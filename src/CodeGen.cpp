#include "CodeGen.h"

#include <llvm/ADT/DepthFirstIterator.h>
#include <llvm/ADT/SmallPtrSet.h>
#include <llvm/Analysis/ConstantFolding.h>
#include <llvm/IR/Constants.h>
#include <llvm/IR/DebugInfoMetadata.h>
#include <llvm/IR/DerivedTypes.h>
#include <llvm/IR/Function.h>
#include <llvm/IR/GlobalValue.h>
#include <llvm/IR/Instructions.h>
#include <llvm/IR/Intrinsics.h>
#include <llvm/IR/LegacyPassManager.h>
#include <llvm/IR/Operator.h>
#include <llvm/IR/Verifier.h>
#include <llvm/MC/TargetRegistry.h>
#include <llvm/Passes/PassBuilder.h>
#include <llvm/Support/CodeGen.h>
#include <llvm/Support/FileSystem.h>
#include <llvm/Support/TargetSelect.h>
#include <llvm/Support/raw_ostream.h>
#include <llvm/Target/TargetOptions.h>
#include <llvm/TargetParser/Host.h>
#include <llvm/TargetParser/Triple.h>

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdlib>
#include <limits>
#include <utility>

using namespace stobx;

namespace {

struct PrefixGuard {
    std::string& ref;
    std::string saved;
    PrefixGuard(std::string& r, const std::string& n) : ref(r), saved(r) { ref = n; }
    ~PrefixGuard() { ref = saved; }
};

struct SpeculativeGuard {
    bool& ref;
    bool saved;
    explicit SpeculativeGuard(bool& r, bool val = true) : ref(r), saved(r) { ref = val; }
    ~SpeculativeGuard() { ref = saved; }
};

struct ConstEvalDepthGuard {
    int& depth;
    bool ok = true;
    explicit ConstEvalDepthGuard(int& d, int maxDepth) : depth(d) {
        if (++depth > maxDepth) {
            ok = false;
        }
    }
    ~ConstEvalDepthGuard() {
        if (depth > 0) --depth;
    }
};

std::string joinPath(const std::vector<std::string>& parts, const std::string& sep = "__") {
    std::string out;
    for (std::size_t i = 0; i < parts.size(); ++i) {
        if (i > 0) out += sep;
        out += parts[i];
    }
    return out;
}

std::string stripQuotes(const std::string& raw) {
    if (raw.size() >= 2 && raw.front() == '"' && raw.back() == '"') {
        return raw.substr(1, raw.size() - 2);
    }
    return raw;
}

int hexDigitValue(char ch) noexcept {
    const unsigned char uc = static_cast<unsigned char>(ch);
    if (uc >= '0' && uc <= '9') return uc - '0';
    if (uc >= 'a' && uc <= 'f') return 10 + (uc - 'a');
    if (uc >= 'A' && uc <= 'F') return 10 + (uc - 'A');
    return -1;
}

void appendUtf8Codepoint(std::string& out, uint32_t cp) {
    if (cp <= 0x7FU) {
        out.push_back(static_cast<char>(cp));
    } else if (cp <= 0x7FFU) {
        out.push_back(static_cast<char>(0xC0U | (cp >> 6)));
        out.push_back(static_cast<char>(0x80U | (cp & 0x3FU)));
    } else if (cp <= 0xFFFFU) {
        out.push_back(static_cast<char>(0xE0U | (cp >> 12)));
        out.push_back(static_cast<char>(0x80U | ((cp >> 6) & 0x3FU)));
        out.push_back(static_cast<char>(0x80U | (cp & 0x3FU)));
    } else {
        out.push_back(static_cast<char>(0xF0U | (cp >> 18)));
        out.push_back(static_cast<char>(0x80U | ((cp >> 12) & 0x3FU)));
        out.push_back(static_cast<char>(0x80U | ((cp >> 6) & 0x3FU)));
        out.push_back(static_cast<char>(0x80U | (cp & 0x3FU)));
    }
}

std::string decodeStringEscapesCharByChar(const std::string& rawBody) {
    std::string out;
    out.reserve(rawBody.size());
    std::size_t i = 0;
    while (i < rawBody.size()) {
        const char ch = rawBody[i];
        if (ch != '\\') {
            out.push_back(ch);
            ++i;
            continue;
        }
        if (i + 1 >= rawBody.size()) {
            out.push_back('\\');
            break;
        }
        const char esc = rawBody[i + 1];
        switch (esc) {
            case 'n': out.push_back('\n'); i += 2; break;
            case 't': out.push_back('\t'); i += 2; break;
            case 'r': out.push_back('\r'); i += 2; break;
            case '0': out.push_back('\0'); i += 2; break;
            case '\\': out.push_back('\\'); i += 2; break;
            case '\'': out.push_back('\''); i += 2; break;
            case '"': out.push_back('"'); i += 2; break;
            case 'x': {
                if (i + 3 < rawBody.size()) {
                    const int h1 = hexDigitValue(rawBody[i + 2]);
                    const int h2 = hexDigitValue(rawBody[i + 3]);
                    if (h1 >= 0 && h2 >= 0) {
                        out.push_back(static_cast<char>((h1 << 4) | h2));
                        i += 4;
                        break;
                    }
                }
                out.push_back('\\');
                out.push_back('x');
                i += 2;
                break;
            }
            case 'u': {
                if (i + 3 < rawBody.size() && rawBody[i + 2] == '{') {
                    const std::size_t closeBrace = rawBody.find('}', i + 3);
                    if (closeBrace != std::string::npos && closeBrace > i + 3) {
                        uint32_t cp = 0;
                        bool valid = true;
                        for (std::size_t k = i + 3; k < closeBrace; ++k) {
                            const int hv = hexDigitValue(rawBody[k]);
                            if (hv < 0 || cp > 0x10FFFFU / 16U) {
                                valid = false;
                                break;
                            }
                            cp = (cp << 4) | static_cast<uint32_t>(hv);
                        }
                        if (valid && cp <= 0x10FFFFU) {
                            appendUtf8Codepoint(out, cp);
                            i = closeBrace + 1;
                            break;
                        }
                    }
                } else if (i + 5 < rawBody.size()) {
                    uint32_t cp = 0;
                    bool valid = true;
                    for (int k = 0; k < 4; ++k) {
                        const int hv = hexDigitValue(rawBody[i + 2 + static_cast<std::size_t>(k)]);
                        if (hv < 0) {
                            valid = false;
                            break;
                        }
                        cp = (cp << 4) | static_cast<uint32_t>(hv);
                    }
                    if (valid && cp <= 0x10FFFFU) {
                        appendUtf8Codepoint(out, cp);
                        i += 6;
                        break;
                    }
                }
                out.push_back('\\');
                out.push_back('u');
                i += 2;
                break;
            }
            default:
                out.push_back(esc);
                i += 2;
                break;
        }
    }
    return out;
}

unsigned char decodeCharEscape(const std::string& body) {
    if (body.empty()) return 0;
    const std::string decoded = decodeStringEscapesCharByChar(body);
    if (decoded.empty()) return 0;
    return static_cast<unsigned char>(decoded.front());
}

std::string stripMangledPrefixForDisplay(const std::string& sym) {
    const std::size_t pos = sym.rfind("__");
    if (pos != std::string::npos && pos + 2 < sym.size()) {
        return sym.substr(pos + 2);
    }
    return sym;
}

bool parseIntLiteral(const std::string& raw, uint64_t& outMag, bool& outNeg) {
    outMag = 0;
    outNeg = false;
    std::string s;
    s.reserve(raw.size());
    for (char c : raw) {
        if (c != '_') s.push_back(c);
    }
    if (s.empty()) return false;
    std::size_t idx = 0;
    if (s[idx] == '-') {
        outNeg = true;
        ++idx;
    } else if (s[idx] == '+') {
        ++idx;
    }
    if (idx >= s.size()) return false;

    int base = 10;
    if (s[idx] == '0' && idx + 1 < s.size()) {
        const char p = static_cast<char>(std::tolower(static_cast<unsigned char>(s[idx + 1])));
        if (p == 'x') { base = 16; idx += 2; }
        else if (p == 'b') { base = 2; idx += 2; }
        else if (p == 'o') { base = 8; idx += 2; }
    }
    if (idx >= s.size()) return false;

    uint64_t val = 0;
    for (; idx < s.size(); ++idx) {
        const unsigned char uc = static_cast<unsigned char>(s[idx]);
        int digit = -1;
        if (std::isdigit(uc)) digit = uc - '0';
        else if (uc >= 'a' && uc <= 'f') digit = 10 + (uc - 'a');
        else if (uc >= 'A' && uc <= 'F') digit = 10 + (uc - 'A');
        if (digit < 0 || digit >= base) return false;
        const uint64_t ub = static_cast<uint64_t>(base);
        const uint64_t ud = static_cast<uint64_t>(digit);
        if (val > (std::numeric_limits<uint64_t>::max() - ud) / ub) return false;
        val = val * ub + ud;
    }
    outMag = val;
    return true;
}

bool literalFitsInt(uint64_t mag, bool neg, unsigned bw, bool isSigned) {
    if (bw == 0 || bw > 64) return true;
    if (isSigned) {
        const uint64_t limit = (bw == 64) ? (1ULL << 63) : (1ULL << (bw - 1));
        return neg ? (mag <= limit) : (mag <= limit - 1);
    }
    if (neg) return mag == 0;
    return bw == 64 || mag <= ((1ULL << bw) - 1);
}

uint64_t fpToIntSat(double dv, bool isSigned, unsigned bw) {
    if (bw == 0 || bw > 64) bw = 64;
    if (std::isnan(dv)) return 0;
    if (isSigned) {
        const double lim = std::ldexp(1.0, static_cast<int>(bw) - 1);
        if (dv <= -lim) return static_cast<uint64_t>(llvm::APInt::getSignedMinValue(bw).getSExtValue());
        if (dv >= lim) return static_cast<uint64_t>(llvm::APInt::getSignedMaxValue(bw).getSExtValue());
        return static_cast<uint64_t>(static_cast<int64_t>(dv));
    }
    if (dv <= 0.0) return 0;
    if (dv >= std::ldexp(1.0, static_cast<int>(bw))) return llvm::APInt::getMaxValue(bw).getZExtValue();
    return static_cast<uint64_t>(dv);
}

bool parseFloatLiteral(const std::string& raw, double& outVal) {
    std::string cleaned;
    cleaned.reserve(raw.size());
    for (char c : raw) {
        if (c != '_') cleaned.push_back(c);
    }
    if (cleaned.empty()) return false;

    uint64_t intMag = 0;
    bool intNeg = false;
    if (parseIntLiteral(cleaned, intMag, intNeg)) {
        outVal = intNeg ? -static_cast<double>(intMag) : static_cast<double>(intMag);
        return true;
    }

    char* endPtr = nullptr;
    const double v = std::strtod(cleaned.c_str(), &endPtr);
    if (endPtr == cleaned.c_str() || *endPtr != '\0') return false;
    outVal = v;
    return true;
}

bool sameTypeStructure(const CodeGen::TypeInfo& a, const CodeGen::TypeInfo& b) {
    if (a.pointerDepth != b.pointerDepth || a.isArray != b.isArray) return false;
    if (a.isArray) {
        if (a.hasArraySize != b.hasArraySize) return false;
        if (a.hasArraySize && a.arraySize != b.arraySize) return false;
        if (a.elementType && b.elementType) {
            return sameTypeStructure(*a.elementType, *b.elementType);
        }
        return (!a.elementType && !b.elementType && a.name == b.name);
    }
    if (a.kind != b.kind) return false;
    if (a.id.isValid() && b.id.isValid()) {
        return a.id == b.id;
    }
    if (a.kind == CodeGen::TypeInfo::Kind::Struct ||
        a.kind == CodeGen::TypeInfo::Kind::Union ||
        a.kind == CodeGen::TypeInfo::Kind::Enum) {
        return a.name == b.name;
    }
    return a.bitWidth == b.bitWidth;
}

} // namespace

CodeGen::TypeInfo CodeGen::cloneNestedArrayType(const TypeInfo& src) {
    TypeInfo copy = src;
    if (src.elementType) {
        copy.elementType = std::make_shared<TypeInfo>(cloneNestedArrayType(*src.elementType));
    }
    if (src.fnReturnType) {
        copy.fnReturnType = std::make_shared<TypeInfo>(cloneNestedArrayType(*src.fnReturnType));
    }
    return copy;
}

CodeGen::CodeGen(const std::string& moduleName, const std::string& cpuName)
    : module(std::make_unique<llvm::Module>(moduleName, context)),
      builder(std::make_unique<llvm::IRBuilder<>>(context)) {
    configureTarget(cpuName);
}

CodeGen::~CodeGen() {
    if (diBuilder && !debugInfoFinalized) {
        diBuilder->finalize();
        debugInfoFinalized = true;
    }
}

std::string CodeGen::fullTypeCacheKey(const TypeInfo& info) const {
    std::string key = std::to_string(static_cast<int>(info.kind)) + ":" +
                      std::to_string(info.bitWidth) + ":" +
                      std::to_string(info.pointerDepth) + ":" +
                      (info.isArray ? "A" : "S") + ":" +
                      (info.hasArraySize ? std::to_string(info.arraySize) : "0") + ":" +
                      (info.isMutable ? "M" : "I") + ":";
    for (bool m : info.innerMut) {
        key += (m ? "M" : "I");
    }
    key += ":" + info.name;
    if (info.elementType) {
        key += "<" + fullTypeCacheKey(*info.elementType) + ">";
    }
    if (info.hasFnSignature) {
        key += std::string(":FN(") + (info.fnIsVariadic ? "V" : "F") + ";";
        for (const auto& pt : info.fnParamTypes) {
            key += fullTypeCacheKey(pt) + ",";
        }
        key += "->";
        key += info.fnReturnType ? fullTypeCacheKey(*info.fnReturnType) : "void";
        key += ")";
    }
    return key;
}

CodeGen::TypeId CodeGen::assignTypeId(const TypeInfo& info) {
    const std::string key = fullTypeCacheKey(info);
    auto it = canonicalTypeIds.find(key);
    if (it != canonicalTypeIds.end()) {
        return TypeId{it->second};
    }
    const uint32_t fresh = nextTypeIdCounter++;
    canonicalTypeIds[key] = fresh;
    return TypeId{fresh};
}

CodeGen::TypeInfo CodeGen::realArrayType(llvm::Value* v, const TypeInfo& ty) const {
    if (v) {
        const llvm::Value* stripped = v->stripPointerCasts();
        auto it = decayedArrayMap.find(stripped);
        if (it != decayedArrayMap.end() && it->second.valid &&
            activeDecayedArrayKeys.count(stripped) != 0) {
            return cloneNestedArrayType(it->second.arrayType);
        }
        auto rawIt = decayedArrayMap.find(v);
        if (rawIt != decayedArrayMap.end() && rawIt->second.valid &&
            activeDecayedArrayKeys.count(v) != 0) {
            return cloneNestedArrayType(rawIt->second.arrayType);
        }
    }
    return cloneNestedArrayType(ty);
}

void CodeGen::registerDecayedArrayEntry(llvm::Value* addr, const TypeInfo& arrTy) {
    if (!addr || speculativeMode) return;

    invalidateDecayedArrayEntry(addr);

    DecayedArrayRecord rec;
    rec.arrayType = cloneNestedArrayType(arrTy);
    rec.valid = true;
    rec.generation = ++decayedArrayGeneration;

    const llvm::Value* stripped = addr->stripPointerCasts();
    decayedArrayMap[stripped] = rec;
    activeDecayedArrayKeys.insert(stripped);
    if (!scopeDecayedArrayKeys.empty()) {
        scopeDecayedArrayKeys.back().push_back(stripped);
    }

    if (stripped != addr) {
        decayedArrayMap[addr] = rec;
        activeDecayedArrayKeys.insert(addr);
        if (!scopeDecayedArrayKeys.empty()) {
            scopeDecayedArrayKeys.back().push_back(addr);
        }
    }
}

void CodeGen::invalidateDecayedArrayEntry(const llvm::Value* addr) {
    if (!addr) return;

    const llvm::Value* stripped = addr->stripPointerCasts();
    activeDecayedArrayKeys.erase(stripped);
    decayedArrayMap.erase(stripped);

    if (stripped != addr) {
        activeDecayedArrayKeys.erase(addr);
        decayedArrayMap.erase(addr);
    }
}

void CodeGen::clearDecayedArrayState() {
    decayedArrayMap.clear();
    activeDecayedArrayKeys.clear();
    scopeDecayedArrayKeys.clear();
    lastValueIsDecayedArray = false;
    lastDecayType = TypeInfo{};
}

bool CodeGen::isReservedLibcSymbol(const std::string& sym) const noexcept {
    static const std::unordered_set<std::string> kReserved = {
        "exit", "write", "_write", "malloc", "calloc", "realloc", "free",
        "memcpy", "memmove", "memset", "memcmp",
        "strlen", "strcmp", "strncmp", "strcpy", "strncpy", "strcat", "strncat",
        "printf", "snprintf", "vsnprintf", "puts", "putchar", "getchar", "fopen", "fclose", "fread", "fwrite",
        "abort", "abs", "labs", "llabs", "rand", "srand", "atoi", "atol", "atoll", "strtol", "strtoul"
    };
    return kReserved.count(sym) != 0;
}

bool CodeGen::isTargetWindows() const noexcept {
    if (targetMachine) {
        return targetMachine->getTargetTriple().isOSWindows();
    }
    if (!targetTripleStr.empty()) {
        return llvm::Triple(targetTripleStr).isOSWindows();
    }
#if defined(_WIN32)
    return true;
#else
    return false;
#endif
}

bool CodeGen::isBlockReachable(llvm::BasicBlock* bb) const {
    if (!bb || !currentFunction || currentFunction->empty()) return false;
    llvm::SmallPtrSet<llvm::BasicBlock*, 32> visited;
    for (llvm::BasicBlock* b : llvm::depth_first(&currentFunction->getEntryBlock())) {
        visited.insert(b);
    }
    return visited.count(bb) != 0;
}

bool CodeGen::computeCheckedArrayElements(const TypeInfo& arrTy, uint64_t& outElements, const Span& span) {
    outElements = 1ULL;
    const TypeInfo* cur = &arrTy;
    while (cur && cur->isArray && cur->pointerDepth == 0) {
        if (!cur->hasArraySize || cur->arraySize == 0) {
            reportErrorAt("C011", "Array dimension size must be a positive constant", span);
            return false;
        }
        if (cur->arraySize > kMaxArrayElements || outElements > kMaxArrayElements / cur->arraySize) {
            reportErrorAt("C011", "Nested array element count exceeds maximum allowed elements", span);
            return false;
        }
        outElements *= cur->arraySize;
        cur = cur->elementType.get();
    }
    return true;
}

bool CodeGen::checkedByteSize(llvm::Type* llvmTy, uint64_t& outBytes, const Span& span) {
    outBytes = 0;
    if (!llvmTy || llvmTy->isVoidTy()) return true;
    const llvm::DataLayout& dl = module->getDataLayout();
    if (auto* arrTy = llvm::dyn_cast<llvm::ArrayType>(llvmTy)) {
        const uint64_t count = arrTy->getNumElements();
        uint64_t elemBytes = 0;
        if (!checkedByteSize(arrTy->getElementType(), elemBytes, span)) return false;
        if (elemBytes > 0 && count > std::numeric_limits<uint64_t>::max() / elemBytes) {
            reportErrorAt("C011", "Array byte size overflows 64-bit address space", span);
            return false;
        }
        outBytes = count * elemBytes;
        return true;
    }
    outBytes = dl.getTypeAllocSize(llvmTy);
    return true;
}

bool CodeGen::validateArrayAllocationSize(const TypeInfo& arrTy, bool stackAlloc, const Span& span) {
    if (!arrTy.isArray || arrTy.pointerDepth != 0) return true;
    uint64_t totalElems = 0;
    if (!computeCheckedArrayElements(arrTy, totalElems, span)) {
        return false;
    }
    llvm::Type* llvmArrTy = resolveLLVMType(arrTy);
    if (!llvmArrTy) return true;
    uint64_t bytes = 0;
    if (!checkedByteSize(llvmArrTy, bytes, span)) {
        return false;
    }
    if (stackAlloc && bytes > kMaxStackAllocBytes) {
        reportErrorAt(
            "C011",
            "Stack array allocation of " + std::to_string(bytes) +
            " bytes exceeds stack limit (" + std::to_string(kMaxStackAllocBytes) + " bytes)",
            span
        );
        return false;
    }
    return true;
}

void CodeGen::emitAggregateZero(llvm::Value* dstPtr, llvm::Type* llvmTy, const Span& span) {
    if (!dstPtr || !llvmTy || llvmTy->isVoidTy() || !requireInsertBlock(span, "emitAggregateZero")) return;
    uint64_t bytes = 0;
    if (!checkedByteSize(llvmTy, bytes, span) || bytes == 0) return;
    if (bytes > kLargeAggregateThresholdBytes) {
        builder->CreateMemSet(
            dstPtr,
            llvm::ConstantInt::get(getInt8Type(), 0, false),
            llvm::ConstantInt::get(getIntPtrType(), bytes, false),
            llvm::MaybeAlign(),
            false
        );
    } else {
        builder->CreateStore(llvm::Constant::getNullValue(llvmTy), dstPtr);
    }
}

void CodeGen::emitAggregateCopy(llvm::Value* dstPtr, llvm::Value* srcPtr, llvm::Type* llvmTy, const Span& span) {
    if (!dstPtr || !srcPtr || !llvmTy || llvmTy->isVoidTy() || !requireInsertBlock(span, "emitAggregateCopy")) return;
    uint64_t bytes = 0;
    if (!checkedByteSize(llvmTy, bytes, span) || bytes == 0) return;
    if (bytes > kLargeAggregateThresholdBytes) {
        builder->CreateMemMove(
            dstPtr,
            llvm::MaybeAlign(),
            srcPtr,
            llvm::MaybeAlign(),
            llvm::ConstantInt::get(getIntPtrType(), bytes, false),
            false
        );
    } else {
        llvm::Value* loaded = builder->CreateLoad(llvmTy, srcPtr, "agg.copy.load");
        builder->CreateStore(loaded, dstPtr);
    }
}

void CodeGen::applyFunctionSecurityAttributes(llvm::Function* fn, bool isMain) {
    if (!fn) return;
    fn->addFnAttr("probe-stack", "inline-asm");
    fn->addFnAttr("stack-probe-size", "4096");
    if (!isMain) {
        fn->addFnAttr(llvm::Attribute::StackProtectStrong);
    }
}

bool CodeGen::canEscapedLocalPointer(llvm::Value* val, const TypeInfo& ty) const {
    if (!val || !ty.isPointer()) return false;
    std::vector<const llvm::Value*> worklist;
    std::unordered_set<const llvm::Value*> visited;
    worklist.push_back(val);

    while (!worklist.empty() && visited.size() < 64) {
        const llvm::Value* cur = worklist.back();
        worklist.pop_back();
        if (!cur) continue;
        cur = cur->stripPointerCasts();
        if (!visited.insert(cur).second) continue;

        if (isStackLocalAddress(const_cast<llvm::Value*>(cur))) return true;
        if (localStackAllocas.count(cur) != 0) return true;

        if (const auto* gep = llvm::dyn_cast<llvm::GEPOperator>(cur)) {
            worklist.push_back(gep->getPointerOperand());
        } else if (const auto* li = llvm::dyn_cast<llvm::LoadInst>(cur)) {
            const llvm::Value* ptrOp = li->getPointerOperand()->stripPointerCasts();
            if (localPointerHolders.count(ptrOp) != 0) {
                return true;
            }
        } else if (const auto* phi = llvm::dyn_cast<llvm::PHINode>(cur)) {
            for (unsigned i = 0; i < phi->getNumIncomingValues(); ++i) {
                worklist.push_back(phi->getIncomingValue(i));
            }
        } else if (const auto* sel = llvm::dyn_cast<llvm::SelectInst>(cur)) {
            worklist.push_back(sel->getTrueValue());
            worklist.push_back(sel->getFalseValue());
        }
    }
    return false;
}

void CodeGen::emitSignedIntegerLiteral(uint64_t mag, bool neg, const Span& span) {
    if (activeExpectedType && activeExpectedType->kind == TypeInfo::Kind::Bool &&
        activeExpectedType->pointerDepth == 0 && !activeExpectedType->isArray) {
        lastTypeInfo = makeBuiltinTypeInfo("bool");
        lastValue = llvm::ConstantInt::get(getBoolType(), (mag != 0) ? 1ULL : 0ULL, false);
        lastValueIsPointer = false;
        lastValueIsLValue = false;
        lastValueIsMutable = false;
        return;
    }

    if (activeExpectedType && activeExpectedType->isIntegerLike() && activeExpectedType->kind != TypeInfo::Kind::Bool) {
        lastTypeInfo = *activeExpectedType;
        lastTypeInfo.isMutable = false;
        llvm::Type* llvmIntTy = resolveLLVMType(lastTypeInfo);
        if (!llvmIntTy || !llvmIntTy->isIntegerTy()) {
            lastTypeInfo = makeBuiltinTypeInfo("i64");
            llvmIntTy = getInt64Type();
        }
        const unsigned bw = llvmIntTy->getIntegerBitWidth();
        if (!literalFitsInt(mag, neg, bw, isSignedIntType(lastTypeInfo))) {
            reportWarningAt("W002", "Integer literal does not fit in '" +
                lastTypeInfo.toString() + "' and will be truncated", span);
        }
        const uint64_t bits = neg ? (0ULL - mag) : mag;
        lastValue = llvm::ConstantInt::get(context, llvm::APInt(64, bits).zextOrTrunc(bw));
        lastValueIsPointer = false;
        lastValueIsLValue = false;
        lastValueIsMutable = false;
        return;
    }

    if (neg) {
        if (mag > static_cast<uint64_t>(std::numeric_limits<int64_t>::max()) + 1ULL) {
            reportErrorAt("C005", "Negative integer literal out of range", span);
            lastTypeInfo = makeBuiltinTypeInfo("i64");
            lastValue = getDefaultZeroConstant(lastTypeInfo);
            lastValueIsPointer = false;
            lastValueIsLValue = false;
            lastValueIsMutable = false;
            return;
        }
        lastTypeInfo = makeBuiltinTypeInfo("i64");
        const uint64_t bits = (mag == static_cast<uint64_t>(std::numeric_limits<int64_t>::max()) + 1ULL)
            ? static_cast<uint64_t>(std::numeric_limits<int64_t>::min())
            : (0ULL - mag);
        lastValue = llvm::ConstantInt::get(getInt64Type(), bits, true);
    } else if (mag > static_cast<uint64_t>(std::numeric_limits<int64_t>::max())) {
        lastTypeInfo = makeBuiltinTypeInfo("u64");
        lastValue = llvm::ConstantInt::get(getInt64Type(), mag, false);
    } else {
        lastTypeInfo = makeBuiltinTypeInfo("i64");
        lastValue = llvm::ConstantInt::get(getInt64Type(), mag, true);
    }
    lastValueIsPointer = false;
    lastValueIsLValue = false;
    lastValueIsMutable = false;
}

void CodeGen::registerImplMethods(ImplBlockASTNode& node, bool emitBodies) {
    const std::string targetRaw = node.targetType;
    const std::string ownerName = applyModulePrefix(targetRaw);

    TypeInfo selfBaseTy = makeBuiltinTypeInfo(targetRaw, node.span);
    if (selfBaseTy.name.empty() && !ownerName.empty()) {
        selfBaseTy.name = ownerName;
    }
    if (selfBaseTy.pointerDepth > 1 || (selfBaseTy.pointerDepth == 1 && selfBaseTy.kind == TypeInfo::Kind::Pointer)) {
        reportErrorAt("C012", "Method receiver cannot be a multi-level pointer '" + selfBaseTy.toString() + "'", node.span);
        return;
    }
    if (!selfBaseTy.isPointer() && !selfBaseTy.isArray &&
        (selfBaseTy.kind == TypeInfo::Kind::Struct || selfBaseTy.kind == TypeInfo::Kind::Union)) {
        finalizeStructOrUnionBody(selfBaseTy.name, node.span);
    }

    const bool selfMut = selfBaseTy.isMutable;
    TypeInfo selfPtrTy = selfBaseTy.isPointer() ? selfBaseTy : selfBaseTy.pointerTo(selfMut);
    selfPtrTy.isMutable = selfMut;

    for (const auto& methodPtr : node.methods) {
        if (!methodPtr) continue;
        const std::string mSym = methodSymbolName(ownerName, methodPtr->name);
        TypeInfo mRet = resolveTypeSpec(methodPtr->returnTypeSpec, methodPtr->returnType, methodPtr->span);
        if (!mRet.isPointer() && !mRet.isArray &&
            (mRet.kind == TypeInfo::Kind::Struct || mRet.kind == TypeInfo::Kind::Union)) {
            finalizeStructOrUnionBody(mRet.name, methodPtr->span);
        }

        const bool hasSelf = std::any_of(
            methodPtr->parameters.begin(),
            methodPtr->parameters.end(),
            [](const auto& p) { return p && p->name == "self"; }
        );

        TypeInfo effectiveSelfTy = selfPtrTy;
        if (hasSelf) {
            for (const auto& p : methodPtr->parameters) {
                if (p && p->name == "self") {
                    const bool explicitMut = p->isMutable || p->typeSpec.isMutable;
                    if (p->typeSpec.pointerDepth > 1) {
                        reportErrorAt("C012", "Method 'self' cannot be a multi-level pointer", p->span.isValid() ? p->span : methodPtr->span);
                    }
                    if (selfBaseTy.isPointer()) {
                        effectiveSelfTy = selfBaseTy;
                        effectiveSelfTy.isMutable = explicitMut || selfBaseTy.isMutable;
                    } else {
                        effectiveSelfTy = selfBaseTy.pointerTo(explicitMut);
                        effectiveSelfTy.isMutable = explicitMut;
                    }
                    break;
                }
            }
        }

        std::vector<TypeInfo> mParams;
        std::vector<std::string> mNames;
        if (hasSelf) {
            mParams.push_back(effectiveSelfTy);
            mNames.push_back("self");
        }

        for (const auto& p : methodPtr->parameters) {
            if (!p || p->name == "self") continue;
            TypeInfo pt = resolveTypeSpec(p->typeSpec, p->type, p->span);
            if (!pt.isPointer()) {
                pt.isMutable = p->isMutable || p->typeSpec.isMutable;
            }
            if (!pt.isPointer() && !pt.isArray &&
                (pt.kind == TypeInfo::Kind::Struct || pt.kind == TypeInfo::Kind::Union)) {
                finalizeStructOrUnionBody(pt.name, p->span);
            }
            mParams.push_back(pt);
            mNames.push_back(p->name);
        }

        llvm::Function* mFn = declareFunctionPrototype(
            mSym, mRet, mParams, mNames, false, methodPtr->isExtern, hasSelf, methodPtr->span
        );
        if (emitBodies && !methodPtr->isExtern && mFn && mFn->empty()) {
            emitFunctionBody(*methodPtr, mSym, mRet, mParams, hasSelf, hasSelf ? &effectiveSelfTy : nullptr);
        }
    }
}

void CodeGen::declareTopLevelVariable(VariableDeclarationASTNode& node) {
    if (declaredTopLevelVars.count(&node) != 0) return;
    declaredTopLevelVars.insert(&node);

    const bool isLocalStatic = (scopes.size() > 1) && node.isStatic;
    const std::string rawSym = isLocalStatic && currentFunction
        ? (currentFunction->getName().str() + "." + node.name + "." + std::to_string(staticCounter[currentFunction->getName().str() + "." + node.name]++))
        : applyModulePrefix(node.name);
    const std::string globalSymName = isReservedLibcSymbol(rawSym) ? ("stobx_" + rawSym) : rawSym;

    const bool hasExplicitType = !node.type.empty() || !node.typeSpec.name.empty() ||
                                 node.typeSpec.isFunctionType || node.typeSpec.elementType != nullptr ||
                                 node.typeSpec.pointerDepth > 0;
    TypeInfo varTy;
    if (hasExplicitType) {
        varTy = resolveTypeSpec(node.typeSpec, node.type, node.span);
    } else if (node.value) {
        TypeInfo hint = makeBuiltinTypeInfo("i64");
        TypeInfo cTy;
        llvm::Constant* cInit = evaluateConstantExpr(node.value.get(), hint, &cTy);
        if (cInit) {
            varTy = cTy;
        } else {
            varTy = typeOfExprNoEmit(node.value.get());
        }
    } else {
        varTy = makeBuiltinTypeInfo("i64");
    }

    if (!varTy.isPointer()) {
        varTy.isMutable = node.isMutable || node.typeSpec.isMutable;
    }

    if (!varTy.isPointer() && !varTy.isArray &&
        (varTy.kind == TypeInfo::Kind::Struct || varTy.kind == TypeInfo::Kind::Union)) {
        finalizeStructOrUnionBody(varTy.name, node.span);
    }

    if (varTy.isArray && varTy.pointerDepth == 0) {
        validateArrayAllocationSize(varTy, false, node.span);
    }

    llvm::Type* llvmTy = resolveLLVMType(varTy);
    if (!llvmTy || llvmTy->isVoidTy()) {
        varTy = makeBuiltinTypeInfo("i64");
        llvmTy = getInt64Type();
    }

    llvm::Constant* initConst = nullptr;
    bool needsRuntimeInit = false;

    if (node.value) {
        TypeInfo constTy;
        initConst = evaluateConstantExpr(node.value.get(), varTy, &constTy, false);
        if (initConst) {
            if (varTy.kind == TypeInfo::Kind::Bool && varTy.pointerDepth == 0 && !varTy.isArray) {
                if (auto* ci = llvm::dyn_cast<llvm::ConstantInt>(initConst)) {
                    initConst = llvm::ConstantInt::get(getBoolType(), !ci->isZero() ? 1ULL : 0ULL, false);
                } else if (auto* cfp = llvm::dyn_cast<llvm::ConstantFP>(initConst)) {
                    initConst = llvm::ConstantInt::get(getBoolType(), !cfp->isZero() ? 1ULL : 0ULL, false);
                }
            } else if (initConst->getType() != llvmTy) {
                if (auto* ci = llvm::dyn_cast<llvm::ConstantInt>(initConst)) {
                    if (llvmTy->isIntegerTy()) {
                        const unsigned bw = llvmTy->getIntegerBitWidth();
                        initConst = llvm::ConstantInt::get(
                            context,
                            isSignedIntType(constTy) ? ci->getValue().sextOrTrunc(bw) : ci->getValue().zextOrTrunc(bw)
                        );
                    } else if (llvmTy->isFloatingPointTy()) {
                        const double dv = isSignedIntType(constTy)
                            ? static_cast<double>(ci->getSExtValue())
                            : static_cast<double>(ci->getZExtValue());
                        initConst = llvm::ConstantFP::get(llvmTy, dv);
                    } else if (llvmTy->isPointerTy()) {
                        reportErrorAt("C005", "Cannot implicitly convert integer to pointer in global initializer", node.span);
                        initConst = llvm::ConstantPointerNull::get(getPtrType());
                    }
                } else if (auto* cfp = llvm::dyn_cast<llvm::ConstantFP>(initConst)) {
                    if (llvmTy->isFloatingPointTy()) {
                        initConst = llvm::ConstantFP::get(llvmTy, cfp->getValueAPF().convertToDouble());
                    } else if (llvmTy->isIntegerTy()) {
                        reportWarningAt("W009", "Implicit float to integer conversion in global initializer", node.span);
                        const unsigned bw = llvmTy->getIntegerBitWidth();
                        initConst = llvm::ConstantInt::get(
                            context,
                            llvm::APInt(64, fpToIntSat(cfp->getValueAPF().convertToDouble(), isSignedIntType(varTy), bw)).zextOrTrunc(bw)
                        );
                    }
                } else if (initConst->getType()->isPointerTy() && llvmTy->isPointerTy()) {
                    if (!varTy.isPointer() && varTy.isStringType()) {
                        initConst = llvm::ConstantPointerNull::get(getPtrType());
                    }
                }
            }
            if (initConst && varTy.isPointer() && varTy.isMutable && dynamic_cast<StringASTNode*>(node.value.get())) {
                reportErrorAt("C002", "Cannot initialize mutable pointer with string literal", node.span);
            }
            if (!initConst || initConst->getType() != llvmTy) {
                initConst = getDefaultZeroConstant(varTy);
                if (initConst->getType() != llvmTy) {
                    initConst = llvm::Constant::getNullValue(llvmTy);
                }
                needsRuntimeInit = true;
            }
        } else {
            initConst = getDefaultZeroConstant(varTy);
            if (initConst->getType() != llvmTy) {
                initConst = llvm::Constant::getNullValue(llvmTy);
            }
            needsRuntimeInit = true;
        }
    } else {
        initConst = getDefaultZeroConstant(varTy);
        if (initConst->getType() != llvmTy) {
            initConst = llvm::Constant::getNullValue(llvmTy);
        }
    }

    const bool effectiveMutable = node.isMutable || node.typeSpec.isMutable;
    const bool isConstGlobal = (!effectiveMutable && !node.isStatic && !needsRuntimeInit &&
                                  !varTy.isPointer() && !varTy.isArray && varTy.kind != TypeInfo::Kind::Struct && varTy.kind != TypeInfo::Kind::Union);
    llvm::GlobalValue::LinkageTypes linkage = isLocalStatic
        ? llvm::GlobalValue::PrivateLinkage
        : llvm::GlobalValue::ExternalLinkage;

    llvm::GlobalVariable* gv = module->getNamedGlobal(globalSymName);
    if (gv) {
        if (gv->getValueType() != llvmTy) {
            reportErrorAt("C013", "Conflicting global declaration for '" + globalSymName + "'", node.span);
        }
        if (initConst && gv->isDeclaration()) {
            gv->setInitializer(initConst);
            gv->setConstant(isConstGlobal);
        }
    } else {
        gv = new llvm::GlobalVariable(
            *module,
            llvmTy,
            isConstGlobal,
            linkage,
            initConst,
            globalSymName
        );
    }

    if (needsRuntimeInit && node.value) {
        if (isLocalStatic && currentFunction && builder->GetInsertBlock()) {
            llvm::GlobalVariable* guardGV = new llvm::GlobalVariable(
                *module,
                getBoolType(),
                false,
                llvm::GlobalValue::PrivateLinkage,
                llvm::ConstantInt::get(getBoolType(), 0, false),
                globalSymName + ".init_guard"
            );
            llvm::Value* alreadyInit = builder->CreateLoad(getBoolType(), guardGV, "static.guard.load");
            llvm::BasicBlock* initBB = llvm::BasicBlock::Create(context, "static.init", currentFunction);
            llvm::BasicBlock* contBB = llvm::BasicBlock::Create(context, "static.cont", currentFunction);
            builder->CreateCondBr(alreadyInit, contBB, initBB);

            builder->SetInsertPoint(initBB);
            TypeInfo initTy;
            llvm::Value* initVal = generateExpression(node.value.get(), &initTy, nullptr, nullptr, &varTy);
            initVal = requireValue(initVal, initTy, node.value ? node.value->span : node.span);
            if (varTy.isArray && varTy.pointerDepth == 0) {
                emitArrayCopy(gv, initVal, varTy, &initTy, node.span);
            } else {
                llvm::Value* coerced = castValueToType(initVal, initTy, varTy, node.span);
                builder->CreateStore(coerced, gv);
            }
            builder->CreateStore(llvm::ConstantInt::get(getBoolType(), 1, false), guardGV);
            emitBranchIfNotTerminated(contBB);
            builder->SetInsertPoint(contBB);
        } else {
            pendingRuntimeGlobalInits.push_back(PendingRuntimeGlobalInit{
                gv, varTy, &node, currentModulePrefix
            });
        }
    }

    VarBinding vb;
    vb.pointer = gv;
    vb.llvmType = llvmTy;
    vb.typeInfo = varTy;
    vb.isMutable = effectiveMutable;
    vb.isConst = !effectiveMutable;
    vb.isStatic = node.isStatic;
    vb.isExtern = false;
    vb.isString = varTy.isStringType();
    vb.isStackLocal = false;
    vb.declLine = node.span.isValid() ? node.span.start.line : 1u;
    vb.declColumn = node.span.isValid() ? node.span.start.column : 1u;
    vb.declLength = node.name.empty() ? 1u : static_cast<uint32_t>(CodeGenDiag::utf8CodepointCount(node.name));
    declareVariable(node.name, vb, globalSymName);
}

llvm::Value* CodeGen::requireValue(llvm::Value* v, TypeInfo& t, const Span& s) {
    if (v) return v;
    reportErrorAt("C005", "void value used as a value", s);
    t = makeBuiltinTypeInfo("i64");
    return getDefaultZeroConstant(t);
}

bool CodeGen::isStackLocalAddress(llvm::Value* addr) const {
    if (!addr) return false;
    {
        llvm::Value* base = addr;
        for (int i = 0; i < 16; ++i) {
            base = base->stripPointerCasts();
            if (localStackAllocas.count(base) != 0) return true;
            if (auto* g = llvm::dyn_cast<llvm::GEPOperator>(base)) base = g->getPointerOperand();
            else break;
        }
        if (llvm::isa<llvm::AllocaInst>(base)) return true;
        addr = base;
    }
    if (llvm::isa<llvm::AllocaInst>(addr) || localStackAllocas.count(addr) != 0) return true;
    for (const auto& sc : scopes) {
        for (const auto& kv : sc) {
            if (kv.second.pointer == addr && kv.second.isStackLocal) {
                return true;
            }
        }
    }
    return false;
}

void CodeGen::configureTarget(const std::string& cpuName) {
    llvm::InitializeAllTargetInfos();
    llvm::InitializeAllTargets();
    llvm::InitializeAllTargetMCs();
    llvm::InitializeAllAsmParsers();
    llvm::InitializeAllAsmPrinters();

    if (const char* _envT = std::getenv("STOBX_TARGET_TRIPLE"); _envT && *_envT) {
        targetTripleStr = _envT;
    } else {
        targetTripleStr = llvm::sys::getDefaultTargetTriple();
    }
    llvm::Triple targetTriple(targetTripleStr);

#if defined(LLVM_VERSION_MAJOR) && LLVM_VERSION_MAJOR >= 21
    module->setTargetTriple(targetTriple);
#else
    module->setTargetTriple(targetTripleStr);
#endif

    std::string errStr;
    const llvm::Target* target = llvm::TargetRegistry::lookupTarget(targetTripleStr, errStr);
    if (!target) {
        reportErrorAt("C000", "Failed to lookup LLVM target '" + targetTripleStr + "': " + errStr, Span{});
        return;
    }

    configuredCPU = !cpuName.empty() ? cpuName : std::string("generic");

    llvm::TargetOptions opt;
#if defined(LLVM_VERSION_MAJOR) && LLVM_VERSION_MAJOR >= 21
    targetMachine = std::unique_ptr<llvm::TargetMachine>(
        target->createTargetMachine(targetTriple, configuredCPU, "", opt, llvm::Reloc::PIC_)
    );
#else
    targetMachine = std::unique_ptr<llvm::TargetMachine>(
        target->createTargetMachine(targetTripleStr, configuredCPU, "", opt, llvm::Reloc::PIC_)
    );
#endif
    if (!targetMachine) {
        reportErrorAt("C000", "Failed to create LLVM TargetMachine", Span{});
        return;
    }

    module->setDataLayout(targetMachine->createDataLayout());
}

void CodeGen::generate(ProgramASTNode* program, const std::string& fileName, const std::string& sourceTextArg) {
    diagnostics.clear();
    if (!fileName.empty()) {
        sourceFileName = fileName;
    }
    sourceText = sourceTextArg;
    const std::string modName = module ? module->getName().str() : std::string("stobx_module");
    module = std::make_unique<llvm::Module>(modName, context);
    builder = std::make_unique<llvm::IRBuilder<>>(context);
    if (targetMachine) {
        module->setDataLayout(targetMachine->createDataLayout());
#if defined(LLVM_VERSION_MAJOR) && LLVM_VERSION_MAJOR >= 21
        module->setTargetTriple(targetMachine->getTargetTriple());
#else
        module->setTargetTriple(targetMachine->getTargetTriple().str());
#endif
    } else if (!targetTripleStr.empty()) {
#if defined(LLVM_VERSION_MAJOR) && LLVM_VERSION_MAJOR >= 21
        module->setTargetTriple(llvm::Triple(targetTripleStr));
#else
        module->setTargetTriple(targetTripleStr);
#endif
    }

    diBuilder.reset();
    diCompileUnit = nullptr;
    diMainFile = nullptr;
    diScopeStack.clear();
    diTypeCache.clear();
    debugInfoEnabled = false;
    debugInfoFinalized = false;
    nextTypeIdCounter = 1;
    canonicalTypeIds.clear();
    staticCounter.clear();
    formatStrings.clear();
    stringLiteralCache.clear();
    localStackAllocas.clear();
    clearDecayedArrayState();
    evalAddressCache.clear();

    if (!program) {
        reportErrorAt("C000", "Null program AST passed to CodeGen::generate", Span{});
        return;
    }

    program->accept(*this);
}

bool CodeGen::hasErrors() const noexcept {
    for (const auto& d : diagnostics) {
        if (d.severity == CodeGenSeverity::Error) {
            return true;
        }
    }
    return false;
}

bool CodeGen::hasWarnings() const noexcept {
    for (const auto& d : diagnostics) {
        if (d.severity == CodeGenSeverity::Warning) {
            return true;
        }
    }
    return false;
}

const std::vector<std::string>& CodeGen::getErrors() const {
    if (!legacyErrorsDirty) {
        return cachedLegacyErrors;
    }
    cachedLegacyErrors.clear();
    for (const auto& d : diagnostics) {
        if (d.severity == CodeGenSeverity::Error) {
            cachedLegacyErrors.push_back(
                d.filePath + ":" + std::to_string(d.line) + ":" + std::to_string(d.column) +
                ": [" + d.stage + ":" + d.code + "] " + d.message
            );
        }
    }
    legacyErrorsDirty = false;
    return cachedLegacyErrors;
}

void CodeGen::reportErrorAt(
    const std::string& code,
    const std::string& msg,
    const Span& span,
    const std::string& suggestion,
    const std::string& note,
    const std::string& help
) {
    if (speculativeMode) return;
    const Span& s = span.isValid() ? span : currentSpan;
    const uint32_t line = (s.isValid() && s.start.line > 0u) ? s.start.line : 1u;
    const uint32_t col = (s.isValid() && s.start.column > 0u) ? s.start.column : 1u;
    const uint32_t len = (s.isValid() && s.end.offset > s.start.offset) ? (s.end.offset - s.start.offset) : 1u;

    CodeGenDiagnostic d = CodeGenDiag::makeStageDiagnostic(
        code, "codegen", msg, sourceFileName, line, col, len,
        CodeGenSeverity::Error, suggestion, note, help, sourceText
    );
    bool dup = false;
    const std::size_t n = diagnostics.size();
    for (std::size_t k = n; k > 0 && k + 8 > n; --k) {
        const auto& e = diagnostics[k - 1];
        if (e.code == d.code && e.line == d.line && e.column == d.column && e.message == d.message) { dup = true; break; }
    }
    if (!dup) diagnostics.push_back(std::move(d));
    legacyErrorsDirty = true;
}

void CodeGen::reportWarningAt(
    const std::string& code,
    const std::string& msg,
    const Span& span,
    const std::string& suggestion,
    const std::string& note,
    const std::string& help
) {
    if (speculativeMode) return;
    const Span& s = span.isValid() ? span : currentSpan;
    const uint32_t line = (s.isValid() && s.start.line > 0u) ? s.start.line : 1u;
    const uint32_t col = (s.isValid() && s.start.column > 0u) ? s.start.column : 1u;
    const uint32_t len = (s.isValid() && s.end.offset > s.start.offset) ? (s.end.offset - s.start.offset) : 1u;

    CodeGenDiagnostic d = CodeGenDiag::makeStageDiagnostic(
        code, "codegen", msg, sourceFileName, line, col, len,
        CodeGenSeverity::Warning, suggestion, note, help, sourceText
    );
    bool dup = false;
    const std::size_t n = diagnostics.size();
    for (std::size_t k = n; k > 0 && k + 8 > n; --k) {
        const auto& e = diagnostics[k - 1];
        if (e.code == d.code && e.line == d.line && e.column == d.column && e.message == d.message) { dup = true; break; }
    }
    if (!dup) diagnostics.push_back(std::move(d));
    legacyErrorsDirty = true;
}

bool CodeGen::verifyModuleWithDiagnostics(const std::string& phaseLabel) {
    if (!module) {
        reportErrorAt("C000", "Null LLVM module during " + phaseLabel, Span{});
        return false;
    }
    if (hasErrors()) {
        return false;
    }
    std::string verifyErr;
    llvm::raw_string_ostream rso(verifyErr);
    if (llvm::verifyModule(*module, &rso)) {
        rso.flush();
        reportErrorAt("C000", "LLVM module verification failed (" + phaseLabel + "): " + verifyErr, Span{});
        return false;
    }
    return true;
}

bool CodeGen::requireInsertBlock(const Span& span, const char* contextName) {
    if (!builder->GetInsertBlock()) {
        reportErrorAt(
            "C000",
            std::string("Internal codegen error: missing active basic block in ") + contextName,
            span
        );
        return false;
    }
    return true;
}

void CodeGen::initializeDebugInfo(const std::string& filePath, bool isOptimized) {
    if (!emitDebugInfoFlag) {
        debugInfoEnabled = false;
        return;
    }
    diBuilder = std::make_unique<llvm::DIBuilder>(*module);
    debugInfoFinalized = false;
    diTypeCache.clear();

    std::string dir = ".";
    std::string file = filePath.empty() ? "main.stobx" : filePath;
    const std::size_t slash = file.find_last_of("/\\");
    if (slash != std::string::npos) {
        dir = file.substr(0, slash);
        file = file.substr(slash + 1);
    }

    diMainFile = diBuilder->createFile(file, dir);
    diCompileUnit = diBuilder->createCompileUnit(
        llvm::dwarf::DW_LANG_C,
        diMainFile,
        "stobx compiler",
        isOptimized,
        "",
        0
    );
    diScopeStack.clear();
    diScopeStack.push_back(diCompileUnit);
    debugInfoEnabled = true;

    module->addModuleFlag(llvm::Module::Warning, "Debug Info Version", llvm::DEBUG_METADATA_VERSION);
    module->addModuleFlag(llvm::Module::Warning, "Dwarf Version", 4);
}

void CodeGen::finalizeDebugInfo() {
    if (diBuilder && !debugInfoFinalized) {
        diBuilder->finalize();
        debugInfoFinalized = true;
    }
}

llvm::DIScope* CodeGen::currentDIScope() const noexcept {
    if (!diScopeStack.empty()) {
        return diScopeStack.back();
    }
    if (currentFunction && currentFunction->getSubprogram()) {
        return currentFunction->getSubprogram();
    }
    return diMainFile;
}

void CodeGen::setDebugLocation(const Span& span) {
    if (!debugInfoEnabled || !diBuilder || !currentFunction || !currentFunction->getSubprogram()) {
        return;
    }
    const uint32_t line = (span.isValid() && span.start.line > 0u) ? span.start.line : 1u;
    const uint32_t col = (span.isValid() && span.start.column > 0u) ? span.start.column : 1u;
    setDebugLocation(line, col);
}

void CodeGen::setDebugLocation(uint32_t line, uint32_t column) {
    if (!debugInfoEnabled || !diBuilder || !currentFunction || !currentFunction->getSubprogram()) {
        return;
    }
    llvm::DIScope* scope = currentDIScope();
    if (!scope || llvm::isa<llvm::DICompileUnit>(scope)) {
        return;
    }
    llvm::DILocation* loc = llvm::DILocation::get(context, line > 0 ? line : 1u, column > 0 ? column : 1u, scope);
    builder->SetCurrentDebugLocation(loc);
}

llvm::DIType* CodeGen::getDebugType(const TypeInfo& ty) {
    if (!debugInfoEnabled || !diBuilder) {
        return nullptr;
    }
    if (ty.kind == TypeInfo::Kind::Void && ty.pointerDepth == 0 && !ty.isArray) {
        return nullptr;
    }

    const unsigned ptrBits = getIntPtrType()->getBitWidth();
    const std::string cacheKey = fullTypeCacheKey(ty);
    auto cached = diTypeCache.find(cacheKey);
    if (cached != diTypeCache.end() && cached->second) {
        return cached->second;
    }

    if (ty.isPointer()) {
        llvm::DIType* placeholder = diBuilder->createBasicType("ptr", ptrBits, llvm::dwarf::DW_ATE_unsigned);
        diTypeCache[cacheKey] = placeholder;
        TypeInfo inner = ty.derefOnce();
        llvm::DIType* pointeeDI = nullptr;
        if (!(inner.kind == TypeInfo::Kind::Void && inner.pointerDepth == 0 && !inner.isArray)) {
            pointeeDI = getDebugType(inner);
        }
        llvm::DIType* fullPtrDI = diBuilder->createPointerType(pointeeDI, ptrBits);
        diTypeCache[cacheKey] = fullPtrDI ? fullPtrDI : placeholder;
        return diTypeCache[cacheKey];
    }

    if (ty.isArray && ty.elementType) {
        const uint64_t count = ty.hasArraySize ? ty.arraySize : 1ULL;
        const uint64_t elemBits = module->getDataLayout().getTypeSizeInBits(resolveLLVMType(*ty.elementType));
        llvm::DIType* placeholder = diBuilder->createBasicType("array", count * elemBits, llvm::dwarf::DW_ATE_unsigned);
        diTypeCache[cacheKey] = placeholder;
        llvm::DIType* elemDI = getDebugType(*ty.elementType);
        auto subrange = diBuilder->getOrCreateSubrange(0, static_cast<int64_t>(count));
        llvm::DINodeArray elems = diBuilder->getOrCreateArray({subrange});
        const uint32_t elemAlign = static_cast<uint32_t>(
            module->getDataLayout().getABITypeAlign(resolveLLVMType(*ty.elementType)).value() * 8);
        llvm::DIType* fullArrDI = diBuilder->createArrayType(count * elemBits, elemAlign, elemDI, elems);
        diTypeCache[cacheKey] = fullArrDI ? fullArrDI : placeholder;
        return diTypeCache[cacheKey];
    }

    if (ty.kind == TypeInfo::Kind::Bool) {
        llvm::DIType* d = diBuilder->createBasicType("bool", 1, llvm::dwarf::DW_ATE_boolean);
        diTypeCache[cacheKey] = d;
        return d;
    }
    if (ty.kind == TypeInfo::Kind::Char) {
        llvm::DIType* d = diBuilder->createBasicType("char", 8, llvm::dwarf::DW_ATE_unsigned_char);
        diTypeCache[cacheKey] = d;
        return d;
    }
    if (ty.kind == TypeInfo::Kind::String) {
        llvm::DIType* d = diBuilder->createPointerType(
            diBuilder->createBasicType("char", 8, llvm::dwarf::DW_ATE_signed_char),
            ptrBits
        );
        diTypeCache[cacheKey] = d;
        return d;
    }
    if (ty.kind == TypeInfo::Kind::SignedInt) {
        const unsigned bw = ty.bitWidth ? ty.bitWidth : ptrBits;
        llvm::DIType* d = diBuilder->createBasicType(ty.name.empty() ? "isize" : ty.name, bw, llvm::dwarf::DW_ATE_signed);
        diTypeCache[cacheKey] = d;
        return d;
    }
    if (ty.kind == TypeInfo::Kind::UnsignedInt || ty.kind == TypeInfo::Kind::Enum) {
        const unsigned bw = ty.bitWidth ? ty.bitWidth : ptrBits;
        llvm::DIType* d = diBuilder->createBasicType(ty.name.empty() ? "usize" : ty.name, bw, llvm::dwarf::DW_ATE_unsigned);
        diTypeCache[cacheKey] = d;
        return d;
    }
    if (ty.kind == TypeInfo::Kind::Float) {
        const unsigned bw = ty.bitWidth ? ty.bitWidth : 64;
        llvm::DIType* d = diBuilder->createBasicType(ty.name.empty() ? "f64" : ty.name, bw, llvm::dwarf::DW_ATE_float);
        diTypeCache[cacheKey] = d;
        return d;
    }

    if (ty.kind == TypeInfo::Kind::Struct || ty.kind == TypeInfo::Kind::Union) {
        const StructLayoutInfo* sl = findStructLayout(ty.name);
        if (sl && sl->bodyFinalized && sl->llvmStructType) {
            const llvm::DataLayout& dl = module->getDataLayout();
            const uint64_t sizeBits = dl.getTypeSizeInBits(sl->llvmStructType);
            const uint32_t alignBits = static_cast<uint32_t>(dl.getABITypeAlign(sl->llvmStructType).value() * 8);
            const llvm::dwarf::Tag tag = sl->isUnion ? llvm::dwarf::DW_TAG_union_type : llvm::dwarf::DW_TAG_structure_type;

            llvm::DICompositeType* fwd = diBuilder->createReplaceableCompositeType(
                tag, sl->name, diMainFile, diMainFile, 1, 0, sizeBits, alignBits, llvm::DINode::FlagZero
            );
            diTypeCache[cacheKey] = fwd;

            std::vector<llvm::Metadata*> memberNodes;
            const llvm::StructLayout* llvmSL = sl->isUnion ? nullptr : dl.getStructLayout(sl->llvmStructType);
            for (std::size_t i = 0; i < sl->fieldNames.size() && i < sl->fieldTypes.size(); ++i) {
                llvm::Type* fLLVM = resolveLLVMType(sl->fieldTypes[i]);
                const uint64_t fBits = dl.getTypeSizeInBits(fLLVM);
                const uint32_t fAlign = static_cast<uint32_t>(dl.getABITypeAlign(fLLVM).value() * 8);
                const uint64_t offsetBits = sl->isUnion ? 0ULL : llvmSL->getElementOffsetInBits(static_cast<unsigned>(i)) ;
                llvm::DIType* fDI = getDebugType(sl->fieldTypes[i]);
                if (!fDI) fDI = diBuilder->createBasicType("isize", ptrBits, llvm::dwarf::DW_ATE_signed);
                memberNodes.push_back(diBuilder->createMemberType(
                    diMainFile, sl->fieldNames[i], diMainFile, 1, fBits, fAlign, offsetBits, llvm::DINode::FlagZero, fDI
                ));
            }
            llvm::DINodeArray elements = diBuilder->getOrCreateArray(memberNodes);
            llvm::DIType* finalComp = sl->isUnion
                ? diBuilder->createUnionType(diMainFile, sl->name, diMainFile, 1, sizeBits, alignBits, llvm::DINode::FlagZero, elements)
                : diBuilder->createStructType(diMainFile, sl->name, diMainFile, 1, sizeBits, alignBits, llvm::DINode::FlagZero, nullptr, elements);

            diTypeCache[cacheKey] = finalComp;
            diBuilder->replaceTemporary(llvm::TempMDNode(fwd), finalComp);
            return finalComp;
        }
    }

    llvm::DIType* fallback = diBuilder->createBasicType(ty.name.empty() ? "isize" : ty.name, ptrBits, llvm::dwarf::DW_ATE_signed);
    diTypeCache[cacheKey] = fallback;
    return fallback;
}

void CodeGen::emitVariableDebugInfo(
    VarBinding& binding,
    const std::string& name,
    uint32_t line,
    uint32_t column,
    bool isParam,
    unsigned argNo
) {
    if (!debugInfoEnabled || !diBuilder || !binding.pointer || !currentFunction || !currentFunction->getSubprogram()) {
        return;
    }
    if (!builder->GetInsertBlock() || blockHasTerminator(builder->GetInsertBlock())) {
        return;
    }
    llvm::DIScope* scope = currentDIScope();
    if (!scope || llvm::isa<llvm::DICompileUnit>(scope)) {
        return;
    }
    llvm::DIType* diTy = getDebugType(binding.typeInfo);
    if (!diTy) {
        diTy = diBuilder->createBasicType("isize", getIntPtrType()->getBitWidth(), llvm::dwarf::DW_ATE_signed);
    }
    llvm::DILocalVariable* var = isParam
        ? diBuilder->createParameterVariable(scope, name, argNo, diMainFile, line > 0 ? line : 1u, diTy, true)
        : diBuilder->createAutoVariable(scope, name, diMainFile, line > 0 ? line : 1u, diTy, true);
    binding.debugVar = var;

    llvm::DILocation* loc = llvm::DILocation::get(
        context, line > 0 ? line : 1u, column > 0 ? column : 1u, scope
    );
    diBuilder->insertDeclare(
        binding.pointer, var, diBuilder->createExpression(), loc, builder->GetInsertBlock()
    );
}

void CodeGen::pushScope() {
    scopes.emplace_back();
    scopeDecayedArrayKeys.emplace_back();
    if (debugInfoEnabled && diBuilder && currentFunction && currentFunction->getSubprogram()) {
        llvm::DIScope* parent = currentDIScope();
        if (parent && !llvm::isa<llvm::DICompileUnit>(parent)) {
            uint32_t line = currentSpan.isValid() && currentSpan.start.line > 0 ? currentSpan.start.line : 1u;
            uint32_t col = currentSpan.isValid() && currentSpan.start.column > 0 ? currentSpan.start.column : 1u;
            llvm::DILexicalBlock* lb = diBuilder->createLexicalBlock(parent, diMainFile, line, col);
            diScopeStack.push_back(lb);
        }
    }
}

void CodeGen::emitRecursiveDropValue(llvm::Value* valPtr, const TypeInfo& ty, std::unordered_set<std::string>& visiting, const char* tagPrefix) {
    if (!valPtr || !valPtr->getType()->isPointerTy()) return;
    if (!currentFunction || !builder || !builder->GetInsertBlock() || builder->GetInsertBlock()->getTerminator()) return;
    if (ty.isPointer()) return;

    if (ty.isListType()) {
        llvm::StructType* listStructTy = llvm::StructType::get(
            context, {getPtrType(), getInt64Type(), getInt64Type()}
        );
        llvm::FunctionCallee freeFn = module->getOrInsertFunction(
            "free", llvm::FunctionType::get(getVoidType(), {getPtrType()}, false)
        );
        const std::string pfx(tagPrefix ? tagPrefix : "autodrop");
        llvm::Value* dPtr = builder->CreateStructGEP(listStructTy, valPtr, 0, pfx + ".data.ptr");
        llvm::Value* lPtr = builder->CreateStructGEP(listStructTy, valPtr, 1, pfx + ".len.ptr");
        llvm::Value* cPtr = builder->CreateStructGEP(listStructTy, valPtr, 2, pfx + ".cap.ptr");
        llvm::Value* dataPtr = builder->CreateLoad(getPtrType(), dPtr, pfx + ".data");
        llvm::Value* isNull = builder->CreateIsNull(dataPtr, pfx + ".isnull");
        llvm::BasicBlock* freeBB = llvm::BasicBlock::Create(context, pfx + ".free", currentFunction);
        llvm::BasicBlock* doneBB = llvm::BasicBlock::Create(context, pfx + ".done", currentFunction);
        builder->CreateCondBr(isNull, doneBB, freeBB);
        builder->SetInsertPoint(freeBB);
        builder->CreateCall(freeFn, {dataPtr});
        builder->CreateStore(llvm::ConstantPointerNull::get(getPtrType()), dPtr);
        builder->CreateStore(llvm::ConstantInt::get(getInt64Type(), 0), lPtr);
        builder->CreateStore(llvm::ConstantInt::get(getInt64Type(), 0), cPtr);
        builder->CreateBr(doneBB);
        builder->SetInsertPoint(doneBB);
        return;
    }

    if (ty.kind == TypeInfo::Kind::Struct && !ty.name.empty()) {
        if (visiting.count(ty.name) != 0) return;
        auto it = structLayouts.find(ty.name);
        if (it == structLayouts.end() && structLayoutAliases.count(ty.name)) {
            it = structLayouts.find(structLayoutAliases.at(ty.name));
        }
        if (it == structLayouts.end() || it->second.isUnion || !it->second.llvmStructType) return;
        const StructLayoutInfo& sl = it->second;
        visiting.insert(ty.name);
        for (unsigned i = 0; i < sl.fieldTypes.size(); ++i) {
            const TypeInfo& fTy = sl.fieldTypes[i];
            if (fTy.isPointer()) continue;
            if (!fTy.isListType() && fTy.kind != TypeInfo::Kind::Struct) continue;
            llvm::Value* fieldPtr = builder->CreateStructGEP(sl.llvmStructType, valPtr, i, "autodrop.field");
            emitRecursiveDropValue(fieldPtr, fTy, visiting, tagPrefix);
        }
        visiting.erase(ty.name);
    }
}

void CodeGen::emitMoveZeroValue(llvm::Value* valPtr, const TypeInfo& ty, std::unordered_set<std::string>& visiting) {
    if (!valPtr || !valPtr->getType()->isPointerTy()) return;
    if (!currentFunction || !builder || !builder->GetInsertBlock() || builder->GetInsertBlock()->getTerminator()) return;
    if (ty.isPointer()) return;
    if (ty.isListType()) {
        llvm::StructType* listStructTy = llvm::StructType::get(
            context, {getPtrType(), getInt64Type(), getInt64Type()}
        );
        llvm::Value* dPtr = builder->CreateStructGEP(listStructTy, valPtr, 0, "move.zero.data");
        llvm::Value* lPtr = builder->CreateStructGEP(listStructTy, valPtr, 1, "move.zero.len");
        llvm::Value* cPtr = builder->CreateStructGEP(listStructTy, valPtr, 2, "move.zero.cap");
        builder->CreateStore(llvm::ConstantPointerNull::get(getPtrType()), dPtr);
        builder->CreateStore(llvm::ConstantInt::get(getInt64Type(), 0), lPtr);
        builder->CreateStore(llvm::ConstantInt::get(getInt64Type(), 0), cPtr);
        return;
    }
    if (ty.kind == TypeInfo::Kind::Struct && !ty.name.empty()) {
        if (visiting.count(ty.name) != 0) return;
        auto it = structLayouts.find(ty.name);
        if (it == structLayouts.end() && structLayoutAliases.count(ty.name)) {
            it = structLayouts.find(structLayoutAliases.at(ty.name));
        }
        if (it == structLayouts.end() || it->second.isUnion || !it->second.llvmStructType) return;
        const StructLayoutInfo& sl = it->second;
        visiting.insert(ty.name);
        for (unsigned i = 0; i < sl.fieldTypes.size(); ++i) {
            const TypeInfo& fTy = sl.fieldTypes[i];
            if (fTy.isPointer()) continue;
            if (!fTy.isListType() && fTy.kind != TypeInfo::Kind::Struct) continue;
            llvm::Value* fieldPtr = builder->CreateStructGEP(sl.llvmStructType, valPtr, i, "move.zero.field");
            emitMoveZeroValue(fieldPtr, fTy, visiting);
        }
        visiting.erase(ty.name);
    }
}

void CodeGen::popScope() {
    if (!scopeDecayedArrayKeys.empty()) {
        for (const llvm::Value* keyPtr : scopeDecayedArrayKeys.back()) {
            invalidateDecayedArrayEntry(keyPtr);
        }
        scopeDecayedArrayKeys.pop_back();
    }
        if (!scopes.empty() && scopes.size() > 1 && currentFunction && builder &&
        builder->GetInsertBlock() && !builder->GetInsertBlock()->getTerminator()) {
        llvm::StructType* listStructTy = llvm::StructType::get(
            context, {getPtrType(), getInt64Type(), getInt64Type()}
        );
        llvm::FunctionCallee freeFn = module->getOrInsertFunction(
            "free", llvm::FunctionType::get(getVoidType(), {getPtrType()}, false)
        );
        for (const auto& kv : scopes.back()) {
            const VarBinding& b = kv.second;
            if (!b.isStackLocal || b.isStatic || b.isExtern) continue;
            if (b.typeInfo.isPointer()) continue;
            if (!b.typeInfo.isListType() && b.typeInfo.kind != TypeInfo::Kind::Struct) continue;
            if (!b.pointer || !b.pointer->getType()->isPointerTy()) continue;
            std::unordered_set<std::string> visiting;
            emitRecursiveDropValue(b.pointer, b.typeInfo, visiting, "autodrop");
            continue;

            llvm::Value* dataPtrField = builder->CreateStructGEP(listStructTy, b.pointer, 0, "autodrop.data.ptr");
            llvm::Value* lenPtrField  = builder->CreateStructGEP(listStructTy, b.pointer, 1, "autodrop.len.ptr");
            llvm::Value* capPtrField  = builder->CreateStructGEP(listStructTy, b.pointer, 2, "autodrop.cap.ptr");
            llvm::Value* dataPtr = builder->CreateLoad(getPtrType(), dataPtrField, "autodrop.data");
            llvm::Value* isNull = builder->CreateIsNull(dataPtr, "autodrop.isnull");

            llvm::BasicBlock* freeBB = llvm::BasicBlock::Create(context, "autodrop.free", currentFunction);
            llvm::BasicBlock* doneBB = llvm::BasicBlock::Create(context, "autodrop.done", currentFunction);
            builder->CreateCondBr(isNull, doneBB, freeBB);

            builder->SetInsertPoint(freeBB);
            builder->CreateCall(freeFn, {dataPtr});
            builder->CreateStore(llvm::ConstantPointerNull::get(getPtrType()), dataPtrField);
            builder->CreateStore(llvm::ConstantInt::get(getInt64Type(), 0), lenPtrField);
            builder->CreateStore(llvm::ConstantInt::get(getInt64Type(), 0), capPtrField);
            builder->CreateBr(doneBB);

            builder->SetInsertPoint(doneBB);
        }
    }

    if (!scopes.empty()) {
        scopes.pop_back();
    }
    if (debugInfoEnabled && diScopeStack.size() > 1 && llvm::isa<llvm::DILexicalBlock>(diScopeStack.back())) {
        diScopeStack.pop_back();
    }
}

bool CodeGen::declareVariable(const std::string& name, VarBinding binding, const std::string& globalKey) {
    if (scopes.empty()) {
        scopes.emplace_back();
    }
    const std::string key = (scopes.size() == 1 && !globalKey.empty()) ? globalKey : name;
    auto& top = scopes.back();
    if (top.count(key) != 0 && scopes.size() == 1) {
        reportErrorAt("C013", "Duplicate declaration of '" + name + "' in the same scope", currentSpan);
        return false;
    }
    if (binding.pointer) {
        invalidateDecayedArrayEntry(binding.pointer);
    }
    top[key] = std::move(binding);
    return true;
}

CodeGen::VarBinding* CodeGen::lookupVariable(const std::string& name) {
    for (std::size_t i = scopes.size(); i > 1; --i) {
        auto& sc = scopes[i - 1];
        const auto found = sc.find(name);
        if (found != sc.end()) {
            return &found->second;
        }
    }
    if (!scopes.empty()) {
        auto& globalSc = scopes[0];
        if (!currentModulePrefix.empty()) {
            const std::string prefixed = applyModulePrefix(name);
            const auto foundPref = globalSc.find(prefixed);
            if (foundPref != globalSc.end()) {
                return &foundPref->second;
            }
        }
        const auto foundRaw = globalSc.find(name);
        if (foundRaw != globalSc.end()) {
            return &foundRaw->second;
        }
    }
    return nullptr;
}

llvm::Type* CodeGen::getVoidType() { return llvm::Type::getVoidTy(context); }
llvm::Type* CodeGen::getBoolType() { return llvm::Type::getInt1Ty(context); }
llvm::Type* CodeGen::getCharType() { return llvm::Type::getInt8Ty(context); }
llvm::Type* CodeGen::getInt8Type() { return llvm::Type::getInt8Ty(context); }
llvm::Type* CodeGen::getInt16Type() { return llvm::Type::getInt16Ty(context); }
llvm::Type* CodeGen::getInt32Type() { return llvm::Type::getInt32Ty(context); }
llvm::Type* CodeGen::getInt64Type() { return llvm::Type::getInt64Ty(context); }
llvm::IntegerType* CodeGen::getIntPtrType() {
    if (module) {
        return module->getDataLayout().getIntPtrType(context, 0);
    }
    return llvm::Type::getInt64Ty(context);
}
llvm::Type* CodeGen::getFloatType() { return llvm::Type::getFloatTy(context); }
llvm::Type* CodeGen::getDoubleType() { return llvm::Type::getDoubleTy(context); }
llvm::Type* CodeGen::getStringType() { return llvm::PointerType::get(context, 0); }
llvm::PointerType* CodeGen::getPtrType(llvm::Type*) { return llvm::PointerType::get(context, 0); }

bool CodeGen::isBuiltinTypeName(const std::string& typeName) const {
    static const std::unordered_set<std::string> kBuiltins = {
        "", "void",
        "bool", "i1", "u1",
        "char",
        "string", "str",
        "i8", "i16", "i32", "i64", "isize",
        "u8", "u16", "u32", "u64", "usize",
        "f32", "f64"
    };
    return kBuiltins.count(typeName) != 0;
}

stobx::TypeSpec CodeGen::expandTypeAlias(const TypeSpec& spec, std::unordered_set<std::string>& visited, const Span& span, int depth) {
    if (depth >= kMaxTypeAliasDepth) {
        reportErrorAt("C016", "Type alias expansion depth exceeded (possible cycle)", span);
        TypeSpec err;
        err.name = "<error>";
        return err;
    }
    if (spec.isFunctionType || spec.name.empty()) {
        return spec;
    }
    std::string key;
    auto it = typeAliases.end();
    if (!currentModulePrefix.empty()) {
        const std::string pref = applyModulePrefix(spec.name);
        auto prefIt = typeAliases.find(pref);
        if (prefIt != typeAliases.end()) {
            key = pref;
            it = prefIt;
        }
    }
    if (it == typeAliases.end()) {
        key = spec.name;
        it = typeAliases.find(key);
    }
    if (it == typeAliases.end()) {
        return spec;
    }
    if (visited.count(key) != 0) {
        reportErrorAt("C016", "Cyclic type alias involving '" + spec.name + "'", span);
        TypeSpec err;
        err.name = "<error>";
        return err;
    }
    visited.insert(key);
    TypeSpec expanded = expandTypeAlias(it->second, visited, span, depth + 1);
    visited.erase(key);

    expanded.pointerDepth += spec.pointerDepth;
    expanded.isMutable = expanded.isMutable || spec.isMutable;
    return expanded;
}

CodeGen::TypeInfo CodeGen::makeBuiltinTypeInfo(const std::string& typeName, const Span& span) {
    TypeInfo info;
    info.name = typeName;
    const unsigned ptrBits = getIntPtrType()->getBitWidth();
    if (typeName.empty() || typeName == "void") {
        info.kind = TypeInfo::Kind::Void;
        info.name = "void";
        info.bitWidth = 0;
    } else if (typeName == "fn" || typeName == "<error>") {
        info.kind = (typeName == "fn") ? TypeInfo::Kind::Function : TypeInfo::Kind::Void;
        info.bitWidth = 0;
    } else if (typeName == "bool" || typeName == "i1") {
        info.kind = TypeInfo::Kind::Bool;
        info.bitWidth = 1;
    } else if (typeName == "u1") {
        info.kind = TypeInfo::Kind::UnsignedInt;
        info.bitWidth = 1;
    } else if (typeName == "char") {
        info.kind = TypeInfo::Kind::Char;
        info.bitWidth = 8;
    } else if (typeName == "string" || typeName == "str") {
        info.kind = TypeInfo::Kind::String;
        info.name = "string";
        info.bitWidth = ptrBits;
    } else if (typeName == "i8") {
        info.kind = TypeInfo::Kind::SignedInt;
        info.bitWidth = 8;
    } else if (typeName == "i16") {
        info.kind = TypeInfo::Kind::SignedInt;
        info.bitWidth = 16;
    } else if (typeName == "i32") {
        info.kind = TypeInfo::Kind::SignedInt;
        info.bitWidth = 32;
    } else if (typeName == "i64") {
        info.kind = TypeInfo::Kind::SignedInt;
        info.bitWidth = 64;
    } else if (typeName == "isize") {
        info.kind = TypeInfo::Kind::SignedInt;
        info.bitWidth = ptrBits;
    } else if (typeName == "u8") {
        info.kind = TypeInfo::Kind::UnsignedInt;
        info.bitWidth = 8;
    } else if (typeName == "u16") {
        info.kind = TypeInfo::Kind::UnsignedInt;
        info.bitWidth = 16;
    } else if (typeName == "u32") {
        info.kind = TypeInfo::Kind::UnsignedInt;
        info.bitWidth = 32;
    } else if (typeName == "u64") {
        info.kind = TypeInfo::Kind::UnsignedInt;
        info.bitWidth = 64;
    } else if (typeName == "usize") {
        info.kind = TypeInfo::Kind::UnsignedInt;
        info.bitWidth = ptrBits;
    } else if (typeName == "f32") {
        info.kind = TypeInfo::Kind::Float;
        info.bitWidth = 32;
    } else if (typeName == "f64") {
        info.kind = TypeInfo::Kind::Float;
        info.bitWidth = 64;
    } else {
        const std::string pref = applyModulePrefix(typeName);
        if (const auto* sl = findStructLayout(typeName)) {
            info.name = sl->name;
            info.kind = sl->isUnion ? TypeInfo::Kind::Union : TypeInfo::Kind::Struct;
            info.id = sl->typeId;
        } else if (!currentModulePrefix.empty() && enumValues.count(pref)) {
            info.name = pref;
            info.kind = TypeInfo::Kind::Enum;
            info.bitWidth = 32;
            if (enumTypeIds.count(pref)) info.id = enumTypeIds.at(pref);
        } else if (enumValues.count(typeName)) {
            info.name = typeName;
            info.kind = TypeInfo::Kind::Enum;
            info.bitWidth = 32;
            if (enumTypeIds.count(typeName)) info.id = enumTypeIds.at(typeName);
        } else if (enumValueAliases.count(typeName)) {
            info.name = enumValueAliases.at(typeName);
            info.kind = TypeInfo::Kind::Enum;
            info.bitWidth = 32;
            if (enumTypeIds.count(info.name)) info.id = enumTypeIds.at(info.name);
        } else {
            info.name = typeName;
            info.kind = TypeInfo::Kind::Struct;
            if (strictTypeCheckPhase) {
                reportErrorAt("C004", "Unknown type '" + typeName + "'", span);
            }
        }
    }
    if (!info.id.isValid()) {
        info.id = assignTypeId(info);
    }
    return info;
}

CodeGen::TypeInfo CodeGen::resolveTypeSpec(const TypeSpec& spec, const std::string& fallbackName, const Span& span, int depth) {
    if (depth >= kMaxTypeAliasDepth) {
        reportErrorAt("C016", "Type resolution depth exceeded (possible recursive type alias)", span);
        return makeBuiltinTypeInfo("i64", span);
    }
    std::unordered_set<std::string> visited;
    TypeSpec expanded = expandTypeAlias(spec, visited, span, depth);
    if (expanded.isFunctionType) {
        TypeInfo fnInfo;
        fnInfo.kind = TypeInfo::Kind::Function;
        fnInfo.name = "fn";
        fnInfo.pointerDepth = 1;
        fnInfo.isMutable = expanded.isMutable;
        fnInfo.hasFnSignature = true;
        fnInfo.fnIsVariadic = false;
        if (expanded.fnReturn) {
            fnInfo.fnReturnType = std::make_shared<TypeInfo>(
                resolveTypeSpec(*expanded.fnReturn, "void", span, depth + 1)
            );
        } else {
            fnInfo.fnReturnType = std::make_shared<TypeInfo>(makeBuiltinTypeInfo("void", span));
        }
        for (const auto& pSpec : expanded.fnParams) {
            fnInfo.fnParamTypes.push_back(resolveTypeSpec(pSpec, "i64", span, depth + 1));
        }
        fnInfo.id = assignTypeId(fnInfo);
        return fnInfo;
    }

    TypeInfo base;
    if (expanded.elementType) {
        if (!expanded.hasArraySize) {
            reportErrorAt("C011", "Unsized array type '[T]' is not allowed; specify a fixed size like '[T; N]'", span);
        }
        TypeInfo elem = resolveTypeSpec(*expanded.elementType, "i64", span, depth + 1);
        uint64_t count = expanded.hasArraySize ? expanded.arraySize : 1ULL;
        if (expanded.hasArraySize && count == 0) {
            reportErrorAt("C011", "Array size must be greater than zero", span);
            count = 1ULL;
        }
        base.kind = TypeInfo::Kind::Array;
        base.name = elem.toString();
        base.isArray = true;
        base.hasArraySize = expanded.hasArraySize;
        base.arraySize = count;
        base.isMutable = expanded.isMutable;
        base.elementType = std::make_shared<TypeInfo>(std::move(elem));
        base.id = assignTypeId(base);
        validateArrayAllocationSize(base, false, span);
    } else {
        const std::string chosen = !expanded.name.empty()
            ? expanded.name
            : (!fallbackName.empty() ? fallbackName : std::string("i64"));

                    auto gIt = activeGenericBindings.find(chosen);
        if (gIt != activeGenericBindings.end()) {
            base = gIt->second;
            if (expanded.isMutable) base.isMutable = true;
        } else {
                    if (chosen == "List") {
            TypeInfo elem = !expanded.genericArgs.empty()
                ? resolveTypeSpec(expanded.genericArgs[0], "i64", span, depth + 1)
                : makeBuiltinTypeInfo("i64", span);
            base.kind = TypeInfo::Kind::List;
            base.name = "List<" + elem.toString() + ">";
            base.isMutable = expanded.isMutable;
            base.elementType = std::make_shared<TypeInfo>(std::move(elem));
            base.id = assignTypeId(base);
        } else {

            base = makeBuiltinTypeInfo(chosen, span);
            base.isMutable = expanded.isMutable;
        }

    }
    }
    for (int i = 0; i < expanded.pointerDepth; ++i) {
        base = base.pointerTo(expanded.isMutable);
        base.id = assignTypeId(base);
    }
    return base;
}

llvm::Type* CodeGen::resolveLLVMType(const TypeInfo& info) {
    if (info.isPointer()) {
        return getPtrType();
    }
    if (info.isArray) {
        llvm::Type* elemTy = info.elementType
            ? resolveLLVMType(*info.elementType)
            : resolveLLVMType(makeBuiltinTypeInfo(info.name));
        if (!elemTy || elemTy->isVoidTy()) {
            elemTy = getInt8Type();
        }
        const uint64_t count = info.hasArraySize ? info.arraySize : 1ULL;
        return llvm::ArrayType::get(elemTy, count);
    }
    switch (info.kind) {
        case TypeInfo::Kind::Void: return getVoidType();
        case TypeInfo::Kind::Bool: return getBoolType();
        case TypeInfo::Kind::Char: return getCharType();
        case TypeInfo::Kind::SignedInt:
        case TypeInfo::Kind::UnsignedInt:
            switch (info.bitWidth) {
                case 1: return getBoolType();
                case 8: return getInt8Type();
                case 16: return getInt16Type();
                case 32: return getInt32Type();
                case 64: return getInt64Type();
                default: return getIntPtrType();
            }
        case TypeInfo::Kind::Float:
            return (info.bitWidth == 32) ? getFloatType() : getDoubleType();
        case TypeInfo::Kind::String:
        case TypeInfo::Kind::Pointer:
        case TypeInfo::Kind::Function:
            return getPtrType();
               case TypeInfo::Kind::Enum: {
            auto _et = enumTaggedTypes.find(info.name);
            if (_et != enumTaggedTypes.end()) return _et->second;
            auto _al = enumValueAliases.find(info.name);
            if (_al != enumValueAliases.end()) {
                auto _ea = enumTaggedTypes.find(_al->second);
                if (_ea != enumTaggedTypes.end()) return _ea->second;
            }
            return getInt32Type();
        }
        case TypeInfo::Kind::List:
            return llvm::StructType::get(context, {getPtrType(), getInt64Type(), getInt64Type()});

            return getInt32Type();
        case TypeInfo::Kind::Struct:
        case TypeInfo::Kind::Union: {
            if (StructLayoutInfo* sl = findStructLayout(info.name)) {
                if (sl->llvmStructType) {
                    return sl->llvmStructType;
                }
            }
            return getPtrType();
        }
    }
    return getIntPtrType();
}

bool CodeGen::isSignedIntType(const TypeInfo& info) const noexcept {
    return info.isSignedIntType();
}

bool CodeGen::isUnsignedIntType(const TypeInfo& info) const noexcept {
    return info.isUnsignedIntType();
}

bool CodeGen::isFloatingType(const TypeInfo& info) const noexcept {
    return info.isFloatType();
}

bool CodeGen::isNumericType(const TypeInfo& info) const noexcept {
    return info.isSignedIntType() || info.isUnsignedIntType() || info.isFloatType() ||
           (info.kind == TypeInfo::Kind::Char && info.pointerDepth == 0 && !info.isArray);
}

bool CodeGen::arePointerQualifiersCompatible(const TypeInfo& fromPtr, const TypeInfo& toPtr, const Span& span, bool allowExplicitCast) {
    if (!fromPtr.isPointer() || !toPtr.isPointer()) return true;
    if (!fromPtr.isMutable && toPtr.isMutable) {
        // Reassignable immutable-borrow binding (let mut q = &x; q = pick(&x, &y);)
        // Mutability safety is already enforced by OwnershipChecker.
        if (!allowExplicitCast) {
            return true;
        }
        reportWarningAt("W007", "Casting immutable pointer '" + fromPtr.toString() +
                        "' to mutable pointer '" + toPtr.toString() + "'", span);
    }

    const std::size_t minInner = std::min(fromPtr.innerMut.size(), toPtr.innerMut.size());
    for (std::size_t i = 0; i < minInner; ++i) {
        if (!fromPtr.innerMut[i] && toPtr.innerMut[i]) {
            if (!allowExplicitCast) {
                reportErrorAt("C002", "Cannot implicitly drop immutability on nested pointer level in '" +
                              fromPtr.toString() + "' -> '" + toPtr.toString() + "'", span);
                return false;
            }
            reportWarningAt("W007", "Casting nested immutable pointer level to mutable in '" +
                            fromPtr.toString() + "' -> '" + toPtr.toString() + "'", span);
        }
    }

    const TypeInfo fe = fromPtr.derefOnce();
    const TypeInfo te = toPtr.derefOnce();
    const bool fromVoid = fe.kind == TypeInfo::Kind::Void && fe.pointerDepth == 0 && !fe.isArray;
    const bool toVoid = te.kind == TypeInfo::Kind::Void && te.pointerDepth == 0 && !te.isArray;
    if (!fromVoid && !toVoid && !sameTypeStructure(fe, te)) {
        if (!allowExplicitCast) {
            reportErrorAt("C005", "Cannot implicitly convert pointer of type '" + fromPtr.toString() +
                          "' to '" + toPtr.toString() + "'; use explicit 'as' cast", span);
            return false;
        }
        reportWarningAt("W007", "Pointer cast between distinct pointee types '" + fromPtr.toString() +
                        "' and '" + toPtr.toString() + "'", span);
    }
    return true;
}

bool CodeGen::areArrayTypesCompatible(const TypeInfo& dstArr, const TypeInfo& srcArr, const Span& span) {
    if (!dstArr.isArray || dstArr.pointerDepth != 0 || !srcArr.isArray || srcArr.pointerDepth != 0) {
        reportErrorAt("C005", "Expected array types for array operation", span);
        return false;
    }
    if (!dstArr.hasArraySize || !srcArr.hasArraySize) {
        reportErrorAt("C011", "Array size must be statically known for array copy/pass", span);
        return false;
    }
    if (dstArr.arraySize != srcArr.arraySize) {
        reportErrorAt(
            "C011",
            "Array size mismatch: cannot copy/pass [" + (dstArr.elementType ? dstArr.elementType->toString() : dstArr.name) +
            "; " + std::to_string(srcArr.arraySize) + "] as [" +
            (dstArr.elementType ? dstArr.elementType->toString() : dstArr.name) + "; " + std::to_string(dstArr.arraySize) + "]",
            span
        );
        return false;
    }
    if (dstArr.elementType && srcArr.elementType) {
        if (dstArr.elementType->isArray && srcArr.elementType->isArray) {
            return areArrayTypesCompatible(*dstArr.elementType, *srcArr.elementType, span);
        }
        if (!sameTypeStructure(*dstArr.elementType, *srcArr.elementType)) {
            reportErrorAt(
                "C005",
                "Array element type mismatch between '" + srcArr.elementType->toString() + "' and '" + dstArr.elementType->toString() + "'",
                span
            );
            return false;
        }
    }
    return true;
}

bool CodeGen::checkStructForRecursiveValue(
    const std::string& rootStructName,
    const TypeInfo& fieldTy,
    std::unordered_set<std::string>& visited,
    const Span& span
) {
    if (fieldTy.isPointer()) return false;
    if (fieldTy.isArray) {
        if (fieldTy.elementType) {
            return checkStructForRecursiveValue(rootStructName, *fieldTy.elementType, visited, span);
        }
        return false;
    }
    if (fieldTy.kind == TypeInfo::Kind::Struct || fieldTy.kind == TypeInfo::Kind::Union) {
        StructLayoutInfo* child = findStructLayout(fieldTy.name);
        const std::string childCanon = child ? child->name : fieldTy.name;
        if (childCanon == rootStructName || visited.count(childCanon) != 0
            || (child && child->finalizing)) {
            reportErrorAt("C006", "Recursive by-value struct/union '" + rootStructName + "' has infinite layout", span);
            return true;
        }
        if (child && !child->bodyFinalized && !child->finalizing) {
            visited.insert(childCanon);
            finalizeStructOrUnionBody(child->name, span);
            visited.erase(childCanon);
        }
    }
    return false;
}

llvm::Value* CodeGen::createEntryAlloca(llvm::Function* fn, llvm::Type* ty, const std::string& name) {
    if (!ty || ty->isVoidTy()) {
        ty = getIntPtrType();
    }
    if (!fn || fn->empty()) {
        if (builder->GetInsertBlock()) {
            llvm::Value* a = builder->CreateAlloca(ty, nullptr, name);
            invalidateDecayedArrayEntry(a);
            localStackAllocas.insert(a);
            return a;
        }
        reportErrorAt("C000", "Cannot create stack allocation '" + name + "' outside of an active function", currentSpan);
        return llvm::PoisonValue::get(getPtrType());
    }
    llvm::BasicBlock& entry = fn->getEntryBlock();
    llvm::IRBuilder<> entryBuilder(&entry, entry.begin());
    if (debugInfoEnabled && builder->getCurrentDebugLocation()) {
        entryBuilder.SetCurrentDebugLocation(builder->getCurrentDebugLocation());
    }
    llvm::AllocaInst* allocaInst = entryBuilder.CreateAlloca(ty, nullptr, name);
    invalidateDecayedArrayEntry(allocaInst);
    localStackAllocas.insert(allocaInst);
    return allocaInst;
}

void CodeGen::emitZeroArray(llvm::Value* arrayPtr, const TypeInfo& arrTy, const Span& span) {
    if (!arrayPtr || !requireInsertBlock(span, "emitZeroArray")) return;
    if (!validateArrayAllocationSize(arrTy, isStackLocalAddress(arrayPtr), span)) return;
    llvm::Type* llvmArrTy = resolveLLVMType(arrTy);
    if (!llvmArrTy) return;
    emitAggregateZero(arrayPtr, llvmArrTy, span);
}

void CodeGen::emitArrayCopy(
    llvm::Value* dstArrayPtr,
    llvm::Value* srcArrayPtr,
    const TypeInfo& dstArrTy,
    const TypeInfo* srcArrTy,
    const Span& span
) {
    if (!dstArrayPtr || !srcArrayPtr || !requireInsertBlock(span, "emitArrayCopy")) return;
    const TypeInfo src = realArrayType(srcArrayPtr, srcArrTy ? *srcArrTy : TypeInfo{});
    if (!areArrayTypesCompatible(dstArrTy, src, span)) {
        return;
    }

    llvm::Type* llvmArrTy = resolveLLVMType(dstArrTy);
    if (!llvmArrTy || !llvmArrTy->isArrayTy()) return;
    emitAggregateCopy(dstArrayPtr, srcArrayPtr, llvmArrTy, span);
}

llvm::Value* CodeGen::ensureRValue(llvm::Value* val, TypeInfo& info, bool isLValue, const Span& span) {
    if (!val) {
        return getPoisonOrFallback(info);
    }
    if (!isLValue) {
        return val;
    }
    if (!requireInsertBlock(span, "ensureRValue")) {
        return getPoisonOrFallback(info);
    }
    if (info.isArray && info.pointerDepth == 0) {
        llvm::Type* elemTy = info.elementType ? resolveLLVMType(*info.elementType) : getInt8Type();
        if (!elemTy || elemTy->isVoidTy()) {
            elemTy = getInt8Type();
        }
        llvm::Value* decayed = builder->CreateConstGEP2_64(resolveLLVMType(info), val, 0, 0, "arr.decay");
        TypeInfo ptrInfo = info.elementType
            ? info.elementType->pointerTo(info.isMutable)
            : makeBuiltinTypeInfo("u8").pointerTo(info.isMutable);
        ptrInfo.id = assignTypeId(ptrInfo);
        lastValueIsDecayedArray = true;
        lastDecayType = cloneNestedArrayType(info);
        registerDecayedArrayEntry(decayed, info);
        info = ptrInfo;
        return decayed;
    }
    llvm::Type* ty = resolveLLVMType(info);
    if (!ty || ty->isVoidTy()) {
        return val;
    }
    return builder->CreateLoad(ty, val, "loadtmp");
}

bool CodeGen::areFunctionSignaturesCompatible(const TypeInfo& fromFn, const TypeInfo& toFn, const Span& span) {
    if (!fromFn.hasFnSignature || !toFn.hasFnSignature) {
        return true;
    }
    if (fromFn.fnIsVariadic != toFn.fnIsVariadic) {
        reportErrorAt("C012", "Incompatible function pointer variadic signature", span);
        return false;
    }
    if (fromFn.fnParamTypes.size() != toFn.fnParamTypes.size()) {
        reportErrorAt("C012", "Function pointer parameter count mismatch: expected " +
                      std::to_string(toFn.fnParamTypes.size()) + ", got " +
                      std::to_string(fromFn.fnParamTypes.size()), span);
        return false;
    }
    if (fromFn.fnReturnType && toFn.fnReturnType && !sameTypeStructure(*fromFn.fnReturnType, *toFn.fnReturnType)) {
        reportErrorAt("C012", "Function pointer return type mismatch: expected '" +
                      toFn.fnReturnType->toString() + "', got '" +
                      fromFn.fnReturnType->toString() + "'", span);
        return false;
    }
    for (std::size_t i = 0; i < fromFn.fnParamTypes.size(); ++i) {
        if (!sameTypeStructure(fromFn.fnParamTypes[i], toFn.fnParamTypes[i])) {
            reportErrorAt("C012", "Function pointer parameter " + std::to_string(i + 1) +
                          " type mismatch: expected '" + toFn.fnParamTypes[i].toString() +
                          "', got '" + fromFn.fnParamTypes[i].toString() + "'", span);
            return false;
        }
    }
    return true;
}

llvm::Value* CodeGen::castValueToType(llvm::Value* val, const TypeInfo& fromInfo, const TypeInfo& toInfo, const Span& span, bool allowExplicitCast) {
    if (!allowExplicitCast && fromInfo.isStringType()
        && toInfo.isPointer() && toInfo.isMutable) {
        reportErrorAt("C002", "Cannot convert string to *mut", span);
    }
    if (!allowExplicitCast &&
        fromInfo.kind == TypeInfo::Kind::Function &&
        toInfo.kind == TypeInfo::Kind::Function) {
        if (!areFunctionSignaturesCompatible(fromInfo, toInfo, span)) {
            return getDefaultZeroConstant(toInfo);
        }
    }
    if (fromInfo.isPointer() && toInfo.isPointer()) {
        if (!arePointerQualifiersCompatible(fromInfo, toInfo, span, allowExplicitCast) && !allowExplicitCast) {
            return getDefaultZeroConstant(toInfo);
        }
    }
    llvm::Type* dstTy = resolveLLVMType(toInfo);
    if (!dstTy || dstTy->isVoidTy()) {
        return val;
    }
    if (!val) {
        return getPoisonOrFallback(toInfo);
    }
    llvm::Type* srcTy = val->getType();
    if (!requireInsertBlock(span, "castValueToType")) {
        return getPoisonOrFallback(toInfo);
    }

    if (!allowExplicitCast) {
        if (srcTy->isIntegerTy() && dstTy->isIntegerTy() &&
            srcTy->getIntegerBitWidth() > dstTy->getIntegerBitWidth() &&
            dstTy->getIntegerBitWidth() > 1 && fromInfo.kind != TypeInfo::Kind::Bool) {
            reportWarningAt("W004", "Implicit narrowing conversion from '" + fromInfo.toString() +
                "' to '" + toInfo.toString() + "'; use 'as'", span);
        }
        if (srcTy->isFloatingPointTy() && dstTy->isIntegerTy() && dstTy->getIntegerBitWidth() > 1) {
            reportWarningAt("W009", "Implicit float to integer conversion; use 'as'", span);
        }
        if (srcTy->isIntegerTy() && toInfo.kind == TypeInfo::Kind::Enum &&
            fromInfo.kind != TypeInfo::Kind::Enum && !toInfo.isPointer()) {
            reportWarningAt("W008", "Implicit integer to enum conversion; use 'as'", span);
        }
    }

    if (srcTy == dstTy) {
        return val;
    }

    if (dstTy->isIntegerTy(1)) {
        if (srcTy->isIntegerTy(1)) return val;
        if (srcTy->isPointerTy()) return builder->CreateIsNotNull(val, "ptr2bool");
        if (srcTy->isIntegerTy()) return builder->CreateICmpNE(val, llvm::Constant::getNullValue(srcTy), "int2bool");
        if (srcTy->isFloatingPointTy()) return builder->CreateFCmpONE(val, llvm::Constant::getNullValue(srcTy), "fp2bool");
    }

    if (srcTy->isPointerTy() && dstTy->isPointerTy()) {
        return val;
    }
    if (srcTy->isPointerTy() && dstTy->isIntegerTy()) {
        if (!allowExplicitCast) {
            reportErrorAt("C005", "Cannot implicitly convert '" + fromInfo.toString() + "' to '" + toInfo.toString() + "'; use explicit 'as' cast", span);
            return getDefaultZeroConstant(toInfo);
        }
        return builder->CreatePtrToInt(val, dstTy, "ptr2int");
    }
    if (srcTy->isIntegerTy() && dstTy->isPointerTy()) {
        if (!allowExplicitCast) {
            reportErrorAt("C005", "Cannot implicitly convert integer '" + fromInfo.toString() + "' to '" + toInfo.toString() + "'; use explicit 'as' cast", span);
            return getDefaultZeroConstant(toInfo);
        }
        return builder->CreateIntToPtr(val, dstTy, "int2ptr");
    }
    if (srcTy->isIntegerTy() && dstTy->isIntegerTy()) {
        const unsigned srcBits = srcTy->getIntegerBitWidth();
        const unsigned dstBits = dstTy->getIntegerBitWidth();
        if (srcBits == dstBits) return val;
        if (srcBits < dstBits) {
            return isSignedIntType(fromInfo)
                ? builder->CreateSExt(val, dstTy, "sext")
                : builder->CreateZExt(val, dstTy, "zext");
        }
        return builder->CreateTrunc(val, dstTy, "trunc");
    }
    if (srcTy->isFloatingPointTy() && dstTy->isFloatingPointTy()) {
        if (srcTy->getPrimitiveSizeInBits() < dstTy->getPrimitiveSizeInBits()) {
            return builder->CreateFPExt(val, dstTy, "fpext");
        }
        return builder->CreateFPTrunc(val, dstTy, "fptrunc");
    }
    const bool canIntToFloat = isNumericType(fromInfo) ||
                             fromInfo.kind == TypeInfo::Kind::Bool ||
                             fromInfo.kind == TypeInfo::Kind::Enum;
    if (canIntToFloat && dstTy->isFloatingPointTy() && srcTy->isIntegerTy()) {
        return (isSignedIntType(fromInfo) || fromInfo.kind == TypeInfo::Kind::Enum)
            ? builder->CreateSIToFP(val, dstTy, "sitofp")
            : builder->CreateUIToFP(val, dstTy, "uitofp");
    }
    if (srcTy->isFloatingPointTy() && dstTy->isIntegerTy()) {
        llvm::Function* satFn = nullptr;
        const llvm::Intrinsic::ID intrId = isSignedIntType(toInfo)
            ? llvm::Intrinsic::fptosi_sat
            : llvm::Intrinsic::fptoui_sat;
#if defined(LLVM_VERSION_MAJOR) && LLVM_VERSION_MAJOR >= 20
        satFn = llvm::Intrinsic::getOrInsertDeclaration(module.get(), intrId, {dstTy, srcTy});
#else
        satFn = llvm::Intrinsic::getDeclaration(module.get(), intrId, {dstTy, srcTy});
#endif
        if (satFn) {
            return builder->CreateCall(satFn, {val}, "fpsat");
        }
        return isSignedIntType(toInfo)
            ? builder->CreateFPToSI(val, dstTy, "fptosi")
            : builder->CreateFPToUI(val, dstTy, "fptoui");
    }

    reportErrorAt("C005", "Unsupported value conversion from '" + fromInfo.toString() + "' to '" + toInfo.toString() + "'", span);
    return getDefaultZeroConstant(toInfo);
}

llvm::Value* CodeGen::promoteVariadicArg(llvm::Value* val, const TypeInfo& argTy, const Span& span) {
    if (!val || !requireInsertBlock(span, "promoteVariadicArg")) return val;
    llvm::Type* ty = val->getType();
    if (ty->isFloatTy()) {
        return builder->CreateFPExt(val, getDoubleType(), "va.fpext");
    }
    if (ty->isIntegerTy() && ty->getIntegerBitWidth() < 32) {
        return isSignedIntType(argTy)
            ? builder->CreateSExt(val, getInt32Type(), "va.sext")
            : builder->CreateZExt(val, getInt32Type(), "va.zext");
    }
    return val;
}

llvm::Constant* CodeGen::getNullConstantForType(const TypeInfo& info) {
    llvm::Type* ty = resolveLLVMType(info);
    if (!ty || ty->isVoidTy()) {
        return llvm::ConstantPointerNull::get(getPtrType());
    }
    return llvm::Constant::getNullValue(ty);
}

llvm::Constant* CodeGen::getDefaultZeroConstant(const TypeInfo& info) {
    if (info.isStringType()) {
        llvm::GlobalVariable* emptyGV = getOrCreateStringLiteral("");
        llvm::Constant* zero = llvm::ConstantInt::get(getIntPtrType(), 0);
        return llvm::ConstantExpr::getInBoundsGetElementPtr(
            emptyGV->getValueType(),
            emptyGV,
            llvm::ArrayRef<llvm::Constant*>{zero, zero}
        );
    }
    llvm::Type* ty = resolveLLVMType(info);
    if (!ty || ty->isVoidTy()) {
        return llvm::ConstantInt::get(getIntPtrType(), 0);
    }
    return llvm::Constant::getNullValue(ty);
}

llvm::Value* CodeGen::getPoisonOrFallback(const TypeInfo& info) {
    llvm::Type* ty = resolveLLVMType(info);
    if (!ty || ty->isVoidTy()) {
        ty = getIntPtrType();
    }
    return llvm::PoisonValue::get(ty);
}

llvm::FunctionCallee CodeGen::getPrintfCallee() {
    llvm::FunctionType* ft = llvm::FunctionType::get(getInt32Type(), {getPtrType()}, true);
    return module->getOrInsertFunction("printf", ft);
}

llvm::GlobalVariable* CodeGen::getOrCreateFormatString(const std::string& key, const std::string& fmt) {
    auto it = formatStrings.find(key);
    if (it != formatStrings.end() && it->second) {
        return it->second;
    }
    llvm::Constant* strConst = llvm::ConstantDataArray::getString(context, fmt, true);
    auto* gv = new llvm::GlobalVariable(
        *module,
        strConst->getType(),
        true,
        llvm::GlobalValue::PrivateLinkage,
        strConst,
        key
    );
    formatStrings[key] = gv;
    return gv;
}

llvm::GlobalVariable* CodeGen::getOrCreateStringLiteral(const std::string& text) {
    auto it = stringLiteralCache.find(text);
    if (it != stringLiteralCache.end() && it->second) {
        return it->second;
    }
    llvm::Constant* strConst = llvm::ConstantDataArray::getString(context, text, true);
    auto* gv = new llvm::GlobalVariable(
        *module,
        strConst->getType(),
        true,
        llvm::GlobalValue::PrivateLinkage,
        strConst,
        "gstr"
    );
    gv->setUnnamedAddr(llvm::GlobalValue::UnnamedAddr::Global);
    stringLiteralCache[text] = gv;
    return gv;
}

void CodeGen::ensureStringHelpersDeclared() {
    llvm::Type* sizeTy = getIntPtrType();
    auto ensureHelper = [&](const std::string& name, llvm::FunctionType* expectedTy) {
        llvm::GlobalValue* existingGV = module->getNamedValue(name);
        if (existingGV) {
            auto* existingFn = llvm::dyn_cast<llvm::Function>(existingGV);
            if (!existingFn) {
                reportErrorAt(
                    "C013",
                    "Global symbol '" + name + "' conflicts with runtime helper function",
                    currentSpan
                );
                return;
            }
            if (existingFn->getFunctionType() != expectedTy) {
                reportErrorAt(
                    "C013",
                    "Incompatible declaration for runtime helper '" + name + "'",
                    currentSpan
                );
            }
            return;
        }
        module->getOrInsertFunction(name, expectedTy);
    };

    ensureHelper("strlen", llvm::FunctionType::get(sizeTy, {getPtrType()}, false));
    ensureHelper("strcmp", llvm::FunctionType::get(getInt32Type(), {getPtrType(), getPtrType()}, false));
    ensureHelper("malloc", llvm::FunctionType::get(getPtrType(), {sizeTy}, false));
    ensureHelper("free", llvm::FunctionType::get(getVoidType(), {getPtrType()}, false));
    ensureHelper("memcpy", llvm::FunctionType::get(getPtrType(), {getPtrType(), getPtrType(), sizeTy}, false));
}

llvm::Value* CodeGen::emitSafeStrLen(llvm::Value* strPtr) {
    ensureStringHelpersDeclared();
    llvm::Type* sizeTy = getIntPtrType();
    llvm::Function* strlenFn = llvm::dyn_cast_or_null<llvm::Function>(module->getNamedValue("strlen"));
    llvm::FunctionType* expectedTy = llvm::FunctionType::get(sizeTy, {getPtrType()}, false);
    if (!strlenFn || strlenFn->getFunctionType() != expectedTy) {
        return llvm::ConstantInt::get(sizeTy, 0, false);
    }

    llvm::Value* p = strPtr ? strPtr : llvm::ConstantPointerNull::get(getPtrType());
    llvm::Value* isNull = builder->CreateIsNull(p, "str.isnull");

    llvm::BasicBlock* nullBB = llvm::BasicBlock::Create(context, "str.len.null", currentFunction);
    llvm::BasicBlock* nonNullBB = llvm::BasicBlock::Create(context, "str.len.nonnull", currentFunction);
    llvm::BasicBlock* mergeBB = llvm::BasicBlock::Create(context, "str.len.merge", currentFunction);

    builder->CreateCondBr(isNull, nullBB, nonNullBB);

    builder->SetInsertPoint(nullBB);
    llvm::Value* zeroLen = llvm::ConstantInt::get(sizeTy, 0, false);
    builder->CreateBr(mergeBB);

    builder->SetInsertPoint(nonNullBB);
    llvm::Value* realLen = builder->CreateCall(expectedTy, strlenFn, {p}, "str.len.call");
    builder->CreateBr(mergeBB);

    builder->SetInsertPoint(mergeBB);
    llvm::PHINode* phi = builder->CreatePHI(sizeTy, 2, "str.safelen");
    phi->addIncoming(zeroLen, nullBB);
    phi->addIncoming(realLen, nonNullBB);
    return phi;
}

void CodeGen::emitStringIndexBoundsCheck(llvm::Value* strPtr, llvm::Value* idxVal, const Span& span) {
    if (!currentFunction || !builder->GetInsertBlock()) return;
    llvm::Type* sizeTy = getIntPtrType();
    llvm::Value* p = strPtr ? strPtr : llvm::ConstantPointerNull::get(getPtrType());
    llvm::Value* isNull = builder->CreateIsNull(p, "str.idx.isnull");

    llvm::BasicBlock* nullFailBB = llvm::BasicBlock::Create(context, "str.idx.nullfail", currentFunction);
    llvm::BasicBlock* checkLenBB = llvm::BasicBlock::Create(context, "str.idx.checklen", currentFunction);
    builder->CreateCondBr(isNull, nullFailBB, checkLenBB);

    builder->SetInsertPoint(nullFailBB);
    emitRuntimePanicTrap("string index out of bounds (null string)", "str.idx.null");

    builder->SetInsertPoint(checkLenBB);
    if (idxVal->getType() != sizeTy) {
        idxVal = builder->CreateIntCast(idxVal, sizeTy, true, "str.idx.cast");
    }
    llvm::Value* strLen = emitSafeStrLen(p);
    llvm::Value* zero = llvm::ConstantInt::get(sizeTy, 0, true);
    llvm::Value* geZero = builder->CreateICmpSGE(idxVal, zero, "str.idx.ge0");
    llvm::Value* ltLen = builder->CreateICmpULT(idxVal, strLen, "str.idx.ltlen");
    llvm::Value* inBounds = builder->CreateAnd(geZero, ltLen, "str.idx.inbounds");

    llvm::BasicBlock* failBB = llvm::BasicBlock::Create(context, "str.idx.fail", currentFunction);
    llvm::BasicBlock* okBB = llvm::BasicBlock::Create(context, "str.idx.ok", currentFunction);
    builder->CreateCondBr(inBounds, okBB, failBB);

    builder->SetInsertPoint(failBB);
    emitRuntimePanicTrap("string index out of bounds", "str.idx");

    builder->SetInsertPoint(okBB);
    (void)span;
}

void CodeGen::emitFreeIfTempString(llvm::Value* val) {
    if (!val) return;
    auto it = tempAllocatedStrings.find(val);
    if (it == tempAllocatedStrings.end()) return;
    tempAllocatedStrings.erase(it);
    ensureStringHelpersDeclared();
    llvm::Function* freeFn = llvm::dyn_cast_or_null<llvm::Function>(module->getNamedValue("free"));
    llvm::FunctionType* freeTy = llvm::FunctionType::get(getVoidType(), {getPtrType()}, false);
    if (freeFn && freeFn->getFunctionType() == freeTy && builder && builder->GetInsertBlock()) {
        builder->CreateCall(freeTy, freeFn, {val});
    }
}

void CodeGen::consumeTempString(llvm::Value* val) {
    if (val) {
        tempAllocatedStrings.erase(val);
    }
}

// Ownership rule: emitStringConcat allocates a fresh heap buffer via malloc and registers it in
// tempAllocatedStrings. Intermediate concat operands are freed immediately after copying, and
// consumers either free temporary results (PrintASTNode, string comparisons) or take ownership
// via consumeTempString (variable store, assignment, return, function call arguments).
llvm::Value* CodeGen::emitStringConcat(llvm::Value* lhs, llvm::Value* rhs) {
    ensureStringHelpersDeclared();
    llvm::Type* sizeTy = getIntPtrType();
    llvm::Function* mallocFn = llvm::dyn_cast_or_null<llvm::Function>(module->getNamedValue("malloc"));
    llvm::Function* memcpyFn = llvm::dyn_cast_or_null<llvm::Function>(module->getNamedValue("memcpy"));
    llvm::FunctionType* mallocTy = llvm::FunctionType::get(getPtrType(), {sizeTy}, false);
    llvm::FunctionType* memcpyTy = llvm::FunctionType::get(getPtrType(), {getPtrType(), getPtrType(), sizeTy}, false);
    if (!mallocFn || mallocFn->getFunctionType() != mallocTy || !memcpyFn || memcpyFn->getFunctionType() != memcpyTy) {
        reportErrorAt("C013", "Runtime helpers 'malloc'/'memcpy' are unavailable or have incompatible signatures", currentSpan);
        return llvm::ConstantPointerNull::get(getPtrType());
    }

    llvm::GlobalVariable* emptyGV = getOrCreateStringLiteral("");
    llvm::Value* emptyPtr = builder->CreateConstGEP2_64(emptyGV->getValueType(), emptyGV, 0, 0, "str.empty");

    llvm::Value* lRaw = lhs ? lhs : llvm::ConstantPointerNull::get(getPtrType());
    llvm::Value* rRaw = rhs ? rhs : llvm::ConstantPointerNull::get(getPtrType());
    llvm::Value* lPtr = builder->CreateSelect(builder->CreateIsNull(lRaw), emptyPtr, lRaw, "str.l.safe");
    llvm::Value* rPtr = builder->CreateSelect(builder->CreateIsNull(rRaw), emptyPtr, rRaw, "str.r.safe");

    llvm::Value* lLen = emitSafeStrLen(lPtr);
    llvm::Value* rLen = emitSafeStrLen(rPtr);
    llvm::Value* sumLen = builder->CreateAdd(lLen, rLen, "str.sumlen");

    llvm::Value* ovf = builder->CreateICmpULT(sumLen, lLen, "str.len.ovf");
    llvm::BasicBlock* ovfBB = llvm::BasicBlock::Create(context, "str.len.ovf.fail", currentFunction);
    llvm::BasicBlock* lenOkBB = llvm::BasicBlock::Create(context, "str.len.ok", currentFunction);
    builder->CreateCondBr(ovf, ovfBB, lenOkBB);
    builder->SetInsertPoint(ovfBB);
    emitRuntimePanicTrap("string length overflow", "str.ovf");
    builder->SetInsertPoint(lenOkBB);

    llvm::Value* totalAlloc = builder->CreateAdd(sumLen, llvm::ConstantInt::get(sizeTy, 1), "str.alloc");

    llvm::Value* buf = builder->CreateCall(mallocTy, mallocFn, {totalAlloc}, "str.buf");
    llvm::Value* allocNull = builder->CreateIsNull(buf, "str.alloc.isnull");
    llvm::BasicBlock* failBB = llvm::BasicBlock::Create(context, "str.alloc.fail", currentFunction);
    llvm::BasicBlock* okBB = llvm::BasicBlock::Create(context, "str.alloc.ok", currentFunction);
    builder->CreateCondBr(allocNull, failBB, okBB);

    builder->SetInsertPoint(failBB);
    emitRuntimePanicTrap("out of memory in string concatenation", "str.alloc");

    builder->SetInsertPoint(okBB);
    builder->CreateCall(memcpyTy, memcpyFn, {buf, lPtr, lLen});

    llvm::Value* dstR = builder->CreateGEP(getInt8Type(), buf, {lLen}, "str.dst.r");
    llvm::Value* rWithNull = builder->CreateAdd(rLen, llvm::ConstantInt::get(sizeTy, 1), "r.with.null");
    builder->CreateCall(memcpyTy, memcpyFn, {dstR, rPtr, rWithNull});

    emitFreeIfTempString(lhs);
    emitFreeIfTempString(rhs);
    tempAllocatedStrings.insert(buf);
    return buf;
}

llvm::Value* CodeGen::emitStringEquals(llvm::Value* lhs, llvm::Value* rhs, bool negate) {
    ensureStringHelpersDeclared();
    llvm::Function* strcmpFn = llvm::dyn_cast_or_null<llvm::Function>(module->getNamedValue("strcmp"));
    llvm::FunctionType* strcmpTy = llvm::FunctionType::get(getInt32Type(), {getPtrType(), getPtrType()}, false);
    if (!strcmpFn || strcmpFn->getFunctionType() != strcmpTy) {
        return llvm::ConstantInt::get(getBoolType(), negate ? 1 : 0, false);
    }

    llvm::GlobalVariable* emptyGV = getOrCreateStringLiteral("");
    llvm::Value* emptyPtr = builder->CreateConstGEP2_64(emptyGV->getValueType(), emptyGV, 0, 0, "str.eq.empty");

    llvm::Value* lRaw = lhs ? lhs : llvm::ConstantPointerNull::get(getPtrType());
    llvm::Value* rRaw = rhs ? rhs : llvm::ConstantPointerNull::get(getPtrType());
    llvm::Value* lPtr = builder->CreateSelect(builder->CreateIsNull(lRaw), emptyPtr, lRaw, "str.eq.l");
    llvm::Value* rPtr = builder->CreateSelect(builder->CreateIsNull(rRaw), emptyPtr, rRaw, "str.eq.r");

    llvm::Value* cmp = builder->CreateCall(strcmpTy, strcmpFn, {lPtr, rPtr}, "strcmp.res");
    llvm::Value* zero = llvm::ConstantInt::get(getInt32Type(), 0);
    return negate ? builder->CreateICmpNE(cmp, zero, "str.ne") : builder->CreateICmpEQ(cmp, zero, "str.eq");
}

llvm::Value* CodeGen::emitStringCompare(llvm::Value* lhs, llvm::Value* rhs, const std::string& op) {
    ensureStringHelpersDeclared();
    llvm::Function* strcmpFn = llvm::dyn_cast_or_null<llvm::Function>(module->getNamedValue("strcmp"));
    llvm::FunctionType* strcmpTy = llvm::FunctionType::get(getInt32Type(), {getPtrType(), getPtrType()}, false);
    if (!strcmpFn || strcmpFn->getFunctionType() != strcmpTy) {
        return llvm::ConstantInt::get(getBoolType(), 0, false);
    }

    llvm::GlobalVariable* emptyGV = getOrCreateStringLiteral("");
    llvm::Value* emptyPtr = builder->CreateConstGEP2_64(emptyGV->getValueType(), emptyGV, 0, 0, "str.cmp.empty");

    llvm::Value* lRaw = lhs ? lhs : llvm::ConstantPointerNull::get(getPtrType());
    llvm::Value* rRaw = rhs ? rhs : llvm::ConstantPointerNull::get(getPtrType());
    llvm::Value* lPtr = builder->CreateSelect(builder->CreateIsNull(lRaw), emptyPtr, lRaw, "str.cmp.l");
    llvm::Value* rPtr = builder->CreateSelect(builder->CreateIsNull(rRaw), emptyPtr, rRaw, "str.cmp.r");

    llvm::Value* cmp = builder->CreateCall(strcmpTy, strcmpFn, {lPtr, rPtr}, "strcmp.rel");
    llvm::Value* zero = llvm::ConstantInt::get(getInt32Type(), 0);
    if (op == "<") return builder->CreateICmpSLT(cmp, zero, "str.lt");
    if (op == "<=") return builder->CreateICmpSLE(cmp, zero, "str.le");
    if (op == ">") return builder->CreateICmpSGT(cmp, zero, "str.gt");
    if (op == ">=") return builder->CreateICmpSGE(cmp, zero, "str.ge");
    if (op == "!=") return builder->CreateICmpNE(cmp, zero, "str.ne");
    return builder->CreateICmpEQ(cmp, zero, "str.eq");
}

void CodeGen::emitPrintValue(llvm::Value* val, const TypeInfo& info) {
    if (!val) {
        reportErrorAt("C005", "Cannot print null/missing value", currentSpan);
        return;
    }
    if (!currentFunction) return;
    llvm::FunctionCallee printfFn = getPrintfCallee();
    llvm::Type* ty = val->getType();

    if (info.isStringType()) {
        llvm::GlobalVariable* emptyGV = getOrCreateStringLiteral("");
        llvm::Value* emptyPtr = builder->CreateConstGEP2_64(emptyGV->getValueType(), emptyGV, 0, 0);
        llvm::Value* safeStr = ty->isPointerTy()
            ? builder->CreateSelect(builder->CreateIsNull(val), emptyPtr, val, "print.str.safe")
            : emptyPtr;
        llvm::GlobalVariable* fmtGV = getOrCreateFormatString("fmt.str", "%s\n");
        llvm::Value* fmtPtr = builder->CreateConstGEP2_64(fmtGV->getValueType(), fmtGV, 0, 0);
        builder->CreateCall(printfFn, {fmtPtr, safeStr});
        return;
    }
    const bool plainValue = !info.isPointer() && !info.isArray;
    if ((plainValue && info.kind == TypeInfo::Kind::Bool) || ty->isIntegerTy(1)) {
        llvm::Value* b1 = ty->isIntegerTy(1) ? val : castValueToType(val, info, makeBuiltinTypeInfo("bool"), currentSpan);
        llvm::GlobalVariable* tGV = getOrCreateStringLiteral("true");
        llvm::GlobalVariable* fGV = getOrCreateStringLiteral("false");
        llvm::Value* tPtr = builder->CreateConstGEP2_64(tGV->getValueType(), tGV, 0, 0);
        llvm::Value* fPtr = builder->CreateConstGEP2_64(fGV->getValueType(), fGV, 0, 0);
        llvm::Value* chosen = builder->CreateSelect(b1, tPtr, fPtr, "bool.str");
        llvm::GlobalVariable* fmtGV = getOrCreateFormatString("fmt.bool", "%s\n");
        llvm::Value* fmtPtr = builder->CreateConstGEP2_64(fmtGV->getValueType(), fmtGV, 0, 0);
        builder->CreateCall(printfFn, {fmtPtr, chosen});
        return;
    }
    if (plainValue && info.kind == TypeInfo::Kind::Char) {
        llvm::Value* c32 = builder->CreateZExt(val, getInt32Type(), "char.zext");
        llvm::GlobalVariable* fmtGV = getOrCreateFormatString("fmt.char", "%c\n");
        llvm::Value* fmtPtr = builder->CreateConstGEP2_64(fmtGV->getValueType(), fmtGV, 0, 0);
        builder->CreateCall(printfFn, {fmtPtr, c32});
        return;
    }
    if (ty->isFloatingPointTy()) {
        llvm::Value* dVal = ty->isDoubleTy() ? val : builder->CreateFPExt(val, getDoubleType(), "fp.ext");
        llvm::GlobalVariable* fmtGV = getOrCreateFormatString("fmt.float", "%g\n");
        llvm::Value* fmtPtr = builder->CreateConstGEP2_64(fmtGV->getValueType(), fmtGV, 0, 0);
        builder->CreateCall(printfFn, {fmtPtr, dVal});
        return;
    }
    if (ty->isPointerTy()) {
        llvm::GlobalVariable* fmtGV = getOrCreateFormatString("fmt.ptr", "%p\n");
        llvm::Value* fmtPtr = builder->CreateConstGEP2_64(fmtGV->getValueType(), fmtGV, 0, 0);
        builder->CreateCall(printfFn, {fmtPtr, val});
        return;
    }
    if (ty->isIntegerTy()) {
        if (isUnsignedIntType(info)) {
            llvm::Value* u64 = (ty->getIntegerBitWidth() < 64)
                ? builder->CreateZExt(val, getInt64Type(), "u.zext")
                : (ty->getIntegerBitWidth() > 64 ? builder->CreateTrunc(val, getInt64Type(), "u.trunc") : val);
            llvm::GlobalVariable* fmtGV = getOrCreateFormatString("fmt.u64", "%llu\n");
            llvm::Value* fmtPtr = builder->CreateConstGEP2_64(fmtGV->getValueType(), fmtGV, 0, 0);
            builder->CreateCall(printfFn, {fmtPtr, u64});
        } else {
            llvm::Value* i64 = (ty->getIntegerBitWidth() < 64)
                ? builder->CreateSExt(val, getInt64Type(), "s.sext")
                : (ty->getIntegerBitWidth() > 64 ? builder->CreateTrunc(val, getInt64Type(), "s.trunc") : val);
            llvm::GlobalVariable* fmtGV = getOrCreateFormatString("fmt.i64", "%lld\n");
            llvm::Value* fmtPtr = builder->CreateConstGEP2_64(fmtGV->getValueType(), fmtGV, 0, 0);
            builder->CreateCall(printfFn, {fmtPtr, i64});
        }
        return;
    }
    if (plainValue && (info.kind == TypeInfo::Kind::Struct || info.kind == TypeInfo::Kind::Union)) {
        llvm::GlobalVariable* fmtGV = getOrCreateFormatString("fmt.struct", "<%s>\n");
        llvm::Value* fmtPtr = builder->CreateConstGEP2_64(fmtGV->getValueType(), fmtGV, 0, 0);
        llvm::GlobalVariable* nameGV = getOrCreateStringLiteral(stripMangledPrefixForDisplay(info.name));
        llvm::Value* namePtr = builder->CreateConstGEP2_64(nameGV->getValueType(), nameGV, 0, 0);
        builder->CreateCall(printfFn, {fmtPtr, namePtr});
    }
}

void CodeGen::emitRuntimePanicTrap(const std::string& msg, const char* blockPrefix) {
    if (!currentFunction || !builder->GetInsertBlock()) return;

    const std::string fullMsg = "stobx runtime panic: " + msg + "\n";
    llvm::GlobalVariable* msgGV = getOrCreateStringLiteral(fullMsg);
    llvm::Value* msgPtr = builder->CreateConstGEP2_64(msgGV->getValueType(), msgGV, 0, 0, std::string(blockPrefix) + ".panic.msg");
    if (isTargetWindows()) {
        auto writeFn = module->getOrInsertFunction("_write",
            llvm::FunctionType::get(getInt32Type(), {getInt32Type(), getPtrType(), getInt32Type()}, false));
        builder->CreateCall(writeFn, {llvm::ConstantInt::get(getInt32Type(), 2), msgPtr,
                                      llvm::ConstantInt::get(getInt32Type(), static_cast<uint32_t>(fullMsg.size()))});
    } else {
        auto writeFn = module->getOrInsertFunction("write",
            llvm::FunctionType::get(getInt64Type(), {getInt32Type(), getPtrType(), getInt64Type()}, false));
        builder->CreateCall(writeFn, {llvm::ConstantInt::get(getInt32Type(), 2), msgPtr,
                                      llvm::ConstantInt::get(getInt64Type(), fullMsg.size())});
    }
    auto abortFn = module->getOrInsertFunction("abort",
        llvm::FunctionType::get(getVoidType(), {}, false));
    llvm::CallInst* abortCall = builder->CreateCall(abortFn, {});
    abortCall->setDoesNotReturn();
    builder->CreateUnreachable();
}

void CodeGen::emitNullCheck(llvm::Value* ptrVal, const Span& span) {
    (void)span;
    if (!ptrVal || !ptrVal->getType()->isPointerTy() || !currentFunction || !builder->GetInsertBlock()) {
        return;
    }
    llvm::Value* isNull = builder->CreateIsNull(ptrVal, "ptr.isnull");
    llvm::BasicBlock* failBB = llvm::BasicBlock::Create(context, "ptr.null.fail", currentFunction);
    llvm::BasicBlock* okBB = llvm::BasicBlock::Create(context, "ptr.null.ok", currentFunction);
    builder->CreateCondBr(isNull, failBB, okBB);

    builder->SetInsertPoint(failBB);
    emitRuntimePanicTrap("null pointer dereference", "ptr.null");

    builder->SetInsertPoint(okBB);
}

void CodeGen::emitBoundsCheck(llvm::Value* idxVal, uint64_t arraySize, const Span& span) {
    if (!idxVal || !currentFunction || !builder->GetInsertBlock()) return;
    llvm::Type* idxTy = getIntPtrType();
    if (idxVal->getType() != idxTy) {
        idxVal = builder->CreateIntCast(idxVal, idxTy, true, "idx.cast");
    }
    llvm::Value* zero = llvm::ConstantInt::get(idxTy, 0, true);
    llvm::Value* sizeConst = llvm::ConstantInt::get(idxTy, arraySize, false);
    llvm::Value* geZero = builder->CreateICmpSGE(idxVal, zero, "idx.ge0");
    llvm::Value* ltSize = builder->CreateICmpULT(idxVal, sizeConst, "idx.lt.len");
    llvm::Value* inBounds = builder->CreateAnd(geZero, ltSize, "idx.inbounds");

    llvm::BasicBlock* failBB = llvm::BasicBlock::Create(context, "bounds.fail", currentFunction);
    llvm::BasicBlock* okBB = llvm::BasicBlock::Create(context, "bounds.ok", currentFunction);
    builder->CreateCondBr(inBounds, okBB, failBB);

    builder->SetInsertPoint(failBB);
    emitRuntimePanicTrap("array index out of bounds", "bounds");
    builder->SetInsertPoint(okBB);
    (void)span;
}

void CodeGen::emitDivRemSafetyChecks(const std::string& op, llvm::Value* lhs, llvm::Value* rhs, bool isSigned, const Span& span) {
    if (!lhs || !rhs || !currentFunction || !builder->GetInsertBlock()) return;
    llvm::Type* ty = rhs->getType();
    if (!ty->isIntegerTy()) return;

    llvm::Value* zero = llvm::Constant::getNullValue(ty);
    llvm::Value* isZero = builder->CreateICmpEQ(rhs, zero, "div.iszero");

    llvm::Value* badCond = isZero;
    if (isSigned && (op == "/" || op == "%")) {
        const unsigned bw = ty->getIntegerBitWidth();
        llvm::Value* minVal = llvm::ConstantInt::get(ty->getContext(), llvm::APInt::getSignedMinValue(bw));
        llvm::Value* negOne = llvm::Constant::getAllOnesValue(ty);
        llvm::Value* isMin = builder->CreateICmpEQ(lhs, minVal, "div.ismin");
        llvm::Value* isNegOne = builder->CreateICmpEQ(rhs, negOne, "div.isneg1");
        llvm::Value* isOv = builder->CreateAnd(isMin, isNegOne, "div.ov");
        badCond = builder->CreateOr(isZero, isOv, "div.bad");
    }

    llvm::BasicBlock* failBB = llvm::BasicBlock::Create(context, "div.fail", currentFunction);
    llvm::BasicBlock* okBB = llvm::BasicBlock::Create(context, "div.ok", currentFunction);
    builder->CreateCondBr(badCond, failBB, okBB);

    builder->SetInsertPoint(failBB);
    emitRuntimePanicTrap("division/remainder by zero or signed overflow", "div");
    (void)span;

    builder->SetInsertPoint(okBB);
}

llvm::Value* CodeGen::emitAddOverflowCheck(llvm::Value* lhs, llvm::Value* rhs, bool isSigned, const Span& span) {
    if (!lhs || !rhs || !lhs->getType()->isIntegerTy() || !currentFunction || !builder->GetInsertBlock()) {
        return nullptr;
    }
    llvm::Type* intTy = lhs->getType();
    if (rhs->getType() != intTy) {
        rhs = builder->CreateIntCast(rhs, intTy, isSigned, "add.ov.cast");
    }
    const llvm::Intrinsic::ID intrId = isSigned ? llvm::Intrinsic::sadd_with_overflow : llvm::Intrinsic::uadd_with_overflow;
#if defined(LLVM_VERSION_MAJOR) && LLVM_VERSION_MAJOR >= 20
    llvm::Function* ovFn = llvm::Intrinsic::getOrInsertDeclaration(module.get(), intrId, {intTy});
#else
    llvm::Function* ovFn = llvm::Intrinsic::getDeclaration(module.get(), intrId, {intTy});
#endif
    if (!ovFn) {
        return builder->CreateAdd(lhs, rhs, "add");
    }
    llvm::Value* resPair = builder->CreateCall(ovFn, {lhs, rhs}, "add.ov.res");
    llvm::Value* sum = builder->CreateExtractValue(resPair, 0, "add.val");
    llvm::Value* ovFlag = builder->CreateExtractValue(resPair, 1, "add.ov.flag");

    llvm::BasicBlock* failBB = llvm::BasicBlock::Create(context, "add.ov.fail", currentFunction);
    llvm::BasicBlock* okBB = llvm::BasicBlock::Create(context, "add.ov.ok", currentFunction);
    builder->CreateCondBr(ovFlag, failBB, okBB);

    builder->SetInsertPoint(failBB);
    emitRuntimePanicTrap("integer addition overflow", "add.ov");

    builder->SetInsertPoint(okBB);
    (void)span;
    return sum;
}

llvm::Value* CodeGen::emitSubOverflowCheck(llvm::Value* lhs, llvm::Value* rhs, bool isSigned, const Span& span) {
    if (!lhs || !rhs || !lhs->getType()->isIntegerTy() || !currentFunction || !builder->GetInsertBlock()) {
        return nullptr;
    }
    llvm::Type* intTy = lhs->getType();
    if (rhs->getType() != intTy) {
        rhs = builder->CreateIntCast(rhs, intTy, isSigned, "sub.ov.cast");
    }
    const llvm::Intrinsic::ID intrId = isSigned ? llvm::Intrinsic::ssub_with_overflow : llvm::Intrinsic::usub_with_overflow;
#if defined(LLVM_VERSION_MAJOR) && LLVM_VERSION_MAJOR >= 20
    llvm::Function* ovFn = llvm::Intrinsic::getOrInsertDeclaration(module.get(), intrId, {intTy});
#else
    llvm::Function* ovFn = llvm::Intrinsic::getDeclaration(module.get(), intrId, {intTy});
#endif
    if (!ovFn) {
        return builder->CreateSub(lhs, rhs, "sub");
    }
    llvm::Value* resPair = builder->CreateCall(ovFn, {lhs, rhs}, "sub.ov.res");
    llvm::Value* diff = builder->CreateExtractValue(resPair, 0, "sub.val");
    llvm::Value* ovFlag = builder->CreateExtractValue(resPair, 1, "sub.ov.flag");

    llvm::BasicBlock* failBB = llvm::BasicBlock::Create(context, "sub.ov.fail", currentFunction);
    llvm::BasicBlock* okBB = llvm::BasicBlock::Create(context, "sub.ov.ok", currentFunction);
    builder->CreateCondBr(ovFlag, failBB, okBB);

    builder->SetInsertPoint(failBB);
    emitRuntimePanicTrap("integer subtraction overflow", "sub.ov");

    builder->SetInsertPoint(okBB);
    (void)span;
    return diff;
}

llvm::Value* CodeGen::emitMulOverflowCheck(llvm::Value* lhs, llvm::Value* rhs, bool isSigned, const Span& span) {
    if (!lhs || !rhs || !lhs->getType()->isIntegerTy() || !currentFunction || !builder->GetInsertBlock()) {
        return nullptr;
    }
    llvm::Type* intTy = lhs->getType();
    if (rhs->getType() != intTy) {
        rhs = castValueToType(rhs, makeBuiltinTypeInfo("i64"), makeBuiltinTypeInfo("i64"), span, true);
        if (rhs->getType() != intTy) {
            rhs = builder->CreateTruncOrBitCast(rhs, intTy, "mul.ov.cast");
        }
    }
    const llvm::Intrinsic::ID intrId = isSigned ? llvm::Intrinsic::smul_with_overflow : llvm::Intrinsic::umul_with_overflow;
#if defined(LLVM_VERSION_MAJOR) && LLVM_VERSION_MAJOR >= 20
    llvm::Function* ovFn = llvm::Intrinsic::getOrInsertDeclaration(module.get(), intrId, {intTy});
#else
    llvm::Function* ovFn = llvm::Intrinsic::getDeclaration(module.get(), intrId, {intTy});
#endif
    if (!ovFn) {
        return builder->CreateMul(lhs, rhs, "mul");
    }
    llvm::Value* resPair = builder->CreateCall(ovFn, {lhs, rhs}, "mul.ov.res");
    llvm::Value* prod = builder->CreateExtractValue(resPair, 0, "mul.val");
    llvm::Value* ovFlag = builder->CreateExtractValue(resPair, 1, "mul.ov.flag");

    llvm::BasicBlock* failBB = llvm::BasicBlock::Create(context, "mul.ov.fail", currentFunction);
    llvm::BasicBlock* okBB = llvm::BasicBlock::Create(context, "mul.ov.ok", currentFunction);
    builder->CreateCondBr(ovFlag, failBB, okBB);

    builder->SetInsertPoint(failBB);
    emitRuntimePanicTrap("integer multiplication overflow", "mul.ov");

    builder->SetInsertPoint(okBB);
    return prod;
}

llvm::Value* CodeGen::maskShiftAmount(llvm::Value* shiftAmt, llvm::Type* targetIntTy) {
    if (!shiftAmt || !targetIntTy || !targetIntTy->isIntegerTy()) return shiftAmt;
    if (shiftAmt->getType() != targetIntTy) {
        shiftAmt = castValueToType(shiftAmt, makeBuiltinTypeInfo("i64"), makeBuiltinTypeInfo("i64"), currentSpan, true);
        if (shiftAmt->getType() != targetIntTy) {
            shiftAmt = builder->CreateTruncOrBitCast(shiftAmt, targetIntTy, "sh.cast");
        }
    }
    const unsigned bw = targetIntTy->getIntegerBitWidth();
    if (bw == 0) return shiftAmt;
    llvm::Value* mask = llvm::ConstantInt::get(targetIntTy, bw - 1ULL, false);
    return builder->CreateAnd(shiftAmt, mask, "sh.mask");
}

llvm::Value* CodeGen::emitCompoundAssignmentOp(
    const std::string& op,
    llvm::Value* lhsVal,
    const TypeInfo& lhsTy,
    llvm::Value* rhsVal,
    const TypeInfo& rhsTy,
    const Span& span
) {
    if (!lhsVal || !rhsVal || !requireInsertBlock(span, "emitCompoundAssignmentOp")) {
        return rhsVal;
    }

    std::string baseOp = op;
    if (baseOp.size() >= 2 && baseOp.back() == '=') {
        baseOp.pop_back();
    }

    if (lhsTy.isStringType() && rhsTy.isStringType() && baseOp == "+") {
        llvm::Value* concatRes = emitStringConcat(lhsVal, rhsVal);
        emitFreeIfTempString(lhsVal);
        emitFreeIfTempString(rhsVal);
        return concatRes;
    }

    if (lhsTy.isPointer() && rhsTy.isIntegerLike() && rhsTy.kind != TypeInfo::Kind::Bool &&
        (baseOp == "+" || baseOp == "-")) {
        llvm::Value* idx = castValueToType(rhsVal, rhsTy, makeBuiltinTypeInfo("isize"), span, true);
        TypeInfo elemTy = lhsTy.derefOnce();
        llvm::Type* llvmElemTy = resolveLLVMType(elemTy);
        if (!llvmElemTy || llvmElemTy->isVoidTy()) llvmElemTy = getInt8Type();
        if (baseOp == "+") {
            return builder->CreateGEP(llvmElemTy, lhsVal, {idx}, "ptr.add.assign");
        }
        llvm::Value* negIdx = emitSubOverflowCheck(llvm::Constant::getNullValue(idx->getType()), idx, true, span);
        return builder->CreateGEP(llvmElemTy, lhsVal, {negIdx}, "ptr.sub.assign");
    }

    llvm::Value* rhsCoerced = castValueToType(rhsVal, rhsTy, lhsTy, span);
    llvm::Type* ty = lhsVal->getType();

    if (ty->isFloatingPointTy()) {
        if (baseOp == "+") return builder->CreateFAdd(lhsVal, rhsCoerced, "fadd.assign");
        if (baseOp == "-") return builder->CreateFSub(lhsVal, rhsCoerced, "fsub.assign");
        if (baseOp == "*") return builder->CreateFMul(lhsVal, rhsCoerced, "fmul.assign");
        if (baseOp == "/") {
            llvm::Value* isZero = builder->CreateFCmpOEQ(rhsCoerced, llvm::Constant::getNullValue(ty), "fdiv.zero");
            llvm::BasicBlock* failBB = llvm::BasicBlock::Create(context, "fdiv.assign.fail", currentFunction);
            llvm::BasicBlock* okBB = llvm::BasicBlock::Create(context, "fdiv.assign.ok", currentFunction);
            builder->CreateCondBr(isZero, failBB, okBB);
            builder->SetInsertPoint(failBB);
            emitRuntimePanicTrap("floating-point division by zero", "fdiv.assign");
            builder->SetInsertPoint(okBB);
            return builder->CreateFDiv(lhsVal, rhsCoerced, "fdiv.assign");
        }
        reportErrorAt("C005", "Unsupported floating-point compound assignment operator '" + op + "'", span);
        return lhsVal;
    }

    if (ty->isIntegerTy()) {
        const bool isSigned = isSignedIntType(lhsTy);
        if (baseOp == "+") return emitAddOverflowCheck(lhsVal, rhsCoerced, isSigned, span);
        if (baseOp == "-") return emitSubOverflowCheck(lhsVal, rhsCoerced, isSigned, span);
        if (baseOp == "*") return emitMulOverflowCheck(lhsVal, rhsCoerced, isSigned, span);
        if (baseOp == "/") {
            emitDivRemSafetyChecks("/", lhsVal, rhsCoerced, isSigned, span);
            return isSigned ? builder->CreateSDiv(lhsVal, rhsCoerced, "sdiv.assign")
                            : builder->CreateUDiv(lhsVal, rhsCoerced, "udiv.assign");
        }
        if (baseOp == "%") {
            emitDivRemSafetyChecks("%", lhsVal, rhsCoerced, isSigned, span);
            return isSigned ? builder->CreateSRem(lhsVal, rhsCoerced, "srem.assign")
                            : builder->CreateURem(lhsVal, rhsCoerced, "urem.assign");
        }
        if (baseOp == "&") return builder->CreateAnd(lhsVal, rhsCoerced, "band.assign");
        if (baseOp == "|") return builder->CreateOr(lhsVal, rhsCoerced, "bor.assign");
        if (baseOp == "^") return builder->CreateXor(lhsVal, rhsCoerced, "bxor.assign");
        if (baseOp == "<<") {
            llvm::Value* shAmt = maskShiftAmount(rhsCoerced, ty);
            return builder->CreateShl(lhsVal, shAmt, "shl.assign");
        }
        if (baseOp == ">>") {
            llvm::Value* shAmt = maskShiftAmount(rhsCoerced, ty);
            return isSigned ? builder->CreateAShr(lhsVal, shAmt, "ashr.assign")
                            : builder->CreateLShr(lhsVal, shAmt, "lshr.assign");
        }
    }

    reportErrorAt("C005", "Unsupported compound assignment operator '" + op + "'", span);
    return lhsVal;
}

std::string CodeGen::applyModulePrefix(const std::string& name) const {
    if (name.empty() || name == "main" || currentModulePrefix.empty()) {
        return name;
    }
    const std::string pref = currentModulePrefix + "__";
    if (name.rfind(pref, 0) == 0) {
        return name;
    }
    return pref + name;
}

std::string CodeGen::mangleSymbolName(const std::string& baseName) const {
    if (baseName.empty() || baseName == "main") {
        return baseName;
    }
    const std::string prefixed = applyModulePrefix(baseName);
    if (isReservedLibcSymbol(prefixed)) {
        return "stobx_" + prefixed;
    }
    return prefixed;
}

std::string CodeGen::methodSymbolName(const std::string& ownerType, const std::string& methodName) const {
    if (ownerType.empty()) {
        return mangleSymbolName(methodName);
    }
    const std::string combined = ownerType + "__" + methodName;
    if (isReservedLibcSymbol(combined)) {
        return "stobx_" + combined;
    }
    return combined;
}

std::vector<std::string> CodeGen::getPathCandidates(const std::vector<std::string>& path) const {
    std::vector<std::string> out;
    if (path.empty()) return out;
    const std::string joined = joinPath(path, "__");

    if (!currentModulePrefix.empty()) {
        const std::string pref = currentModulePrefix + "__" + joined;
        out.push_back(pref);
    }

    const auto it = importedModules.find(path.front());
    if (it != importedModules.end()) {
        std::string aliased = it->second;
        for (std::size_t i = 1; i < path.size(); ++i) {
            aliased += "__" + path[i];
        }
        if (std::find(out.begin(), out.end(), aliased) == out.end()) {
            out.push_back(aliased);
        }
    }

    if (std::find(out.begin(), out.end(), joined) == out.end()) {
        out.push_back(joined);
    }
    return out;
}

CodeGen::StructLayoutInfo* CodeGen::findStructLayout(const std::string& rawName) {
    if (!currentModulePrefix.empty()) {
        const std::string pref = applyModulePrefix(rawName);
        auto prefIt = structLayouts.find(pref);
        if (prefIt != structLayouts.end()) return &prefIt->second;
    }
    auto directIt = structLayouts.find(rawName);
    if (directIt != structLayouts.end()) return &directIt->second;

    auto aliasIt = structLayoutAliases.find(rawName);
    if (aliasIt != structLayoutAliases.end()) {
        auto it = structLayouts.find(aliasIt->second);
        if (it != structLayouts.end()) return &it->second;
    }
    return nullptr;
}

const CodeGen::StructLayoutInfo* CodeGen::findStructLayout(const std::string& rawName) const {
    if (!currentModulePrefix.empty()) {
        const std::string pref = applyModulePrefix(rawName);
        auto prefIt = structLayouts.find(pref);
        if (prefIt != structLayouts.end()) return &prefIt->second;
    }
    auto directIt = structLayouts.find(rawName);
    if (directIt != structLayouts.end()) return &directIt->second;

    auto aliasIt = structLayoutAliases.find(rawName);
    if (aliasIt != structLayoutAliases.end()) {
        auto it = structLayouts.find(aliasIt->second);
        if (it != structLayouts.end()) return &it->second;
    }
    return nullptr;
}

void CodeGen::registerStructOrUnionStub(
    const std::string& rawName,
    bool isUnion,
    const std::vector<StructFieldDecl>& fields,
    const Span& span
) {
    const std::string fullName = applyModulePrefix(rawName);
    if (structLayouts.count(fullName) != 0) {
        reportErrorAt("C013", "Duplicate struct/union declaration '" + rawName + "'", span);
        return;
    }
    {
        std::unordered_set<std::string> seen;
        for (const auto& f : fields) {
            if (!seen.insert(f.name).second) {
                reportErrorAt("C013", "Duplicate field '" + f.name + "' in '" + rawName + "'", span);
            }
        }
    }
    llvm::StructType* st = llvm::StructType::create(context, fullName);
    StructLayoutInfo info;
    info.name = fullName;
    info.modulePrefix = currentModulePrefix;
    info.isUnion = isUnion;
    info.bodyFinalized = false;
    info.finalizing = false;
    info.llvmStructType = st;
    info.rawFields = fields;

    TypeInfo nominal;
    nominal.kind = isUnion ? TypeInfo::Kind::Union : TypeInfo::Kind::Struct;
    nominal.name = fullName;
    info.typeId = assignTypeId(nominal);

    structLayouts[fullName] = std::move(info);
    if (fullName != rawName && structLayoutAliases.count(rawName) == 0) {
        structLayoutAliases[rawName] = fullName;
    }
}

void CodeGen::finalizeStructOrUnionBody(const std::string& rawName, const Span& span) {
    StructLayoutInfo* sl = findStructLayout(rawName);
    if (!sl || sl->bodyFinalized || !sl->llvmStructType) {
        return;
    }
    PrefixGuard prefixGuard(currentModulePrefix, sl->modulePrefix);
    if (sl->finalizing) {
        reportErrorAt("C006", "Recursive by-value struct/union '" + sl->name + "' has infinite layout", span);
        if (sl->llvmStructType->isOpaque()) {
            sl->llvmStructType->setBody({getInt8Type()}, false);
        }
        sl->finalizing = false;
        sl->bodyFinalized = true;
        return;
    }

    sl->finalizing = true;
    sl->fieldNames.clear();
    sl->fieldTypes.clear();
    sl->fieldIndexMap.clear();

    std::unordered_set<std::string> visited{sl->name};
    std::vector<llvm::Type*> memberTypes;
    uint64_t maxUnionBytes = 1;
    unsigned maxUnionAlign = 1;

    for (std::size_t i = 0; i < sl->rawFields.size(); ++i) {
        const auto& rf = sl->rawFields[i];
        const Span fSpan = span;
        TypeInfo ft = resolveTypeSpec(rf.type, "i64", fSpan);
        ft.isMutable = rf.type.isMutable;
        if (checkStructForRecursiveValue(sl->name, ft, visited, fSpan)) {
            ft = makeBuiltinTypeInfo("i8");
        } else if (!ft.isPointer() && !ft.isArray && (ft.kind == TypeInfo::Kind::Struct || ft.kind == TypeInfo::Kind::Union)) {
            finalizeStructOrUnionBody(ft.name, fSpan);
        }
        llvm::Type* llvmFT = resolveLLVMType(ft);
        if (!llvmFT || llvmFT->isVoidTy()) {
            llvmFT = getInt8Type();
        }
        sl->fieldNames.push_back(rf.name);
        sl->fieldTypes.push_back(ft);
        sl->fieldIndexMap[rf.name] = static_cast<unsigned>(i);

        if (sl->isUnion) {
            const llvm::DataLayout& dl = module->getDataLayout();
            const uint64_t sz = dl.getTypeAllocSize(llvmFT);
            const unsigned al = static_cast<unsigned>(dl.getABITypeAlign(llvmFT).value());
            if (sz > maxUnionBytes) maxUnionBytes = sz;
            if (al > maxUnionAlign) maxUnionAlign = al;
        } else {
            memberTypes.push_back(llvmFT);
        }
    }

    if (sl->llvmStructType->isOpaque()) {
        if (sl->isUnion) {
            llvm::Type* unitTy = getInt8Type();
            uint64_t count = maxUnionBytes;
            if (maxUnionAlign >= 8) {
                unitTy = getInt64Type();
                count = (maxUnionBytes + 7ULL) / 8ULL;
            } else if (maxUnionAlign >= 4) {
                unitTy = getInt32Type();
                count = (maxUnionBytes + 3ULL) / 4ULL;
            } else if (maxUnionAlign >= 2) {
                unitTy = getInt16Type();
                count = (maxUnionBytes + 1ULL) / 2ULL;
            }
            if (count == 0) count = 1;
            sl->llvmStructType->setBody({llvm::ArrayType::get(unitTy, count)}, false);
        } else {
            if (memberTypes.empty()) {
                memberTypes.push_back(getInt8Type());
            }
            sl->llvmStructType->setBody(memberTypes, false);
        }
    }

    sl->finalizing = false;
    sl->bodyFinalized = true;
}

void CodeGen::registerEnumDecl(const EnumDeclASTNode& node) {
    const std::string fullName = applyModulePrefix(node.name);
    if (enumValues.count(fullName) != 0) {
        reportErrorAt("C013", "Duplicate enum declaration '" + node.name + "'", node.span);
        return;
    }
    {
        std::unordered_set<std::string> seen;
        for (const auto& v : node.variants) {
            if (!seen.insert(v).second) {
                reportErrorAt("C013", "Duplicate variant '" + v + "' in enum '" + node.name + "'", node.span);
            }
        }
    }
    std::unordered_map<std::string, int64_t> vals;
    for (std::size_t i = 0; i < node.variants.size(); ++i) {
        vals[node.variants[i]] = static_cast<int64_t>(i);
    }
    enumValues[fullName] = std::move(vals);

    TypeInfo nominal;
    nominal.kind = TypeInfo::Kind::Enum;
    nominal.name = fullName;
    nominal.bitWidth = 32;
    enumTypeIds[fullName] = assignTypeId(nominal);

    bool _hasPayload = false;
    for (bool hp : node.variantHasPayload) {
        if (hp) { _hasPayload = true; break; }
    }
    if (_hasPayload) {
        uint64_t _maxBytes = 8;
        std::unordered_map<std::string, TypeInfo> _pMap;
        for (std::size_t i = 0; i < node.variants.size(); ++i) {
            if (i < node.variantHasPayload.size() && node.variantHasPayload[i] &&
                i < node.variantPayloadTypes.size()) {
                TypeInfo _pt = resolveTypeSpec(node.variantPayloadTypes[i], "", node.span);
                _pMap[node.variants[i]] = _pt;
                llvm::Type* _pLL = resolveLLVMType(_pt);
                if (_pLL && module) {
                    uint64_t _sz = module->getDataLayout().getTypeAllocSize(_pLL);
                    if (_sz > _maxBytes) _maxBytes = _sz;
                }
            }
        }
        llvm::StructType* _st = llvm::StructType::create(
            context,
            {getInt64Type(), llvm::ArrayType::get(getInt8Type(), _maxBytes)},
            "enum." + fullName
        );
        enumTaggedTypes[fullName] = _st;
        enumPayloadTypes[fullName] = std::move(_pMap);
        enumPayloadMaxBytes[fullName] = _maxBytes;
    }

    if (fullName != node.name && enumValueAliases.count(node.name) == 0) {
        enumValueAliases[node.name] = fullName;
    }
}

llvm::Constant* CodeGen::evaluateConstantExpr(ASTNode* expr, const TypeInfo& targetHint, TypeInfo* outTy, bool allowExplicitCast) {
    if (!expr) return nullptr;
    ConstEvalDepthGuard depthGuard(constEvalDepth, kMaxConstEvalDepth);
    if (!depthGuard.ok) {
        reportErrorAt("C000", "Constant expression evaluation depth exceeded", expr->span);
        return nullptr;
    }

    if (auto* num = dynamic_cast<NumberASTNode*>(expr)) {
        const bool isFloat = num->literalKind == TokenType::FLOAT_LITERAL ||
                             num->value.find('.') != std::string::npos ||
                             targetHint.isFloatType();
        if (isFloat) {
            double dv = 0.0;
            if (!parseFloatLiteral(num->value, dv)) return nullptr;
            TypeInfo ft = (targetHint.isFloatType() && targetHint.bitWidth == 32)
                ? makeBuiltinTypeInfo("f32")
                : makeBuiltinTypeInfo("f64");
            if (outTy) *outTy = ft;
            return llvm::ConstantFP::get(resolveLLVMType(ft), dv);
        }

        uint64_t mag = 0;
        bool neg = false;
        if (!parseIntLiteral(num->value, mag, neg)) return nullptr;

        const bool hintIsInt = (targetHint.isSignedIntType() || targetHint.isUnsignedIntType() ||
                               (targetHint.kind == TypeInfo::Kind::Char && targetHint.pointerDepth == 0 && !targetHint.isArray));
        TypeInfo intTy = hintIsInt
            ? targetHint
            : makeBuiltinTypeInfo((!neg && mag > static_cast<uint64_t>(std::numeric_limits<int64_t>::max())) ? "u64" : "i64");
        llvm::Type* llvmIntTy = resolveLLVMType(intTy);
        if (!llvmIntTy || !llvmIntTy->isIntegerTy()) {
            intTy = makeBuiltinTypeInfo("i64");
            llvmIntTy = getInt64Type();
        }
        if (outTy) *outTy = intTy;
        const unsigned bw = llvmIntTy->getIntegerBitWidth();
        if (!literalFitsInt(mag, neg, bw, isSignedIntType(intTy))) {
            reportWarningAt("W002", "Integer literal '" + num->value + "' does not fit in '" +
                intTy.toString() + "' and will be truncated", num->span);
        }
        const uint64_t bits = neg ? (0ULL - mag) : mag;
        return llvm::ConstantInt::get(context, llvm::APInt(64, bits).zextOrTrunc(bw));
    }

    if (auto* bl = dynamic_cast<BoolLiteralASTNode*>(expr)) {
        if (outTy) *outTy = makeBuiltinTypeInfo("bool");
        return llvm::ConstantInt::get(getBoolType(), bl->value ? 1ULL : 0ULL, false);
    }

    if (auto* ch = dynamic_cast<CharLiteralASTNode*>(expr)) {
        const std::string body = (ch->value.size() >= 2 && ch->value.front() == '\'' && ch->value.back() == '\'')
            ? ch->value.substr(1, ch->value.size() - 2)
            : ch->value;
        const unsigned char c = decodeCharEscape(body);
        if (outTy) *outTy = makeBuiltinTypeInfo("char");
        return llvm::ConstantInt::get(getCharType(), static_cast<uint64_t>(c), false);
    }

    if (dynamic_cast<NullLiteralASTNode*>(expr)) {
        if (outTy) *outTy = makeBuiltinTypeInfo("void").pointerTo(false);
        return llvm::ConstantPointerNull::get(getPtrType());
    }

    if (auto* str = dynamic_cast<StringASTNode*>(expr)) {
        const std::string unq = decodeStringEscapesCharByChar(stripQuotes(str->value));
        llvm::GlobalVariable* gv = getOrCreateStringLiteral(unq);
        if (outTy) *outTy = makeBuiltinTypeInfo("string");
        llvm::Constant* zero = llvm::ConstantInt::get(getIntPtrType(), 0);
        return llvm::ConstantExpr::getInBoundsGetElementPtr(gv->getValueType(), gv, llvm::ArrayRef<llvm::Constant*>{zero, zero});
    }

    if (auto* sc = dynamic_cast<ScopeResolutionASTNode*>(expr)) {
        if (sc->path.size() >= 2) {
            std::vector<std::string> enumParts(sc->path.begin(), sc->path.end() - 1);
            const std::string variantName = sc->path.back();
            for (const auto& ec : getPathCandidates(enumParts)) {
                std::string canonicalEnum = ec;
                if (enumValues.count(canonicalEnum) == 0) {
                    auto aliasIt = enumValueAliases.find(ec);
                    if (aliasIt != enumValueAliases.end()) canonicalEnum = aliasIt->second;
                }
                const auto eIt = enumValues.find(canonicalEnum);
                if (eIt != enumValues.end()) {
                    const auto vIt = eIt->second.find(variantName);
                    if (vIt != eIt->second.end()) {
                        TypeInfo et;
                        et.kind = TypeInfo::Kind::Enum;
                        et.name = canonicalEnum;
                        et.bitWidth = 32;
                        if (enumTypeIds.count(canonicalEnum)) et.id = enumTypeIds.at(canonicalEnum);
                        else et.id = assignTypeId(et);
                        if (outTy) *outTy = et;
                        return llvm::ConstantInt::get(getInt32Type(), static_cast<uint64_t>(vIt->second), true);
                    }
                }
            }
        }
        return nullptr;
    }

    if (auto* sz = dynamic_cast<SizeOfASTNode*>(expr)) {
        llvm::Type* targetLLVM = nullptr;
        if (sz->isTypeTarget) {
            TypeInfo ty = resolveTypeSpec(sz->targetType, {}, sz->span);
            if (!ty.isPointer() && !ty.isArray && (ty.kind == TypeInfo::Kind::Struct || ty.kind == TypeInfo::Kind::Union)) {
                finalizeStructOrUnionBody(ty.name, sz->span);
            }
            targetLLVM = resolveLLVMType(ty);
        } else if (sz->targetExpr) {
            return nullptr;
        }
        if (!targetLLVM || targetLLVM->isVoidTy()) {
            targetLLVM = getInt8Type();
        }
        uint64_t bytes = 0;
        if (!checkedByteSize(targetLLVM, bytes, sz->span)) return nullptr;
        TypeInfo sizeTy = makeBuiltinTypeInfo("usize");
        if (outTy) *outTy = sizeTy;
        return llvm::ConstantInt::get(getIntPtrType(), bytes, false);
    }

    if (auto* castN = dynamic_cast<CastASTNode*>(expr)) {
        TypeInfo srcTy;
        llvm::Constant* srcC = evaluateConstantExpr(castN->expression.get(), TypeInfo{}, &srcTy, false);
        if (!srcC) return nullptr;
        TypeInfo dstTy = resolveTypeSpec(castN->targetType, {}, castN->span);
        if (outTy) *outTy = dstTy;
        llvm::Type* dstLLVM = resolveLLVMType(dstTy);
        if (!dstLLVM || dstLLVM->isVoidTy()) return nullptr;
        if (srcC->getType() == dstLLVM) return srcC;

        if (dstLLVM->isIntegerTy(1)) {
            if (auto* ci = llvm::dyn_cast<llvm::ConstantInt>(srcC)) {
                return llvm::ConstantInt::get(getBoolType(), !ci->isZero() ? 1ULL : 0ULL, false);
            }
            if (auto* cfp = llvm::dyn_cast<llvm::ConstantFP>(srcC)) {
                return llvm::ConstantInt::get(getBoolType(), !cfp->isZero() ? 1ULL : 0ULL, false);
            }
            if (llvm::isa<llvm::ConstantPointerNull>(srcC)) {
                return llvm::ConstantInt::get(getBoolType(), 0ULL, false);
            }
        }
        if (auto* ci = llvm::dyn_cast<llvm::ConstantInt>(srcC)) {
            if (dstLLVM->isIntegerTy()) {
                const unsigned dstBits = dstLLVM->getIntegerBitWidth();
                const llvm::APInt adjusted = (isSignedIntType(srcTy) || srcTy.kind == TypeInfo::Kind::Enum)
                    ? ci->getValue().sextOrTrunc(dstBits)
                    : ci->getValue().zextOrTrunc(dstBits);
                return llvm::ConstantInt::get(dstLLVM, adjusted);
            }
            if (dstLLVM->isFloatingPointTy()) {
                const double dv = (isSignedIntType(srcTy) || srcTy.kind == TypeInfo::Kind::Enum)
                    ? static_cast<double>(ci->getSExtValue())
                    : static_cast<double>(ci->getZExtValue());
                return llvm::ConstantFP::get(dstLLVM, dv);
            }
            if (dstLLVM->isPointerTy()) {
                return llvm::ConstantExpr::getIntToPtr(ci, dstLLVM);
            }
        }
        if (auto* cfp = llvm::dyn_cast<llvm::ConstantFP>(srcC)) {
            if (dstLLVM->isFloatingPointTy()) {
                return llvm::ConstantFP::get(dstLLVM, cfp->getValueAPF().convertToDouble());
            }
            if (dstLLVM->isIntegerTy()) {
                const double dv = cfp->getValueAPF().convertToDouble();
                const unsigned bw = dstLLVM->getIntegerBitWidth();
                const uint64_t bits = fpToIntSat(dv, isSignedIntType(dstTy), bw);
                return llvm::ConstantInt::get(context, llvm::APInt(64, bits).zextOrTrunc(bw));
            }
        }
        if (srcC->getType()->isPointerTy() && dstLLVM->isIntegerTy()) {
            return llvm::ConstantExpr::getPtrToInt(srcC, dstLLVM);
        }
        if (srcC->getType()->isPointerTy() && dstLLVM->isPointerTy()) {
            return llvm::ConstantExpr::getBitCast(srcC, dstLLVM);
        }
        (void)allowExplicitCast;
        return nullptr;
    }

    if (auto* un = dynamic_cast<UnaryASTNode*>(expr)) {
        if (un->op == "-") {
            if (auto* num = dynamic_cast<NumberASTNode*>(un->operand.get())) {
                if (num->literalKind != TokenType::FLOAT_LITERAL && num->value.find('.') == std::string::npos) {
                    uint64_t mag = 0;
                    bool neg = false;
                    if (parseIntLiteral(num->value, mag, neg)) {
                        const bool combNeg = !neg;
                        const bool hintIsInt = (targetHint.isSignedIntType() || targetHint.isUnsignedIntType() ||
                                               (targetHint.kind == TypeInfo::Kind::Char && targetHint.pointerDepth == 0 && !targetHint.isArray));
                        TypeInfo intTy = hintIsInt ? targetHint : makeBuiltinTypeInfo("i64");
                        llvm::Type* llvmIntTy = resolveLLVMType(intTy);
                        if (!llvmIntTy || !llvmIntTy->isIntegerTy()) {
                            intTy = makeBuiltinTypeInfo("i64");
                            llvmIntTy = getInt64Type();
                        }
                        if (outTy) *outTy = intTy;
                        const unsigned bw = llvmIntTy->getIntegerBitWidth();
                        if (!literalFitsInt(mag, combNeg, bw, isSignedIntType(intTy))) {
                            reportWarningAt("W002", "Integer literal does not fit in '" +
                                intTy.toString() + "' and will be truncated", un->span);
                        }
                        const uint64_t bits = combNeg ? (0ULL - mag) : mag;
                        return llvm::ConstantInt::get(context, llvm::APInt(64, bits).zextOrTrunc(bw));
                    }
                }
            }
        }

        TypeInfo subTy;
        llvm::Constant* subC = evaluateConstantExpr(un->operand.get(), targetHint, &subTy, allowExplicitCast);
        if (!subC) return nullptr;
        if (un->op == "+") {
            if (outTy) *outTy = subTy;
            return subC;
        }
        if (un->op == "-") {
            if (auto* cfp = llvm::dyn_cast<llvm::ConstantFP>(subC)) {
                if (outTy) *outTy = subTy;
                llvm::APFloat val = cfp->getValueAPF();
                val.changeSign();
                return llvm::ConstantFP::get(context, val);
            }
            if (auto* ci = llvm::dyn_cast<llvm::ConstantInt>(subC)) {
                if (outTy) *outTy = subTy;
                return llvm::ConstantInt::get(ci->getType(), -ci->getValue());
            }
            return nullptr;
        }
        if (un->op == "not") {
            bool isZero = false;
            if (auto* ci = llvm::dyn_cast<llvm::ConstantInt>(subC)) isZero = ci->isZero();
            else if (auto* cf = llvm::dyn_cast<llvm::ConstantFP>(subC)) isZero = cf->isZero();
            else if (llvm::isa<llvm::ConstantPointerNull>(subC)) isZero = true;
            else return nullptr;
            if (outTy) *outTy = makeBuiltinTypeInfo("bool");
            return llvm::ConstantInt::get(getBoolType(), isZero ? 1ULL : 0ULL, false);
        }
        if (un->op == "~") {
            if (auto* ci = llvm::dyn_cast<llvm::ConstantInt>(subC)) {
                if (outTy) *outTy = subTy;
                return llvm::ConstantInt::get(ci->getType(), ~ci->getValue());
            }
            return nullptr;
        }
    }

    if (auto* bin = dynamic_cast<BinaryASTNode*>(expr)) {
        TypeInfo lTy, rTy;
        llvm::Constant* lC = evaluateConstantExpr(bin->left.get(), targetHint, &lTy, allowExplicitCast);
        llvm::Constant* rC = evaluateConstantExpr(bin->right.get(), targetHint, &rTy, allowExplicitCast);
        if (!lC || !rC) return nullptr;

        if (auto* lInt = llvm::dyn_cast<llvm::ConstantInt>(lC)) {
            if (auto* rInt = llvm::dyn_cast<llvm::ConstantInt>(rC)) {
                if (lInt->getType() != rInt->getType()) {
                    const unsigned w = std::max(lInt->getBitWidth(), rInt->getBitWidth());
                    lInt = llvm::ConstantInt::get(context, isSignedIntType(lTy)
                        ? lInt->getValue().sextOrTrunc(w)
                        : lInt->getValue().zextOrTrunc(w));
                    rInt = llvm::ConstantInt::get(context, isSignedIntType(rTy)
                        ? rInt->getValue().sextOrTrunc(w)
                        : rInt->getValue().zextOrTrunc(w));
                }
                const bool isSigned = isSignedIntType(lTy);
                if (bin->op == "+") {
                    if (outTy) *outTy = lTy;
                    return llvm::ConstantInt::get(lInt->getType(), lInt->getValue() + rInt->getValue());
                }
                if (bin->op == "-") {
                    if (outTy) *outTy = lTy;
                    return llvm::ConstantInt::get(lInt->getType(), lInt->getValue() - rInt->getValue());
                }
                if (bin->op == "*") {
                    if (outTy) *outTy = lTy;
                    return llvm::ConstantInt::get(lInt->getType(), lInt->getValue() * rInt->getValue());
                }
                if (bin->op == "/") {
                    if (rInt->isZero()) return nullptr;
                    if (outTy) *outTy = lTy;
                    return llvm::ConstantInt::get(lInt->getType(), isSigned
                        ? lInt->getValue().sdiv(rInt->getValue())
                        : lInt->getValue().udiv(rInt->getValue()));
                }
                if (bin->op == "%") {
                    if (rInt->isZero()) return nullptr;
                    if (outTy) *outTy = lTy;
                    return llvm::ConstantInt::get(lInt->getType(), isSigned
                        ? lInt->getValue().srem(rInt->getValue())
                        : lInt->getValue().urem(rInt->getValue()));
                }
                if (bin->op == "&") {
                    if (outTy) *outTy = lTy;
                    return llvm::ConstantInt::get(lInt->getType(), lInt->getValue() & rInt->getValue());
                }
                if (bin->op == "|") {
                    if (outTy) *outTy = lTy;
                    return llvm::ConstantInt::get(lInt->getType(), lInt->getValue() | rInt->getValue());
                }
                if (bin->op == "^") {
                    if (outTy) *outTy = lTy;
                    return llvm::ConstantInt::get(lInt->getType(), lInt->getValue() ^ rInt->getValue());
                }
                if (bin->op == "<<") {
                    if (outTy) *outTy = lTy;
                    const unsigned bw = lInt->getBitWidth();
                    const llvm::APInt maskedAmt = (bw > 0)
                        ? rInt->getValue().zextOrTrunc(bw) & llvm::APInt(bw, bw - 1ULL)
                        : rInt->getValue();
                    return llvm::ConstantInt::get(lInt->getType(), lInt->getValue().shl(maskedAmt));
                }
                if (bin->op == ">>") {
                    if (outTy) *outTy = lTy;
                    const unsigned bw = lInt->getBitWidth();
                    const llvm::APInt maskedAmt = (bw > 0)
                        ? rInt->getValue().zextOrTrunc(bw) & llvm::APInt(bw, bw - 1ULL)
                        : rInt->getValue();
                    return llvm::ConstantInt::get(lInt->getType(), isSigned
                        ? lInt->getValue().ashr(maskedAmt)
                        : lInt->getValue().lshr(maskedAmt));
                }
            }
        }

        if (auto* lFP = llvm::dyn_cast<llvm::ConstantFP>(lC)) {
            if (auto* rFP = llvm::dyn_cast<llvm::ConstantFP>(rC)) {
                if (lFP->getType() != rFP->getType()) {
                    if (lFP->getType()->isDoubleTy()) {
                        rFP = llvm::cast<llvm::ConstantFP>(llvm::ConstantFP::get(getDoubleType(), rFP->getValueAPF().convertToDouble()));
                    } else {
                        lFP = llvm::cast<llvm::ConstantFP>(llvm::ConstantFP::get(getDoubleType(), lFP->getValueAPF().convertToDouble()));
                        lTy = makeBuiltinTypeInfo("f64");
                    }
                }
                if (outTy) *outTy = lTy;
                if (bin->op == "+") return llvm::ConstantFP::get(lFP->getType(), lFP->getValueAPF() + rFP->getValueAPF());
                if (bin->op == "-") return llvm::ConstantFP::get(lFP->getType(), lFP->getValueAPF() - rFP->getValueAPF());
                if (bin->op == "*") return llvm::ConstantFP::get(lFP->getType(), lFP->getValueAPF() * rFP->getValueAPF());
                if (bin->op == "/") return llvm::ConstantFP::get(lFP->getType(), lFP->getValueAPF() / rFP->getValueAPF());
            }
        }
    }

    return nullptr;
}

void CodeGen::emitGlobalInitCTORIfNeeded() {
    if (pendingRuntimeGlobalInits.empty()) {
        return;
    }

    llvm::FunctionType* initFnTy = llvm::FunctionType::get(getVoidType(), {}, false);
    llvm::Function* initFn = llvm::Function::Create(
        initFnTy,
        llvm::GlobalValue::InternalLinkage,
        "__stobx_global_init",
        module.get()
    );
    applyFunctionSecurityAttributes(initFn, false);

    llvm::BasicBlock* entry = llvm::BasicBlock::Create(context, "entry", initFn);
    const auto savedIP = builder->saveIP();
    llvm::Function* savedFn = currentFunction;
    const TypeInfo savedRetTy = currentFunctionReturnType;
    const bool savedIsVoid = currentFunctionIsVoid;
    currentFunctionReturnType = makeBuiltinTypeInfo("void");
    currentFunctionIsVoid = true;
    const std::string savedPrefix = currentModulePrefix;

    builder->SetInsertPoint(entry);
    builder->SetCurrentDebugLocation(llvm::DebugLoc());
    currentFunction = initFn;

    for (const auto& item : pendingRuntimeGlobalInits) {
        if (!item.declNode || !item.declNode->value || !item.globalVar) continue;
        currentModulePrefix = item.modulePrefix;
        TypeInfo valTy;
        llvm::Value* val = generateExpression(item.declNode->value.get(), &valTy, nullptr, nullptr, &item.varType);
        val = requireValue(val, valTy, item.declNode->span);
        if (val) {
            if (item.varType.isArray && item.varType.pointerDepth == 0 && val->getType()->isPointerTy()) {
                emitArrayCopy(item.globalVar, val, item.varType, &valTy, item.declNode->span);
            } else {
                llvm::Value* coerced = castValueToType(val, valTy, item.varType, item.declNode->span);
                builder->CreateStore(coerced, item.globalVar);
            }
        }
    }

    builder->CreateRetVoid();

    currentModulePrefix = savedPrefix;
    currentFunction = savedFn;
    currentFunctionReturnType = savedRetTy;
    currentFunctionIsVoid = savedIsVoid;
    builder->restoreIP(savedIP);

    llvm::StructType* ctorElemTy = llvm::StructType::get(
        context,
        {getInt32Type(), getPtrType(), getPtrType()}
    );
    llvm::Constant* ctorEntry = llvm::ConstantStruct::get(
        ctorElemTy,
        {
            llvm::ConstantInt::get(getInt32Type(), 65535),
            initFn,
            llvm::ConstantPointerNull::get(getPtrType())
        }
    );
    llvm::ArrayType* ctorArrTy = llvm::ArrayType::get(ctorElemTy, 1);
    new llvm::GlobalVariable(
        *module,
        ctorArrTy,
        false,
        llvm::GlobalValue::AppendingLinkage,
        llvm::ConstantArray::get(ctorArrTy, {ctorEntry}),
        "llvm.global_ctors"
    );
}

bool CodeGen::resolvePathValue(
    const std::vector<std::string>& path,
    const Span& span,
    TypeInfo& outTy,
    llvm::Value*& outVal,
    bool& outIsPtr,
    bool& outIsLVal,
    bool& outIsMut
) {
    const auto candidates = getPathCandidates(path);
    if (path.size() >= 2) {
        std::vector<std::string> enumParts(path.begin(), path.end() - 1);
        const std::string variantName = path.back();
        const auto enumCands = getPathCandidates(enumParts);
        for (const auto& ec : enumCands) {
            std::string canonicalEnum = ec;
            if (enumValues.count(canonicalEnum) == 0) {
                auto aliasIt = enumValueAliases.find(ec);
                if (aliasIt != enumValueAliases.end()) {
                    canonicalEnum = aliasIt->second;
                }
            }
            const auto eIt = enumValues.find(canonicalEnum);
            if (eIt != enumValues.end()) {
                const auto vIt = eIt->second.find(variantName);
                if (vIt != eIt->second.end()) {
                    TypeInfo et;
                    et.kind = TypeInfo::Kind::Enum;
                    et.name = canonicalEnum;
                    et.bitWidth = 32;
                    if (enumTypeIds.count(canonicalEnum)) et.id = enumTypeIds.at(canonicalEnum);
                    else et.id = assignTypeId(et);
                    outTy = et;
                    auto _ttIt = enumTaggedTypes.find(canonicalEnum);
                    if (_ttIt != enumTaggedTypes.end()) {
                        llvm::StructType* _st = _ttIt->second;
                        llvm::Value* _tmp = createEntryAlloca(currentFunction, _st, "enum.unit.init");
                        builder->CreateStore(llvm::ConstantAggregateZero::get(_st), _tmp);
                        llvm::Value* _tp = builder->CreateStructGEP(_st, _tmp, 0, "enum.tag.ptr");
                        builder->CreateStore(llvm::ConstantInt::get(getInt64Type(), static_cast<uint64_t>(vIt->second), true), _tp);
                        outVal = builder->CreateLoad(_st, _tmp, "enum.unit.val");
                    } else {
                        outVal = llvm::ConstantInt::get(getInt32Type(), static_cast<uint64_t>(vIt->second), true);
                    }
                    outIsPtr = false;
                    outIsLVal = false;
                    outIsMut = false;
                    return true;
                }
            }
        }
    }

    for (const auto& c : candidates) {
        if (VarBinding* b = lookupVariable(c)) {
            outTy = b->typeInfo;
            outVal = b->pointer;
            outIsPtr = true;
            outIsLVal = true;
            outIsMut = b->isMutable && !b->isConst;
            return true;
        }
        const auto fIt = functionTable.find(c);
        if (fIt != functionTable.end() && fIt->second.fn) {
            TypeInfo ft;
            ft.kind = TypeInfo::Kind::Function;
            ft.name = c;
            ft.pointerDepth = 1;
            ft.hasFnSignature = true;
            ft.fnIsVariadic = fIt->second.isVariadic;
            ft.fnReturnType = std::make_shared<TypeInfo>(fIt->second.returnType);
            ft.fnParamTypes = fIt->second.paramTypes;
            ft.id = assignTypeId(ft);
            outTy = ft;
            outVal = fIt->second.fn;
            outIsPtr = false;
            outIsLVal = false;
            outIsMut = false;
            return true;
        }
    }

    reportErrorAt("C001", "Unresolved path '" + joinPath(path, "::") + "'", span);
    outTy = makeBuiltinTypeInfo("i64");
    outVal = getDefaultZeroConstant(outTy);
    outIsPtr = false;
    outIsLVal = false;
    outIsMut = false;
    return false;
}

llvm::Function* CodeGen::declareFunctionPrototype(
    const std::string& symbolName,
    const TypeInfo& retType,
    const std::vector<TypeInfo>& paramTypes,
    const std::vector<std::string>& paramNames,
    bool isVariadic,
    bool isExtern,
    bool isMethod,
    const Span& declSpan
) {
    const Span& errSpan = declSpan.isValid() ? declSpan : currentSpan;
    if (!isExtern && isReservedLibcSymbol(symbolName)) {
        reportErrorAt("C013", "Refusing to redeclare reserved runtime symbol '" + symbolName + "'", errSpan);
    }

    if (isExtern) {
        if (!retType.isPointer() && !retType.isArray &&
            (retType.kind == TypeInfo::Kind::Struct || retType.kind == TypeInfo::Kind::Union)) {
            reportErrorAt("C012", "Passing/returning struct or union '" + retType.name +
                          "' by value in extern function '" + symbolName + "' is not C-ABI safe; use a pointer instead", errSpan);
        }
        if (retType.isArray && retType.pointerDepth == 0) {
            reportErrorAt("C012", "Returning array by value in extern function '" + symbolName +
                          "' is not C-ABI safe; use a pointer instead", errSpan);
        }
        for (const auto& pt : paramTypes) {
            if (!pt.isPointer() && !pt.isArray &&
                (pt.kind == TypeInfo::Kind::Struct || pt.kind == TypeInfo::Kind::Union)) {
                reportErrorAt("C012", "Passing struct or union '" + pt.name +
                              "' by value to extern function '" + symbolName + "' is not C-ABI safe; pass by pointer", errSpan);
            }
        }
    }

    llvm::Type* llvmRet = resolveLLVMType(retType);
    if (!llvmRet) llvmRet = getVoidType();
    if (symbolName == "main" && retType.kind == TypeInfo::Kind::Void && retType.pointerDepth == 0 && !retType.isArray) {
        llvmRet = getInt32Type();
    }

    std::vector<llvm::Type*> llvmParams;
    llvmParams.reserve(paramTypes.size());
    for (const auto& pt : paramTypes) {
        llvm::Type* lpt = resolveLLVMType(pt);
        if (!lpt || lpt->isVoidTy()) lpt = getPtrType();
        llvmParams.push_back(lpt);
    }

    llvm::FunctionType* fnTy = llvm::FunctionType::get(llvmRet, llvmParams, isVariadic);
    llvm::Function* fn = module->getFunction(symbolName);
    if (fn) {
        if (fn->getFunctionType() != fnTy) {
            reportErrorAt("C013", "Conflicting function prototype declaration for '" + symbolName + "'", errSpan);
            return fn;
        }
    } else {
        const llvm::GlobalValue::LinkageTypes linkage = llvm::GlobalValue::ExternalLinkage;
        fn = llvm::Function::Create(fnTy, linkage, symbolName, module.get());
        applyFunctionSecurityAttributes(fn, symbolName == "main");
        for (std::size_t i = 0; i < fn->arg_size() && i < paramNames.size(); ++i) {
            fn->getArg(static_cast<unsigned>(i))->setName(paramNames[i]);
        }

        if (isExtern) {
            auto extKind = [&](const TypeInfo& t) -> llvm::Attribute::AttrKind {
                return t.isSignedIntType() ? llvm::Attribute::SExt : llvm::Attribute::ZExt;
            };
            auto isSmallInt = [&](const TypeInfo& t) -> bool {
                return !t.isPointer() && !t.isArray && t.isIntegerLike() && t.bitWidth > 0 && t.bitWidth < 32;
            };
            for (std::size_t i = 0; i < paramTypes.size() && i < fn->arg_size(); ++i) {
                if (isSmallInt(paramTypes[i])) {
                    fn->addParamAttr(static_cast<unsigned>(i), extKind(paramTypes[i]));
                }
            }
            if (isSmallInt(retType)) {
                fn->addRetAttr(extKind(retType));
            }
        }
    }

    FunctionMeta meta;
    meta.fn = fn;
    meta.returnType = retType;
    meta.paramTypes = paramTypes;
    meta.isVoid = (retType.kind == TypeInfo::Kind::Void && retType.pointerDepth == 0 && !retType.isArray);
    meta.isExtern = isExtern;
    meta.isVariadic = isVariadic;
    meta.isMethod = isMethod;
    meta.declLine = errSpan.isValid() ? errSpan.start.line : 1u;
    meta.declColumn = errSpan.isValid() ? errSpan.start.column : 1u;
    functionTable[symbolName] = meta;
    return fn;
}

std::string CodeGen::instantiateGenericFunction(
    FunctionASTNode* fnNode,
    const std::string& baseSym,
    const std::vector<TypeInfo>& typeArgs,
    const Span& callSpan
) {
    if (!fnNode) return baseSym;
    std::string instSym = baseSym + "__G";
    for (const auto& t : typeArgs) {
        instSym += "_" + fullTypeCacheKey(t);
    }
    if (functionTable.count(instSym) != 0) {
        return instSym;
    }

    auto savedBindings = activeGenericBindings;
    activeGenericBindings.clear();
    for (std::size_t i = 0; i < fnNode->genericParams.size() && i < typeArgs.size(); ++i) {
        activeGenericBindings[fnNode->genericParams[i]] = typeArgs[i];
    }

    const auto savedLocals = localStackAllocas;
    const auto savedPtrHolders = localPointerHolders;
    const auto savedTempStrings = tempAllocatedStrings;
    const TypeInfo* savedExpected = activeExpectedType;
    activeExpectedType = nullptr;

    TypeInfo retTy = resolveTypeSpec(fnNode->returnTypeSpec, fnNode->returnType, fnNode->span);
    std::vector<TypeInfo> pTypes;
    std::vector<std::string> pNames;
    for (const auto& p : fnNode->parameters) {
        if (!p) continue;
        TypeInfo pt = resolveTypeSpec(p->typeSpec, p->type, p->span);
        if (!pt.isPointer()) pt.isMutable = p->isMutable || p->typeSpec.isMutable;
        pTypes.push_back(pt);
        pNames.push_back(p->name);
    }

    declareFunctionPrototype(instSym, retTy, pTypes, pNames, false, false, false, fnNode->span);
    emitFunctionBody(*fnNode, instSym, retTy, pTypes, false, nullptr);

    activeExpectedType = savedExpected;
    localStackAllocas = savedLocals;
    localPointerHolders = savedPtrHolders;
    tempAllocatedStrings = savedTempStrings;
    activeGenericBindings = std::move(savedBindings);

    return instSym;
}

void CodeGen::emitFunctionBody(
    FunctionASTNode& node,
    const std::string& symbolName,
    const TypeInfo& retType,
    const std::vector<TypeInfo>& paramTypes,
    bool isMethod,
    const TypeInfo* selfType
) {
    if (node.isExtern) return;
    evalAddressCache.clear();
    clearDecayedArrayState();
    localStackAllocas.clear();
    localPointerHolders.clear();
    tempAllocatedStrings.clear();

    llvm::Function* fn = module->getFunction(symbolName);
    if (!fn) {
        std::vector<std::string> pNames;
        if (isMethod) pNames.push_back("self");
        for (const auto& p : node.parameters) {
            if (!p) continue;
            if (isMethod && p->name == "self") continue;
            pNames.push_back(p->name);
        }
        fn = declareFunctionPrototype(symbolName, retType, paramTypes, pNames, false, false, isMethod, node.span);
    }

    if (!fn->empty()) {
        reportErrorAt("C013", "Function '" + symbolName + "' is already defined", node.span);
        return;
    }

    applyFunctionSecurityAttributes(fn, symbolName == "main");

    llvm::Function* prevFn = currentFunction;
    const TypeInfo prevRetTy = currentFunctionReturnType;
    const bool prevIsVoid = currentFunctionIsVoid;
    const auto prevInsert = builder->saveIP();

    auto savedScopes = std::move(scopes);
    scopes.clear();
    if (!savedScopes.empty()) {
        scopes.push_back(savedScopes.front());
    } else {
        scopes.emplace_back();
    }

    auto savedLoopStack = std::move(loopStack);
    loopStack.clear();
    llvm::BasicBlock* savedMatchDone = currentMatchDoneBB;
    currentMatchDoneBB = nullptr;

    currentFunction = fn;
    currentFunctionReturnType = retType;
    currentFunctionIsVoid = (retType.kind == TypeInfo::Kind::Void && retType.pointerDepth == 0 && !retType.isArray);

    if (debugInfoEnabled && diBuilder) {
        const uint32_t line = (node.span.isValid() && node.span.start.line > 0u) ? node.span.start.line : 1u;
        llvm::DIType* retDI = getDebugType(retType);
        std::vector<llvm::Metadata*> paramDIs;
        paramDIs.push_back(retDI ? static_cast<llvm::Metadata*>(retDI) : static_cast<llvm::Metadata*>(nullptr));
        for (const auto& pt : paramTypes) {
            llvm::DIType* pd = getDebugType(pt);
            paramDIs.push_back(pd ? static_cast<llvm::Metadata*>(pd) : static_cast<llvm::Metadata*>(nullptr));
        }
        llvm::DISubroutineType* fnSubTy = diBuilder->createSubroutineType(diBuilder->getOrCreateTypeArray(paramDIs));
        llvm::DISubprogram* sp = diBuilder->createFunction(
            diMainFile, symbolName, symbolName, diMainFile, line, fnSubTy, line,
            llvm::DINode::FlagZero, llvm::DISubprogram::SPFlagDefinition
        );
        fn->setSubprogram(sp);
        diScopeStack.push_back(sp);
    }

    llvm::BasicBlock* entryBB = llvm::BasicBlock::Create(context, "entry", fn);
    builder->SetInsertPoint(entryBB);
    setDebugLocation(node.span);

    pushScope();
    unsigned argIdx = 0;

    if (isMethod && selfType && argIdx < fn->arg_size()) {
        llvm::Argument* arg = fn->getArg(argIdx++);
        arg->setName("self");
        llvm::Value* allocaPtr = createEntryAlloca(fn, resolveLLVMType(*selfType), "self.addr");
        builder->CreateStore(arg, allocaPtr);

        VarBinding vb;
        vb.pointer = allocaPtr;
        vb.llvmType = resolveLLVMType(*selfType);
        vb.typeInfo = *selfType;
        vb.isMutable = selfType->isMutable;
        vb.isConst = !selfType->isMutable;
        vb.isStackLocal = true;
        vb.declLine = node.span.isValid() ? node.span.start.line : 1u;
        vb.declColumn = node.span.isValid() ? node.span.start.column : 1u;
        vb.declLength = 4u;
        declareVariable("self", vb);
        emitVariableDebugInfo(scopes.back()["self"], "self", vb.declLine, vb.declColumn, true, argIdx);
    }

    std::size_t typeIdx = isMethod ? 1u : 0u;
    for (std::size_t i = 0; i < node.parameters.size() && argIdx < fn->arg_size(); ++i) {
        const auto& param = node.parameters[i];
        if (!param) continue;
        if (isMethod && param->name == "self") continue;
        llvm::Argument* arg = fn->getArg(argIdx++);
        arg->setName(param->name);
        TypeInfo pTy = (typeIdx < paramTypes.size())
            ? paramTypes[typeIdx]
            : resolveTypeSpec(param->typeSpec, param->type, param->span);
        ++typeIdx;
        if (!pTy.isPointer()) {
            pTy.isMutable = param->isMutable || param->typeSpec.isMutable;
        }
        if (pTy.isArray && pTy.pointerDepth == 0) {
            validateArrayAllocationSize(pTy, true, param->span);
        }
        llvm::Type* llvmParamTy = resolveLLVMType(pTy);
        if (!llvmParamTy || llvmParamTy->isVoidTy()) llvmParamTy = getPtrType();
        llvm::Value* allocaPtr = createEntryAlloca(fn, llvmParamTy, param->name + ".addr");
        builder->CreateStore(castValueToType(arg, pTy, pTy, param->span), allocaPtr);

        VarBinding vb;
        vb.pointer = allocaPtr;
        vb.llvmType = llvmParamTy;
        vb.typeInfo = pTy;
        vb.isMutable = param->isMutable || param->typeSpec.isMutable;
        vb.isConst = !vb.isMutable;
        vb.isString = pTy.isStringType();
        vb.isStackLocal = true;
        vb.declLine = param->span.isValid() ? param->span.start.line : 1u;
        vb.declColumn = param->span.isValid() ? param->span.start.column : 1u;
        vb.declLength = param->name.empty() ? 1u : static_cast<uint32_t>(CodeGenDiag::utf8CodepointCount(param->name));
        declareVariable(param->name, vb);
        emitVariableDebugInfo(scopes.back()[param->name], param->name, vb.declLine, vb.declColumn, true, argIdx);
    }

    for (const auto& stmt : node.statements) {
        if (!stmt) continue;
        if (builder->GetInsertBlock() && blockHasTerminator(builder->GetInsertBlock())) {
            break;
        }
        generateStatement(stmt.get());
    }

    if (builder->GetInsertBlock() && !blockHasTerminator(builder->GetInsertBlock())) {
        setDebugLocation(node.span);
        if (!isBlockReachable(builder->GetInsertBlock())) {
            builder->CreateUnreachable();
        } else if (symbolName == "main") {
            llvm::Type* mainRetTy = fn->getReturnType();
            if (mainRetTy && mainRetTy->isIntegerTy()) {
                builder->CreateRet(llvm::ConstantInt::get(mainRetTy, 0, true));
            } else {
                builder->CreateRet(llvm::ConstantInt::get(getInt32Type(), 0, true));
            }
        } else    if (currentFunctionIsVoid) {
            builder->CreateRetVoid();
        } else {
            reportErrorAt("C005", "Non-void function '" + symbolName + "' reaches end without returning a value", node.span);
            builder->CreateRet(getDefaultZeroConstant(retType));
        }
    }

    popScope();

    if (debugInfoEnabled && !diScopeStack.empty() && llvm::isa<llvm::DISubprogram>(diScopeStack.back())) {
        diScopeStack.pop_back();
    }

    if (!scopes.empty() && !savedScopes.empty()) {
        savedScopes.front() = std::move(scopes.front());
    }
    scopes = std::move(savedScopes);

    currentFunction = prevFn;
    currentFunctionReturnType = prevRetTy;
    currentFunctionIsVoid = prevIsVoid;
    loopStack = std::move(savedLoopStack);
    currentMatchDoneBB = savedMatchDone;
    evalAddressCache.clear();
    clearDecayedArrayState();
    builder->restoreIP(prevInsert);
}

bool CodeGen::blockHasTerminator(llvm::BasicBlock* bb) const noexcept {
    return bb && bb->getTerminator() != nullptr;
}

void CodeGen::emitBranchIfNotTerminated(llvm::BasicBlock* target) {
    if (!target) return;
    llvm::BasicBlock* cur = builder->GetInsertBlock();
    if (cur && !blockHasTerminator(cur)) {
        builder->CreateBr(target);
    }
}

llvm::Value* CodeGen::getObjectAddress(ASTNode* obj, TypeInfo& ty, bool& mut) {
    if (!obj) return nullptr;
    auto cached = evalAddressCache.find(obj);
    if (cached != evalAddressCache.end() && cached->second.addr) {
        ty = cached->second.typeInfo;
        mut = cached->second.isMutable;
        return cached->second.addr;
    }

    if (auto* v = dynamic_cast<VariableASTNode*>(obj)) {
        if (VarBinding* b = lookupVariable(v->name)) {
            ty = b->typeInfo;
            mut = b->isMutable && !b->isConst;
            return b->pointer;
        }
        return nullptr;
    }
    if (auto* sc = dynamic_cast<ScopeResolutionASTNode*>(obj)) {
        TypeInfo pTy;
        llvm::Value* pVal = nullptr;
        bool isPtr = false;
        bool isLVal = false;
        bool isMut = false;
        if (resolvePathValue(sc->path, sc->span, pTy, pVal, isPtr, isLVal, isMut) && isLVal && pVal) {
            ty = pTy;
            mut = isMut;
            return pVal;
        }
        return nullptr;
    }
    if (dynamic_cast<FieldAccessASTNode*>(obj) ||
        dynamic_cast<IndexASTNode*>(obj) ||
        (dynamic_cast<UnaryASTNode*>(obj) && static_cast<UnaryASTNode*>(obj)->op == "*")) {
        TypeInfo pty;
        llvm::Value* p = generateAddressOfExpression(obj, &pty, &mut);
        ty = pty.derefOnce();
        if (p && !speculativeMode) {
            evalAddressCache[obj] = CachedAddressEntry{p, ty, mut};
        }
        return p;
    }
    return nullptr;
}

llvm::Value* CodeGen::generateAddressOfExpression(ASTNode* expr, TypeInfo* outType, bool* outMutable) {
    if (!expr || !requireInsertBlock(expr->span, "generateAddressOfExpression")) {
        if (outType) *outType = makeBuiltinTypeInfo("void").pointerTo(false);
        if (outMutable) *outMutable = false;
        return getDefaultZeroConstant(makeBuiltinTypeInfo("void").pointerTo(false));
    }

    if (auto* varNode = dynamic_cast<VariableASTNode*>(expr)) {
        VarBinding* b = lookupVariable(varNode->name);
        if (!b || !b->pointer) {
            reportErrorAt("C001", "Undefined variable '" + varNode->name + "' in address-of", varNode->span);
            return getDefaultZeroConstant(makeBuiltinTypeInfo("i64").pointerTo(false));
        }
        const bool objMut = b->isMutable && !b->isConst;
        if (outType) *outType = b->typeInfo.pointerTo(objMut);
        if (outMutable) *outMutable = objMut;
        return b->pointer;
    }

    if (auto* scNode = dynamic_cast<ScopeResolutionASTNode*>(expr)) {
        TypeInfo pTy;
        llvm::Value* pVal = nullptr;
        bool isPtr = false;
        bool isLVal = false;
        bool isMut = false;
        if (!resolvePathValue(scNode->path, scNode->span, pTy, pVal, isPtr, isLVal, isMut) || !isLVal || !pVal) {
            reportErrorAt("C010", "Cannot take address of non-lvalue path", scNode->span);
            return getDefaultZeroConstant(pTy.pointerTo(false));
        }
        if (outType) *outType = pTy.pointerTo(isMut);
        if (outMutable) *outMutable = isMut;
        return pVal;
    }

    if (auto* unNode = dynamic_cast<UnaryASTNode*>(expr)) {
        if (unNode->op == "*") {
            TypeInfo subTy;
            bool subMut = false;
            llvm::Value* ptrVal = generateExpression(unNode->operand.get(), &subTy, nullptr, &subMut);
            ptrVal = requireValue(ptrVal, subTy, unNode->span);
            if (subTy.isStringType()) {
                reportErrorAt("C002", "Cannot dereference string as a mutable memory target", unNode->span);
                if (outType) *outType = makeBuiltinTypeInfo("char").pointerTo(false);
                if (outMutable) *outMutable = false;
                return getDefaultZeroConstant(makeBuiltinTypeInfo("char").pointerTo(false));
            }
            if (ptrVal && ptrVal->getType()->isPointerTy()) {
                emitNullCheck(ptrVal, unNode->span);
            }
            const bool writable = subTy.isMutable;
            if (outType) *outType = subTy;
            if (outMutable) *outMutable = writable;
            return ptrVal ? ptrVal : getDefaultZeroConstant(subTy);
        }
    }

    if (auto* fldNode = dynamic_cast<FieldAccessASTNode*>(expr)) {
        TypeInfo baseTy;
        bool baseMut = false;
        llvm::Value* baseAddr = getObjectAddress(fldNode->object.get(), baseTy, baseMut);

        TypeInfo structTy = baseTy;
        llvm::Value* structPtr = nullptr;

        if (!baseAddr) {
            TypeInfo objTy;
            bool objMut = false;
            llvm::Value* objVal = generateExpression(fldNode->object.get(), &objTy, nullptr, &objMut);
            objVal = requireValue(objVal, objTy, fldNode->span);
            if (objTy.isPointer()) {
                structTy = objTy.derefOnce();
                objMut = objTy.isMutable;
                structPtr = objVal;
                if (structPtr && structPtr->getType()->isPointerTy()) {
                    emitNullCheck(structPtr, fldNode->span);
                }
            } else {
                structTy = objTy;
                llvm::Type* sty = resolveLLVMType(objTy);
                llvm::Value* tmp = createEntryAlloca(currentFunction, sty, "fld.addr.tmp");
                if (objVal) builder->CreateStore(objVal, tmp);
                structPtr = tmp;
            }
            baseMut = objMut;
        } else if (baseTy.isPointer()) {
            structTy = baseTy.derefOnce();
            baseMut = baseTy.isMutable;
            structPtr = builder->CreateLoad(getPtrType(), baseAddr, "ptr.obj.load");
            emitNullCheck(structPtr, fldNode->span);
        } else {
            structPtr = baseAddr;
        }

        if (structTy.isPointer() || structTy.isArray) {
            reportErrorAt("C007", "Field access on non-struct type '" + structTy.toString() + "'", fldNode->span);
            return getDefaultZeroConstant(makeBuiltinTypeInfo("i64").pointerTo(false));
        }

        StructLayoutInfo* sl = findStructLayout(structTy.name);
        if (!sl || !sl->bodyFinalized || !sl->llvmStructType) {
            reportErrorAt("C007", "Unknown struct/union layout for '" + structTy.name + "'", fldNode->span);
            return getDefaultZeroConstant(makeBuiltinTypeInfo("i64").pointerTo(false));
        }
        const auto fIt = sl->fieldIndexMap.find(fldNode->field);
        if (fIt == sl->fieldIndexMap.end()) {
            reportErrorAt("C007", "Unknown field '" + fldNode->field + "' in '" + sl->name + "'", fldNode->span);
            return getDefaultZeroConstant(makeBuiltinTypeInfo("i64").pointerTo(false));
        }
        const unsigned fIdx = fIt->second;
        const TypeInfo fTy = sl->fieldTypes[fIdx];
        llvm::Value* fieldPtr = sl->isUnion
            ? builder->CreateBitCast(structPtr, getPtrType(), "union.field.ptr")
            : builder->CreateStructGEP(sl->llvmStructType, structPtr, fIdx, "field.ptr");

        const bool writable = isStructFieldWritable(baseMut, fTy.isMutable);
        if (outType) *outType = fTy.pointerTo(writable);
        if (outMutable) *outMutable = writable;
        return fieldPtr;
    }

    if (auto* idxNode = dynamic_cast<IndexASTNode*>(expr)) {
        TypeInfo baseTy;
        bool baseLVal = false;
        bool baseMut = false;
        llvm::Value* baseVal = generateExpression(idxNode->target.get(), &baseTy, &baseLVal, &baseMut);
        baseVal = requireValue(baseVal, baseTy, idxNode->target ? idxNode->target->span : idxNode->span);

        TypeInfo idxTy;
        llvm::Value* idxVal = generateExpression(idxNode->index.get(), &idxTy);
        idxVal = requireValue(idxVal, idxTy, idxNode->index ? idxNode->index->span : idxNode->span);
        idxVal = castValueToType(idxVal, idxTy, makeBuiltinTypeInfo("isize"), idxNode->span, true);
        if (baseTy.isPointer()) {
        TypeInfo _d = baseTy.derefOnce();
        if (_d.isListType() && _d.elementType) {
            baseTy = _d;
        }
    }
    if (baseTy.isListType() && baseTy.elementType) {
            llvm::StructType* listStructTy = llvm::StructType::get(
                context, {getPtrType(), getInt64Type(), getInt64Type()}
            );
            llvm::Value* listPtr = baseVal;
            if (!listPtr->getType()->isPointerTy()) {
                llvm::Value* tmp = createEntryAlloca(currentFunction, listStructTy, "list.addr.tmp");
                if (baseVal) builder->CreateStore(baseVal, tmp);
                listPtr = tmp;
            }
            llvm::Value* lenPtrA = builder->CreateStructGEP(listStructTy, listPtr, 1, "list.addr.len.ptr");
            llvm::Value* lenValA = builder->CreateLoad(getInt64Type(), lenPtrA, "list.addr.len");
            llvm::Value* idx64A = (idxVal->getType() == getInt64Type())
                ? idxVal : builder->CreateIntCast(idxVal, getInt64Type(), true, "list.addr.i64");
            llvm::Value* negA = builder->CreateICmpSLT(idx64A, llvm::ConstantInt::get(getInt64Type(), 0), "list.addr.neg");
            llvm::Value* oobA = builder->CreateICmpSGE(idx64A, lenValA, "list.addr.oob");
            llvm::Value* badA = builder->CreateOr(negA, oobA, "list.addr.bad");
            llvm::BasicBlock* laFail = llvm::BasicBlock::Create(context, "list.addr.fail", currentFunction);
            llvm::BasicBlock* laOk = llvm::BasicBlock::Create(context, "list.addr.ok", currentFunction);
            builder->CreateCondBr(badA, laFail, laOk);
            builder->SetInsertPoint(laFail);
            emitRuntimePanicTrap("list index out of bounds", "list.addr");
            builder->SetInsertPoint(laOk);
            llvm::Value* dataPtrField = builder->CreateStructGEP(listStructTy, listPtr, 0, "list.data.ptr");
            llvm::Value* dataPtr = builder->CreateLoad(getPtrType(), dataPtrField, "list.data");
            TypeInfo elemTy = *baseTy.elementType;
            llvm::Type* llvmElemTy = resolveLLVMType(elemTy);
            if (!llvmElemTy || llvmElemTy->isVoidTy()) llvmElemTy = getInt8Type();
            llvm::Value* elemPtr = builder->CreateGEP(llvmElemTy, dataPtr, {idxVal}, "list.elem.ptr");
            if (outType) *outType = elemTy.pointerTo(baseMut);
            if (outMutable) *outMutable = baseMut;
            return elemPtr;
        }

        const TypeInfo realTy = realArrayType(baseVal, baseTy);
        if (baseTy.isArray && baseTy.pointerDepth == 0) {
            if (!baseTy.hasArraySize) {
                reportErrorAt("C011", "Cannot index unsized array", idxNode->span);
            } else {
                emitBoundsCheck(idxVal, baseTy.arraySize, idxNode->span);
            }
            llvm::Value* arrPtr = baseVal;
            if (!baseLVal) {
                llvm::Value* tmp = createEntryAlloca(currentFunction, resolveLLVMType(baseTy), "arr.addr.tmp");
                if (baseVal) builder->CreateStore(baseVal, tmp);
                arrPtr = tmp;
            }
            llvm::Value* elemPtr = builder->CreateGEP(resolveLLVMType(baseTy), arrPtr, {llvm::ConstantInt::get(getIntPtrType(), 0), idxVal}, "arr.elem.ptr");
            TypeInfo elemTy = baseTy.elementType ? *baseTy.elementType : makeBuiltinTypeInfo("i64");
            if (outType) *outType = elemTy.pointerTo(baseMut);
            if (outMutable) *outMutable = baseMut;
            return elemPtr;
        }
        if (realTy.isArray && realTy.pointerDepth == 0 && baseTy.isPointer()) {
            if (!realTy.hasArraySize) {
                reportErrorAt("C011", "Cannot index unsized array", idxNode->span);
            } else {
                emitBoundsCheck(idxVal, realTy.arraySize, idxNode->span);
            }
            TypeInfo elemTy = realTy.elementType ? *realTy.elementType : baseTy.derefOnce();
            llvm::Type* llvmElemTy = resolveLLVMType(elemTy);
            if (!llvmElemTy || llvmElemTy->isVoidTy()) llvmElemTy = getInt8Type();
            llvm::Value* elemPtr = builder->CreateGEP(llvmElemTy, baseVal, {idxVal}, "arr.elem.ptr");
            const bool writable = realTy.isMutable;
            if (outType) *outType = elemTy.pointerTo(writable);
            if (outMutable) *outMutable = writable;
            return elemPtr;
        }
        if (baseTy.isPointer()) {
            emitNullCheck(baseVal, idxNode->span);
            TypeInfo elemTy = baseTy.derefOnce();
            llvm::Type* llvmElemTy = resolveLLVMType(elemTy);
            if (!llvmElemTy || llvmElemTy->isVoidTy()) llvmElemTy = getInt8Type();
            llvm::Value* elemPtr = builder->CreateGEP(llvmElemTy, baseVal, {idxVal}, "ptr.elem.ptr");
            const bool writable = baseTy.isMutable;
            if (outType) *outType = elemTy.pointerTo(writable);
            if (outMutable) *outMutable = writable;
            return elemPtr;
        }
    }

    reportErrorAt("C010", "Expression does not have an addressable lvalue", expr->span);
    return getDefaultZeroConstant(makeBuiltinTypeInfo("i64").pointerTo(false));
}

CodeGen::TypeInfo CodeGen::typeOfExprNoEmit(ASTNode* expr) {
    TypeInfo result = makeBuiltinTypeInfo("i64");
    if (!expr) return result;
    const auto savedIP = builder->saveIP();
    llvm::Function* savedFn = currentFunction;
    const bool savedDecayed = lastValueIsDecayedArray;
    const TypeInfo savedDecayTy = lastDecayType;
    auto savedAddrCache = evalAddressCache;
    auto savedDecayMap = decayedArrayMap;
    auto savedActiveDecayKeys = activeDecayedArrayKeys;
    auto savedScopeDecayKeys = scopeDecayedArrayKeys;
    auto savedLocalAllocas = std::move(localStackAllocas);
    localStackAllocas.clear();
    auto savedLocalPtrHolders = std::move(localPointerHolders);
    localPointerHolders.clear();
    auto savedTempStrings = std::move(tempAllocatedStrings);
    tempAllocatedStrings.clear();
    const uint64_t savedDecayGen = decayedArrayGeneration;
    SpeculativeGuard specGuard(speculativeMode, true);

    llvm::Function* tmp = llvm::Function::Create(
        llvm::FunctionType::get(getVoidType(), {}, false),
        llvm::GlobalValue::InternalLinkage, "__stobx_typeof_tmp", module.get());
    builder->SetInsertPoint(llvm::BasicBlock::Create(context, "entry", tmp));
    currentFunction = tmp;
    lastValueIsDecayedArray = false;
    TypeInfo ty;
    llvm::Value* v = generateExpression(expr, &ty);
    if (v && lastValueIsDecayedArray) ty = cloneNestedArrayType(lastDecayType);
    result = ty;
    lastValueIsDecayedArray = savedDecayed;
    lastDecayType = savedDecayTy;
    evalAddressCache = std::move(savedAddrCache);
    decayedArrayMap = std::move(savedDecayMap);
    activeDecayedArrayKeys = std::move(savedActiveDecayKeys);
    scopeDecayedArrayKeys = std::move(savedScopeDecayKeys);
    localStackAllocas = std::move(savedLocalAllocas);
    localPointerHolders = std::move(savedLocalPtrHolders);
    tempAllocatedStrings = std::move(savedTempStrings);
    decayedArrayGeneration = savedDecayGen;
    currentFunction = savedFn;
    builder->restoreIP(savedIP);
    tmp->eraseFromParent();
    return result;
}

llvm::Value* CodeGen::generateExpression(
    ASTNode* expr,
    TypeInfo* outType,
    bool* outIsLValue,
    bool* outIsMutable,
    const TypeInfo* expectedType
) {
    if (!expr) {
        if (outType) *outType = makeBuiltinTypeInfo("void");
        if (outIsLValue) *outIsLValue = false;
        if (outIsMutable) *outIsMutable = false;
        return nullptr;
    }
    if (recursionDepth >= kMaxRecursionDepth) {
        reportErrorAt("C000", "Maximum expression depth exceeded in codegen", expr->span);
        TypeInfo errTy = makeBuiltinTypeInfo("i64");
        if (outType) *outType = errTy;
        if (outIsLValue) *outIsLValue = false;
        if (outIsMutable) *outIsMutable = false;
        return getDefaultZeroConstant(errTy);
    }

    const Span prevSpan = currentSpan;
    const TypeInfo* prevExpected = activeExpectedType;
    if (expr->span.isValid()) {
        currentSpan = expr->span;
        setDebugLocation(expr->span);
    }
    activeExpectedType = expectedType;

    ++recursionDepth;
    lastValue = nullptr;
    lastTypeInfo = makeBuiltinTypeInfo("void");
    lastValueIsPointer = false;
    lastValueIsLValue = false;
    lastValueIsMutable = false;
    lastValueIsDecayedArray = false;

    expr->accept(*this);

    --recursionDepth;
    activeExpectedType = prevExpected;
    currentSpan = prevSpan;

    if (outType) *outType = lastTypeInfo;
    if (outIsLValue) *outIsLValue = lastValueIsLValue;
    if (outIsMutable) *outIsMutable = lastValueIsMutable;
    return lastValue;
}

void CodeGen::generateStatement(ASTNode* stmt) {
    if (!stmt) return;
    if (recursionDepth >= kMaxRecursionDepth) {
        reportErrorAt("C000", "Maximum statement depth exceeded in codegen", stmt->span);
        return;
    }
    const Span prevSpan = currentSpan;
    if (stmt->span.isValid()) {
        currentSpan = stmt->span;
        setDebugLocation(stmt->span);
    }
    ++recursionDepth;
    stmt->accept(*this);
    --recursionDepth;
    currentSpan = prevSpan;
}

void CodeGen::collectAllCandidateNames(std::vector<std::string>& out) const {
    out.clear();
    for (const auto& sc : scopes) {
        for (const auto& kv : sc) {
            out.push_back(stripMangledPrefixForDisplay(kv.first));
        }
    }
    for (const auto& kv : functionTable) {
        out.push_back(stripMangledPrefixForDisplay(kv.first));
    }
}

void CodeGen::visit(NumberASTNode& node) {
    if (!requireInsertBlock(node.span, "visit(NumberASTNode)")) {
        lastTypeInfo = makeBuiltinTypeInfo("i64");
        lastValue = getDefaultZeroConstant(lastTypeInfo);
        return;
    }
    const bool isFloat = node.literalKind == TokenType::FLOAT_LITERAL ||
                         node.value.find('.') != std::string::npos ||
                         (activeExpectedType && activeExpectedType->isFloatType());
    if (isFloat) {
        double dv = 0.0;
        if (!parseFloatLiteral(node.value, dv)) {
            reportErrorAt("C005", "Invalid float literal '" + node.value + "'", node.span);
            lastTypeInfo = makeBuiltinTypeInfo("f64");
            lastValue = getDefaultZeroConstant(lastTypeInfo);
            return;
        }
        const bool useF32 = (activeExpectedType && activeExpectedType->isFloatType() && activeExpectedType->bitWidth == 32);
        lastTypeInfo = makeBuiltinTypeInfo(useF32 ? "f32" : "f64");
        lastValue = llvm::ConstantFP::get(resolveLLVMType(lastTypeInfo), dv);
        lastValueIsPointer = false;
        lastValueIsLValue = false;
        lastValueIsMutable = false;
        return;
    }

    uint64_t mag = 0;
    bool neg = false;
    if (!parseIntLiteral(node.value, mag, neg)) {
        reportErrorAt("C005", "Invalid integer literal '" + node.value + "'", node.span);
        lastTypeInfo = makeBuiltinTypeInfo("i64");
        lastValue = getDefaultZeroConstant(lastTypeInfo);
        return;
    }

    emitSignedIntegerLiteral(mag, neg, node.span);
}

void CodeGen::visit(StringASTNode& node) {
    if (!requireInsertBlock(node.span, "visit(StringASTNode)")) return;
    const std::string unq = decodeStringEscapesCharByChar(stripQuotes(node.value));
    llvm::GlobalVariable* gv = getOrCreateStringLiteral(unq);
    lastTypeInfo = makeBuiltinTypeInfo("string");
    lastValue = builder->CreateConstGEP2_64(gv->getValueType(), gv, 0, 0, "str.lit");
    lastValueIsPointer = true;
    lastValueIsLValue = false;
    lastValueIsMutable = false;
}

void CodeGen::visit(CharLiteralASTNode& node) {
    if (!requireInsertBlock(node.span, "visit(CharLiteralASTNode)")) return;
    const std::string body = (node.value.size() >= 2 && node.value.front() == '\'' && node.value.back() == '\'')
        ? node.value.substr(1, node.value.size() - 2)
        : node.value;
    const unsigned char c = decodeCharEscape(body);
    lastTypeInfo = makeBuiltinTypeInfo("char");
    lastValue = llvm::ConstantInt::get(getCharType(), static_cast<uint64_t>(c), false);
    lastValueIsPointer = false;
    lastValueIsLValue = false;
    lastValueIsMutable = false;
}

void CodeGen::visit(BoolLiteralASTNode& node) {
    if (!requireInsertBlock(node.span, "visit(BoolLiteralASTNode)")) return;
    lastTypeInfo = makeBuiltinTypeInfo("bool");
    lastValue = llvm::ConstantInt::get(getBoolType(), node.value ? 1ULL : 0ULL, false);
    lastValueIsPointer = false;
    lastValueIsLValue = false;
    lastValueIsMutable = false;
}

void CodeGen::visit(NullLiteralASTNode& node) {
    if (!requireInsertBlock(node.span, "visit(NullLiteralASTNode)")) return;
    lastTypeInfo = makeBuiltinTypeInfo("void").pointerTo(true);
    lastValue = llvm::ConstantPointerNull::get(getPtrType());
    lastValueIsPointer = true;
    lastValueIsLValue = false;
    lastValueIsMutable = false;
}
void CodeGen::visit(ArrayLiteralASTNode& node) {
    if (!requireInsertBlock(node.span, "visit(ArrayLiteralASTNode)")) return;
    if (node.elements.empty()) {
        reportErrorAt("C011", "Empty array literal is not supported", node.span);
        lastTypeInfo = makeBuiltinTypeInfo("i64", node.span);
        lastValue = getDefaultZeroConstant(lastTypeInfo);
        lastValueIsPointer = false;
        lastValueIsLValue = false;
        lastValueIsMutable = false;
        return;
    }

    const TypeInfo* expElemPtr =
        (activeExpectedType && activeExpectedType->isArray && activeExpectedType->elementType)
            ? activeExpectedType->elementType.get()
            : nullptr;

    TypeInfo elemTy;
    std::vector<llvm::Value*> elemVals;
    elemVals.reserve(node.elements.size());

    for (std::size_t i = 0; i < node.elements.size(); ++i) {
        TypeInfo curTy;
        const TypeInfo* hint = expElemPtr ? expElemPtr : (i > 0 ? &elemTy : nullptr);
        llvm::Value* v = generateExpression(node.elements[i].get(), &curTy, nullptr, nullptr, hint);
        const Span eSpan = node.elements[i] ? node.elements[i]->span : node.span;
        v = requireValue(v, curTy, eSpan);
        if (i == 0) {
            elemTy = expElemPtr ? *expElemPtr : curTy;
        }
        v = castValueToType(v, curTy, elemTy, eSpan, false);
        elemVals.push_back(v);
    }

    TypeInfo arrTy;
    arrTy.kind = TypeInfo::Kind::Array;
    arrTy.name = elemTy.toString();
    arrTy.isArray = true;
    arrTy.hasArraySize = true;
    arrTy.arraySize = node.elements.size();
    arrTy.elementType = std::make_shared<TypeInfo>(elemTy);
    arrTy.id = assignTypeId(arrTy);

    llvm::Type* llvmArrTy = resolveLLVMType(arrTy);
    llvm::Value* tmp = createEntryAlloca(currentFunction, llvmArrTy, "arr.lit.tmp");
    for (std::size_t i = 0; i < elemVals.size(); ++i) {
        llvm::Value* idx = llvm::ConstantInt::get(getIntPtrType(), i);
        llvm::Value* gep = builder->CreateGEP(llvmArrTy, tmp, {llvm::ConstantInt::get(getIntPtrType(), 0), idx}, "arr.lit.elem");
        builder->CreateStore(elemVals[i], gep);
    }

    lastTypeInfo = arrTy;
    lastValue = tmp;
    lastValueIsPointer = false;
    lastValueIsLValue = true;
    lastValueIsMutable = false;
}


void CodeGen::visit(StructLiteralASTNode& node) {
    if (!requireInsertBlock(node.span, "visit(StructLiteralASTNode)")) return;

    StructLayoutInfo* sl = findStructLayout(node.typeName);
    if (!sl) {
        reportErrorAt("C002", "Undefined struct '" + node.typeName + "'", node.span);
        lastTypeInfo = makeBuiltinTypeInfo("i64");
        lastValue = getDefaultZeroConstant(lastTypeInfo);
        lastValueIsPointer = false;
        lastValueIsLValue = false;
        lastValueIsMutable = false;
        return;
    }

    finalizeStructOrUnionBody(sl->name, node.span);
    if (!sl->llvmStructType) {
        lastTypeInfo = makeBuiltinTypeInfo(sl->name, node.span);
        lastValue = getDefaultZeroConstant(lastTypeInfo);
        lastValueIsPointer = false;
        lastValueIsLValue = false;
        lastValueIsMutable = false;
        return;
    }

    TypeInfo structTy = makeBuiltinTypeInfo(sl->name, node.span);
    llvm::Value* tmpAlloca = createEntryAlloca(currentFunction, sl->llvmStructType, sl->name + ".lit");
    emitAggregateZero(tmpAlloca, sl->llvmStructType, node.span);

    for (const auto& f : node.fields) {
        auto fIt = sl->fieldIndexMap.find(f.name);
        if (fIt == sl->fieldIndexMap.end()) {
            reportErrorAt("C004", "Struct '" + sl->name + "' has no field named '" + f.name + "'", f.span);
            continue;
        }
        const unsigned fIdx = fIt->second;
        const TypeInfo& expectedTy = sl->fieldTypes[fIdx];

        TypeInfo valTy;
        llvm::Value* val = f.value
            ? generateExpression(f.value.get(), &valTy, nullptr, nullptr, &expectedTy)
            : getDefaultZeroConstant(expectedTy);
        val = requireValue(val, valTy, f.span);
        val = castValueToType(val, valTy, expectedTy, f.span);

        llvm::Value* fieldPtr = sl->isUnion
            ? builder->CreateBitCast(tmpAlloca, getPtrType(), "union.lit.ptr")
            : builder->CreateStructGEP(sl->llvmStructType, tmpAlloca, fIdx, f.name + ".lit.ptr");

        llvm::Type* expectedLLVM = resolveLLVMType(expectedTy);
        if (val && val->getType()->isPointerTy() && expectedLLVM && !expectedLLVM->isPointerTy()) {
            emitAggregateCopy(fieldPtr, val, expectedLLVM, f.span);
        } else if (val) {
            builder->CreateStore(val, fieldPtr);
        }
        if (f.value && !expectedTy.isPointer() && (expectedTy.isListType() || expectedTy.kind == TypeInfo::Kind::Struct)) {
            if (auto* srcVar = dynamic_cast<VariableASTNode*>(f.value.get())) {
                if (VarBinding* srcB = lookupVariable(srcVar->name)) {
                    if (srcB->pointer && !srcB->typeInfo.isPointer()) {
                        std::unordered_set<std::string> visiting;
                        emitMoveZeroValue(srcB->pointer, srcB->typeInfo, visiting);
                    }
                }
            }
        }
        if (f.value && !expectedTy.isPointer() && (expectedTy.isListType() || expectedTy.kind == TypeInfo::Kind::Struct)) {
            if (auto* srcVar = dynamic_cast<VariableASTNode*>(f.value.get())) {
                if (VarBinding* srcB = lookupVariable(srcVar->name)) {
                    if (srcB->pointer && !srcB->typeInfo.isPointer()) {
                        std::unordered_set<std::string> visiting;
                        emitMoveZeroValue(srcB->pointer, srcB->typeInfo, visiting);
                    }
                }
            }
        }
        if (f.value && !expectedTy.isPointer() && (expectedTy.isListType() || expectedTy.kind == TypeInfo::Kind::Struct)) {
            if (auto* srcVar = dynamic_cast<VariableASTNode*>(f.value.get())) {
                if (VarBinding* srcB = lookupVariable(srcVar->name)) {
                    if (srcB->pointer && !srcB->typeInfo.isPointer()) {
                        std::unordered_set<std::string> visiting;
                        emitMoveZeroValue(srcB->pointer, srcB->typeInfo, visiting);
                    }
                }
            }
        }
    }

    lastTypeInfo = structTy;
    lastValue = builder->CreateLoad(sl->llvmStructType, tmpAlloca, sl->name + ".lit.val");
    lastValueIsPointer = false;
    lastValueIsLValue = false;
    lastValueIsMutable = false;
}

void CodeGen::visit(VariableASTNode& node) {
    if (!requireInsertBlock(node.span, "visit(VariableASTNode)")) return;
    if (VarBinding* b = lookupVariable(node.name)) {
        TypeInfo ty = b->typeInfo;
        const bool wasArray = (ty.isArray && ty.pointerDepth == 0);
        if (wasArray) ty.isMutable = b->isMutable && !b->isConst;
        llvm::Value* loaded = ensureRValue(b->pointer, ty, true, node.span);
        lastTypeInfo = ty;
        lastValue = loaded;
        lastValueIsPointer = ty.isPointer() || ty.isStringType();
        lastValueIsLValue = !wasArray;
        lastValueIsMutable = b->isMutable && !b->isConst;
        return;
    }

    const std::string mangled = mangleSymbolName(node.name);
    auto fnIt = functionTable.find(mangled);
    if (fnIt == functionTable.end()) {
        fnIt = functionTable.find(node.name);
    }
    if (fnIt != functionTable.end() && fnIt->second.fn) {
        TypeInfo ft;
        ft.kind = TypeInfo::Kind::Function;
        ft.name = fnIt->first;
        ft.pointerDepth = 1;
        ft.hasFnSignature = true;
        ft.fnIsVariadic = fnIt->second.isVariadic;
        ft.fnReturnType = std::make_shared<TypeInfo>(fnIt->second.returnType);
        ft.fnParamTypes = fnIt->second.paramTypes;
        ft.id = assignTypeId(ft);
        lastTypeInfo = ft;
        lastValue = fnIt->second.fn;
        lastValueIsPointer = false;
        lastValueIsLValue = false;
        lastValueIsMutable = false;
        return;
    }

    std::vector<std::string> cands;
    collectAllCandidateNames(cands);
    CodeGenDiagnostic d = CodeGenDiag::makeUndefinedVariable(
        sourceFileName, node.name, cands,
        node.span.isValid() ? node.span.start.line : 1u,
        node.span.isValid() ? node.span.start.column : 1u,
        sourceText, false
    );
    if (!speculativeMode) {
        diagnostics.push_back(std::move(d));
        legacyErrorsDirty = true;
    }
    lastTypeInfo = makeBuiltinTypeInfo("i64");
    lastValue = getDefaultZeroConstant(lastTypeInfo);
}

void CodeGen::visit(ScopeResolutionASTNode& node) {
    if (!requireInsertBlock(node.span, "visit(ScopeResolutionASTNode)")) return;
    TypeInfo ty;
    llvm::Value* rawVal = nullptr;
    bool isPtr = false;
    bool isLVal = false;
    bool isMut = false;
    if (!resolvePathValue(node.path, node.span, ty, rawVal, isPtr, isLVal, isMut)) {
        lastTypeInfo = makeBuiltinTypeInfo("i64");
        lastValue = getDefaultZeroConstant(lastTypeInfo);
        return;
    }
    const bool wasArray = (ty.isArray && ty.pointerDepth == 0);
    if (wasArray) ty.isMutable = isMut;
    llvm::Value* rval = ensureRValue(rawVal, ty, isLVal, node.span);
    lastTypeInfo = ty;
    lastValue = rval;
    lastValueIsPointer = isPtr || ty.isPointer() || ty.isStringType();
    lastValueIsLValue = isLVal && !wasArray;
    lastValueIsMutable = isMut;
}

void CodeGen::visit(FieldAccessASTNode& node) {
    if (!requireInsertBlock(node.span, "visit(FieldAccessASTNode)")) return;
    TypeInfo baseTy;
    bool baseMut = false;
    llvm::Value* baseAddr = getObjectAddress(node.object.get(), baseTy, baseMut);

    TypeInfo structTy = baseTy;
    llvm::Value* structPtr = nullptr;
    bool objLVal = (baseAddr != nullptr);

    if (!baseAddr) {
        TypeInfo objTy;
        bool objMut = false;
        llvm::Value* objVal = generateExpression(node.object.get(), &objTy, &objLVal, &objMut);
        objVal = requireValue(objVal, objTy, node.span);
        if (!objVal) {
            lastTypeInfo = makeBuiltinTypeInfo("i64");
            lastValue = getDefaultZeroConstant(lastTypeInfo);
            return;
        }
        if (objTy.isPointer()) {
            structTy = objTy.derefOnce();
            objMut = objTy.isMutable;
            structPtr = objVal;
            objLVal = true;
            emitNullCheck(structPtr, node.span);
        } else {
            structTy = objTy;
            llvm::Type* sty = resolveLLVMType(objTy);
            llvm::Value* tmp = createEntryAlloca(currentFunction, sty, "struct.tmp");
            builder->CreateStore(objVal, tmp);
            structPtr = tmp;
        }
        baseMut = objMut;
    } else if (baseTy.isPointer()) {
        structTy = baseTy.derefOnce();
        baseMut = baseTy.isMutable;
        structPtr = builder->CreateLoad(getPtrType(), baseAddr, "ptr.obj.load");
        emitNullCheck(structPtr, node.span);
        objLVal = true;
    } else {
        structPtr = baseAddr;
        objLVal = true;
    }

    if (structTy.isPointer() || structTy.isArray) {
        reportErrorAt("C007", "Field access on non-struct type '" + structTy.toString() + "'", node.span);
        lastTypeInfo = makeBuiltinTypeInfo("i64");
        lastValue = getDefaultZeroConstant(lastTypeInfo);
        return;
    }

    StructLayoutInfo* sl = findStructLayout(structTy.name);
    if (!sl || !sl->bodyFinalized || !sl->llvmStructType) {
        reportErrorAt("C007", "Missing struct/union layout for '" + structTy.name + "'", node.span);
        lastTypeInfo = makeBuiltinTypeInfo("i64");
        lastValue = getDefaultZeroConstant(lastTypeInfo);
        return;
    }

    const auto fIt = sl->fieldIndexMap.find(node.field);
    if (fIt == sl->fieldIndexMap.end()) {
        reportErrorAt("C007", "Unknown field '" + node.field + "' in '" + sl->name + "'", node.span);
        lastTypeInfo = makeBuiltinTypeInfo("i64");
        lastValue = getDefaultZeroConstant(lastTypeInfo);
        return;
    }

    const unsigned fIdx = fIt->second;
    TypeInfo fieldTy = sl->fieldTypes[fIdx];
    llvm::Value* fieldPtr = sl->isUnion
        ? builder->CreateBitCast(structPtr, getPtrType(), "union.field.ptr")
        : builder->CreateStructGEP(sl->llvmStructType, structPtr, fIdx, "field.ptr");

    const bool writable = isStructFieldWritable(baseMut, fieldTy.isMutable);
    const bool wasArray = (fieldTy.isArray && fieldTy.pointerDepth == 0);
    if (wasArray) fieldTy.isMutable = writable;
    llvm::Value* loaded = ensureRValue(fieldPtr, fieldTy, true, node.span);

    lastTypeInfo = fieldTy;
    lastValue = loaded;
    lastValueIsPointer = fieldTy.isPointer() || fieldTy.isStringType();
    lastValueIsLValue = objLVal && !wasArray;
    lastValueIsMutable = writable;
}

void CodeGen::visit(IndexASTNode& node) {
    if (!requireInsertBlock(node.span, "visit(IndexASTNode)")) return;
    TypeInfo baseTy;
    bool baseLVal = false;
    bool baseMut = false;
    llvm::Value* baseVal = generateExpression(node.target.get(), &baseTy, &baseLVal, &baseMut);
    baseVal = requireValue(baseVal, baseTy, node.target ? node.target->span : node.span);

    TypeInfo idxTy;
    llvm::Value* idxVal = generateExpression(node.index.get(), &idxTy);
    idxVal = requireValue(idxVal, idxTy, node.index ? node.index->span : node.span);
    idxVal = castValueToType(idxVal, idxTy, makeBuiltinTypeInfo("isize"), node.index ? node.index->span : node.span, true);

    if (baseTy.isStringType()) {
        emitStringIndexBoundsCheck(baseVal, idxVal, node.span);
        llvm::Value* chPtr = builder->CreateGEP(getInt8Type(), baseVal, {idxVal}, "str.idx.ptr");
        llvm::Value* chVal = builder->CreateLoad(getCharType(), chPtr, "str.idx.val");
        emitFreeIfTempString(baseVal);
        lastTypeInfo = makeBuiltinTypeInfo("char");
        lastValue = chVal;
        lastValueIsPointer = false;
        lastValueIsLValue = false;
        lastValueIsMutable = false;
        return;
    }
    if (baseTy.isPointer()) {
        TypeInfo _d = baseTy.derefOnce();
        if (_d.isListType() && _d.elementType) {
            baseTy = _d;
        }
    }
    if (baseTy.isListType() && baseTy.elementType) {
        llvm::StructType* listStructTy = llvm::StructType::get(
            context, {getPtrType(), getInt64Type(), getInt64Type()}
        );
        llvm::Value* listPtr = baseVal;
        if (!listPtr->getType()->isPointerTy()) {


            llvm::Value* tmp = createEntryAlloca(currentFunction, listStructTy, "list.tmp");
            if (baseVal) builder->CreateStore(baseVal, tmp);
            listPtr = tmp;
        }
        llvm::Value* lenPtr = builder->CreateStructGEP(listStructTy, listPtr, 1, "list.idx.len.ptr");
        llvm::Value* lenVal = builder->CreateLoad(getInt64Type(), lenPtr, "list.idx.len");
        llvm::Value* idx64 = (idxVal->getType() == getInt64Type())
            ? idxVal : builder->CreateIntCast(idxVal, getInt64Type(), true, "list.idx.i64");
        llvm::Value* neg = builder->CreateICmpSLT(idx64, llvm::ConstantInt::get(getInt64Type(), 0), "list.idx.neg");
        llvm::Value* oob = builder->CreateICmpSGE(idx64, lenVal, "list.idx.oob");
        llvm::Value* badIdx = builder->CreateOr(neg, oob, "list.idx.bad");
        llvm::BasicBlock* lbFailBB = llvm::BasicBlock::Create(context, "list.idx.fail", currentFunction);
        llvm::BasicBlock* lbOkBB = llvm::BasicBlock::Create(context, "list.idx.ok", currentFunction);
        builder->CreateCondBr(badIdx, lbFailBB, lbOkBB);
        builder->SetInsertPoint(lbFailBB);
        emitRuntimePanicTrap("list index out of bounds", "list.idx");
        builder->SetInsertPoint(lbOkBB);
        llvm::Value* dataPtrField = builder->CreateStructGEP(listStructTy, listPtr, 0, "list.data.ptr");
        llvm::Value* dataPtr = builder->CreateLoad(getPtrType(), dataPtrField, "list.data");
        TypeInfo elemTy = *baseTy.elementType;
        llvm::Type* llvmElemTy = resolveLLVMType(elemTy);
        if (!llvmElemTy || llvmElemTy->isVoidTy()) llvmElemTy = getInt8Type();
        llvm::Value* elemPtr = builder->CreateGEP(llvmElemTy, dataPtr, {idxVal}, "list.elem.ptr");
        llvm::Value* elemVal = ensureRValue(elemPtr, elemTy, true, node.span);
        lastTypeInfo = elemTy;
        lastValue = elemVal;
        lastValueIsPointer = elemTy.isPointer() || elemTy.isStringType();
        lastValueIsLValue = baseLVal;
        lastValueIsMutable = baseMut;
        return;
    }

    const TypeInfo realTy = realArrayType(baseVal, baseTy);
    if (baseTy.isArray && baseTy.pointerDepth == 0) {
        if (!baseTy.hasArraySize) {
            reportErrorAt("C011", "Cannot index unsized array", node.span);
        } else {
            emitBoundsCheck(idxVal, baseTy.arraySize, node.span);
        }
        llvm::Value* arrPtr = baseVal;
        if (!baseLVal) {
            llvm::Value* tmp = createEntryAlloca(currentFunction, resolveLLVMType(baseTy), "arr.tmp");
            if (baseVal) builder->CreateStore(baseVal, tmp);
            arrPtr = tmp;
        }
        llvm::Value* elemPtr = builder->CreateGEP(resolveLLVMType(baseTy), arrPtr, {llvm::ConstantInt::get(getIntPtrType(), 0), idxVal}, "arr.elem.ptr");
        TypeInfo elemTy = baseTy.elementType ? *baseTy.elementType : makeBuiltinTypeInfo("i64");
        const bool wasArray = (elemTy.isArray && elemTy.pointerDepth == 0);
        if (wasArray) elemTy.isMutable = baseMut;
        llvm::Value* elemVal = ensureRValue(elemPtr, elemTy, true, node.span);
        lastTypeInfo = elemTy;
        lastValue = elemVal;
        lastValueIsPointer = elemTy.isPointer() || elemTy.isStringType();
        lastValueIsLValue = baseLVal && !wasArray;
        lastValueIsMutable = baseMut;
        return;
    }

    if (realTy.isArray && realTy.pointerDepth == 0 && baseTy.isPointer()) {
        if (!realTy.hasArraySize) {
            reportErrorAt("C011", "Cannot index unsized array", node.span);
        } else {
            emitBoundsCheck(idxVal, realTy.arraySize, node.span);
        }
        TypeInfo elemTy = realTy.elementType ? *realTy.elementType : baseTy.derefOnce();
        llvm::Type* llvmElemTy = resolveLLVMType(elemTy);
        if (!llvmElemTy || llvmElemTy->isVoidTy()) llvmElemTy = getInt8Type();
        llvm::Value* elemPtr = builder->CreateGEP(llvmElemTy, baseVal, {idxVal}, "arr.elem.ptr");
        const bool writable = realTy.isMutable;
        const bool wasArray = (elemTy.isArray && elemTy.pointerDepth == 0);
        if (wasArray) elemTy.isMutable = writable;
        llvm::Value* elemVal = ensureRValue(elemPtr, elemTy, true, node.span);
        lastTypeInfo = elemTy;
        lastValue = elemVal;
        lastValueIsPointer = elemTy.isPointer() || elemTy.isStringType();
        lastValueIsLValue = !wasArray;
        lastValueIsMutable = writable;
        return;
    }

    if (baseTy.isPointer()) {
        emitNullCheck(baseVal, node.span);
        TypeInfo elemTy = baseTy.derefOnce();
        llvm::Type* llvmElemTy = resolveLLVMType(elemTy);
        if (!llvmElemTy || llvmElemTy->isVoidTy()) llvmElemTy = getInt8Type();
        llvm::Value* elemPtr = builder->CreateGEP(llvmElemTy, baseVal, {idxVal}, "ptr.elem.ptr");
        const bool writable = baseTy.isMutable;
        const bool wasArray = (elemTy.isArray && elemTy.pointerDepth == 0);
        llvm::Value* elemVal = ensureRValue(elemPtr, elemTy, true, node.span);
        lastTypeInfo = elemTy;
        lastValue = elemVal;
        lastValueIsPointer = elemTy.isPointer() || elemTy.isStringType();
        lastValueIsLValue = !wasArray;
        lastValueIsMutable = writable;
        return;
    }

    reportErrorAt("C011", "Invalid indexing target", node.span);
    lastTypeInfo = makeBuiltinTypeInfo("i64");
    lastValue = getDefaultZeroConstant(lastTypeInfo);
    lastValueIsPointer = false;
    lastValueIsLValue = false;
    lastValueIsMutable = false;
}

void CodeGen::visit(AwaitASTNode& node) {
    if (!requireInsertBlock(node.span, "visit(AwaitASTNode)")) return;
    if (node.operand) {
        node.operand->accept(*this);
    }
}

void CodeGen::visit(TryASTNode& node) {
    if (!requireInsertBlock(node.span, "visit(TryASTNode)")) return;
    TypeInfo opTy;
    llvm::Value* opVal = generateExpression(node.operand.get(), &opTy);
    opVal = requireValue(opVal, opTy, node.span);
    if (opTy.kind == TypeInfo::Kind::Struct && !opTy.isPointer()) {
        StructLayoutInfo* sl = findStructLayout(opTy.name);
        if (sl && sl->llvmStructType) {
            auto valIt = sl->fieldIndexMap.find("value");
            auto flagIt = sl->fieldIndexMap.find("is_ok");
            if (flagIt == sl->fieldIndexMap.end()) flagIt = sl->fieldIndexMap.find("is_some");
            if (flagIt != sl->fieldIndexMap.end() && valIt != sl->fieldIndexMap.end()) {
                llvm::Value* structPtr = opVal;
                if (!structPtr->getType()->isPointerTy()) {
                    llvm::Value* tmp = createEntryAlloca(currentFunction, sl->llvmStructType, "try.res.tmp");
                    if (opVal) builder->CreateStore(opVal, tmp);
                    structPtr = tmp;
                }
                llvm::Value* flagPtr = builder->CreateStructGEP(sl->llvmStructType, structPtr, flagIt->second, "try.flag.ptr");
                llvm::Value* flagVal = builder->CreateLoad(getBoolType(), flagPtr, "try.flag");
                llvm::BasicBlock* okBB = llvm::BasicBlock::Create(context, "try.ok", currentFunction);
                llvm::BasicBlock* errBB = llvm::BasicBlock::Create(context, "try.err", currentFunction);
                builder->CreateCondBr(flagVal, okBB, errBB);

                builder->SetInsertPoint(errBB);
                if (currentFunction && currentFunction->getName() == "main") {
                    emitRuntimePanicTrap("error/none propagated from '?' in main", "try.main.err");
                } else if (currentFunctionIsVoid) {
                    builder->CreateRetVoid();
                } else if (currentFunctionReturnType.kind == TypeInfo::Kind::Struct && currentFunctionReturnType.name == opTy.name) {
                    llvm::Value* errRet = builder->CreateLoad(sl->llvmStructType, structPtr, "try.err.ret");
                    builder->CreateRet(errRet);
                } else {
                    emitRuntimePanicTrap("error/none propagated from '?'", "try.err");
                }

                builder->SetInsertPoint(okBB);
                const unsigned vIdx = valIt->second;
                TypeInfo vTy = sl->fieldTypes[vIdx];
                llvm::Value* vPtr = builder->CreateStructGEP(sl->llvmStructType, structPtr, vIdx, "try.val.ptr");
                llvm::Value* vVal = ensureRValue(vPtr, vTy, true, node.span);
                lastTypeInfo = vTy;
                lastValue = vVal;
                lastValueIsPointer = vTy.isPointer() || vTy.isStringType();
                lastValueIsLValue = false;
                lastValueIsMutable = false;
                return;
            }
        }
    }
    if (!opVal || !opVal->getType()->isPointerTy()) {
        reportErrorAt("C012", "Operator '?' requires a pointer operand", node.span);
        lastTypeInfo = makeBuiltinTypeInfo("i64");
        lastValue = getDefaultZeroConstant(lastTypeInfo);
        return;
    }

    if (!currentFunctionIsVoid && !currentFunctionReturnType.isPointer() && !currentFunctionReturnType.isStringType()) {
        reportErrorAt("C005", "Operator '?' used in function with non-pointer return type '" + currentFunctionReturnType.toString() + "'", node.span);
        lastTypeInfo = opTy;
        lastValue = opVal;
        return;
    }

    llvm::Value* isNull = builder->CreateIsNull(opVal, "try.isnull");
    llvm::BasicBlock* errBB = llvm::BasicBlock::Create(context, "try.null", currentFunction);
    llvm::BasicBlock* okBB = llvm::BasicBlock::Create(context, "try.ok", currentFunction);
    builder->CreateCondBr(isNull, errBB, okBB);

    builder->SetInsertPoint(errBB);
    if (currentFunction && currentFunction->getName() == "main") {
        emitRuntimePanicTrap("null propagated from '?' in main", "try.main");
    } else if (currentFunctionIsVoid) {
        builder->CreateRetVoid();
    } else {
        builder->CreateRet(getNullConstantForType(currentFunctionReturnType));
    }

    builder->SetInsertPoint(okBB);
    lastTypeInfo = opTy;
    lastValue = opVal;
    lastValueIsPointer = true;
    lastValueIsLValue = false;
    lastValueIsMutable = false;
}

void CodeGen::visit(FunctionCallASTNode& node) {
    if (!requireInsertBlock(node.span, "visit(FunctionCallASTNode)")) return;

    std::string targetFnName = node.name;
    llvm::Value* implicitSelfObj = nullptr;
    TypeInfo implicitSelfTy;
    bool implicitSelfMut = false;
    bool hasImplicitSelf = false;
    bool callingFunctionPointerVar = false;
    llvm::Value* indirectCalleePtr = nullptr;
    TypeInfo indirectCalleeTy;

    if ( node.callee) {
        targetFnName.clear();
        if (auto* sc = dynamic_cast<ScopeResolutionASTNode*>(node.callee.get())) {
                        if (sc->path.size() == 2 && sc->path[0] == "List" && sc->path[1] == "new") {
                TypeInfo listTy;
                if (activeExpectedType && activeExpectedType->isListType()) {
                    listTy = *activeExpectedType;
                } else {
                    listTy.kind = TypeInfo::Kind::List;
                    listTy.elementType = std::make_shared<TypeInfo>(makeBuiltinTypeInfo("i64", node.span));
                    listTy.name = "List<i64>";
                    listTy.id = assignTypeId(listTy);
                }
                llvm::StructType* listStructTy = llvm::StructType::get(
                    context, {getPtrType(), getInt64Type(), getInt64Type()}
                );
                lastTypeInfo = listTy;
                lastValue = llvm::ConstantAggregateZero::get(listStructTy);
                lastValueIsPointer = false;
                lastValueIsLValue = false;
                lastValueIsMutable = false;
                return;
            }
            if (sc->path.size() == 2) {
                std::string _en = applyModulePrefix(sc->path[0]);
                if (enumTaggedTypes.count(_en) == 0 && enumValueAliases.count(sc->path[0])) {
                    _en = enumValueAliases.at(sc->path[0]);
                } else if (enumTaggedTypes.count(_en) == 0 && enumTaggedTypes.count(sc->path[0])) {
                    _en = sc->path[0];
                }
                auto _ttIt = enumTaggedTypes.find(_en);
                if (_ttIt != enumTaggedTypes.end() && enumValues.count(_en) && enumValues[_en].count(sc->path[1])) {
                    llvm::StructType* _st = _ttIt->second;
                    llvm::Value* _tmp = createEntryAlloca(currentFunction, _st, "enum.init");
                    builder->CreateStore(llvm::ConstantAggregateZero::get(_st), _tmp);
                    int64_t _tag = enumValues[_en][sc->path[1]];
                    llvm::Value* _tp = builder->CreateStructGEP(_st, _tmp, 0, "enum.tag.ptr");
                    builder->CreateStore(llvm::ConstantInt::get(getInt64Type(), static_cast<uint64_t>(_tag), true), _tp);
                    auto _ptMap = enumPayloadTypes.find(_en);
                    if (_ptMap != enumPayloadTypes.end() && _ptMap->second.count(sc->path[1]) && !node.arguments.empty()) {
                        TypeInfo _pTy = _ptMap->second.at(sc->path[1]);
                        TypeInfo _aTy;
                        llvm::Value* _aVal = generateExpression(node.arguments[0].get(), &_aTy);
                        _aVal = requireValue(_aVal, _aTy, node.arguments[0] ? node.arguments[0]->span : node.span);
                        _aVal = castValueToType(_aVal, _aTy, _pTy, node.span);
                        llvm::Value* _pp = builder->CreateStructGEP(_st, _tmp, 1, "enum.pay.ptr");
                        builder->CreateStore(_aVal, _pp);
                    }
                    TypeInfo _retEnum;
                    _retEnum.kind = TypeInfo::Kind::Enum;
                    _retEnum.name = _en;
                    if (enumTypeIds.count(_en)) _retEnum.id = enumTypeIds.at(_en);
                    lastTypeInfo = _retEnum;
                    lastValue = builder->CreateLoad(_st, _tmp, "enum.val");
                    lastValueIsPointer = false;
                    lastValueIsLValue = false;
                    lastValueIsMutable = false;
                    return;
                }
            }

            const auto cands = getPathCandidates(sc->path);
            for (const auto& c : cands) {
                if (functionTable.count(c) != 0) {
                    targetFnName = c;
                    break;
                }
            }
            if (targetFnName.empty()) targetFnName = joinPath(sc->path, "__");
        } else if (auto* v = dynamic_cast<VariableASTNode*>(node.callee.get())) {
            const std::string mangled = mangleSymbolName(v->name);
            if (functionTable.count(mangled) != 0 || functionTable.count(v->name) != 0) {
                targetFnName = v->name;
            } else if (VarBinding* vb = lookupVariable(v->name)) {
                targetFnName = v->name;
                if (vb->typeInfo.kind == TypeInfo::Kind::Function) {
                    callingFunctionPointerVar = true;
                    indirectCalleeTy = vb->typeInfo;
                    indirectCalleePtr = builder->CreateLoad(getPtrType(), vb->pointer, v->name + ".fnptr");
                }
            } else {
                targetFnName = v->name;
            }
        } else if (auto* fld = dynamic_cast<FieldAccessASTNode*>(node.callee.get())) {
            TypeInfo objTy;
            bool objMut = false;
            llvm::Value* objAddr = getObjectAddress(fld->object.get(), objTy, objMut);
            if (objAddr) {
                if (objTy.isPointer()) {
                    llvm::Value* loadedPtr = builder->CreateLoad(getPtrType(), objAddr, "self.ptr.load");
                    emitNullCheck(loadedPtr, fld->object ? fld->object->span : node.span);
                    implicitSelfObj = loadedPtr;
                    implicitSelfTy = objTy;
                    implicitSelfMut = objTy.isMutable;
                } else {
                    implicitSelfObj = objAddr;
                    implicitSelfTy = objTy.pointerTo(objMut);
                    implicitSelfMut = objMut;
                }
            } else {
                bool objLVal = false;
                llvm::Value* objVal = generateExpression(fld->object.get(), &objTy, &objLVal, &objMut);
                objVal = requireValue(objVal, objTy, fld->object ? fld->object->span : node.span);
                if (objTy.isPointer()) {
                    emitNullCheck(objVal, fld->object ? fld->object->span : node.span);
                    implicitSelfObj = objVal;
                    implicitSelfTy = objTy;
                    implicitSelfMut = objTy.isMutable;
                } else {
                    llvm::Value* tmp = createEntryAlloca(currentFunction, resolveLLVMType(objTy), "self.tmp.addr");
                    builder->CreateStore(objVal, tmp);
                    implicitSelfObj = tmp;
                    implicitSelfTy = objTy.pointerTo(objMut);
                    implicitSelfMut = objMut;
                }
            }

            TypeInfo ownerTy = implicitSelfTy.isPointer() ? implicitSelfTy.derefOnce() : implicitSelfTy;
                        if (ownerTy.isListType() && ownerTy.elementType) {
                llvm::StructType* listStructTy = llvm::StructType::get(
                    context, {getPtrType(), getInt64Type(), getInt64Type()}
                );
                TypeInfo elemTy = *ownerTy.elementType;
                llvm::Type* llvmElemTy = resolveLLVMType(elemTy);
                if (!llvmElemTy || llvmElemTy->isVoidTy()) llvmElemTy = getInt8Type();
                llvm::Value* dataPtrField = builder->CreateStructGEP(listStructTy, implicitSelfObj, 0, "list.data.ptr");
                llvm::Value* lenPtrField = builder->CreateStructGEP(listStructTy, implicitSelfObj, 1, "list.len.ptr");
                llvm::Value* capPtrField = builder->CreateStructGEP(listStructTy, implicitSelfObj, 2, "list.cap.ptr");
                const std::string& m = fld->field;

                if (m == "len") {
                    lastValue = builder->CreateLoad(getInt64Type(), lenPtrField, "list.len");
                    lastTypeInfo = makeBuiltinTypeInfo("u64", node.span);
                    lastValueIsPointer = false; lastValueIsLValue = false; lastValueIsMutable = false;
                    return;
                }
                if (m == "free") {
                    llvm::Value* dataPtr = builder->CreateLoad(getPtrType(), dataPtrField, "list.data");
                    llvm::FunctionCallee freeFn = module->getOrInsertFunction(
                        "free", llvm::FunctionType::get(getVoidType(), {getPtrType()}, false)
                    );
                    builder->CreateCall(freeFn, {dataPtr});
                    builder->CreateStore(llvm::ConstantPointerNull::get(getPtrType()), dataPtrField);
                    builder->CreateStore(llvm::ConstantInt::get(getInt64Type(), 0), lenPtrField);
                    builder->CreateStore(llvm::ConstantInt::get(getInt64Type(), 0), capPtrField);
                    lastTypeInfo = makeBuiltinTypeInfo("void", node.span);
                    lastValue = nullptr; lastValueIsPointer = false; lastValueIsLValue = false; lastValueIsMutable = false;
                    return;
                }
                if (m == "pop") {
                    llvm::Value* lenVal = builder->CreateLoad(getInt64Type(), lenPtrField, "list.len");
                    llvm::Value* newLen = builder->CreateSub(lenVal, llvm::ConstantInt::get(getInt64Type(), 1), "list.newlen");
                    builder->CreateStore(newLen, lenPtrField);
                    llvm::Value* dataPtr = builder->CreateLoad(getPtrType(), dataPtrField, "list.data");
                    llvm::Value* elemPtr = builder->CreateGEP(llvmElemTy, dataPtr, {newLen}, "list.pop.ptr");
                    lastValue = builder->CreateLoad(llvmElemTy, elemPtr, "list.pop.val");
                    lastTypeInfo = elemTy;
                    lastValueIsPointer = elemTy.isPointer() || elemTy.isStringType();
                    lastValueIsLValue = false; lastValueIsMutable = false;
                    return;
                }
                if (m == "push" && !node.arguments.empty()) {
                    TypeInfo argTy;
                    llvm::Value* argVal = generateExpression(node.arguments[0].get(), &argTy, nullptr, nullptr, &elemTy);
                    const Span aSpan = node.arguments[0] ? node.arguments[0]->span : node.span;
                    argVal = requireValue(argVal, argTy, aSpan);
                    argVal = castValueToType(argVal, argTy, elemTy, aSpan, false);

                    llvm::Value* lenVal = builder->CreateLoad(getInt64Type(), lenPtrField, "list.len");
                    llvm::Value* capVal = builder->CreateLoad(getInt64Type(), capPtrField, "list.cap");
                    llvm::Value* needGrow = builder->CreateICmpUGE(lenVal, capVal, "list.grow");

                    llvm::BasicBlock* growBB = llvm::BasicBlock::Create(context, "list.grow.bb", currentFunction);
                    llvm::BasicBlock* afterBB = llvm::BasicBlock::Create(context, "list.after.grow", currentFunction);
                    builder->CreateCondBr(needGrow, growBB, afterBB);

                    builder->SetInsertPoint(growBB);
                    llvm::Value* isZero = builder->CreateICmpEQ(capVal, llvm::ConstantInt::get(getInt64Type(), 0));
                    llvm::Value* doubled = builder->CreateMul(capVal, llvm::ConstantInt::get(getInt64Type(), 2));
                    llvm::Value* newCap = builder->CreateSelect(isZero, llvm::ConstantInt::get(getInt64Type(), 4), doubled, "list.newcap");
                    uint64_t elemBytes = module->getDataLayout().getTypeAllocSize(llvmElemTy);
                    if (elemBytes == 0) elemBytes = 1;
                    llvm::Value* totalBytes = builder->CreateMul(newCap, llvm::ConstantInt::get(getInt64Type(), elemBytes), "list.bytes");
                    llvm::Value* oldData = builder->CreateLoad(getPtrType(), dataPtrField, "list.olddata");
                    llvm::FunctionCallee reallocFn = module->getOrInsertFunction(
                        "realloc", llvm::FunctionType::get(getPtrType(), {getPtrType(), getInt64Type()}, false)
                    );
                    llvm::Value* newData = builder->CreateCall(reallocFn, {oldData, totalBytes}, "list.newdata");
                    builder->CreateStore(newData, dataPtrField);
                    builder->CreateStore(newCap, capPtrField);
                    builder->CreateBr(afterBB);

                    builder->SetInsertPoint(afterBB);
                    llvm::Value* dataPtr = builder->CreateLoad(getPtrType(), dataPtrField, "list.data");
                    llvm::Value* elemPtr = builder->CreateGEP(llvmElemTy, dataPtr, {lenVal}, "list.push.ptr");
                    builder->CreateStore(argVal, elemPtr);
                    llvm::Value* nextLen = builder->CreateAdd(lenVal, llvm::ConstantInt::get(getInt64Type(), 1));
                    builder->CreateStore(nextLen, lenPtrField);
                    lastTypeInfo = makeBuiltinTypeInfo("void", node.span);
                    lastValue = nullptr; lastValueIsPointer = false; lastValueIsLValue = false; lastValueIsMutable = false;
                    return;
                }
            }

            if (!ownerTy.name.empty()) {
                const std::string mSym = methodSymbolName(ownerTy.name, fld->field);
                if (functionTable.count(mSym) != 0) {
                    targetFnName = mSym;
                    hasImplicitSelf = true;
                }
            }
            if (targetFnName.empty()) {
                StructLayoutInfo* sl = findStructLayout(ownerTy.name);
                if (sl && sl->bodyFinalized && sl->llvmStructType) {
                    const auto fIt = sl->fieldIndexMap.find(fld->field);
                    if (fIt != sl->fieldIndexMap.end()) {
                        const unsigned fIdx = fIt->second;
                        const TypeInfo& fTy = sl->fieldTypes[fIdx];
                        if (fTy.kind == TypeInfo::Kind::Function) {
                            llvm::Value* fieldPtr = sl->isUnion
                                ? builder->CreateBitCast(implicitSelfObj, getPtrType(), "union.fn.ptr")
                                : builder->CreateStructGEP(sl->llvmStructType, implicitSelfObj, fIdx, "field.fn.ptr");
                            callingFunctionPointerVar = true;
                            indirectCalleeTy = fTy;
                            indirectCalleePtr = builder->CreateLoad(getPtrType(), fieldPtr, fld->field + ".fnptr");
                        }
                    }
                }
            }

            if (targetFnName.empty() && !callingFunctionPointerVar) {
                targetFnName = fld->field;
            }

        } else {
            TypeInfo cTy;
            llvm::Value* cVal = generateExpression(node.callee.get(), &cTy);
            if (cVal && cTy.kind == TypeInfo::Kind::Function && cVal->getType()->isPointerTy()) {
                callingFunctionPointerVar = true;
                indirectCalleeTy = cTy;
                indirectCalleePtr = cVal;
            }
        }
    }

    if (callingFunctionPointerVar && indirectCalleePtr) {
        TypeInfo retTy = makeBuiltinTypeInfo("i64");
        std::vector<TypeInfo> sigParams;
        bool hasKnownSig = false;
        bool sigVariadic = false;

        if (indirectCalleeTy.hasFnSignature && indirectCalleeTy.fnReturnType) {
            retTy = *indirectCalleeTy.fnReturnType;
            sigParams = indirectCalleeTy.fnParamTypes;
            sigVariadic = indirectCalleeTy.fnIsVariadic;
            hasKnownSig = true;
        } else if (!indirectCalleeTy.name.empty()) {
            auto fIt = functionTable.find(indirectCalleeTy.name);
            if (fIt != functionTable.end()) {
                retTy = fIt->second.returnType;
                sigParams = fIt->second.paramTypes;
                sigVariadic = fIt->second.isVariadic;
                hasKnownSig = true;
            }
        }

        if (!hasKnownSig) {
            reportErrorAt("C012", "Cannot call function pointer '" + targetFnName + "' with unknown signature", node.span);
            lastTypeInfo = retTy;
            lastValue = getDefaultZeroConstant(retTy);
            lastValueIsPointer = false;
            lastValueIsLValue = false;
            lastValueIsMutable = false;
            return;
        }
        if (hasKnownSig && !sigVariadic && node.arguments.size() != sigParams.size()) {
            reportErrorAt(
                "C009",
                "Function pointer '" + targetFnName + "' expects " + std::to_string(sigParams.size()) +
                " argument(s), but got " + std::to_string(node.arguments.size()),
                node.span
            );
            lastTypeInfo = retTy;
            lastValue = (retTy.kind == TypeInfo::Kind::Void && retTy.pointerDepth == 0 && !retTy.isArray)
                ? nullptr
                : getDefaultZeroConstant(retTy);
            lastValueIsPointer = false;
            lastValueIsLValue = false;
            lastValueIsMutable = false;
            return;
        }

        emitNullCheck(indirectCalleePtr, node.span);

        std::vector<llvm::Value*> callArgs;
        std::vector<llvm::Type*> llvmParams;
        callArgs.reserve(node.arguments.size());
        llvmParams.reserve(node.arguments.size());

        for (std::size_t i = 0; i < node.arguments.size(); ++i) {
            const TypeInfo* expPtr = (hasKnownSig && i < sigParams.size()) ? &sigParams[i] : nullptr;
            TypeInfo argTy;
            llvm::Value* argVal = generateExpression(node.arguments[i].get(), &argTy, nullptr, nullptr, expPtr);
            const Span argSpan = node.arguments[i] ? node.arguments[i]->span : node.span;
            argVal = requireValue(argVal, argTy, argSpan);

            if (expPtr) {
                llvm::Type* expectedLLVMTy = resolveLLVMType(*expPtr);
                if (expPtr->isArray && expPtr->pointerDepth == 0 && argVal->getType()->isPointerTy()) {
                    const TypeInfo realSrc = realArrayType(argVal, argTy);
                    if (areArrayTypesCompatible(*expPtr, realSrc, argSpan)) {
                        llvm::Type* realSrcLLVM = resolveLLVMType(realSrc);
                        if (realSrcLLVM && realSrcLLVM->isArrayTy() &&
                            module->getDataLayout().getTypeAllocSize(realSrcLLVM) >=
                            module->getDataLayout().getTypeAllocSize(expectedLLVMTy)) {
                            argVal = builder->CreateLoad(expectedLLVMTy, argVal, "arg.arr");
                        } else {
                            reportErrorAt("C011", "Source array allocation is smaller than destination array parameter", argSpan);
                            argVal = llvm::Constant::getNullValue(expectedLLVMTy);
                        }
                    } else {
                        argVal = llvm::Constant::getNullValue(expectedLLVMTy);
                    }
                } else {
                    argVal = castValueToType(argVal, argTy, *expPtr, argSpan);
                }
                llvmParams.push_back(expectedLLVMTy ? expectedLLVMTy : getPtrType());
            } else if (hasKnownSig && sigVariadic) {
                argVal = promoteVariadicArg(argVal, argTy, argSpan);
            } else {
                llvmParams.push_back(argVal->getType());
            }
            consumeTempString(argVal);
            callArgs.push_back(argVal);
        }

        llvm::Type* llvmRet = resolveLLVMType(retTy);
        if (!llvmRet) llvmRet = getVoidType();
        llvm::FunctionType* callFnTy = llvm::FunctionType::get(llvmRet, llvmParams, sigVariadic);
        const bool isVoidCall = llvmRet->isVoidTy();
        llvm::Value* callRes = builder->CreateCall(callFnTy, indirectCalleePtr, callArgs, isVoidCall ? "" : "fptrcall");

        if (isVoidCall) {
            lastTypeInfo = makeBuiltinTypeInfo("void");
            lastValue = nullptr;
        } else {
            lastTypeInfo = retTy;
            lastValue = callRes;
        }
        lastValueIsPointer = lastTypeInfo.isPointer() || lastTypeInfo.isStringType();
        lastValueIsLValue = false;
        lastValueIsMutable = false;
        return;
    }
    if (!hasImplicitSelf && !callingFunctionPointerVar && targetFnName == "len" && node.arguments.size() == 1) {
        TypeInfo argTy;
        llvm::Value* argVal = generateExpression(node.arguments[0].get(), &argTy);
        argVal = requireValue(argVal, argTy, node.arguments[0]->span);
        if (argTy.isListType()) {
            llvm::StructType* listStructTy = llvm::StructType::get(
                context, {getPtrType(), getInt64Type(), getInt64Type()}
            );
            llvm::Value* listPtr = argVal;
            if (!listPtr->getType()->isPointerTy()) {
                llvm::Value* tmp = createEntryAlloca(currentFunction, listStructTy, "list.len.tmp");
                if (argVal) builder->CreateStore(argVal, tmp);
                listPtr = tmp;
            }
            llvm::Value* lenPtr = builder->CreateStructGEP(listStructTy, listPtr, 1, "list.len.ptr");
            lastTypeInfo = makeBuiltinTypeInfo("u64", node.span);
            lastValue = builder->CreateLoad(getInt64Type(), lenPtr, "list.len");
            lastValueIsPointer = false;
            lastValueIsLValue = false;
            lastValueIsMutable = false;
            return;
        }
        llvm::Type* sizeTy = getIntPtrType();
        llvm::FunctionType* strlenTy = llvm::FunctionType::get(sizeTy, {getPtrType()}, false);
        llvm::FunctionCallee strlenFn = module->getOrInsertFunction("strlen", strlenTy);
        llvm::Value* p = argVal ? argVal : llvm::ConstantPointerNull::get(getPtrType());
        llvm::Value* isNull = builder->CreateIsNull(p, "len.isnull");
        llvm::BasicBlock* nullBB = llvm::BasicBlock::Create(context, "len.null", currentFunction);
        llvm::BasicBlock* nonNullBB = llvm::BasicBlock::Create(context, "len.nonnull", currentFunction);
        llvm::BasicBlock* mergeBB = llvm::BasicBlock::Create(context, "len.merge", currentFunction);
        builder->CreateCondBr(isNull, nullBB, nonNullBB);
        builder->SetInsertPoint(nullBB);
        llvm::Value* zeroLen = llvm::ConstantInt::get(sizeTy, 0, false);
        builder->CreateBr(mergeBB);
        builder->SetInsertPoint(nonNullBB);
        llvm::Value* realLen = builder->CreateCall(strlenFn, {p}, "len.call");
        builder->CreateBr(mergeBB);
        builder->SetInsertPoint(mergeBB);
        llvm::PHINode* phi = builder->CreatePHI(sizeTy, 2, "len.res");
        phi->addIncoming(zeroLen, nullBB);
        phi->addIncoming(realLen, nonNullBB);
        lastTypeInfo = makeBuiltinTypeInfo("u64", node.span);
        lastValue = builder->CreateZExtOrTrunc(phi, getInt64Type(), "len.u64");
        lastValueIsPointer = false;
        lastValueIsLValue = false;
        lastValueIsMutable = false;
        return;
    }

    if (!hasImplicitSelf && !callingFunctionPointerVar && targetFnName == "slice" && node.arguments.size() == 3) {
        TypeInfo strTy, startTy, endTy;
        llvm::Value* strVal = generateExpression(node.arguments[0].get(), &strTy);
        strVal = requireValue(strVal, strTy, node.arguments[0]->span);
        llvm::Value* startVal = generateExpression(node.arguments[1].get(), &startTy);
        startVal = requireValue(startVal, startTy, node.arguments[1]->span);
        llvm::Value* endVal = generateExpression(node.arguments[2].get(), &endTy);
        endVal = requireValue(endVal, endTy, node.arguments[2]->span);

        llvm::Type* sizeTy = getIntPtrType();
        startVal = castValueToType(startVal, startTy, makeBuiltinTypeInfo("u64"), node.span, true);
        endVal = castValueToType(endVal, endTy, makeBuiltinTypeInfo("u64"), node.span, true);
        startVal = builder->CreateZExtOrTrunc(startVal, sizeTy, "slice.s");
        endVal = builder->CreateZExtOrTrunc(endVal, sizeTy, "slice.e");

        llvm::FunctionType* strlenTy = llvm::FunctionType::get(sizeTy, {getPtrType()}, false);
        llvm::FunctionCallee strlenFn = module->getOrInsertFunction("strlen", strlenTy);
        llvm::Value* p = strVal ? strVal : llvm::ConstantPointerNull::get(getPtrType());
        llvm::Value* isNull = builder->CreateIsNull(p, "slice.isnull");
        llvm::BasicBlock* nullBB = llvm::BasicBlock::Create(context, "slice.null", currentFunction);
        llvm::BasicBlock* nonNullBB = llvm::BasicBlock::Create(context, "slice.nonnull", currentFunction);
        llvm::BasicBlock* mergeBB = llvm::BasicBlock::Create(context, "slice.merge", currentFunction);
        builder->CreateCondBr(isNull, nullBB, nonNullBB);
        builder->SetInsertPoint(nullBB);
        llvm::Value* zeroLen = llvm::ConstantInt::get(sizeTy, 0, false);
        builder->CreateBr(mergeBB);
        builder->SetInsertPoint(nonNullBB);
        llvm::Value* realLen = builder->CreateCall(strlenFn, {p}, "slice.strlen");
        builder->CreateBr(mergeBB);
        builder->SetInsertPoint(mergeBB);
        llvm::PHINode* strLen = builder->CreatePHI(sizeTy, 2, "slice.totallen");
        strLen->addIncoming(zeroLen, nullBB);
        strLen->addIncoming(realLen, nonNullBB);
        llvm::Value* sGtE = builder->CreateICmpUGT(startVal, endVal, "slice.sgte");
        llvm::Value* eGtL = builder->CreateICmpUGT(endVal, strLen, "slice.egtl");
        llvm::Value* badSlice = builder->CreateOr(sGtE, eGtL, "slice.bad");
        llvm::BasicBlock* slFail = llvm::BasicBlock::Create(context, "slice.fail", currentFunction);
        llvm::BasicBlock* slOk = llvm::BasicBlock::Create(context, "slice.ok", currentFunction);
        builder->CreateCondBr(badSlice, slFail, slOk);
        builder->SetInsertPoint(slFail);
        emitRuntimePanicTrap("string slice out of bounds", "str.slice");
        builder->SetInsertPoint(slOk);

        llvm::Value* clampedEnd = builder->CreateSelect(builder->CreateICmpUGT(endVal, strLen), strLen, endVal, "slice.end");
        llvm::Value* clampedStart = builder->CreateSelect(builder->CreateICmpUGT(startVal, clampedEnd), clampedEnd, startVal, "slice.start");
        llvm::Value* sliceLen = builder->CreateSub(clampedEnd, clampedStart, "slice.len");
        llvm::Value* allocSz = builder->CreateAdd(sliceLen, llvm::ConstantInt::get(sizeTy, 1, false), "slice.alloc");

        llvm::FunctionType* mallocTy = llvm::FunctionType::get(getPtrType(), {sizeTy}, false);
        llvm::FunctionCallee mallocFn = module->getOrInsertFunction("malloc", mallocTy);
        llvm::Value* buf = builder->CreateCall(mallocFn, {allocSz}, "slice.buf");

        llvm::Value* hasBytes = builder->CreateICmpUGT(sliceLen, llvm::ConstantInt::get(sizeTy, 0, false), "slice.hasbytes");
        llvm::BasicBlock* copyBB = llvm::BasicBlock::Create(context, "slice.copy", currentFunction);
        llvm::BasicBlock* doneBB = llvm::BasicBlock::Create(context, "slice.done", currentFunction);
        builder->CreateCondBr(hasBytes, copyBB, doneBB);
        builder->SetInsertPoint(copyBB);
        llvm::Value* srcPtr = builder->CreateGEP(getInt8Type(), p, {clampedStart}, "slice.src");
        llvm::FunctionType* memcpyTy = llvm::FunctionType::get(getPtrType(), {getPtrType(), getPtrType(), sizeTy}, false);
        llvm::FunctionCallee memcpyFn = module->getOrInsertFunction("memcpy", memcpyTy);
        builder->CreateCall(memcpyFn, {buf, srcPtr, sliceLen});
        builder->CreateBr(doneBB);
        builder->SetInsertPoint(doneBB);

        llvm::Value* termPtr = builder->CreateGEP(getInt8Type(), buf, {sliceLen}, "slice.term");
        builder->CreateStore(llvm::ConstantInt::get(getInt8Type(), 0, false), termPtr);

        lastTypeInfo = makeBuiltinTypeInfo("string", node.span);
        lastValue = buf;
        lastValueIsPointer = true;
        lastValueIsLValue = false;
        lastValueIsMutable = false;
        return;
    }

    if (!callingFunctionPointerVar &&
        functionTable.count(mangleSymbolName(targetFnName)) == 0 &&
        functionTable.count(targetFnName) == 0) {
        auto gIt = genericFunctions.find(mangleSymbolName(targetFnName));
        if (gIt == genericFunctions.end()) {
            gIt = genericFunctions.find(targetFnName);
        }
        if (gIt != genericFunctions.end() && gIt->second) {
            FunctionASTNode* gFn = gIt->second;
            std::vector<TypeInfo> inferredArgs;
            inferredArgs.reserve(gFn->genericParams.size());
            for (const std::string& gp : gFn->genericParams) {
                TypeInfo boundTy;
                bool found = false;
                if (activeExpectedType &&
                    (gFn->returnTypeSpec.name == gp || gFn->returnType == gp)) {
                    boundTy = *activeExpectedType;
                    found = true;
                }
                if (!found) {
                    for (std::size_t i = 0; i < gFn->parameters.size() && i < node.arguments.size(); ++i) {
                        const auto& p = gFn->parameters[i];
                        if (p && (p->typeSpec.name == gp || p->type == gp)) {
                            boundTy = typeOfExprNoEmit(node.arguments[i].get());
                            found = true;
                            break;
                        }
                    }
                }
                if (!found) boundTy = makeBuiltinTypeInfo("i64", node.span);
                inferredArgs.push_back(boundTy);
            }
            targetFnName = instantiateGenericFunction(
                gFn, mangleSymbolName(gFn->name), inferredArgs, node.span
            );
        }
    }

    const std::string mangled = mangleSymbolName(targetFnName);
    auto metaIt = functionTable.find(mangled);
    if (metaIt == functionTable.end()) {
        metaIt = functionTable.find(targetFnName);
    }

    FunctionMeta* meta = (metaIt != functionTable.end()) ? &metaIt->second : nullptr;
    llvm::Function* calleeFn = meta ? meta->fn : module->getFunction(mangled);
    if (!calleeFn) calleeFn = module->getFunction(targetFnName);

    if (!calleeFn) {
        std::vector<std::string> cands;
        collectAllCandidateNames(cands);
        CodeGenDiagnostic d = CodeGenDiag::makeUndefinedFunction(
            sourceFileName, targetFnName, cands,
            node.span.isValid() ? node.span.start.line : 1u,
            node.span.isValid() ? node.span.start.column : 1u,
            sourceText, false
        );
        if (!speculativeMode) {
            diagnostics.push_back(std::move(d));
            legacyErrorsDirty = true;
        }
        lastTypeInfo = makeBuiltinTypeInfo("i64");
        lastValue = getDefaultZeroConstant(lastTypeInfo);
        return;
    }

    const bool prependSelf = hasImplicitSelf && meta && meta->isMethod;
    const std::size_t totalPassedArgs = node.arguments.size() + (prependSelf ? 1u : 0u);

    llvm::FunctionType* fnTy = calleeFn->getFunctionType();
    if (fnTy->isVarArg() && totalPassedArgs < fnTy->getNumParams()) {
        reportErrorAt("C009",
            "Function '" + targetFnName + "' expects at least " + std::to_string(fnTy->getNumParams()) +
            " argument(s), but got " + std::to_string(totalPassedArgs), node.span);
        lastTypeInfo = meta ? meta->returnType : makeBuiltinTypeInfo("i64");
        lastValue = fnTy->getReturnType()->isVoidTy() ? nullptr : getDefaultZeroConstant(lastTypeInfo);
        lastValueIsPointer = false; lastValueIsLValue = false; lastValueIsMutable = false;
        return;
    }
    if (meta && !meta->isVariadic && totalPassedArgs != meta->paramTypes.size()) {
        reportErrorAt(
            "C009",
            "Function '" + targetFnName + "' expects " + std::to_string(meta->paramTypes.size()) +
            " argument(s), but got " + std::to_string(totalPassedArgs),
            node.span
        );
        lastTypeInfo = meta->returnType;
        lastValue = fnTy->getReturnType()->isVoidTy() ? nullptr : getDefaultZeroConstant(lastTypeInfo);
        return;
    }
    if (!meta && !fnTy->isVarArg() && totalPassedArgs != fnTy->getNumParams()) {
        reportErrorAt(
            "C009",
            "Function '" + targetFnName + "' expects " + std::to_string(fnTy->getNumParams()) +
            " argument(s), but got " + std::to_string(totalPassedArgs),
            node.span
        );
        lastTypeInfo = makeBuiltinTypeInfo("i64");
        lastValue = fnTy->getReturnType()->isVoidTy() ? nullptr : getDefaultZeroConstant(lastTypeInfo);
        return;
    }

    std::vector<llvm::Value*> callArgs;
    callArgs.reserve(totalPassedArgs);
    std::size_t argSlot = 0;

    if (prependSelf) {
        TypeInfo expectedSelfTy = (meta && !meta->paramTypes.empty()) ? meta->paramTypes[0] : implicitSelfTy;
        if (expectedSelfTy.isMutable && !implicitSelfMut) {
            reportErrorAt("C002", "Cannot call '&mut self' method on immutable receiver", node.span);
        }
        llvm::Value* selfArgVal = castValueToType(implicitSelfObj, implicitSelfTy, expectedSelfTy, node.span);
        callArgs.push_back(selfArgVal);
        ++argSlot;
    }

    for (std::size_t i = 0; i < node.arguments.size(); ++i, ++argSlot) {
        const TypeInfo* expPtr = (meta && argSlot < meta->paramTypes.size()) ? &meta->paramTypes[argSlot] : nullptr;
        TypeInfo argTy;
        llvm::Value* argVal = generateExpression(node.arguments[i].get(), &argTy, nullptr, nullptr, expPtr);
        const Span argSpan = node.arguments[i] ? node.arguments[i]->span : node.span;
        argVal = requireValue(argVal, argTy, argSpan);
        if (argSlot < fnTy->getNumParams()) {
            llvm::Type* expectedLLVMTy = fnTy->getParamType(static_cast<unsigned>(argSlot));
            TypeInfo expectedTy = expPtr ? *expPtr : argTy;
            if (expectedTy.isArray && expectedTy.pointerDepth == 0 && argVal->getType()->isPointerTy()) {
                const TypeInfo realSrc = realArrayType(argVal, argTy);
                if (areArrayTypesCompatible(expectedTy, realSrc, argSpan)) {
                    llvm::Type* realSrcLLVM = resolveLLVMType(realSrc);
                    if (realSrcLLVM && realSrcLLVM->isArrayTy() &&
                        module->getDataLayout().getTypeAllocSize(realSrcLLVM) >=
                        module->getDataLayout().getTypeAllocSize(expectedLLVMTy)) {
                        argVal = builder->CreateLoad(expectedLLVMTy, argVal, "arg.arr");
                    } else {
                        reportErrorAt("C011", "Source array allocation is smaller than destination array parameter", argSpan);
                        argVal = llvm::Constant::getNullValue(expectedLLVMTy);
                    }
                } else {
                    argVal = llvm::Constant::getNullValue(expectedLLVMTy);
                }
            } else {
                argVal = castValueToType(argVal, argTy, expectedTy, argSpan);
            }
        } else if (fnTy->isVarArg()) {
            argVal = promoteVariadicArg(argVal, argTy, argSpan);
        }
        consumeTempString(argVal);
        callArgs.push_back(argVal);
        if (!argTy.isPointer() && (argTy.isListType() || argTy.kind == TypeInfo::Kind::Struct) && i < node.arguments.size()) {
            if (auto* argVar = dynamic_cast<VariableASTNode*>(node.arguments[i].get())) {
                if (auto* srcB = lookupVariable(argVar->name)) {
                    if (srcB->pointer && !srcB->typeInfo.isPointer()) {
                        std::unordered_set<std::string> mv;
                        emitMoveZeroValue(srcB->pointer, srcB->typeInfo, mv);
                    }
                }
            }
        }
    }

    const bool isVoidCall = fnTy->getReturnType()->isVoidTy();
    llvm::Value* callRes = builder->CreateCall(fnTy, calleeFn, callArgs, isVoidCall ? "" : "calltmp");

    TypeInfo retTy = meta ? meta->returnType : makeBuiltinTypeInfo("void");
    if (isVoidCall) {
        lastTypeInfo = makeBuiltinTypeInfo("void");
        lastValue = nullptr;
    } else {
        lastTypeInfo = retTy;
        lastValue = callRes;
    }
    lastValueIsPointer = lastTypeInfo.isPointer() || lastTypeInfo.isStringType();
    lastValueIsLValue = false;
    lastValueIsMutable = false;
}

void CodeGen::visit(UnaryASTNode& node) {
    if (!requireInsertBlock(node.span, "visit(UnaryASTNode)")) return;

    if (node.op == "&" || node.op == "&mut") {
        TypeInfo ptrTy;
        bool isMut = false;
        llvm::Value* addr = generateAddressOfExpression(node.operand.get(), &ptrTy, &isMut);
        lastTypeInfo = ptrTy;
        lastValue = addr;
        lastValueIsPointer = true;
        lastValueIsLValue = false;
        lastValueIsMutable = false;
        return;
    }

    if (node.op == "*") {
        TypeInfo ptrTy;
        bool isMut = false;
        llvm::Value* ptrVal = generateExpression(node.operand.get(), &ptrTy, nullptr, &isMut);
        ptrVal = requireValue(ptrVal, ptrTy, node.span);
        if (!ptrVal || !ptrVal->getType()->isPointerTy()) {
            reportErrorAt("C010", "Dereference requires a pointer expression", node.span);
            lastTypeInfo = makeBuiltinTypeInfo("i64");
            lastValue = getDefaultZeroConstant(lastTypeInfo);
            return;
        }
        if (ptrTy.isStringType()) {
            emitNullCheck(ptrVal, node.span);
            llvm::Value* chVal = builder->CreateLoad(getCharType(), ptrVal, "str.deref.char");
            lastTypeInfo = makeBuiltinTypeInfo("char");
            lastValue = chVal;
            lastValueIsPointer = false;
            lastValueIsLValue = false;
            lastValueIsMutable = false;
            return;
        }
        emitNullCheck(ptrVal, node.span);
        TypeInfo elemTy = ptrTy.derefOnce();
        if (elemTy.kind == TypeInfo::Kind::Void && elemTy.pointerDepth == 0 && !elemTy.isArray) {
            elemTy = makeBuiltinTypeInfo("u8");
        }
        const bool writable = ptrTy.isMutable;
        const bool wasArray = (elemTy.isArray && elemTy.pointerDepth == 0);
        llvm::Value* loaded = ensureRValue(ptrVal, elemTy, true, node.span);
        lastTypeInfo = elemTy;
        lastValue = loaded;
        lastValueIsPointer = elemTy.isPointer() || elemTy.isStringType();
        lastValueIsLValue = !wasArray;
        lastValueIsMutable = writable;
        return;
    }

    if (node.op == "-") {
        if (auto* num = dynamic_cast<NumberASTNode*>(node.operand.get())) {
            if (num->literalKind != TokenType::FLOAT_LITERAL && num->value.find('.') == std::string::npos) {
                uint64_t mag = 0;
                bool neg = false;
                if (parseIntLiteral(num->value, mag, neg)) {
                    emitSignedIntegerLiteral(mag, !neg, node.span);
                    return;
                }
            }
        }
        TypeInfo opTy;
        llvm::Value* opVal = generateExpression(node.operand.get(), &opTy, nullptr, nullptr, activeExpectedType);
        opVal = requireValue(opVal, opTy, node.span);
        if (opVal->getType()->isFloatingPointTy()) {
            lastTypeInfo = opTy;
            lastValue = builder->CreateFNeg(opVal, "fneg");
            lastValueIsPointer = false;
            lastValueIsLValue = false;
            lastValueIsMutable = false;
            return;
        }
        if (opVal->getType()->isIntegerTy()) {
            llvm::Value* zero = llvm::Constant::getNullValue(opVal->getType());
            lastTypeInfo = opTy;
            lastValue = emitSubOverflowCheck(zero, opVal, isSignedIntType(opTy), node.span);
            lastValueIsPointer = false;
            lastValueIsLValue = false;
            lastValueIsMutable = false;
            return;
        }
        reportErrorAt("C005", "Unary '-' requires a numeric operand", node.span);
        lastTypeInfo = makeBuiltinTypeInfo("i64");
        lastValue = getDefaultZeroConstant(lastTypeInfo);
        return;
    }

    if (node.op == "+") {
        TypeInfo opTy;
        llvm::Value* opVal = generateExpression(node.operand.get(), &opTy, nullptr, nullptr, activeExpectedType);
        opVal = requireValue(opVal, opTy, node.span);
        if (!isNumericType(opTy) && !opTy.isIntegerLike()) {
            reportErrorAt("C005", "Unary '+' requires a numeric operand", node.span);
        }
        lastTypeInfo = opTy;
        lastValue = opVal;
        lastValueIsPointer = opTy.isPointer() || opTy.isStringType();
        lastValueIsLValue = false;
        lastValueIsMutable = false;
        return;
    }

    if (node.op == "not" || node.op == "!") {
        TypeInfo opTy;
        llvm::Value* opVal = generateExpression(node.operand.get(), &opTy);
        opVal = requireValue(opVal, opTy, node.span);
        llvm::Value* bVal = castValueToType(opVal, opTy, makeBuiltinTypeInfo("bool"), node.span);
        lastTypeInfo = makeBuiltinTypeInfo("bool");
        lastValue = builder->CreateNot(bVal, "lnot");
        lastValueIsPointer = false;
        lastValueIsLValue = false;
        lastValueIsMutable = false;
        return;
    }

    if (node.op == "~") {
        TypeInfo opTy;
        llvm::Value* opVal = generateExpression(node.operand.get(), &opTy, nullptr, nullptr, activeExpectedType);
        opVal = requireValue(opVal, opTy, node.span);
        if (!opVal->getType()->isIntegerTy()) {
            reportErrorAt("C005", "Bitwise '~' requires an integer operand", node.span);
            lastTypeInfo = makeBuiltinTypeInfo("i64");
            lastValue = getDefaultZeroConstant(lastTypeInfo);
            return;
        }
        lastTypeInfo = opTy;
        lastValue = builder->CreateNot(opVal, "bnot");
        lastValueIsPointer = false;
        lastValueIsLValue = false;
        lastValueIsMutable = false;
        return;
    }

    reportErrorAt("C005", "Unsupported unary operator '" + node.op + "'", node.span);
    lastTypeInfo = makeBuiltinTypeInfo("i64");
    lastValue = getDefaultZeroConstant(lastTypeInfo);
}

void CodeGen::visit(CastASTNode& node) {
    if (!requireInsertBlock(node.span, "visit(CastASTNode)")) return;
    TypeInfo dstTy = resolveTypeSpec(node.targetType, {}, node.span);
    TypeInfo srcTy;
    llvm::Value* srcVal = generateExpression(node.expression.get(), &srcTy, nullptr, nullptr, &dstTy);
    srcVal = requireValue(srcVal, srcTy, node.span);
    llvm::Value* casted = castValueToType(srcVal, srcTy, dstTy, node.span, true);
    lastTypeInfo = dstTy;
    lastValue = casted;
    lastValueIsPointer = dstTy.isPointer() || dstTy.isStringType();
    lastValueIsLValue = false;
    lastValueIsMutable = false;
}

void CodeGen::visit(SizeOfASTNode& node) {
    if (!requireInsertBlock(node.span, "visit(SizeOfASTNode)")) return;
    llvm::Type* llvmTy = nullptr;
    if (node.isTypeTarget) {
        TypeInfo ty = resolveTypeSpec(node.targetType, {}, node.span);
        if (!ty.isPointer() && !ty.isArray && (ty.kind == TypeInfo::Kind::Struct || ty.kind == TypeInfo::Kind::Union)) {
            finalizeStructOrUnionBody(ty.name, node.span);
        }
        llvmTy = resolveLLVMType(ty);
    } else if (node.targetExpr) {
        TypeInfo exprTy = typeOfExprNoEmit(node.targetExpr.get());
        if (!exprTy.isPointer() && !exprTy.isArray &&
            (exprTy.kind == TypeInfo::Kind::Struct || exprTy.kind == TypeInfo::Kind::Union)) {
            finalizeStructOrUnionBody(exprTy.name, node.span);
        }
        llvmTy = resolveLLVMType(exprTy);
    }
    if (!llvmTy || llvmTy->isVoidTy()) {
        llvmTy = getInt8Type();
    }
    uint64_t bytes = 0;
    checkedByteSize(llvmTy, bytes, node.span);
    lastTypeInfo = makeBuiltinTypeInfo("usize");
    lastValue = llvm::ConstantInt::get(getIntPtrType(), bytes, false);
    lastValueIsPointer = false;
    lastValueIsLValue = false;
    lastValueIsMutable = false;
}

void CodeGen::visit(BinaryASTNode& node) {
    if (!requireInsertBlock(node.span, "visit(BinaryASTNode)")) return;

    if (node.op == "and" || node.op == "&&") {
        TypeInfo lTy;
        llvm::Value* lVal = generateExpression(node.left.get(), &lTy);
        lVal = requireValue(lVal, lTy, node.left ? node.left->span : node.span);
        llvm::Value* lBool = castValueToType(lVal, lTy, makeBuiltinTypeInfo("bool"), node.left ? node.left->span : node.span);

        llvm::BasicBlock* lhsTrueBB = llvm::BasicBlock::Create(context, "land.rhs", currentFunction);
        llvm::BasicBlock* mergeBB = llvm::BasicBlock::Create(context, "land.end", currentFunction);
        llvm::BasicBlock* entryBB = builder->GetInsertBlock();
        builder->CreateCondBr(lBool, lhsTrueBB, mergeBB);

        builder->SetInsertPoint(lhsTrueBB);
        TypeInfo rTy;
        llvm::Value* rVal = generateExpression(node.right.get(), &rTy);
        rVal = requireValue(rVal, rTy, node.right ? node.right->span : node.span);
        llvm::Value* rBool = castValueToType(rVal, rTy, makeBuiltinTypeInfo("bool"), node.right ? node.right->span : node.span);
        llvm::BasicBlock* rhsEndBB = builder->GetInsertBlock();
        const bool rhsFallsThrough = rhsEndBB && !blockHasTerminator(rhsEndBB);
        if (rhsFallsThrough) {
            builder->CreateBr(mergeBB);
        }

        builder->SetInsertPoint(mergeBB);
        llvm::PHINode* phi = builder->CreatePHI(getBoolType(), rhsFallsThrough ? 2 : 1, "land.val");
        phi->addIncoming(llvm::ConstantInt::get(getBoolType(), 0, false), entryBB);
        if (rhsFallsThrough) {
            phi->addIncoming(rBool, rhsEndBB);
        }

        lastTypeInfo = makeBuiltinTypeInfo("bool");
        lastValue = phi;
        lastValueIsPointer = false;
        lastValueIsLValue = false;
        lastValueIsMutable = false;
        return;
    }

    if (node.op == "or" || node.op == "||") {
        TypeInfo lTy;
        llvm::Value* lVal = generateExpression(node.left.get(), &lTy);
        lVal = requireValue(lVal, lTy, node.left ? node.left->span : node.span);
        llvm::Value* lBool = castValueToType(lVal, lTy, makeBuiltinTypeInfo("bool"), node.left ? node.left->span : node.span);

        llvm::BasicBlock* lhsFalseBB = llvm::BasicBlock::Create(context, "lor.rhs", currentFunction);
        llvm::BasicBlock* mergeBB = llvm::BasicBlock::Create(context, "lor.end", currentFunction);
        llvm::BasicBlock* entryBB = builder->GetInsertBlock();
        builder->CreateCondBr(lBool, mergeBB, lhsFalseBB);
        builder->SetInsertPoint(lhsFalseBB);
        TypeInfo rTy;
        llvm::Value* rVal = generateExpression(node.right.get(), &rTy);
        rVal = requireValue(rVal, rTy, node.right ? node.right->span : node.span);
        llvm::Value* rBool = castValueToType(rVal, rTy, makeBuiltinTypeInfo("bool"), node.right ? node.right->span : node.span);
        llvm::BasicBlock* rhsEndBB = builder->GetInsertBlock();
        const bool rhsFallsThrough = rhsEndBB && !blockHasTerminator(rhsEndBB);
        if (rhsFallsThrough) {
            builder->CreateBr(mergeBB);
        }

        builder->SetInsertPoint(mergeBB);
        llvm::PHINode* phi = builder->CreatePHI(getBoolType(), rhsFallsThrough ? 2 : 1, "lor.val");
        phi->addIncoming(llvm::ConstantInt::get(getBoolType(), 1, false), entryBB);
        if (rhsFallsThrough) {
            phi->addIncoming(rBool, rhsEndBB);
        }

        lastTypeInfo = makeBuiltinTypeInfo("bool");
        lastValue = phi;
        lastValueIsPointer = false;
        lastValueIsLValue = false;
        lastValueIsMutable = false;
        return;
    }

    TypeInfo lTy, rTy;
    llvm::Value* lVal = nullptr;
    llvm::Value* rVal = nullptr;
    if (dynamic_cast<NumberASTNode*>(node.left.get())) {
        rVal = generateExpression(node.right.get(), &rTy, nullptr, nullptr, activeExpectedType);
        rVal = requireValue(rVal, rTy, node.right ? node.right->span : node.span);
        lVal = generateExpression(node.left.get(), &lTy, nullptr, nullptr, &rTy);
        lVal = requireValue(lVal, lTy, node.left ? node.left->span : node.span);
    } else {
        lVal = generateExpression(node.left.get(), &lTy, nullptr, nullptr, activeExpectedType);
        lVal = requireValue(lVal, lTy, node.left ? node.left->span : node.span);
        rVal = generateExpression(node.right.get(), &rTy, nullptr, nullptr, &lTy);
        rVal = requireValue(rVal, rTy, node.right ? node.right->span : node.span);
    }

    if (lTy.isStringType() && rTy.isStringType()) {
        if (node.op == "+") {
            llvm::Value* concatRes = emitStringConcat(lVal, rVal);
            emitFreeIfTempString(lVal);
            emitFreeIfTempString(rVal);
            lastTypeInfo = makeBuiltinTypeInfo("string");
            lastValue = concatRes;
            lastValueIsPointer = true;
            lastValueIsLValue = false;
            lastValueIsMutable = false;
            return;
        }
        if (node.op == "==" || node.op == "!=") {
            llvm::Value* eqVal = emitStringEquals(lVal, rVal, node.op == "!=");
            emitFreeIfTempString(lVal);
            emitFreeIfTempString(rVal);
            lastTypeInfo = makeBuiltinTypeInfo("bool");
            lastValue = eqVal;
            lastValueIsPointer = false;
            lastValueIsLValue = false;
            lastValueIsMutable = false;
            return;
        }
        if (node.op == "<" || node.op == "<=" || node.op == ">" || node.op == ">=") {
            llvm::Value* cmpVal = emitStringCompare(lVal, rVal, node.op);
            emitFreeIfTempString(lVal);
            emitFreeIfTempString(rVal);
            lastTypeInfo = makeBuiltinTypeInfo("bool");
            lastValue = cmpVal;
            lastValueIsPointer = false;
            lastValueIsLValue = false;
            lastValueIsMutable = false;
            return;
        }
    }

    if (lTy.isPointer() && rTy.isIntegerLike() && rTy.kind != TypeInfo::Kind::Bool) {
        llvm::Value* idx = castValueToType(rVal, rTy, makeBuiltinTypeInfo("isize"), node.span, true);
        TypeInfo elemTy = lTy.derefOnce();
        llvm::Type* llvmElemTy = resolveLLVMType(elemTy);
        if (!llvmElemTy || llvmElemTy->isVoidTy()) llvmElemTy = getInt8Type();
        if (node.op == "+") {
            lastTypeInfo = lTy;
            lastValue = builder->CreateGEP(llvmElemTy, lVal, {idx}, "ptr.add");
            lastValueIsPointer = true;
            lastValueIsLValue = false;
            lastValueIsMutable = false;
            return;
        }
        if (node.op == "-") {
            llvm::Value* negIdx = emitSubOverflowCheck(llvm::Constant::getNullValue(idx->getType()), idx, true, node.span);
            lastTypeInfo = lTy;
            lastValue = builder->CreateGEP(llvmElemTy, lVal, {negIdx}, "ptr.sub");
            lastValueIsPointer = true;
            lastValueIsLValue = false;
            lastValueIsMutable = false;
            return;
        }
    }

    if (lTy.isPointer() && rTy.isPointer() && node.op == "-") {
        llvm::Value* lInt = builder->CreatePtrToInt(lVal, getIntPtrType(), "pdiff.l");
        llvm::Value* rInt = builder->CreatePtrToInt(rVal, getIntPtrType(), "pdiff.r");
        TypeInfo elemTy = lTy.derefOnce();
        llvm::Type* llvmElemTy = resolveLLVMType(elemTy);
        if (!llvmElemTy || llvmElemTy->isVoidTy()) llvmElemTy = getInt8Type();
        uint64_t elemBytes = 1;
        checkedByteSize(llvmElemTy, elemBytes, node.span);
        if (elemBytes == 0) elemBytes = 1;
        llvm::Value* byteDiff = builder->CreateSub(lInt, rInt, "pdiff.bytes");
        lastTypeInfo = makeBuiltinTypeInfo("isize");
        lastValue = builder->CreateSDiv(byteDiff, llvm::ConstantInt::get(getIntPtrType(), elemBytes, false), "pdiff.elems");
        lastValueIsPointer = false;
        lastValueIsLValue = false;
        lastValueIsMutable = false;
        return;
    }

    TypeInfo commonTy = lTy;
    if (lVal->getType() != rVal->getType()) {
        if (lVal->getType()->isFloatingPointTy() || rVal->getType()->isFloatingPointTy()) {
            const bool useF64 = (lVal->getType()->isDoubleTy() || rVal->getType()->isDoubleTy());
            commonTy = makeBuiltinTypeInfo(useF64 ? "f64" : "f32");
            lVal = castValueToType(lVal, lTy, commonTy, node.span, true);
            rVal = castValueToType(rVal, rTy, commonTy, node.span, true);
        } else if (lVal->getType()->isPointerTy() || rVal->getType()->isPointerTy()) {
            if (lVal->getType()->isPointerTy() && rVal->getType()->isPointerTy()) {
                commonTy = lTy;
                rVal = castValueToType(rVal, rTy, lTy, node.span, true);
            } else {
                reportErrorAt("C005", "Cannot mix pointer and non-pointer operands in '" + node.op + "'", node.span);
            }
        } else if (lVal->getType()->isIntegerTy() && rVal->getType()->isIntegerTy()) {
            const unsigned lw = lVal->getType()->getIntegerBitWidth();
            const unsigned rw = rVal->getType()->getIntegerBitWidth();
            if (lw >= rw) {
                commonTy = lTy;
                rVal = castValueToType(rVal, rTy, lTy, node.span, true);
            } else {
                commonTy = rTy;
                lVal = castValueToType(lVal, lTy, rTy, node.span, true);
            }
        }
    }

    llvm::Type* ty = lVal->getType();
    if (node.op == "==" || node.op == "!=" || node.op == "<" || node.op == "<=" || node.op == ">" || node.op == ">=") {
        const bool lAgg = (!lTy.isPointer() && (lTy.isArray || lTy.kind == TypeInfo::Kind::Struct || lTy.kind == TypeInfo::Kind::Union));
        const bool rAgg = (!rTy.isPointer() && (rTy.isArray || rTy.kind == TypeInfo::Kind::Struct || rTy.kind == TypeInfo::Kind::Union));
        if (lAgg || rAgg) {
            reportErrorAt("C012", "Cannot compare non-primitive types '" + lTy.toString() + "' and '" + rTy.toString() + "' with '" + node.op + "'", node.span);
            lastTypeInfo = makeBuiltinTypeInfo("bool");
            lastValue = llvm::ConstantInt::get(getBoolType(), 0, false);
            lastValueIsPointer = false;
            lastValueIsLValue = false;
            lastValueIsMutable = false;
            return;
        }
        if (lTy.kind == TypeInfo::Kind::SignedInt && rTy.kind == TypeInfo::Kind::UnsignedInt ||
            lTy.kind == TypeInfo::Kind::UnsignedInt && rTy.kind == TypeInfo::Kind::SignedInt) {
            reportWarningAt("W005", "Mixed signed and unsigned comparison between '" + lTy.toString() + "' and '" + rTy.toString() + "'", node.span);
            llvm::Type* i128Ty = llvm::Type::getInt128Ty(context);
            llvm::Value* l128 = (lTy.kind == TypeInfo::Kind::SignedInt)
                ? builder->CreateSExt(lVal, i128Ty, "cmp.sext.l")
                : builder->CreateZExt(lVal, i128Ty, "cmp.zext.l");
            llvm::Value* r128 = (rTy.kind == TypeInfo::Kind::SignedInt)
                ? builder->CreateSExt(rVal, i128Ty, "cmp.sext.r")
                : builder->CreateZExt(rVal, i128Ty, "cmp.zext.r");
            lastTypeInfo = makeBuiltinTypeInfo("bool");
            if (node.op == "==") lastValue = builder->CreateICmpEQ(l128, r128, "mix.eq");
            else if (node.op == "!=") lastValue = builder->CreateICmpNE(l128, r128, "mix.ne");
            else if (node.op == "<") lastValue = builder->CreateICmpSLT(l128, r128, "mix.slt");
            else if (node.op == "<=") lastValue = builder->CreateICmpSLE(l128, r128, "mix.sle");
            else if (node.op == ">") lastValue = builder->CreateICmpSGT(l128, r128, "mix.sgt");
            else lastValue = builder->CreateICmpSGE(l128, r128, "mix.sge");
            lastValueIsPointer = false;
            lastValueIsLValue = false;
            lastValueIsMutable = false;
            return;
        }
        lastTypeInfo = makeBuiltinTypeInfo("bool");
        if (ty->isFloatingPointTy()) {
            if (node.op == "==") lastValue = builder->CreateFCmpOEQ(lVal, rVal, "feq");
            else if (node.op == "!=") lastValue = builder->CreateFCmpONE(lVal, rVal, "fne");
            else if (node.op == "<") lastValue = builder->CreateFCmpOLT(lVal, rVal, "flt");
            else if (node.op == "<=") lastValue = builder->CreateFCmpOLE(lVal, rVal, "fle");
            else if (node.op == ">") lastValue = builder->CreateFCmpOGT(lVal, rVal, "fgt");
            else lastValue = builder->CreateFCmpOGE(lVal, rVal, "fge");
        } else if (ty->isPointerTy()) {
            if (node.op == "==") lastValue = builder->CreateICmpEQ(lVal, rVal, "peq");
            else if (node.op == "!=") lastValue = builder->CreateICmpNE(lVal, rVal, "pne");
            else {
                llvm::Value* li = builder->CreatePtrToInt(lVal, getIntPtrType(), "pi.l");
                llvm::Value* ri = builder->CreatePtrToInt(rVal, getIntPtrType(), "pi.r");
                if (node.op == "<") lastValue = builder->CreateICmpULT(li, ri, "plt");
                else if (node.op == "<=") lastValue = builder->CreateICmpULE(li, ri, "ple");
                else if (node.op == ">") lastValue = builder->CreateICmpUGT(li, ri, "pgt");
                else lastValue = builder->CreateICmpUGE(li, ri, "pge");
            }
        } else {
            const bool isSigned = isSignedIntType(commonTy);
            if (lVal->getType()->isIntegerTy() && rVal->getType()->isIntegerTy() &&
                lVal->getType() != rVal->getType()) {
                unsigned lw = lVal->getType()->getIntegerBitWidth();
                unsigned rw = rVal->getType()->getIntegerBitWidth();
                llvm::Type* wideTy = lw > rw ? lVal->getType() : rVal->getType();
                lVal = builder->CreateIntCast(lVal, wideTy, isSigned, "cmp.lw");
                rVal = builder->CreateIntCast(rVal, wideTy, isSigned, "cmp.rw");
            }
            if (node.op == "==") lastValue = builder->CreateICmpEQ(lVal, rVal, "eq");
            else if (node.op == "!=") lastValue = builder->CreateICmpNE(lVal, rVal, "ne");
            else if (node.op == "<") lastValue = isSigned ? builder->CreateICmpSLT(lVal, rVal, "slt") : builder->CreateICmpULT(lVal, rVal, "ult");
            else if (node.op == "<=") lastValue = isSigned ? builder->CreateICmpSLE(lVal, rVal, "sle") : builder->CreateICmpULE(lVal, rVal, "ule");
            else if (node.op == ">") lastValue = isSigned ? builder->CreateICmpSGT(lVal, rVal, "sgt") : builder->CreateICmpUGT(lVal, rVal, "ugt");
            else lastValue = isSigned ? builder->CreateICmpSGE(lVal, rVal, "sge") : builder->CreateICmpUGE(lVal, rVal, "uge");
        }
        lastValueIsPointer = false;
        lastValueIsLValue = false;
        lastValueIsMutable = false;
        return;
    }

    lastTypeInfo = commonTy;
    if (ty->isFloatingPointTy()) {
        if (node.op == "+") lastValue = builder->CreateFAdd(lVal, rVal, "fadd");
        else if (node.op == "-") lastValue = builder->CreateFSub(lVal, rVal, "fsub");
        else if (node.op == "*") lastValue = builder->CreateFMul(lVal, rVal, "fmul");
        else if (node.op == "/") {
            llvm::Value* isZero = builder->CreateFCmpOEQ(rVal, llvm::Constant::getNullValue(ty), "fdiv.zero");
            llvm::BasicBlock* failBB = llvm::BasicBlock::Create(context, "fdiv.fail", currentFunction);
            llvm::BasicBlock* okBB = llvm::BasicBlock::Create(context, "fdiv.ok", currentFunction);
            builder->CreateCondBr(isZero, failBB, okBB);
            builder->SetInsertPoint(failBB);
            emitRuntimePanicTrap("floating-point division by zero", "fdiv");
            builder->SetInsertPoint(okBB);
            lastValue = builder->CreateFDiv(lVal, rVal, "fdiv");
        } else {
            reportErrorAt("C005", "Unsupported floating-point operator '" + node.op + "'", node.span);
            lastValue = getDefaultZeroConstant(lastTypeInfo);
        }
    } else if (ty->isIntegerTy()) {
        const bool isSigned = isSignedIntType(commonTy);
        if (node.op == "+") lastValue = emitAddOverflowCheck(lVal, rVal, isSigned, node.span);
        else if (node.op == "-") lastValue = emitSubOverflowCheck(lVal, rVal, isSigned, node.span);
        else if (node.op == "*") lastValue = emitMulOverflowCheck(lVal, rVal, isSigned, node.span);
        else if (node.op == "/") {
            emitDivRemSafetyChecks("/", lVal, rVal, isSigned, node.span);
            lastValue = isSigned ? builder->CreateSDiv(lVal, rVal, "sdiv") : builder->CreateUDiv(lVal, rVal, "udiv");
        } else if (node.op == "%") {
            emitDivRemSafetyChecks("%", lVal, rVal, isSigned, node.span);
            lastValue = isSigned ? builder->CreateSRem(lVal, rVal, "srem") : builder->CreateURem(lVal, rVal, "urem");
        } else if (node.op == "&") lastValue = builder->CreateAnd(lVal, rVal, "band");
        else if (node.op == "|") lastValue = builder->CreateOr(lVal, rVal, "bor");
        else if (node.op == "^") lastValue = builder->CreateXor(lVal, rVal, "bxor");
        else if (node.op == "<<") {
            llvm::Value* shAmt = maskShiftAmount(rVal, ty);
            lastValue = builder->CreateShl(lVal, shAmt, "shl");
        } else if (node.op == ">>") {
            llvm::Value* shAmt = maskShiftAmount(rVal, ty);
            lastValue = isSigned ? builder->CreateAShr(lVal, shAmt, "ashr") : builder->CreateLShr(lVal, shAmt, "lshr");
        } else {
            reportErrorAt("C005", "Unsupported integer operator '" + node.op + "'", node.span);
            lastValue = getDefaultZeroConstant(lastTypeInfo);
        }
    } else {
        reportErrorAt("C005", "Unsupported binary operator '" + node.op + "'", node.span);
        lastValue = getDefaultZeroConstant(lastTypeInfo);
    }

    lastValueIsPointer = lastTypeInfo.isPointer() || lastTypeInfo.isStringType();
    lastValueIsLValue = false;
    lastValueIsMutable = false;
}

void CodeGen::visit(PrintASTNode& node) {
    if (!requireInsertBlock(node.span, "visit(PrintASTNode)")) return;
    if (node.expression) {
        TypeInfo exprTy;
        llvm::Value* raw = generateExpression(node.expression.get(), &exprTy);
        if (!raw) {
            reportErrorAt("C005", "Cannot print expression with void or missing value",
                          node.expression ? node.expression->span : node.span);
            lastTypeInfo = makeBuiltinTypeInfo("void");
            lastValue = nullptr;
            lastValueIsPointer = false;
            lastValueIsLValue = false;
            lastValueIsMutable = false;
            return;
        }
        if (exprTy.pointerDepth == 1 && raw && raw->getType()->isPointerTy() &&
            (exprTy.name == "i64" || exprTy.name == "i32" || exprTy.name == "u64" || exprTy.name == "u32" ||
             exprTy.name == "f64" || exprTy.name == "f32" || exprTy.name == "bool" || exprTy.name == "isize" || exprTy.name == "usize")) {
            TypeInfo derefTy = exprTy.derefOnce();
            if (llvm::Type* dt = resolveLLVMType(derefTy)) {
                raw = builder->CreateLoad(dt, raw, "pri.deref");
                exprTy = derefTy;
            }
        }
        emitPrintValue(raw, exprTy);
        emitFreeIfTempString(raw);
    } else {
        llvm::FunctionCallee printfFn = getPrintfCallee();
        llvm::GlobalVariable* fmtGV = getOrCreateFormatString("fmt.newline", "\n");
        llvm::Value* fmtPtr = builder->CreateConstGEP2_64(fmtGV->getValueType(), fmtGV, 0, 0);
        builder->CreateCall(printfFn, {fmtPtr});
    }
    lastTypeInfo = makeBuiltinTypeInfo("void");
    lastValue = nullptr;
    lastValueIsPointer = false;
    lastValueIsLValue = false;
    lastValueIsMutable = false;
}

void CodeGen::visit(AssignmentASTNode& node) {
    if (!requireInsertBlock(node.span, "visit(AssignmentASTNode)")) return;
    const Span targetSpan = node.target ? node.target->span : node.span;
    const bool isCompound = !node.op.empty() && node.op != "=";

    if (auto* varNode = dynamic_cast<VariableASTNode*>(node.target.get())) {
        VarBinding* b = lookupVariable(varNode->name);
        if (!b || !b->pointer) {
            reportErrorAt("C001", "Undefined variable '" + varNode->name + "' in assignment", targetSpan);
            return;
        }
        if (!b->isMutable || b->isConst) {
            reportErrorAt("C002", "Cannot assign to immutable variable '" + varNode->name + "'", targetSpan);
            return;
        }
        TypeInfo rhsTy;
        llvm::Value* rhsVal = generateExpression(node.value.get(), &rhsTy, nullptr, nullptr, &b->typeInfo);
        rhsVal = requireValue(rhsVal, rhsTy, node.value ? node.value->span : node.span);

        if (isCompound) {
            if (b->typeInfo.isArray && b->typeInfo.pointerDepth == 0) {
                reportErrorAt("C005", "Compound assignment is not supported on array variable '" + varNode->name + "'", node.span);
                return;
            }
            llvm::Type* lhsLLVMTy = resolveLLVMType(b->typeInfo);
            if (!lhsLLVMTy || lhsLLVMTy->isVoidTy()) {
                reportErrorAt("C005", "Invalid target type in compound assignment", targetSpan);
                return;
            }
            llvm::Value* curVal = builder->CreateLoad(lhsLLVMTy, b->pointer, varNode->name + ".cur");
            llvm::Value* res = emitCompoundAssignmentOp(node.op, curVal, b->typeInfo, rhsVal, rhsTy, node.span);
            consumeTempString(res);
            builder->CreateStore(res, b->pointer);
            lastTypeInfo = b->typeInfo;
            lastValue = res;
            lastValueIsPointer = b->typeInfo.isPointer() || b->typeInfo.isStringType();
            lastValueIsLValue = false;
            lastValueIsMutable = false;
            return;
        }

        if (b->typeInfo.isArray && b->typeInfo.pointerDepth == 0) {
            emitArrayCopy(b->pointer, rhsVal, b->typeInfo, &rhsTy, node.span);
            lastTypeInfo = b->typeInfo;
            lastValue = rhsVal;
            return;
        }

        if (b->typeInfo.isPointer() && dynamic_cast<StringASTNode*>(node.value.get())) {
            reportErrorAt("C002", "Cannot assign string literal to pointer '" + varNode->name + "'", node.span);
        }
        if (b->typeInfo.isPointer()) {
            if (canEscapedLocalPointer(rhsVal, rhsTy)) {
                reportWarningAt("W006", "Assigning address of local variable to pointer '" + varNode->name + "'", node.span);
                localPointerHolders.insert(b->pointer->stripPointerCasts());
            } else {
                localPointerHolders.erase(b->pointer->stripPointerCasts());
            }
        }

        consumeTempString(rhsVal);
        llvm::Value* coerced = castValueToType(rhsVal, rhsTy, b->typeInfo, node.span);
        consumeTempString(coerced);
        const bool isOwnedAssign = !b->typeInfo.isPointer() &&
            (b->typeInfo.isListType() || b->typeInfo.kind == TypeInfo::Kind::Struct);
        auto* srcAssignVar = dynamic_cast<VariableASTNode*>(node.value.get());
        const bool isSelfAssign = (srcAssignVar && srcAssignVar->name == varNode->name);
        if (isOwnedAssign && !isSelfAssign) {
            std::unordered_set<std::string> dropVisiting;
            emitRecursiveDropValue(b->pointer, b->typeInfo, dropVisiting, "assigndrop");
        }
        builder->CreateStore(coerced, b->pointer);
        if (isOwnedAssign && !isSelfAssign && srcAssignVar) {
            if (VarBinding* srcB = lookupVariable(srcAssignVar->name)) {
                if (srcB->pointer && !srcB->typeInfo.isPointer()) {
                    std::unordered_set<std::string> zeroVisiting;
                    emitMoveZeroValue(srcB->pointer, srcB->typeInfo, zeroVisiting);
                }
            }
        }
        lastTypeInfo = b->typeInfo;
        lastValue = coerced;
        lastValueIsPointer = b->typeInfo.isPointer() || b->typeInfo.isStringType();
        lastValueIsLValue = false;
        lastValueIsMutable = false;
        return;
    }

    TypeInfo ptrTy;
    bool writable = false;
    llvm::Value* targetAddr = generateAddressOfExpression(node.target.get(), &ptrTy, &writable);
    if (!targetAddr) {
        reportErrorAt("C010", "Assignment target is not addressable", targetSpan);
        return;
    }
    if (!writable) {
        reportErrorAt("C002", "Cannot assign to immutable target", targetSpan);
        return;
    }

    TypeInfo elemTy = ptrTy.derefOnce();
    TypeInfo rhsTy;
    llvm::Value* rhsVal = generateExpression(node.value.get(), &rhsTy, nullptr, nullptr, &elemTy);
    rhsVal = requireValue(rhsVal, rhsTy, node.value ? node.value->span : node.span);

    if (isCompound) {
        if (elemTy.isArray && elemTy.pointerDepth == 0) {
            reportErrorAt("C005", "Compound assignment is not supported on array target", node.span);
            return;
        }
        llvm::Type* elemLLVMTy = resolveLLVMType(elemTy);
        if (!elemLLVMTy || elemLLVMTy->isVoidTy()) {
            reportErrorAt("C005", "Invalid target type in compound assignment", targetSpan);
            return;
        }
        llvm::Value* curVal = builder->CreateLoad(elemLLVMTy, targetAddr, "target.cur");
        llvm::Value* res = emitCompoundAssignmentOp(node.op, curVal, elemTy, rhsVal, rhsTy, node.span);
        consumeTempString(res);
        builder->CreateStore(res, targetAddr);
        lastTypeInfo = elemTy;
        lastValue = res;
        lastValueIsPointer = elemTy.isPointer() || elemTy.isStringType();
        lastValueIsLValue = false;
        lastValueIsMutable = false;
        return;
    }

    if (elemTy.isArray && elemTy.pointerDepth == 0) {
        emitArrayCopy(targetAddr, rhsVal, elemTy, &rhsTy, node.span);
        lastTypeInfo = elemTy;
        lastValue = rhsVal;
        return;
    }

    if (elemTy.isPointer() && dynamic_cast<StringASTNode*>(node.value.get())) {
        reportErrorAt("C002", "Cannot assign string literal to mutable pointer target", node.span);
    }
    if (elemTy.isPointer()) {
        if (canEscapedLocalPointer(rhsVal, rhsTy)) {
            reportWarningAt("W006", "Assigning address of local stack object to pointer target", node.span);
            localPointerHolders.insert(targetAddr->stripPointerCasts());
        } else {
            localPointerHolders.erase(targetAddr->stripPointerCasts());
        }
    }

    consumeTempString(rhsVal);
    llvm::Value* coerced = castValueToType(rhsVal, rhsTy, elemTy, node.span);
    consumeTempString(coerced);
    builder->CreateStore(coerced, targetAddr);
    lastTypeInfo = elemTy;
    lastValue = coerced;
    lastValueIsPointer = elemTy.isPointer() || elemTy.isStringType();
    lastValueIsLValue = false;
    lastValueIsMutable = false;
}

void CodeGen::visit(ProgramASTNode& node) {
    currentProgramAST = &node;
    isGeneratingProgram = true;
    strictTypeCheckPhase = false;
    scopes.clear();
    scopes.emplace_back();
    scopeDecayedArrayKeys.clear();
    structLayouts.clear();
    structLayoutAliases.clear();
    enumValues.clear();
    enumValueAliases.clear();
    enumTypeIds.clear();
    functionTable.clear();
        genericFunctions.clear();
    activeGenericBindings.clear();

    typeAliases.clear();
    importedModules.clear();
    declaredModules.clear();
    declaredTopLevelVars.clear();
    pendingRuntimeGlobalInits.clear();
    currentModulePrefix.clear();

    initializeDebugInfo(sourceFileName, false);

    auto joinModulePath = [](const std::vector<std::string>& path) -> std::string {
        std::string out;
        for (std::size_t i = 0; i < path.size(); ++i) {
            if (i > 0) out += "::";
            out += path[i];
        }
        return out;
    };

    for (const auto& stmt : node.statements) {
        if (!stmt) continue;
        if (auto* mod = dynamic_cast<ModuleDeclASTNode*>(stmt.get())) {
            const std::string m = joinModulePath(mod->path);
            if (!m.empty()) {
                declaredModules.insert(m);
            }
        }
    }

    currentModulePrefix.clear();
    for (const auto& stmt : node.statements) {
        if (!stmt) continue;
        if (auto* mod = dynamic_cast<ModuleDeclASTNode*>(stmt.get())) {
            currentModulePrefix = joinPath(mod->path, "__");
        } else if (auto* impDecl = dynamic_cast<ImportDeclASTNode*>(stmt.get())) {
            visit(*impDecl);
        } else if (auto* st = dynamic_cast<StructDeclASTNode*>(stmt.get())) {
            registerStructOrUnionStub(st->name, false, st->fields, st->span);
        } else if (auto* un = dynamic_cast<UnionDeclASTNode*>(stmt.get())) {
            registerStructOrUnionStub(un->name, true, un->fields, un->span);
        } else if (auto* en = dynamic_cast<EnumDeclASTNode*>(stmt.get())) {
            registerEnumDecl(*en);
        } else if (auto* ta = dynamic_cast<TypeAliasASTNode*>(stmt.get())) {
            typeAliases[applyModulePrefix(ta->name)] = ta->targetType;
        }
    }

    strictTypeCheckPhase = true;
    for (auto& kv : structLayouts) {
        finalizeStructOrUnionBody(kv.second.name, Span{});
    }

    currentModulePrefix.clear();
    for (const auto& stmt : node.statements) {
        if (!stmt) continue;
        if (auto* mod = dynamic_cast<ModuleDeclASTNode*>(stmt.get())) {
            currentModulePrefix = joinPath(mod->path, "__");
        } else if (auto* fnNode = dynamic_cast<FunctionASTNode*>(stmt.get())) {
                        if (!fnNode->genericParams.empty()) {
                genericFunctions[mangleSymbolName(fnNode->name)] = fnNode;
                genericFunctions[fnNode->name] = fnNode;
                continue;
            }

            const std::string sym = fnNode->isExtern ? fnNode->name : mangleSymbolName(fnNode->name);
            TypeInfo retTy = resolveTypeSpec(fnNode->returnTypeSpec, fnNode->returnType, fnNode->span);
            std::vector<TypeInfo> pTypes;
            std::vector<std::string> pNames;
            for (const auto& p : fnNode->parameters) {
                if (!p) continue;
                TypeInfo pt = resolveTypeSpec(p->typeSpec, p->type, p->span);
                if (!pt.isPointer()) pt.isMutable = p->isMutable || p->typeSpec.isMutable;
                pTypes.push_back(pt);
                pNames.push_back(p->name);
            }
            declareFunctionPrototype(sym, retTy, pTypes, pNames, false, fnNode->isExtern, false, fnNode->span);
        } else if (auto* imp = dynamic_cast<ImplBlockASTNode*>(stmt.get())) {
            registerImplMethods(*imp, false);
        }
    }

    currentModulePrefix.clear();
    for (const auto& stmt : node.statements) {
        if (!stmt) continue;
        if (auto* mod = dynamic_cast<ModuleDeclASTNode*>(stmt.get())) {
            currentModulePrefix = joinPath(mod->path, "__");
        } else if (auto* varNode = dynamic_cast<VariableDeclarationASTNode*>(stmt.get())) {
            declareTopLevelVariable(*varNode);
        }
    }

    currentModulePrefix.clear();
    for (const auto& stmt : node.statements) {
        if (!stmt) continue;
        if (auto* mod = dynamic_cast<ModuleDeclASTNode*>(stmt.get())) {
            currentModulePrefix = joinPath(mod->path, "__");
        } else if (auto* fnNode = dynamic_cast<FunctionASTNode*>(stmt.get())) {
                        if (!fnNode->genericParams.empty()) continue;

            if (!fnNode->isExtern) {
                const std::string sym = mangleSymbolName(fnNode->name);
                const auto fIt = functionTable.find(sym);
                if (fIt != functionTable.end()) {
                    emitFunctionBody(*fnNode, sym, fIt->second.returnType, fIt->second.paramTypes, false, nullptr);
                }
            }
        } else if (auto* imp = dynamic_cast<ImplBlockASTNode*>(stmt.get())) {
            registerImplMethods(*imp, true);
        } else if (!dynamic_cast<StructDeclASTNode*>(stmt.get()) &&
                   !dynamic_cast<UnionDeclASTNode*>(stmt.get()) &&
                   !dynamic_cast<EnumDeclASTNode*>(stmt.get()) &&
                   !dynamic_cast<TypeAliasASTNode*>(stmt.get()) &&
                   !dynamic_cast<VariableDeclarationASTNode*>(stmt.get()) &&
                   !dynamic_cast<ImportDeclASTNode*>(stmt.get())) {
            generateStatement(stmt.get());
        }
    }
    currentModulePrefix.clear();

    emitGlobalInitCTORIfNeeded();
    finalizeDebugInfo();
    verifyModuleWithDiagnostics("ProgramASTNode");
    isGeneratingProgram = false;
}

void CodeGen::visit(ModuleDeclASTNode& node) {
    const std::string modName = joinPath(node.path, "::");
    if (!modName.empty()) {
        declaredModules.insert(modName);
    }
    currentModulePrefix = joinPath(node.path, "__");
}

void CodeGen::visit(ImportDeclASTNode& node) {
    if (node.path.empty()) {
        reportErrorAt("C001", "Empty module path in import declaration", node.span);
        return;
    }
    std::string fullMod;
    for (std::size_t i = 0; i < node.path.size(); ++i) {
        if (i > 0) fullMod += "::";
        fullMod += node.path[i];
    }
    bool foundModule = (declaredModules.count(fullMod) != 0);
    if (!foundModule) {
        const std::string prefix = fullMod + "::";
        for (const auto& dm : declaredModules) {
            if (dm.compare(0, prefix.size(), prefix) == 0) {
                foundModule = true;
                break;
            }
        }
    }
    if (!foundModule) {
        reportErrorAt("C001", "Undefined module '" + fullMod + "' in import", node.span);
        return;
    }
    const std::string& targetMod = node.path.back();
    const std::string mangledMod = joinPath(node.path, "__");
    if (!targetMod.empty() && !mangledMod.empty()) {
        importedModules[targetMod] = mangledMod;
        importedModules[fullMod] = mangledMod;
        importedModules[mangledMod] = mangledMod;
    }
}

void CodeGen::visit(TypeAliasASTNode& node) {
    const std::string fullName = applyModulePrefix(node.name);
    typeAliases[fullName] = node.targetType;
}

void CodeGen::visit(StructDeclASTNode& node) {
    if (!findStructLayout(node.name)) {
        registerStructOrUnionStub(node.name, false, node.fields, node.span);
    }
    finalizeStructOrUnionBody(node.name, node.span);
}

void CodeGen::visit(UnionDeclASTNode& node) {
    if (!findStructLayout(node.name)) {
        registerStructOrUnionStub(node.name, true, node.fields, node.span);
    }
    finalizeStructOrUnionBody(node.name, node.span);
}

void CodeGen::visit(EnumDeclASTNode& node) {
    const std::string fullName = applyModulePrefix(node.name);
    if (enumValues.count(fullName) == 0) {
        registerEnumDecl(node);
    }
}

void CodeGen::visit(WildcardPatternASTNode& node) {
    (void)node;
    if (!requireInsertBlock(node.span, "visit(WildcardPatternASTNode)")) return;
    lastTypeInfo = makeBuiltinTypeInfo("bool");
    lastValue = llvm::ConstantInt::get(getBoolType(), 1, false);
}

void CodeGen::visit(LiteralPatternASTNode& node) {
    if (!requireInsertBlock(node.span, "visit(LiteralPatternASTNode)")) return;
    if (!node.literal) {
        lastTypeInfo = makeBuiltinTypeInfo("bool");
        lastValue = llvm::ConstantInt::get(getBoolType(), 0, false);
        return;
    }

    TypeInfo patTy;
    llvm::Value* patVal = generateExpression(node.literal.get(), &patTy, nullptr, nullptr, &currentMatchType);
    patVal = requireValue(patVal, patTy, node.span);

    if (currentMatchIsString || patTy.isStringType()) {
        lastTypeInfo = makeBuiltinTypeInfo("bool");
        lastValue = emitStringEquals(currentMatchValue, patVal, false);
        return;
    }

    llvm::Value* lhs = currentMatchValue;
    llvm::Value* rhs = patVal;
    if (lhs && rhs && lhs->getType() != rhs->getType()) {
        if (lhs->getType()->isFloatingPointTy() || rhs->getType()->isFloatingPointTy()) {
            const bool useF64 = lhs->getType()->isDoubleTy() || rhs->getType()->isDoubleTy();
            TypeInfo fTy = makeBuiltinTypeInfo(useF64 ? "f64" : "f32");
            lhs = castValueToType(lhs, currentMatchType, fTy, node.span, true);
            rhs = castValueToType(rhs, patTy, fTy, node.span, true);
        } else if (lhs->getType()->isIntegerTy() && rhs->getType()->isIntegerTy()) {
            if (lhs->getType()->getIntegerBitWidth() >= rhs->getType()->getIntegerBitWidth()) {
                rhs = castValueToType(rhs, patTy, currentMatchType, node.span, true);
            } else {
                lhs = castValueToType(lhs, currentMatchType, patTy, node.span, true);
            }
        }
    }

    lastTypeInfo = makeBuiltinTypeInfo("bool");
    if (!lhs || !rhs) {
        lastValue = llvm::ConstantInt::get(getBoolType(), 0, false);
    } else if (lhs->getType()->isFloatingPointTy()) {
        lastValue = builder->CreateFCmpOEQ(lhs, rhs, "pat.feq");
    } else {
        lastValue = builder->CreateICmpEQ(lhs, rhs, "pat.eq");
    }
}

void CodeGen::visit(IdentifierPatternASTNode& node) {
    if (!requireInsertBlock(node.span, "visit(IdentifierPatternASTNode)")) return;
    if (node.name == "_") {
        lastTypeInfo = makeBuiltinTypeInfo("bool");
        lastValue = llvm::ConstantInt::get(getBoolType(), 1, false);
        return;
    }

    TypeInfo bindTy = currentMatchType;
    if (!bindTy.isPointer()) {
        bindTy.isMutable = node.isMutable;
    }
    llvm::Type* llvmBindTy = resolveLLVMType(bindTy);
    if (!llvmBindTy || llvmBindTy->isVoidTy()) llvmBindTy = getInt64Type();

    llvm::Value* allocaPtr = createEntryAlloca(currentFunction, llvmBindTy, node.name + ".pat");
    if (currentMatchValue) {
        llvm::Value* coerced = castValueToType(currentMatchValue, currentMatchType, bindTy, node.span);
        builder->CreateStore(coerced, allocaPtr);
    }

    VarBinding vb;
    vb.pointer = allocaPtr;
    vb.llvmType = llvmBindTy;
    vb.typeInfo = bindTy;
    vb.isMutable = node.isMutable;
    vb.isConst = !node.isMutable;
    vb.isString = bindTy.isStringType();
    vb.isStackLocal = true;
    vb.declLine = node.span.isValid() ? node.span.start.line : 1u;
    vb.declColumn = node.span.isValid() ? node.span.start.column : 1u;
    vb.declLength = node.name.empty() ? 1u : static_cast<uint32_t>(CodeGenDiag::utf8CodepointCount(node.name));
    declareVariable(node.name, vb);
    emitVariableDebugInfo(scopes.back()[node.name], node.name, vb.declLine, vb.declColumn, false, 1);

    lastTypeInfo = makeBuiltinTypeInfo("bool");
    lastValue = llvm::ConstantInt::get(getBoolType(), 1, false);
}

void CodeGen::visit(PathPatternASTNode& node) {
    if (!requireInsertBlock(node.span, "visit(PathPatternASTNode)")) return;
    if (currentMatchType.kind == TypeInfo::Kind::Enum && currentMatchValue && node.path.size() >= 2) {
        std::string _en = currentMatchType.name;
        if (enumTaggedTypes.count(_en) == 0 && enumValueAliases.count(_en)) {
            _en = enumValueAliases.at(_en);
        }
        auto _ttIt = enumTaggedTypes.find(_en);
        if (_ttIt != enumTaggedTypes.end()) {
            const std::string& _vname = node.path.back();
            auto _eIt = enumValues.find(_en);
            if (_eIt != enumValues.end() && _eIt->second.count(_vname)) {
                llvm::StructType* _st = _ttIt->second;
                llvm::Value* _scrPtr = createEntryAlloca(currentFunction, _st, "enum.scr");
                builder->CreateStore(currentMatchValue, _scrPtr);
                llvm::Value* _tagPtr = builder->CreateStructGEP(_st, _scrPtr, 0, "enum.scr.tag.ptr");
                llvm::Value* _scrTag = builder->CreateLoad(getInt64Type(), _tagPtr, "enum.scr.tag");
                llvm::Value* _expTag = llvm::ConstantInt::get(getInt64Type(), static_cast<uint64_t>(_eIt->second.at(_vname)), true);
                llvm::Value* _cmp = builder->CreateICmpEQ(_scrTag, _expTag, "pat.enum.eq");
                if (!node.bindingName.empty()) {
                    auto _ptMap = enumPayloadTypes.find(_en);
                    if (_ptMap != enumPayloadTypes.end() && _ptMap->second.count(_vname)) {
                        TypeInfo _pTy = _ptMap->second.at(_vname);
                        llvm::Type* _pLL = resolveLLVMType(_pTy);
                        llvm::Value* _payPtr = builder->CreateStructGEP(_st, _scrPtr, 1, "enum.scr.pay.ptr");
                        llvm::Value* _payVal = builder->CreateLoad(_pLL, _payPtr, node.bindingName + ".load");
                        llvm::Value* _bindPtr = createEntryAlloca(currentFunction, _pLL, node.bindingName + ".pat");
                        builder->CreateStore(_payVal, _bindPtr);
                        VarBinding vb;
                        vb.pointer = _bindPtr;
                        vb.llvmType = _pLL;
                        vb.typeInfo = _pTy;
                        vb.isMutable = false;
                        vb.isConst = true;
                        vb.isString = _pTy.isStringType();
                        vb.isStackLocal = true;
                        vb.declLine = node.span.isValid() ? node.span.start.line : 1u;
                        vb.declColumn = node.span.isValid() ? node.span.start.column : 1u;
                        vb.declLength = node.bindingName.empty() ? 1u : static_cast<uint32_t>(CodeGenDiag::utf8CodepointCount(node.bindingName));
                        declareVariable(node.bindingName, vb);
                    }
                }
                lastTypeInfo = makeBuiltinTypeInfo("bool");
                lastValue = _cmp;
                return;
            }
        }
    }
    TypeInfo pTy;
    llvm::Value* pVal = nullptr;
    bool isPtr = false;
    bool isLVal = false;
    bool isMut = false;
    if (!resolvePathValue(node.path, node.span, pTy, pVal, isPtr, isLVal, isMut) || !pVal) {
        lastTypeInfo = makeBuiltinTypeInfo("bool");
        lastValue = llvm::ConstantInt::get(getBoolType(), 0, false);
        return;
    }
    llvm::Value* rval = ensureRValue(pVal, pTy, isLVal, node.span);
    llvm::Value* lhs = currentMatchValue;
    llvm::Value* rhs = rval;

    if (lhs && rhs && lhs->getType() != rhs->getType() && lhs->getType()->isIntegerTy() && rhs->getType()->isIntegerTy()) {
        if (lhs->getType()->getIntegerBitWidth() >= rhs->getType()->getIntegerBitWidth()) {
                        rhs = builder->CreateIntCast(rhs, lhs->getType(), isSignedIntType(pTy), "pat.cast");
        } else {
                lhs = builder->CreateIntCast(lhs, rhs->getType(), isSignedIntType(currentMatchType), "pat.cast");
        }
    }
    lastTypeInfo = makeBuiltinTypeInfo("bool");
    lastValue = (lhs && rhs) ? builder->CreateICmpEQ(lhs, rhs, "pat.path.eq") : llvm::ConstantInt::get(getBoolType(), 0, false);
}

void CodeGen::visit(MatchArmASTNode& node) {
    if (!requireInsertBlock(node.span, "visit(MatchArmASTNode)")) return;
    pushScope();

    llvm::Value* condVal = llvm::ConstantInt::get(getBoolType(), 1, false);
    if (node.pattern) {
        TypeInfo patTy;
        llvm::Value* pv = generateExpression(node.pattern.get(), &patTy);
        pv = requireValue(pv, patTy, node.pattern ? node.pattern->span : node.span);
        condVal = castValueToType(pv, patTy, makeBuiltinTypeInfo("bool"), node.span);
    }

    llvm::BasicBlock* bodyBB = llvm::BasicBlock::Create(context, "match.arm.body", currentFunction);
    llvm::BasicBlock* skipBB = llvm::BasicBlock::Create(context, "match.arm.skip", currentFunction);
    auto* cc = llvm::dyn_cast<llvm::ConstantInt>(condVal);
    if (cc && cc->isOne()) builder->CreateBr(bodyBB);
    else builder->CreateCondBr(condVal, bodyBB, skipBB);

    builder->SetInsertPoint(bodyBB);
    

    builder->SetInsertPoint(bodyBB);
    llvm::Value* armVal = nullptr;
    TypeInfo armTy = makeBuiltinTypeInfo("void");
    bool armHasValue = false;

    if (node.hasBlockBody) {
        for (size_t i = 0; i < node.bodyStatements.size(); ++i) {
            const auto& stmt = node.bodyStatements[i];
            if (!stmt) continue;
            if (builder->GetInsertBlock() && blockHasTerminator(builder->GetInsertBlock())) break;
            if (i + 1 == node.bodyStatements.size()) {
                lastValue = nullptr;
                lastTypeInfo = makeBuiltinTypeInfo("void");
            }
            generateStatement(stmt.get());
        }
        if (lastValue && lastTypeInfo.kind != TypeInfo::Kind::Void) {
            armVal = lastValue;
            armTy = lastTypeInfo;
            armHasValue = true;
        }
    } else if (node.bodyExpr) {
        armVal = generateExpression(node.bodyExpr.get(), &armTy, nullptr, nullptr, activeExpectedType);
        if (armVal && armTy.kind != TypeInfo::Kind::Void) {
            armHasValue = true;
        }
    }

    if (currentMatchResults && armHasValue && builder->GetInsertBlock() && !blockHasTerminator(builder->GetInsertBlock())) {
        currentMatchResults->push_back(MatchArmResult{builder->GetInsertBlock(), armVal, armTy});
    }

    if (currentMatchDoneBB) {
        emitBranchIfNotTerminated(currentMatchDoneBB);
    }

    builder->SetInsertPoint(skipBB);
    popScope();
    lastTypeInfo = makeBuiltinTypeInfo("void");
    lastValue = nullptr;
}

void CodeGen::visit(MatchASTNode& node) {
    if (!requireInsertBlock(node.span, "visit(MatchASTNode)")) return;

    TypeInfo scrTy;
    llvm::Value* scrVal = generateExpression(node.scrutinee.get(), &scrTy);
    scrVal = requireValue(scrVal, scrTy, node.scrutinee ? node.scrutinee->span : node.span);

    const TypeInfo savedMatchTy = currentMatchType;
    llvm::Value* savedMatchVal = currentMatchValue;
    const bool savedMatchStr = currentMatchIsString;
    llvm::BasicBlock* savedMatchDone = currentMatchDoneBB;

    currentMatchType = scrTy;
    currentMatchValue = scrVal;
    currentMatchIsString = scrTy.isStringType();
    llvm::BasicBlock* doneBB = llvm::BasicBlock::Create(context, "match.done", currentFunction);
    currentMatchDoneBB = doneBB;

    std::vector<MatchArmResult> armResults;
    auto* savedMatchResults = currentMatchResults;
    currentMatchResults = &armResults;


    for (const auto& arm : node.arms) {
        if (!arm) continue;
        if (!builder->GetInsertBlock() || blockHasTerminator(builder->GetInsertBlock())) break;
        generateStatement(arm.get());
    }

    if (builder->GetInsertBlock() && !blockHasTerminator(builder->GetInsertBlock())) {
        llvm::BasicBlock* fallthroughBB = builder->GetInsertBlock();
        if (llvm::pred_empty(fallthroughBB) || !isBlockReachable(fallthroughBB)) {
            builder->CreateUnreachable();
        } else if ((scrTy.kind == TypeInfo::Kind::Enum && !scrTy.isPointer() && !scrTy.isArray) || !armResults.empty()) {
            emitRuntimePanicTrap("non-exhaustive match", "match.nonexhaustive");
        } else {
            builder->CreateBr(doneBB);
        }
    }

    currentMatchType = savedMatchTy;
    currentMatchValue = savedMatchVal;
    currentMatchIsString = savedMatchStr;
    currentMatchDoneBB = savedMatchDone;
    currentMatchResults = savedMatchResults;

    builder->SetInsertPoint(doneBB);
    if (llvm::pred_empty(doneBB) || !isBlockReachable(doneBB)) {
        builder->CreateUnreachable();
        lastTypeInfo = makeBuiltinTypeInfo("void");
        lastValue = nullptr;
    } else if (!armResults.empty()) {
        TypeInfo resTy = (activeExpectedType && activeExpectedType->kind != TypeInfo::Kind::Void)
            ? *activeExpectedType
            : armResults.front().type;
        llvm::Type* resLLVM = resolveLLVMType(resTy);
        if (resLLVM && !resLLVM->isVoidTy()) {
            llvm::PHINode* phi = builder->CreatePHI(resLLVM, static_cast<unsigned>(armResults.size()), "match.val");
            for (const auto& ar : armResults) {
                llvm::Value* v = ar.value;
                if (v->getType() != resLLVM && ar.block && ar.block->getTerminator()) {
                    llvm::IRBuilder<>::InsertPointGuard guard(*builder);
                    builder->SetInsertPoint(ar.block->getTerminator());
                    v = castValueToType(v, ar.type, resTy, node.span);
                }
                phi->addIncoming(v, ar.block);
            }
            lastTypeInfo = resTy;
            lastValue = phi;
            lastValueIsPointer = resTy.isPointer() || resTy.isStringType();
            lastValueIsLValue = false;
            lastValueIsMutable = false;
        } else {
            lastTypeInfo = makeBuiltinTypeInfo("void");
            lastValue = nullptr;
        }
    } else {
        lastTypeInfo = makeBuiltinTypeInfo("void");
        lastValue = nullptr;
    }
}


void CodeGen::visit(IfASTNode& node) {
    if (!requireInsertBlock(node.span, "visit(IfASTNode)")) return;

    TypeInfo condTy;
    llvm::Value* condVal = generateExpression(node.condition.get(), &condTy);
    condVal = requireValue(condVal, condTy, node.condition ? node.condition->span : node.span);
    llvm::Value* condBool = castValueToType(condVal, condTy, makeBuiltinTypeInfo("bool"), node.condition ? node.condition->span : node.span);

    llvm::BasicBlock* thenBB = llvm::BasicBlock::Create(context, "if.then", currentFunction);
    llvm::BasicBlock* elseBB = !node.elseStatements.empty() ? llvm::BasicBlock::Create(context, "if.else", currentFunction) : nullptr;
    llvm::BasicBlock* mergeBB = llvm::BasicBlock::Create(context, "if.end", currentFunction);

    builder->CreateCondBr(condBool, thenBB, elseBB ? elseBB : mergeBB);

    builder->SetInsertPoint(thenBB);
    pushScope();
    for (const auto& stmt : node.statements) {
        if (!stmt) continue;
        if (builder->GetInsertBlock() && blockHasTerminator(builder->GetInsertBlock())) break;
        generateStatement(stmt.get());
    }
    popScope();
    emitBranchIfNotTerminated(mergeBB);

    if (elseBB) {
        builder->SetInsertPoint(elseBB);
        pushScope();
        for (const auto& stmt : node.elseStatements) {
            if (!stmt) continue;
            if (builder->GetInsertBlock() && blockHasTerminator(builder->GetInsertBlock())) break;
            generateStatement(stmt.get());
        }
        popScope();
        emitBranchIfNotTerminated(mergeBB);
    }

    builder->SetInsertPoint(mergeBB);
    if (!isBlockReachable(mergeBB)) {
        builder->CreateUnreachable();
    }
}

void CodeGen::visit(WhileASTNode& node) {
    if (!requireInsertBlock(node.span, "visit(WhileASTNode)")) return;

    llvm::BasicBlock* condBB = llvm::BasicBlock::Create(context, "while.cond", currentFunction);
    llvm::BasicBlock* bodyBB = llvm::BasicBlock::Create(context, "while.body", currentFunction);
    llvm::BasicBlock* exitBB = llvm::BasicBlock::Create(context, "while.exit", currentFunction);

    builder->CreateBr(condBB);
    builder->SetInsertPoint(condBB);

    TypeInfo condTy;
    llvm::Value* condVal = generateExpression(node.condition.get(), &condTy);
    condVal = requireValue(condVal, condTy, node.condition ? node.condition->span : node.span);
    llvm::Value* condBool = castValueToType(condVal, condTy, makeBuiltinTypeInfo("bool"), node.condition ? node.condition->span : node.span);
    builder->CreateCondBr(condBool, bodyBB, exitBB);

    loopStack.push_back(LoopContext{condBB, exitBB});
    builder->SetInsertPoint(bodyBB);
    pushScope();
    for (const auto& stmt : node.statements) {
        if (!stmt) continue;
        if (builder->GetInsertBlock() && blockHasTerminator(builder->GetInsertBlock())) break;
        generateStatement(stmt.get());
    }
    popScope();
    emitBranchIfNotTerminated(condBB);
    loopStack.pop_back();

    builder->SetInsertPoint(exitBB);
    if (!isBlockReachable(exitBB)) {
        builder->CreateUnreachable();
    }
}

void CodeGen::visit(ForASTNode& node) {
    if (!requireInsertBlock(node.span, "visit(ForASTNode)")) return;

    pushScope();

    if (node.initialization) {
        generateStatement(node.initialization.get());
    }

    llvm::BasicBlock* condBB = llvm::BasicBlock::Create(context, "for.cond", currentFunction);
    llvm::BasicBlock* bodyBB = llvm::BasicBlock::Create(context, "for.body", currentFunction);
    llvm::BasicBlock* stepBB = llvm::BasicBlock::Create(context, "for.step", currentFunction);
    llvm::BasicBlock* exitBB = llvm::BasicBlock::Create(context, "for.exit", currentFunction);

    emitBranchIfNotTerminated(condBB);
    builder->SetInsertPoint(condBB);

    if (node.condition) {
        TypeInfo condTy;
        llvm::Value* condVal = generateExpression(node.condition.get(), &condTy);
        condVal = requireValue(condVal, condTy, node.condition ? node.condition->span : node.span);
        llvm::Value* condBool = castValueToType(condVal, condTy, makeBuiltinTypeInfo("bool"), node.condition ? node.condition->span : node.span);
        builder->CreateCondBr(condBool, bodyBB, exitBB);
    } else {
        builder->CreateBr(bodyBB);
    }

    loopStack.push_back(LoopContext{stepBB, exitBB});
    builder->SetInsertPoint(bodyBB);
    pushScope();
    for (const auto& stmt : node.statements) {
        if (!stmt) continue;
        if (builder->GetInsertBlock() && blockHasTerminator(builder->GetInsertBlock())) break;
        generateStatement(stmt.get());
    }
    popScope();
    emitBranchIfNotTerminated(stepBB);

    builder->SetInsertPoint(stepBB);
    if (node.update) {
        generateStatement(node.update.get());
    }
    emitBranchIfNotTerminated(condBB);
    loopStack.pop_back();

    builder->SetInsertPoint(exitBB);
    if (!isBlockReachable(exitBB)) {
        builder->CreateUnreachable();
    }

    popScope();
}

void CodeGen::visit(UnsafeBlockASTNode& node) {
 if (!requireInsertBlock(node.span, "visit(UnsafeBlockASTNode)")) return;
 pushScope();
 for (auto& s : node.statements) if (s) s->accept(*this);
 popScope();
}

void CodeGen::visit(LoopASTNode& node) {
    if (!requireInsertBlock(node.span, "visit(LoopASTNode)")) return;

    llvm::BasicBlock* bodyBB = llvm::BasicBlock::Create(context, "loop.body", currentFunction);
    llvm::BasicBlock* exitBB = llvm::BasicBlock::Create(context, "loop.exit", currentFunction);

    builder->CreateBr(bodyBB);
    loopStack.push_back(LoopContext{bodyBB, exitBB});

    builder->SetInsertPoint(bodyBB);
    pushScope();
    for (const auto& stmt : node.statements) {
        if (!stmt) continue;
        if (builder->GetInsertBlock() && blockHasTerminator(builder->GetInsertBlock())) break;
        generateStatement(stmt.get());
    }
    popScope();
    emitBranchIfNotTerminated(bodyBB);
    loopStack.pop_back();

    builder->SetInsertPoint(exitBB);
    if (!isBlockReachable(exitBB)) {
        builder->CreateUnreachable();
    }
}

void CodeGen::visit(BreakASTNode& node) {
    if (!requireInsertBlock(node.span, "visit(BreakASTNode)")) return;
    if (loopStack.empty()) {
        reportErrorAt("C014", "'break' statement outside of any loop", node.span);
        return;
    }
    if (!scopes.empty() && scopes.size() > 1) {
        for (const auto& kv : scopes.back()) {
            const VarBinding& b = kv.second;
            if (!b.isStackLocal || b.isStatic || b.isExtern) continue;
            if (b.typeInfo.isPointer()) continue;
            if (!b.typeInfo.isListType() && b.typeInfo.kind != TypeInfo::Kind::Struct) continue;
            if (!b.pointer || !b.pointer->getType()->isPointerTy()) continue;
            std::unordered_set<std::string> visiting;
            emitRecursiveDropValue(b.pointer, b.typeInfo, visiting, "loopdrop");
        }
    }
    builder->CreateBr(loopStack.back().breakBlock);
    llvm::BasicBlock* deadBB = llvm::BasicBlock::Create(context, "break.dead", currentFunction);
    builder->SetInsertPoint(deadBB);
}

void CodeGen::visit(ContinueASTNode& node) {
    if (!requireInsertBlock(node.span, "visit(ContinueASTNode)")) return;
    if (loopStack.empty()) {
        reportErrorAt("C014", "'continue' statement outside of any loop", node.span);
        return;
    }
    if (!scopes.empty() && scopes.size() > 1) {
        for (const auto& kv : scopes.back()) {
            const VarBinding& b = kv.second;
            if (!b.isStackLocal || b.isStatic || b.isExtern) continue;
            if (b.typeInfo.isPointer()) continue;
            if (!b.typeInfo.isListType() && b.typeInfo.kind != TypeInfo::Kind::Struct) continue;
            if (!b.pointer || !b.pointer->getType()->isPointerTy()) continue;
            std::unordered_set<std::string> visiting;
            emitRecursiveDropValue(b.pointer, b.typeInfo, visiting, "loopdrop");
        }
    }
    builder->CreateBr(loopStack.back().continueBlock);
    llvm::BasicBlock* deadBB = llvm::BasicBlock::Create(context, "continue.dead", currentFunction);
    builder->SetInsertPoint(deadBB);
}

void CodeGen::visit(ParameterASTNode& node) {
    (void)node;
}

void CodeGen::visit(FunctionASTNode& node) {
    const std::string sym = node.isExtern ? node.name : mangleSymbolName(node.name);
    TypeInfo retTy = resolveTypeSpec(node.returnTypeSpec, node.returnType, node.span);
    std::vector<TypeInfo> pTypes;
    std::vector<std::string> pNames;
    for (const auto& p : node.parameters) {
        if (!p) continue;
        TypeInfo pt = resolveTypeSpec(p->typeSpec, p->type, p->span);
        if (!pt.isPointer()) pt.isMutable = p->isMutable || p->typeSpec.isMutable;
        pTypes.push_back(pt);
        pNames.push_back(p->name);
    }
    declareFunctionPrototype(sym, retTy, pTypes, pNames, false, node.isExtern, false, node.span);
    if (!node.isExtern) {
        emitFunctionBody(node, sym, retTy, pTypes, false, nullptr);
    }
}

void CodeGen::visit(TraitDeclASTNode& node) { (void)node; }

void CodeGen::visit(ImplBlockASTNode& node) {
    registerImplMethods(node, true);
}

void CodeGen::visit(VariableDeclarationASTNode& node) {
    if (scopes.size() <= 1 || node.isStatic) {
        declareTopLevelVariable(node);
        return;
    }
    if (!requireInsertBlock(node.span, "visit(VariableDeclarationASTNode)")) return;

    const bool hasExplicitType = !node.type.empty() || !node.typeSpec.name.empty() ||
                                 node.typeSpec.isFunctionType || node.typeSpec.elementType != nullptr ||
                                 node.typeSpec.pointerDepth > 0;
    TypeInfo varTy;
    if (hasExplicitType) {
        varTy = resolveTypeSpec(node.typeSpec, node.type, node.span);
    } else if (node.value) {
        TypeInfo hint = makeBuiltinTypeInfo("i64");
        varTy = typeOfExprNoEmit(node.value.get());
        if (varTy.kind == TypeInfo::Kind::Void && varTy.pointerDepth == 0 && !varTy.isArray) {
            varTy = hint;
        }
    } else {
        varTy = makeBuiltinTypeInfo("i64");
    }

    if (!varTy.isPointer()) {
        varTy.isMutable = node.isMutable || node.typeSpec.isMutable;
    }
    if (!varTy.isPointer() && !varTy.isArray &&
        (varTy.kind == TypeInfo::Kind::Struct || varTy.kind == TypeInfo::Kind::Union)) {
        finalizeStructOrUnionBody(varTy.name, node.span);
    }
    if (varTy.isArray && varTy.pointerDepth == 0) {
        validateArrayAllocationSize(varTy, true, node.span);
    }

    llvm::Type* llvmTy = resolveLLVMType(varTy);
    if (!llvmTy || llvmTy->isVoidTy()) {
        varTy = makeBuiltinTypeInfo("i64");
        llvmTy = getInt64Type();
    }

    llvm::Value* allocaPtr = createEntryAlloca(currentFunction, llvmTy, node.name);

    if (node.value) {
        TypeInfo rhsTy;
        llvm::Value* rhsVal = generateExpression(node.value.get(), &rhsTy, nullptr, nullptr, &varTy);
        rhsVal = requireValue(rhsVal, rhsTy, node.value ? node.value->span : node.span);

        if (varTy.isArray && varTy.pointerDepth == 0) {
            emitArrayCopy(allocaPtr, rhsVal, varTy, &rhsTy, node.span);
        } else {
            if (varTy.isPointer() && dynamic_cast<StringASTNode*>(node.value.get())) {
                reportErrorAt("C002", "Cannot initialize pointer variable '" + node.name + "' with string literal", node.span);
            }
            if (varTy.isPointer() && canEscapedLocalPointer(rhsVal, rhsTy)) {
                reportWarningAt("W006", "Storing local stack address into pointer '" + node.name + "'", node.span);
                localPointerHolders.insert(allocaPtr->stripPointerCasts());
            }
            consumeTempString(rhsVal);
            llvm::Value* coerced = castValueToType(rhsVal, rhsTy, varTy, node.span);
            consumeTempString(coerced);
            builder->CreateStore(coerced, allocaPtr);
            if (!varTy.isPointer() && (varTy.isListType() || varTy.kind == TypeInfo::Kind::Struct)) {
                if (auto* srcVar = dynamic_cast<VariableASTNode*>(node.value.get())) {
                    if (VarBinding* srcB = lookupVariable(srcVar->name)) {
                        if (srcB->pointer && !srcB->typeInfo.isPointer()) {
                            std::unordered_set<std::string> visiting;
                            emitMoveZeroValue(srcB->pointer, srcB->typeInfo, visiting);
                        }
                    }
                }
                if (auto* srcFld = dynamic_cast<FieldAccessASTNode*>(node.value.get())) {
                    if (!varTy.isPointer() && (varTy.isListType() || varTy.kind == TypeInfo::Kind::Struct)) {
                        if (auto* baseV = dynamic_cast<VariableASTNode*>(srcFld->object.get())) {
                            if (auto* baseB = lookupVariable(baseV->name)) {
                                if (baseB->pointer && !baseB->typeInfo.isPointer() && baseB->typeInfo.kind == TypeInfo::Kind::Struct) {
                                    auto sit = structLayouts.find(baseB->typeInfo.name);
                                    if (sit != structLayouts.end()) {
                                        const auto& sl = sit->second;
                                        for (size_t fi = 0; fi < sl.fieldNames.size() && fi < sl.fieldTypes.size(); ++fi) {
                                            if (sl.fieldNames[fi] == srcFld->field) {
                                                llvm::Value* fp = builder->CreateStructGEP(sl.llvmStructType, baseB->pointer, fi, "move.zero.pf");
                                                std::unordered_set<std::string> zv;
                                                emitMoveZeroValue(fp, sl.fieldTypes[fi], zv);
                                                break;
                                            }
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
            }
            if (false)
                if (auto* srcVar = dynamic_cast<VariableASTNode*>(node.value.get())) {
                    if (VarBinding* srcB = lookupVariable(srcVar->name)) {
                        if (srcB->pointer && srcB->typeInfo.isListType() && !srcB->typeInfo.isPointer()) {
                            llvm::StructType* listStructTy = llvm::StructType::get(
                                context, {getPtrType(), getInt64Type(), getInt64Type()}
                            );
                            llvm::Value* dPtr = builder->CreateStructGEP(listStructTy, srcB->pointer, 0, "move.zero.data");
                            llvm::Value* lPtr = builder->CreateStructGEP(listStructTy, srcB->pointer, 1, "move.zero.len");
                            llvm::Value* cPtr = builder->CreateStructGEP(listStructTy, srcB->pointer, 2, "move.zero.cap");
                            builder->CreateStore(llvm::ConstantPointerNull::get(getPtrType()), dPtr);
                            builder->CreateStore(llvm::ConstantInt::get(getInt64Type(), 0), lPtr);
                            builder->CreateStore(llvm::ConstantInt::get(getInt64Type(), 0), cPtr);
                        }
                    }
                }
            }
        
    } else {
        if (varTy.isArray && varTy.pointerDepth == 0) {
            emitZeroArray(allocaPtr, varTy, node.span);
        } else if (varTy.kind == TypeInfo::Kind::Struct || varTy.kind == TypeInfo::Kind::Union) {
            emitAggregateZero(allocaPtr, llvmTy, node.span);
        } else {
            builder->CreateStore(getDefaultZeroConstant(varTy), allocaPtr);
        }
    }

    VarBinding vb;
    vb.pointer = allocaPtr;
    vb.llvmType = llvmTy;
    vb.typeInfo = varTy;
    vb.isMutable = node.isMutable || node.typeSpec.isMutable;
    vb.isConst = !vb.isMutable;
    vb.isString = varTy.isStringType();
    vb.isStackLocal = true;
    vb.declLine = node.span.isValid() ? node.span.start.line : 1u;
    vb.declColumn = node.span.isValid() ? node.span.start.column : 1u;
    vb.declLength = node.name.empty() ? 1u : static_cast<uint32_t>(CodeGenDiag::utf8CodepointCount(node.name));
    declareVariable(node.name, vb);
    emitVariableDebugInfo(scopes.back()[node.name], node.name, vb.declLine, vb.declColumn, false, 1);
}

void CodeGen::visit(ReturnASTNode& node) {
    if (!requireInsertBlock(node.span, "visit(ReturnASTNode)")) return;
 auto emitDropsBeforeReturn = [&](const std::string& skipVar) {
        if (!currentFunction || !builder || !builder->GetInsertBlock() ||
            builder->GetInsertBlock()->getTerminator()) {
            return;
        }
        llvm::StructType* listStructTy = llvm::StructType::get(
            context, {getPtrType(), getInt64Type(), getInt64Type()}
        );
        llvm::FunctionCallee freeFn = module->getOrInsertFunction(
            "free", llvm::FunctionType::get(getVoidType(), {getPtrType()}, false)
        );
        for (int si = static_cast<int>(scopes.size()) - 1; si >= 1; --si) {
            for (const auto& kv : scopes[si]) {
                if (!skipVar.empty() && kv.first == skipVar) continue;
                const VarBinding& b = kv.second;
                if (!b.isStackLocal || b.isStatic || b.isExtern) continue;
                if (b.typeInfo.isPointer()) continue;
                if (!b.typeInfo.isListType() && b.typeInfo.kind != TypeInfo::Kind::Struct) continue;
                if (!b.pointer || !b.pointer->getType()->isPointerTy()) continue;
                std::unordered_set<std::string> visiting;
                emitRecursiveDropValue(b.pointer, b.typeInfo, visiting, "retdrop");
                continue;
                llvm::Value* dPtr = builder->CreateStructGEP(listStructTy, b.pointer, 0, "retdrop.data.ptr");
                llvm::Value* lPtr = builder->CreateStructGEP(listStructTy, b.pointer, 1, "retdrop.len.ptr");
                llvm::Value* cPtr = builder->CreateStructGEP(listStructTy, b.pointer, 2, "retdrop.cap.ptr");
                llvm::Value* dataPtr = builder->CreateLoad(getPtrType(), dPtr, "retdrop.data");
                llvm::Value* isNull = builder->CreateIsNull(dataPtr, "retdrop.isnull");
                llvm::BasicBlock* freeBB = llvm::BasicBlock::Create(context, "retdrop.free", currentFunction);
                llvm::BasicBlock* doneBB = llvm::BasicBlock::Create(context, "retdrop.done", currentFunction);
                builder->CreateCondBr(isNull, doneBB, freeBB);
                builder->SetInsertPoint(freeBB);
                builder->CreateCall(freeFn, {dataPtr});
                builder->CreateStore(llvm::ConstantPointerNull::get(getPtrType()), dPtr);
                builder->CreateStore(llvm::ConstantInt::get(getInt64Type(), 0), lPtr);
                builder->CreateStore(llvm::ConstantInt::get(getInt64Type(), 0), cPtr);
                builder->CreateBr(doneBB);
                builder->SetInsertPoint(doneBB);
            }
        }
    };

     auto setDeadAfterReturn = [&]() {
        if (currentFunction) {
            llvm::BasicBlock* deadBB = llvm::BasicBlock::Create(context, "ret.dead", currentFunction);
            builder->SetInsertPoint(deadBB);
        }
    };

    if (currentFunctionIsVoid) {
        if (node.value) {
            reportErrorAt("C005", "Returning a value from a void function", node.span);
            generateExpression(node.value.get());
        }
        llvm::Type* rt = currentFunction ? currentFunction->getReturnType() : nullptr;
        emitDropsBeforeReturn("");
 if (rt && rt->isIntegerTy()) builder->CreateRet(llvm::ConstantInt::get(rt, 0));
        else builder->CreateRetVoid();
        setDeadAfterReturn();
        return;
    }

    if (!node.value) {
        reportErrorAt("C005", "Non-void function must return a value", node.span);
        builder->CreateRet(getDefaultZeroConstant(currentFunctionReturnType));
        setDeadAfterReturn();
        return;
    }

    TypeInfo retValTy;
    llvm::Value* retVal = generateExpression(node.value.get(), &retValTy, nullptr, nullptr, &currentFunctionReturnType);
    retVal = requireValue(retVal, retValTy, node.value ? node.value->span : node.span);

    if (currentFunctionReturnType.isArray && currentFunctionReturnType.pointerDepth == 0) {
        llvm::Type* expectedArrLLVM = resolveLLVMType(currentFunctionReturnType);
        TypeInfo nestedSrcTy = realArrayType(retVal, retValTy);
        areArrayTypesCompatible(currentFunctionReturnType, nestedSrcTy, node.span);

        if (retVal && retVal->getType() == expectedArrLLVM) {
            builder->CreateRet(retVal);
            setDeadAfterReturn();
            return;
        }
        if (retVal && retVal->getType()->isPointerTy()) {
            emitNullCheck(retVal, node.span);
            llvm::Type* srcArrLLVM = resolveLLVMType(nestedSrcTy);
            llvm::Type* loadTy = (srcArrLLVM && srcArrLLVM->isArrayTy()) ? srcArrLLVM : expectedArrLLVM;
            const llvm::DataLayout& dl = module->getDataLayout();
            if (dl.getTypeAllocSize(loadTy) >= dl.getTypeAllocSize(expectedArrLLVM)) {
                if (loadTy == expectedArrLLVM) {
                    llvm::Value* loadedArr = builder->CreateLoad(expectedArrLLVM, retVal, "ret.arr.load");
                    builder->CreateRet(loadedArr);
                    setDeadAfterReturn();
                    return;
                }
                llvm::Value* tmpArr = createEntryAlloca(currentFunction, expectedArrLLVM, "ret.nested.arr.tmp");
                emitAggregateZero(tmpArr, expectedArrLLVM, node.span);
                emitAggregateCopy(tmpArr, retVal, expectedArrLLVM, node.span);
                builder->CreateRet(builder->CreateLoad(expectedArrLLVM, tmpArr, "ret.nested.arr.load"));
                setDeadAfterReturn();
                return;
            }
            reportErrorAt("C011", "Returned array source is smaller than expected return array type", node.span);
            builder->CreateRet(getDefaultZeroConstant(currentFunctionReturnType));
            setDeadAfterReturn();
            return;
        }
        builder->CreateRet(castValueToType(retVal, nestedSrcTy, currentFunctionReturnType, node.span));
        setDeadAfterReturn();
        return;
    }

    consumeTempString(retVal);
    llvm::Value* coerced = castValueToType(retVal, retValTy, currentFunctionReturnType, node.span);
    consumeTempString(coerced);

    bool escapesLocalPtr = false;
    if (currentFunctionReturnType.isPointer() || retValTy.isPointer()) {
        if (canEscapedLocalPointer(retVal, retValTy) || canEscapedLocalPointer(coerced, currentFunctionReturnType)) {
            escapesLocalPtr = true;
        }
    }
    if (!escapesLocalPtr) {
        if (auto* retVar = dynamic_cast<VariableASTNode*>(node.value.get())) {
            if (VarBinding* b = lookupVariable(retVar->name)) {
                if (b->pointer && localPointerHolders.count(b->pointer->stripPointerCasts()) != 0) {
                    escapesLocalPtr = true;
                }
            }
        }
    }
    if (escapesLocalPtr) {
        reportErrorAt("C010", "Cannot return pointer to local stack variable", node.span);
    }

    std::string retSkip;
 if (auto* rv = dynamic_cast<VariableASTNode*>(node.value.get())) retSkip = rv->name;
 emitDropsBeforeReturn(retSkip);
 builder->CreateRet(coerced);
    setDeadAfterReturn();
}

void CodeGen::dumpIR() const {
    if (module) {
        module->print(llvm::outs(), nullptr);
    }
}

bool CodeGen::emitIRToFile(const std::string& filename) {
    if (!verifyModuleWithDiagnostics("emitIRToFile")) {
        return false;
    }
    std::error_code ec;
    llvm::raw_fd_ostream out(filename, ec, llvm::sys::fs::OF_None);
    if (ec) {
        reportErrorAt("C000", "Failed to open IR output file '" + filename + "': " + ec.message(), Span{});
        return false;
    }
    module->print(out, nullptr);
    out.flush();
    return !out.has_error();
}

bool CodeGen::emitObjectToFile(const std::string& filename, const std::string& cpuName) {
    if (!targetMachine) {
        configureTarget(!cpuName.empty() ? cpuName : configuredCPU);
    } else if (!cpuName.empty() && cpuName != configuredCPU) {
        reportWarningAt("W002", "TargetMachine already initialized with CPU '" + configuredCPU + "'; ignoring '" + cpuName + "'", Span{});
    }
    if (!targetMachine) {
        reportErrorAt("C000", "Cannot emit object file: TargetMachine is not initialized", Span{});
        return false;
    }
    if (!verifyModuleWithDiagnostics("emitObjectToFile")) {
        return false;
    }

    std::error_code ec;
    llvm::raw_fd_ostream dest(filename, ec, llvm::sys::fs::OF_None);
    if (ec) {
        reportErrorAt("C000", "Failed to open object file '" + filename + "': " + ec.message(), Span{});
        return false;
    }

    llvm::legacy::PassManager pass;
    if (targetMachine->addPassesToEmitFile(pass, dest, nullptr, llvm::CodeGenFileType::ObjectFile)) {
        reportErrorAt("C000", "TargetMachine does not support emitting ObjectFile for this target", Span{});
        return false;
    }
    pass.run(*module);
    dest.flush();
    return !dest.has_error();
}

bool CodeGen::runOptimizationPipeline(unsigned optLevel) {
    if (!module || hasErrors()) {
        return false;
    }
    if (optLevel > 3) optLevel = 3;

    llvm::OptimizationLevel llOpt = llvm::OptimizationLevel::O0;
    if (optLevel == 1) llOpt = llvm::OptimizationLevel::O1;
    else if (optLevel == 2) llOpt = llvm::OptimizationLevel::O2;
    else if (optLevel == 3) llOpt = llvm::OptimizationLevel::O3;

    llvm::PassBuilder pb(targetMachine.get());
    llvm::LoopAnalysisManager lam;
    llvm::FunctionAnalysisManager fam;
    llvm::CGSCCAnalysisManager cgam;
    llvm::ModuleAnalysisManager mam;

    pb.registerModuleAnalyses(mam);
    pb.registerCGSCCAnalyses(cgam);
    pb.registerFunctionAnalyses(fam);
    pb.registerLoopAnalyses(lam);
    pb.crossRegisterProxies(lam, fam, cgam, mam);

    llvm::ModulePassManager mpm = pb.buildPerModuleDefaultPipeline(llOpt);
    mpm.run(*module, mam);
    return verifyModuleWithDiagnostics("runOptimizationPipeline");
}