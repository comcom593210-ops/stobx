#include "SemanticAnalyzer.h"

#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <limits>
#include <utility>

namespace stobx {

namespace {

bool parseIntLiteralValue(const std::string& raw, uint64_t& outMag, bool& outNegated) {
    outMag = 0;
    outNegated = false;
    std::string s;
    s.reserve(raw.size());
    for (char c : raw) {
        if (c != '_') {
            s.push_back(c);
        }
    }
    if (s.empty()) {
        return false;
    }
    std::size_t idx = 0;
    if (s[idx] == '-') {
        outNegated = true;
        ++idx;
    } else if (s[idx] == '+') {
        ++idx;
    }
    if (idx >= s.size()) {
        return false;
    }

    int base = 10;
    if (s[idx] == '0' && idx + 1 < s.size()) {
        const char p = static_cast<char>(std::tolower(static_cast<unsigned char>(s[idx + 1])));
        if (p == 'x') {
            base = 16;
            idx += 2;
        } else if (p == 'b') {
            base = 2;
            idx += 2;
        } else if (p == 'o') {
            base = 8;
            idx += 2;
        }
    }
    if (idx >= s.size()) {
        return false;
    }

    uint64_t val = 0;
    for (; idx < s.size(); ++idx) {
        const unsigned char uc = static_cast<unsigned char>(s[idx]);
        int digit = -1;
        if (std::isdigit(uc)) {
            digit = uc - '0';
        } else if (uc >= 'a' && uc <= 'f') {
            digit = 10 + (uc - 'a');
        } else if (uc >= 'A' && uc <= 'F') {
            digit = 10 + (uc - 'A');
        }
        if (digit < 0 || digit >= base) {
            return false;
        }
        const uint64_t ubase = static_cast<uint64_t>(base);
        const uint64_t udigit = static_cast<uint64_t>(digit);
        if (val > (std::numeric_limits<uint64_t>::max() - udigit) / ubase) {
            return false;
        }
        val = val * ubase + udigit;
    }

    outMag = val;
    return true;
}

bool parseFloatLiteralValue(const std::string& raw, double& outVal) {
    std::string cleaned;
    cleaned.reserve(raw.size());
    for (char c : raw) {
        if (c != '_') {
            cleaned.push_back(c);
        }
    }
    if (cleaned.empty()) {
        return false;
    }
    char* endPtr = nullptr;
    const double v = std::strtod(cleaned.c_str(), &endPtr);
    if (endPtr == cleaned.c_str() || *endPtr != '\0') {
        return false;
    }
    outVal = v;
    return true;
}

// Fix #13: Portable checked signed 64-bit arithmetic without compiler-specific builtins
bool checkedAddI64(int64_t a, int64_t b, int64_t& out) {
    if (b > 0 && a > std::numeric_limits<int64_t>::max() - b) return false;
    if (b < 0 && a < std::numeric_limits<int64_t>::min() - b) return false;
    out = a + b;
    return true;
}

bool checkedSubI64(int64_t a, int64_t b, int64_t& out) {
    if (b < 0 && a > std::numeric_limits<int64_t>::max() + b) return false;
    if (b > 0 && a < std::numeric_limits<int64_t>::min() + b) return false;
    out = a - b;
    return true;
}

bool checkedMulI64(int64_t a, int64_t b, int64_t& out) {
    if (a == 0 || b == 0) {
        out = 0;
        return true;
    }
    if (a == std::numeric_limits<int64_t>::min() && b == -1) return false;
    if (b == std::numeric_limits<int64_t>::min() && a == -1) return false;
    if (a > 0) {
        if (b > 0 && a > std::numeric_limits<int64_t>::max() / b) return false;
        if (b < 0 && b < std::numeric_limits<int64_t>::min() / a) return false;
    } else {
        if (b > 0 && a < std::numeric_limits<int64_t>::min() / b) return false;
        if (b < 0 && a < std::numeric_limits<int64_t>::max() / b) return false;
    }
    out = a * b;
    return true;
}

std::string stripMangledPrefixForDisplay(const std::string& sym) {
    const std::size_t pos = sym.rfind("__");
    if (pos != std::string::npos && pos + 2 < sym.size()) {
        return sym.substr(pos + 2);
    }
    return sym;
}

} // namespace

SemanticAnalyzer::SemanticAnalyzer() {
    resetState();
}

void SemanticAnalyzer::resetState() {
    currentSpan = Span{};
    recursionDepth = 0;
    currentModulePrefix.clear();
    importedAliases.clear();
    importedDirectSymbols.clear();
    scopes.clear();
    functions.clear();
    compositeTypes.clear();
    compositeAliases.clear();
    enums.clear();
    enumAliases.clear();
    typeAliases.clear();
    lastExprType = makeVoidType();
    lastExprIsLValue = false;
    lastExprIsMutable = false;
    currentFunctionReturnType = makeVoidType();
    inFunction = false;
    currentFunctionIsMain = false;
    loopDepth = 0;
    currentMatchType = makeVoidType();
    inMatch = false;
    diagnostics.clear();
    legacyErrors.clear();
}

bool SemanticAnalyzer::hasErrors() const {
    for (const auto& d : diagnostics) {
        if (d.severity == CodeGenSeverity::Error) {
            return true;
        }
    }
    return false;
}

bool SemanticAnalyzer::hasWarnings() const {
    for (const auto& d : diagnostics) {
        if (d.severity == CodeGenSeverity::Warning) {
            return true;
        }
    }
    return false;
}

void SemanticAnalyzer::recordDiagnostic(const CodeGenDiagnostic& diag) {
    CodeGenDiagnostic copy = diag;
    if (copy.filePath.empty()) {
        copy.filePath = currentFile;
    }
    if (copy.line == 0 || copy.column == 0) {
        if (currentSpan.isValid()) {
            if (copy.line == 0) copy.line = currentSpan.start.line > 0 ? currentSpan.start.line : 1;
            if (copy.column == 0) copy.column = currentSpan.start.column > 0 ? currentSpan.start.column : 1;
        
const uint32_t curLen = (currentSpan.isValid() && currentSpan.end.offset > currentSpan.start.offset)
    ? (currentSpan.end.offset - currentSpan.start.offset)
    : 0u;
if (copy.length == 0 && curLen > 0) copy.length = curLen;


        } else {
            if (copy.line == 0) copy.line = 1;
            if (copy.column == 0) copy.column = 1;
        }
    }
    CodeGenDiag::finalizeDefaults(copy, currentSource);
    diagnostics.push_back(std::move(copy));
    refreshLegacyErrors();
}

void SemanticAnalyzer::refreshLegacyErrors() {
    legacyErrors.clear();
    for (const auto& d : diagnostics) {
        if (d.severity == CodeGenSeverity::Error) {
            legacyErrors.push_back(
                d.filePath + ":" + std::to_string(d.line) + ":" + std::to_string(d.column) +
                ": [" + d.code + "] " + d.message
            );
        }
    }
}

void SemanticAnalyzer::pushScope() {
    scopes.emplace_back();
}

void SemanticAnalyzer::popScope() {
    if (!scopes.empty()) {
        scopes.pop_back();
    }
}

bool SemanticAnalyzer::declareSymbol(const std::string& name, SymbolInfo info, const Span& span, const std::string& globalKey) {
    if (scopes.empty()) {
        pushScope();
    }
    const std::string key = (scopes.size() == 1)
        ? (!globalKey.empty() ? globalKey : (!info.mangledName.empty() ? info.mangledName : name))
        : name;

    auto& top = scopes.back();
    if (top.count(key) != 0 && scopes.size() == 1) {
        recordDiagnostic(CodeGenDiag::makeStageDiagnostic(
            "C013",
            "semantic",
            "duplicate declaration of '" + name + "' in the same scope",
            currentFile,
            span.isValid() ? span.start.line : 1,
            span.isValid() ? span.start.column : 1,
            name.empty() ? 1 : static_cast<uint32_t>(CodeGenDiag::utf8CodepointCount(name)),
            CodeGenSeverity::Error,
            "rename one of the declarations",
            {},
            {},
            currentSource
        ));
        return false;
    }
    top.emplace(key, std::move(info));
    return true;
}

SemanticAnalyzer::SymbolInfo* SemanticAnalyzer::lookupSymbol(const std::string& name) {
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
            const std::string pref = mangleName(name);
            const auto foundPref = globalSc.find(pref);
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

std::string SemanticAnalyzer::mangleName(const std::string& baseName) const {
    if (baseName == "main" || currentModulePrefix.empty()) {
        return baseName;
    }
    const std::string pref = currentModulePrefix + "__";
    if (baseName.rfind(pref, 0) == 0) {
        return baseName;
    }
    return pref + baseName;
}

std::string SemanticAnalyzer::methodSymbolName(const std::string& ownerType, const std::string& methodName) const {
    if (ownerType.empty()) {
        return mangleName(methodName);
    }
    return ownerType + "__" + methodName;
}

std::vector<std::string> SemanticAnalyzer::buildPathCandidates(const std::vector<std::string>& path) const {
    std::vector<std::string> out;
    if (path.empty()) {
        return out;
    }
    std::string joined;
    for (size_t i = 0; i < path.size(); ++i) {
        if (i > 0) joined += "__";
        joined += path[i];
    }

    if (!currentModulePrefix.empty()) {
        const std::string prefJoined = currentModulePrefix + "__" + joined;
        out.push_back(prefJoined);
    }

    const auto aliasIt = importedAliases.find(path.front());
    if (aliasIt != importedAliases.end()) {
        std::string aliased = aliasIt->second;
        for (size_t i = 1; i < path.size(); ++i) {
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

const SemanticAnalyzer::FunctionSignature* SemanticAnalyzer::findFunctionSignature(
    const std::string& rawName,
    std::string* resolvedKey
) const {
    if (rawName.empty()) {
        return nullptr;
    }
    std::vector<std::string> cands;
    if (!currentModulePrefix.empty()) {
        cands.push_back(currentModulePrefix + "__" + rawName);
    }
    cands.push_back(rawName);
    for (const auto& c : cands) {
        const auto it = functions.find(c);
        if (it != functions.end()) {
            if (resolvedKey) *resolvedKey = it->first;
            return &it->second;
        }
    }
    return nullptr;
}

SemanticAnalyzer::StructInfo* SemanticAnalyzer::findCompositeInfo(const std::string& name) {
    if (name.empty()) return nullptr;
    if (!currentModulePrefix.empty()) {
        const std::string pref = mangleName(name);
        auto prefIt = compositeTypes.find(pref);
        if (prefIt != compositeTypes.end()) {
            return &prefIt->second;
        }
    }
    auto aliasIt = compositeAliases.find(name);
    if (aliasIt != compositeAliases.end()) {
        auto it = compositeTypes.find(aliasIt->second);
        if (it != compositeTypes.end()) {
            return &it->second;
        }
    }
    auto it = compositeTypes.find(name);
    if (it != compositeTypes.end()) {
        return &it->second;
    }
    return nullptr;
}

const SemanticAnalyzer::EnumInfo* SemanticAnalyzer::findEnumInfo(const std::string& name) const {
    if (name.empty()) return nullptr;
    if (!currentModulePrefix.empty()) {
        const std::string pref = mangleName(name);
        auto prefIt = enums.find(pref);
        if (prefIt != enums.end()) {
            return &prefIt->second;
        }
    }
    auto aliasIt = enumAliases.find(name);
    if (aliasIt != enumAliases.end()) {
        auto it = enums.find(aliasIt->second);
        if (it != enums.end()) {
            return &it->second;
        }
    }
    auto it = enums.find(name);
    if (it != enums.end()) {
        return &it->second;
    }
    return nullptr;
}

SemanticAnalyzer::TypeInfo SemanticAnalyzer::makeErrorType(const std::string& msg) const {
    TypeInfo t;
    t.kind = TypeInfo::Kind::Error;
    t.name = msg.empty() ? "<error>" : msg;
    return t;
}

SemanticAnalyzer::TypeInfo SemanticAnalyzer::makeVoidType() const {
    TypeInfo t;
    t.kind = TypeInfo::Kind::Void;
    t.name = "void";
    return t;
}

SemanticAnalyzer::TypeInfo SemanticAnalyzer::makeBoolType() const {
    TypeInfo t;
    t.kind = TypeInfo::Kind::Bool;
    t.name = "bool";
    t.bitWidth = 1;
    t.isSigned = false;
    return t;
}

SemanticAnalyzer::TypeInfo SemanticAnalyzer::makeCharType() const {
    TypeInfo t;
    t.kind = TypeInfo::Kind::Char;
    t.name = "char";
    t.bitWidth = 8;
    t.isSigned = false;
    return t;
}

SemanticAnalyzer::TypeInfo SemanticAnalyzer::makeStringType() const {
    TypeInfo t;
    t.kind = TypeInfo::Kind::String;
    t.name = "string";
    t.bitWidth = 64;
    t.isSigned = false;
    return t;
}

bool SemanticAnalyzer::isBuiltinTypeName(const std::string& typeName) const {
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

SemanticAnalyzer::TypeInfo SemanticAnalyzer::makeBuiltinType(const std::string& typeName) const {
    TypeInfo t;
    t.name = typeName;
    if (typeName.empty() || typeName == "void") {
        t.kind = TypeInfo::Kind::Void;
        t.name = "void";
    } else if (typeName == "bool" || typeName == "i1") {
        t.kind = TypeInfo::Kind::Bool;
        t.bitWidth = 1;
        t.isSigned = false;
    } else if (typeName == "u1") {
        t.kind = TypeInfo::Kind::UInt;
        t.bitWidth = 1;
        t.isSigned = false;
    } else if (typeName == "char") {
        t.kind = TypeInfo::Kind::Char;
        t.bitWidth = 8;
        t.isSigned = false;
    } else if (typeName == "string" || typeName == "str") {
        t.kind = TypeInfo::Kind::String;
        t.name = "string";
        t.bitWidth = 64;
        t.isSigned = false;
    } else if (typeName == "i8") {
        t.kind = TypeInfo::Kind::Int;
        t.bitWidth = 8;
        t.isSigned = true;
    } else if (typeName == "i16") {
        t.kind = TypeInfo::Kind::Int;
        t.bitWidth = 16;
        t.isSigned = true;
    } else if (typeName == "i32") {
        t.kind = TypeInfo::Kind::Int;
        t.bitWidth = 32;
        t.isSigned = true;
    } else if (typeName == "i64" || typeName == "isize") {
        t.kind = TypeInfo::Kind::Int;
        t.bitWidth = 64;
        t.isSigned = true;
    } else if (typeName == "u8") {
        t.kind = TypeInfo::Kind::UInt;
        t.bitWidth = 8;
        t.isSigned = false;
    } else if (typeName == "u16") {
        t.kind = TypeInfo::Kind::UInt;
        t.bitWidth = 16;
        t.isSigned = false;
    } else if (typeName == "u32") {
        t.kind = TypeInfo::Kind::UInt;
        t.bitWidth = 32;
        t.isSigned = false;
    } else if (typeName == "u64" || typeName == "usize") {
        t.kind = TypeInfo::Kind::UInt;
        t.bitWidth = 64;
        t.isSigned = false;
    } else if (typeName == "f32") {
        t.kind = TypeInfo::Kind::Float;
        t.bitWidth = 32;
        t.isSigned = true;
    } else if (typeName == "f64") {
        t.kind = TypeInfo::Kind::Float;
        t.bitWidth = 64;
        t.isSigned = true;
    } else {
        if (const auto* e = findEnumInfo(typeName)) {
            t.kind = TypeInfo::Kind::Enum;
            t.name = e->name;
            t.bitWidth = 32;
            t.isSigned = false;
        } else {
            t.kind = TypeInfo::Kind::Struct;
            t.name = typeName;
        }
    }
    return t;
}

TypeSpec SemanticAnalyzer::expandAliasSpec(const TypeSpec& spec, std::unordered_set<std::string>& visited, const Span& span) {
    if (spec.isFunctionType || spec.elementType) {
        return spec;
    }
    if (spec.name.empty()) {
        return spec;
    }

    std::string aliasKey;
    auto it = typeAliases.end();
    if (!currentModulePrefix.empty()) {
        const std::string pref = mangleName(spec.name);
        auto prefIt = typeAliases.find(pref);
        if (prefIt != typeAliases.end()) {
            aliasKey = pref;
            it = prefIt;
        }
    }
    if (it == typeAliases.end()) {
        aliasKey = spec.name;
        it = typeAliases.find(aliasKey);
    }
    if (it == typeAliases.end()) {
        return spec;
    }

    if (visited.count(aliasKey) != 0) {
        recordDiagnostic(CodeGenDiag::makeCyclicAlias(
            currentFile,
            spec.name,
            span.isValid() ? span.start.line : 1,
            span.isValid() ? span.start.column : 1,
            currentSource,
            spec.name.empty() ? 1 : static_cast<uint32_t>(CodeGenDiag::utf8CodepointCount(spec.name))
        ));
        TypeSpec errSpec;
        errSpec.name = "<error>";
        return errSpec;
    }

    visited.insert(aliasKey);
    TypeSpec expanded = expandAliasSpec(it->second, visited, span);
    visited.erase(aliasKey);

    expanded.pointerDepth += spec.pointerDepth;
    expanded.isMutable = expanded.isMutable || spec.isMutable;
    return expanded;
}

SemanticAnalyzer::TypeInfo SemanticAnalyzer::resolveTypeSpec(const TypeSpec& spec, const std::string& fallbackName, const Span& span) {
    std::unordered_set<std::string> visited;
    TypeSpec expanded = expandAliasSpec(spec, visited, span);
    if (expanded.name == "<error>") {
        return makeErrorType("cyclic type alias");
    }

    if (expanded.isFunctionType) {
        TypeInfo fnTy;
        fnTy.kind = TypeInfo::Kind::Function;
        fnTy.name = "fn";
        fnTy.bitWidth = 64;
        fnTy.pointerDepth = 1;
        fnTy.isMutable = expanded.isMutable;
        return fnTy;
    }

    if (expanded.elementType) {
        if (expanded.hasArraySize) {
            if (expanded.arraySize == 0 || expanded.arraySize > kMaxArrayElements) {
                recordDiagnostic(CodeGenDiag::makeStageDiagnostic(
                    "C011",
                    "semantic",
                    "invalid or excessively large array size: " + std::to_string(expanded.arraySize),
                    currentFile,
                    span.isValid() ? span.start.line : 1,
                    span.isValid() ? span.start.column : 1,
                    1,
                    CodeGenSeverity::Error,
                    "use a positive array size within supported limits",
                    {},
                    {},
                    currentSource
                ));
                return makeErrorType("invalid array size");
            }
        } else if (expanded.pointerDepth == 0) {
            recordDiagnostic(CodeGenDiag::makeStageDiagnostic(
                "C011",
                "semantic",
                "unsized array type '[T]' must be behind a pointer or have a fixed size",
                currentFile,
                span.isValid() ? span.start.line : 1,
                span.isValid() ? span.start.column : 1,
                1,
                CodeGenSeverity::Error,
                "specify `[T; N]` or `*[T]`",
                {},
                {},
                currentSource
            ));
            return makeErrorType("unsized array");
        }

        TypeInfo elem = resolveTypeSpec(*expanded.elementType, "i64", span);
        if (elem.isError()) {
            return makeErrorType();
        }
        TypeInfo arr;
        arr.kind = TypeInfo::Kind::Array;
        arr.name = elem.toString();
        arr.isArray = true;
        arr.hasArraySize = expanded.hasArraySize;
        arr.arraySize = expanded.arraySize;
        arr.isMutable = expanded.isMutable;
        arr.elementType = std::make_shared<TypeInfo>(std::move(elem));

        for (int i = 0; i < expanded.pointerDepth; ++i) {
            arr = arr.pointerTo(expanded.isMutable);
        }
        return arr;
    }

    const std::string chosen = !expanded.name.empty() ? expanded.name : fallbackName;
    if (chosen.empty()) {
        return makeVoidType();
    }
    if (auto gIt = activeGenericBindings.find(chosen); gIt != activeGenericBindings.end()) {
        TypeInfo bound = gIt->second;
        for (int i = 0; i < expanded.pointerDepth; ++i) {
            bound = bound.pointerTo(expanded.isMutable);
        }
        return bound;
    }
    if (chosen == "List") {
        TypeInfo elem = !expanded.genericArgs.empty()
            ? resolveTypeSpec(expanded.genericArgs[0], "i64", span)
            : makeBuiltinType("i64");
        if (elem.isError()) {
            return makeErrorType();
        }
        TypeInfo listTy;
        listTy.kind = TypeInfo::Kind::List;
        listTy.name = "List<" + elem.toString() + ">";
        listTy.isMutable = expanded.isMutable;
        listTy.elementType = std::make_shared<TypeInfo>(std::move(elem));
        for (int i = 0; i < expanded.pointerDepth; ++i) {
            listTy = listTy.pointerTo(expanded.isMutable);
        }
        return listTy;
    }
    
    TypeInfo base = makeBuiltinType(chosen);
    if (!isBuiltinTypeName(chosen)) {
        if (StructInfo* si = findCompositeInfo(chosen)) {
            base.kind = si->isUnion ? TypeInfo::Kind::Union : TypeInfo::Kind::Struct;
            base.name = si->name;
        } else if (const auto* ei = findEnumInfo(chosen)) {
            base.kind = TypeInfo::Kind::Enum;
            base.name = ei->name;
            base.bitWidth = 32;
            base.isSigned = false;
        } else if (expanded.pointerDepth == 0) {
            recordDiagnostic(CodeGenDiag::makeStageDiagnostic(
                "C006",
                "semantic",
                "unknown type '" + chosen + "'",
                currentFile,
                span.isValid() ? span.start.line : 1,
                span.isValid() ? span.start.column : 1,
                static_cast<uint32_t>(CodeGenDiag::utf8CodepointCount(chosen)),
                CodeGenSeverity::Error,
                "check type name, import, or declaration",
                {},
                {},
                currentSource
            ));
            return makeErrorType("unknown type " + chosen);
        }
    }

    base.isMutable = expanded.isMutable;
    for (int i = 0; i < expanded.pointerDepth; ++i) {
        base = base.pointerTo(expanded.isMutable);
    }
    return base;
}

void SemanticAnalyzer::ensureStructFieldsResolved(const std::string& name, const Span& span) {
    StructInfo* info = findCompositeInfo(name);
    if (!info || info->fieldsResolved) {
        return;
    }
    if (info->resolving) {
        recordDiagnostic(CodeGenDiag::makeStageDiagnostic(
            "C006",
            "semantic",
            "recursive by-value struct/union '" + info->name + "' has infinite size",
            currentFile,
            span.isValid() ? span.start.line : 1,
            span.isValid() ? span.start.column : 1,
            info->name.empty() ? 1 : static_cast<uint32_t>(CodeGenDiag::utf8CodepointCount(info->name)),
            CodeGenSeverity::Error,
            "use a pointer field (`*" + info->name + "`) to break the cycle",
            {},
            {},
            currentSource
        ));
        return;
    }

    info->resolving = true;
    info->fieldNames.clear();
    info->fieldTypes.clear();
    info->fieldIndex.clear();

    for (size_t idx = 0; idx < info->rawFields.size(); ++idx) {
        const auto& rf = info->rawFields[idx];
                TypeInfo ft = resolveTypeSpec(rf.type, "i64", span);
        TypeInfo base = ft;
        while (base.isArray && base.pointerDepth == 0 && base.elementType) {
            TypeInfo next = *base.elementType;
            base = next;
        }
        if (!base.isError() && base.pointerDepth == 0 &&
            (base.kind == TypeInfo::Kind::Struct || base.kind == TypeInfo::Kind::Union)) {
            ensureStructFieldsResolved(base.name, span);
        }
        info->fieldNames.push_back(rf.name);
        info->fieldTypes.push_back(ft);
        info->fieldIndex[rf.name] = idx;
    }

    info->resolving = false;
    info->fieldsResolved = true;
}

bool SemanticAnalyzer::checkLiteralFitsType(const TypeInfo& literalInfo, const TypeInfo& targetType) const {
    if (literalInfo.isIntLiteral && targetType.isIntegerLike()) {
        if (targetType.kind == TypeInfo::Kind::Bool) {
            return literalInfo.constUIntVal <= 1ULL && !literalInfo.constIsUnsigned && literalInfo.constIntVal >= 0;
        }
        if (targetType.isInt()) {
            const int bw = targetType.bitWidth > 0 ? targetType.bitWidth : 64;
            if (literalInfo.constIsUnsigned) {
                const uint64_t maxSigned = (bw >= 64)
                    ? static_cast<uint64_t>(std::numeric_limits<int64_t>::max())
                    : ((1ULL << (bw - 1)) - 1ULL);
                return literalInfo.constUIntVal <= maxSigned;
            }
            const int64_t v = literalInfo.constIntVal;
            if (bw >= 64) return true;
            const int64_t minV = -(1LL << (bw - 1));
            const int64_t maxV = (1LL << (bw - 1)) - 1LL;
            return v >= minV && v <= maxV;
        }
        if (targetType.isUInt() || targetType.isChar()) {
            const int bw = targetType.bitWidth > 0 ? targetType.bitWidth : 64;
            if (!literalInfo.constIsUnsigned && literalInfo.constIntVal < 0) {
                return false;
            }
            const uint64_t uval = literalInfo.constIsUnsigned
                ? literalInfo.constUIntVal
                : static_cast<uint64_t>(literalInfo.constIntVal);
            if (bw >= 64) return true;
            const uint64_t maxU = (1ULL << bw) - 1ULL;
            return uval <= maxU;
        }
    }
    if (literalInfo.isIntLiteral && targetType.isFloat()) {
        return true;
    }
    if (literalInfo.isFloatLiteral && targetType.isFloat()) {
        return true;
    }
    return false;
}

bool SemanticAnalyzer::isImplicitlyConvertible(const TypeInfo& target, const TypeInfo& source) const {
    if (target.isError() || source.isError()) {
        return true;
    }
    if (checkLiteralFitsType(source, target)) {
        return true;
    }
    if (target.equals(source)) {
        return true;
    }
        if (target.isArray && source.isArray &&
        target.hasArraySize == source.hasArraySize &&
        (!target.hasArraySize || target.arraySize == source.arraySize) &&
        target.elementType && source.elementType &&
        isImplicitlyConvertible(*target.elementType, *source.elementType)) {
        return true;
    }
        if (target.isList() && source.isList() &&
        target.elementType && source.elementType &&
        (source.elementType->isVoid() || target.elementType->equals(*source.elementType))) {
        return true;
    }

    if (target.isPointer() && source.isPointer()) {
        if (source.isNullLiteral) {
            return true;
        }
        if (target.isMutable && !source.isMutable) {
            return false;
        }
        if (source.elementType && source.elementType->isVoid()) {
            return true;
        }
        if (target.elementType && target.elementType->isVoid()) {
            return true;
        }
        if (target.pointerDepth == source.pointerDepth && target.elementType && source.elementType) {
            return target.elementType->equals(*source.elementType);
        }
        return false;
    }
    if (target.isPointer() && source.isArrayType() && source.pointerDepth == 0 && source.elementType) {
        if (target.isMutable && !source.isMutable) {
            return false;
        }
        if (target.elementType && target.elementType->isVoid()) {
            return true;
        }
        return target.pointerDepth == 1 && target.elementType && target.elementType->equals(*source.elementType);
    }
    if (target.isFloat() && source.isFloat() && target.bitWidth >= source.bitWidth) {
        return true;
    }
    if (source.isInt() && target.isInt() && target.bitWidth >= source.bitWidth) {
        return true;
    }
    if (source.isUInt() && target.isUInt() && target.bitWidth >= source.bitWidth) {
        return true;
    }
    if (source.isChar() && target.isUInt() && target.bitWidth >= 8) {
        return true;
    }
    if (source.isChar() && target.isInt() && target.bitWidth > 8) {
        return true;
    }
    return false;
}

bool SemanticAnalyzer::areTypesComparable(const TypeInfo& lhs, const TypeInfo& rhs) const {
    if (lhs.isError() || rhs.isError()) {
        return true;
    }
    if (lhs.isStruct() || lhs.isUnion() || lhs.isArrayType() ||
        rhs.isStruct() || rhs.isUnion() || rhs.isArrayType()) {
        return false;
    }
    if (lhs.equals(rhs)) {
        return true;
    }
    if (checkLiteralFitsType(rhs, lhs) || checkLiteralFitsType(lhs, rhs)) {
        return true;
    }
    if (lhs.isPointer() && rhs.isPointer()) {
        return true;
    }
    if (lhs.isNumeric() && rhs.isNumeric()) {
        return (lhs.isFloat() && rhs.isFloat()) ||
               (lhs.isInt() && rhs.isInt()) ||
               (lhs.isUInt() && rhs.isUInt());
    }
    return false;
}

SemanticAnalyzer::TypeInfo SemanticAnalyzer::usualArithmeticConversions(const TypeInfo& lhs, const TypeInfo& rhs) const {
    if (lhs.isError() || rhs.isError()) {
        return makeErrorType();
    }
    if (lhs.isFloat() || rhs.isFloat()) {
        const int bw = std::max(lhs.isFloat() ? lhs.bitWidth : 0, rhs.isFloat() ? rhs.bitWidth : 0);
        return makeBuiltinType(bw >= 64 ? "f64" : "f32");
    }
    if (lhs.isIntLiteral && rhs.isIntegerLike() && !rhs.isIntLiteral) {
        if (checkLiteralFitsType(lhs, rhs)) {
            TypeInfo out = rhs;
            out.isMutable = false;
            return out;
        }
    }
    if (rhs.isIntLiteral && lhs.isIntegerLike() && !lhs.isIntLiteral) {
        if (checkLiteralFitsType(rhs, lhs)) {
            TypeInfo out = lhs;
            out.isMutable = false;
            return out;
        }
    }
    const int bw = std::max(lhs.bitWidth > 0 ? lhs.bitWidth : 32, rhs.bitWidth > 0 ? rhs.bitWidth : 32);
    if (lhs.isUInt() && rhs.isUInt()) {
        return makeBuiltinType("u" + std::to_string(bw));
    }
    if (lhs.isInt() && rhs.isInt()) {
        return makeBuiltinType("i" + std::to_string(bw));
    }
    if (lhs.equals(rhs)) {
        TypeInfo out = lhs;
        out.isMutable = false;
        return out;
    }
    return makeErrorType("mixed signedness without explicit cast");
}

bool SemanticAnalyzer::tryEvaluateConstInt(ASTNode* expr, int64_t& outSigned, uint64_t& outUnsigned, bool& outIsUnsigned) const {
    if (!expr) return false;
    if (auto* num = dynamic_cast<NumberASTNode*>(expr)) {
        if (num->literalKind == TokenType::FLOAT_LITERAL || num->value.find('.') != std::string::npos) {
            return false;
        }
        uint64_t mag = 0;
        bool neg = false;
        if (!parseIntLiteralValue(num->value, mag, neg)) {
            return false;
        }
        const uint64_t maxPos = static_cast<uint64_t>(std::numeric_limits<int64_t>::max());
        if (neg) {
            if (mag > maxPos + 1ULL) {
                return false;
            }
            outSigned = (mag == maxPos + 1ULL)
                ? std::numeric_limits<int64_t>::min()
                : -static_cast<int64_t>(mag);
            outUnsigned = static_cast<uint64_t>(outSigned);
            outIsUnsigned = false;
            return true;
        }
        outUnsigned = mag;
        outSigned = (mag <= maxPos) ? static_cast<int64_t>(mag) : 0;
        outIsUnsigned = (mag > maxPos);
        return true;
    }
    if (auto* un = dynamic_cast<UnaryASTNode*>(expr)) {
        int64_t s = 0;
        uint64_t u = 0;
        bool isU = false;
        if (!tryEvaluateConstInt(un->operand.get(), s, u, isU)) return false;
        if (un->op == "-") {
            const uint64_t maxPos = static_cast<uint64_t>(std::numeric_limits<int64_t>::max());
            if (isU) {
                if (u > maxPos + 1ULL) return false;
                outSigned = (u == maxPos + 1ULL)
                    ? std::numeric_limits<int64_t>::min()
                    : -static_cast<int64_t>(u);
                outUnsigned = static_cast<uint64_t>(outSigned);
                outIsUnsigned = false;
                return true;
            }
            if (s == std::numeric_limits<int64_t>::min()) return false;
            outSigned = -s;
            outUnsigned = static_cast<uint64_t>(outSigned);
            outIsUnsigned = false;
            return true;
        }
        if (un->op == "+") {
            outSigned = s;
            outUnsigned = u;
            outIsUnsigned = isU;
            return true;
        }
    }
    if (auto* bin = dynamic_cast<BinaryASTNode*>(expr)) {
        int64_t ls = 0, rs = 0;
        uint64_t lu = 0, ru = 0;
        bool lU = false, rU = false;
        if (!tryEvaluateConstInt(bin->left.get(), ls, lu, lU) ||
            !tryEvaluateConstInt(bin->right.get(), rs, ru, rU)) {
            return false;
        }
        if (lU || rU) {
            if ((!lU && ls < 0) || (!rU && rs < 0)) return false;
            outIsUnsigned = true;
            if (bin->op == "+") {
                if (lu > std::numeric_limits<uint64_t>::max() - ru) return false;
                outUnsigned = lu + ru;
                return true;
            }
            if (bin->op == "-") {
                if (lu < ru) return false;
                outUnsigned = lu - ru;
                return true;
            }
            if (bin->op == "*") {
                if (ru != 0 && lu > std::numeric_limits<uint64_t>::max() / ru) return false;
                outUnsigned = lu * ru;
                return true;
            }
            if (bin->op == "/" && ru != 0) { outUnsigned = lu / ru; return true; }
            if (bin->op == "%" && ru != 0) { outUnsigned = lu % ru; return true; }
            return false;
        }
        outIsUnsigned = false;
        int64_t res = 0;
        if (bin->op == "+") {
            if (!checkedAddI64(ls, rs, res)) return false;
            outSigned = res;
            outUnsigned = static_cast<uint64_t>(outSigned);
            return true;
        }
        if (bin->op == "-") {
            if (!checkedSubI64(ls, rs, res)) return false;
            outSigned = res;
            outUnsigned = static_cast<uint64_t>(outSigned);
            return true;
        }
        if (bin->op == "*") {
            if (!checkedMulI64(ls, rs, res)) return false;
            outSigned = res;
            outUnsigned = static_cast<uint64_t>(outSigned);
            return true;
        }
        if (bin->op == "/" && rs != 0 && !(ls == std::numeric_limits<int64_t>::min() && rs == -1)) {
            outSigned = ls / rs;
            outUnsigned = static_cast<uint64_t>(outSigned);
            return true;
        }
        if (bin->op == "%" && rs != 0 && !(ls == std::numeric_limits<int64_t>::min() && rs == -1)) {
            outSigned = ls % rs;
            outUnsigned = static_cast<uint64_t>(outSigned);
            return true;
        }
    }
    return false;
}

bool SemanticAnalyzer::isConstantZeroExpr(ASTNode* expr) const {
    if (!expr) return false;
    if (auto* num = dynamic_cast<NumberASTNode*>(expr)) {
        uint64_t mag = 0;
        bool neg = false;
        if (parseIntLiteralValue(num->value, mag, neg)) {
            return mag == 0;
        }
        double fv = 0.0;
        if (parseFloatLiteralValue(num->value, fv)) {
            return fv == 0.0;
        }
    }
    int64_t s = 0;
    uint64_t u = 0;
    bool isU = false;
    if (tryEvaluateConstInt(expr, s, u, isU)) {
        return isU ? (u == 0) : (s == 0);
    }
    return false;
}

void SemanticAnalyzer::checkDivisionByZero(const std::string& op, ASTNode* rhs, const TypeInfo& rhsType, const Span& span) {
    if (op != "/" && op != "%") {
        return;
    }
    if (rhsType.isFloat() && op == "/") {
        return;
    }
    if (isConstantZeroExpr(rhs)) {
        recordDiagnostic(CodeGenDiag::makeDivisionByZero(
            currentFile,
            span.isValid() ? span.start.line : 1,
            span.isValid() ? span.start.column : 1,
            currentSource,
   (span.isValid() && span.end .offset > span.start.offset) ? (span.end.offset - span.start.offset) : 1u    
        ));
    }
}

void SemanticAnalyzer::checkCondition(ASTNode* e) {
    if (!e) return;
    TypeInfo t = evalExpr(e);
    if (t.isError()) return;
    if (t.isStruct() || t.isUnion() || t.isArrayType() || t.isVoid()) {
        recordDiagnostic(CodeGenDiag::makeTypeMismatch(
            currentFile,
            "bool",
            t.toString(),
            e->span.isValid() ? e->span.start.line : 1,
            e->span.isValid() ? e->span.start.column : 1,
            currentSource,
        (e->span.isValid() && e->span.end.offset > e->span.start.offset) ? (e->span.end.offset - e->span.start.offset) : 1u
        ));
    }
}

SemanticAnalyzer::TypeInfo SemanticAnalyzer::evalExpr(
    ASTNode* expr,
    const TypeInfo* expectedType,
    bool* outLValue,
    bool* outMutable
) {
    if (!expr) {
        if (outLValue) *outLValue = false;
        if (outMutable) *outMutable = false;
        return makeVoidType();
    }
    if (recursionDepth >= kMaxRecursionDepth) {
        recordDiagnostic(CodeGenDiag::makeStageDiagnostic(
            "C000",
            "semantic",
            "maximum expression nesting depth exceeded",
            currentFile,
            expr->span.isValid() ? expr->span.start.line : 1,
            expr->span.isValid() ? expr->span.start.column : 1,
            1,
            CodeGenSeverity::Error,
            "simplify nested expression",
            {},
            {},
            currentSource
        ));
        return makeErrorType("nesting limit");
    }

    const Span prevSpan = currentSpan;
    if (expr->span.isValid()) {
        currentSpan = expr->span;
    }

    ++recursionDepth;
    lastExprType = makeVoidType();
    lastExprIsLValue = false;
    lastExprIsMutable = false;

    if (expectedType && !expectedType->isError()) {
        if (auto* un = dynamic_cast<UnaryASTNode*>(expr);
            un && (un->op == "-" || un->op == "+") && dynamic_cast<NumberASTNode*>(un->operand.get())) {
            un->accept(*this);
            if (checkLiteralFitsType(lastExprType, *expectedType)) {
                TypeInfo adapted = *expectedType;
                adapted.isMutable = false;
                adapted.isIntLiteral = lastExprType.isIntLiteral;
                adapted.isFloatLiteral = lastExprType.isFloatLiteral;
                adapted.constIntVal = lastExprType.constIntVal;
                adapted.constUIntVal = lastExprType.constUIntVal;
                adapted.constIsUnsigned = lastExprType.constIsUnsigned;
                adapted.constFloatVal = lastExprType.constFloatVal;
                lastExprType = adapted;
            }
        } else if (auto* num = dynamic_cast<NumberASTNode*>(expr)) {
            num->accept(*this);
            if (checkLiteralFitsType(lastExprType, *expectedType)) {
                TypeInfo adapted = *expectedType;
                adapted.isMutable = false;
                adapted.isIntLiteral = lastExprType.isIntLiteral;
                adapted.isFloatLiteral = lastExprType.isFloatLiteral;
                adapted.constIntVal = lastExprType.constIntVal;
                adapted.constUIntVal = lastExprType.constUIntVal;
                adapted.constIsUnsigned = lastExprType.constIsUnsigned;
                adapted.constFloatVal = lastExprType.constFloatVal;
                lastExprType = adapted;
            }
        } else {
            expr->accept(*this);
        }
    } else {
        expr->accept(*this);
    }

    --recursionDepth;
    currentSpan = prevSpan;

    if (outLValue) *outLValue = lastExprIsLValue;
    if (outMutable) *outMutable = lastExprIsMutable;
    return lastExprType;
}

void SemanticAnalyzer::analyzeStmt(ASTNode* stmt) {
    if (!stmt) return;
    if (recursionDepth >= kMaxRecursionDepth) {
        recordDiagnostic(CodeGenDiag::makeStageDiagnostic(
            "C000",
            "semantic",
            "maximum statement nesting depth exceeded",
            currentFile,
            stmt->span.isValid() ? stmt->span.start.line : 1,
            stmt->span.isValid() ? stmt->span.start.column : 1,
            1,
            CodeGenSeverity::Error,
            "reduce statement nesting depth",
            {},
            {},
            currentSource
        ));
        return;
    }
    const Span prevSpan = currentSpan;
    if (stmt->span.isValid()) {
        currentSpan = stmt->span;
    }
    ++recursionDepth;
    stmt->accept(*this);
    --recursionDepth;
    currentSpan = prevSpan;
}

void SemanticAnalyzer::analyzeBlock(const std::vector<std::unique_ptr<ASTNode>>& stmts, bool createScope) {
    if (createScope) pushScope();
    for (const auto& s : stmts) {
        analyzeStmt(s.get());
    }
    if (createScope) popScope();
}

void SemanticAnalyzer::visit(NumberASTNode& node) {
    const bool isFloat = node.literalKind == TokenType::FLOAT_LITERAL ||
                         node.value.find('.') != std::string::npos;
    if (isFloat) {
        double fv = 0.0;
        if (!parseFloatLiteralValue(node.value, fv)) {
            recordDiagnostic(CodeGenDiag::makeStageDiagnostic(
                "C005",
                "semantic",
                "invalid floating-point literal '" + node.value + "'",
                currentFile,
                node.span.isValid() ? node.span.start.line : 1,
                node.span.isValid() ? node.span.start.column : 1,
                node.value.empty() ? 1 : static_cast<uint32_t>(node.value.size()),
                CodeGenSeverity::Error,
                {},
                {},
                {},
                currentSource
            ));
            lastExprType = makeErrorType("invalid float literal");
            return;
        }
        TypeInfo ft = makeBuiltinType("f64");
        ft.isFloatLiteral = true;
        ft.isConstExpr = true;
        ft.constFloatVal = fv;
        lastExprType = ft;
        lastExprIsLValue = false;
        lastExprIsMutable = false;
        return;
    }

    uint64_t mag = 0;
    bool neg = false;
    if (!parseIntLiteralValue(node.value, mag, neg)) {
        recordDiagnostic(CodeGenDiag::makeStageDiagnostic(
            "C005",
            "semantic",
            "invalid or out-of-range integer literal '" + node.value + "'",
            currentFile,
            node.span.isValid() ? node.span.start.line : 1,
            node.span.isValid() ? node.span.start.column : 1,
            node.value.empty() ? 1 : static_cast<uint32_t>(node.value.size()),
            CodeGenSeverity::Error,
            {},
            {},
            {},
            currentSource
        ));
        lastExprType = makeErrorType("invalid int literal");
        return;
    }

    TypeInfo it = makeBuiltinType("i64");
    it.isIntLiteral = true;
    it.isConstExpr = true;
    if (neg) {
        if (mag > static_cast<uint64_t>(std::numeric_limits<int64_t>::max()) + 1ULL) {
            recordDiagnostic(CodeGenDiag::makeStageDiagnostic(
                "C005",
                "semantic",
                "negative integer literal out of i64 range",
                currentFile,
                node.span.isValid() ? node.span.start.line : 1,
                node.span.isValid() ? node.span.start.column : 1,
                node.value.empty() ? 1 : static_cast<uint32_t>(node.value.size()),
                CodeGenSeverity::Error,
                {},
                {},
                {},
                currentSource
            ));
            lastExprType = makeErrorType("int out of range");
            return;
        }
        it.constIntVal = (mag == static_cast<uint64_t>(std::numeric_limits<int64_t>::max()) + 1ULL)
            ? std::numeric_limits<int64_t>::min()
            : -static_cast<int64_t>(mag);
        it.constUIntVal = static_cast<uint64_t>(it.constIntVal);
        it.constIsUnsigned = false;
    } else if (mag > static_cast<uint64_t>(std::numeric_limits<int64_t>::max())) {
        it = makeBuiltinType("u64");
        it.isIntLiteral = true;
        it.isConstExpr = true;
        it.constUIntVal = mag;
        it.constIntVal = 0;
        it.constIsUnsigned = true;
    } else {
        it.constIntVal = static_cast<int64_t>(mag);
        it.constUIntVal = mag;
        it.constIsUnsigned = false;
    }

    lastExprType = it;
    lastExprIsLValue = false;
    lastExprIsMutable = false;
}

void SemanticAnalyzer::visit(StringASTNode&) {
    lastExprType = makeStringType();
    lastExprIsLValue = false;
    lastExprIsMutable = false;
}

void SemanticAnalyzer::visit(CharLiteralASTNode&) {
    lastExprType = makeCharType();
    lastExprIsLValue = false;
    lastExprIsMutable = false;
}

void SemanticAnalyzer::visit(BoolLiteralASTNode&) {
    lastExprType = makeBoolType();
    lastExprIsLValue = false;
    lastExprIsMutable = false;
}

void SemanticAnalyzer::visit(NullLiteralASTNode&) {
    TypeInfo p = makeVoidType().pointerTo(false);
    p.isNullLiteral = true;
    lastExprType = p;
    lastExprIsLValue = false;
    lastExprIsMutable = false;
}

void SemanticAnalyzer::visit(ArrayLiteralASTNode& node) {
    if (node.elements.empty()) {
        recordDiagnostic(CodeGenDiag::makeStageDiagnostic(
            "C011",
            "semantic",
            "empty array literal requires at least one element",
            currentFile,
            node.span.isValid() ? node.span.start.line : 1,
            node.span.isValid() ? node.span.start.column : 1,
            1,
            CodeGenSeverity::Error,
            {},
            {},
            {},
            currentSource
        ));
        lastExprType = makeErrorType();
        lastExprIsLValue = false;
        lastExprIsMutable = false;
        return;
    }

    TypeInfo elemTy = evalExpr(node.elements[0].get());
    for (size_t i = 1; i < node.elements.size(); ++i) {
        TypeInfo curTy = evalExpr(node.elements[i].get(), elemTy.isError() ? nullptr : &elemTy);
        if (!elemTy.isError() && !curTy.isError() && !isImplicitlyConvertible(elemTy, curTy)) {
            if (isImplicitlyConvertible(curTy, elemTy)) {
                elemTy = curTy;
            } else {
                recordDiagnostic(CodeGenDiag::makeTypeMismatch(
                    currentFile,
                    elemTy.toString(),
                    curTy.toString(),
                    node.elements[i] && node.elements[i]->span.isValid() ? node.elements[i]->span.start.line : 1,
                    node.elements[i] && node.elements[i]->span.isValid() ? node.elements[i]->span.start.column : 1,
                    currentSource,
                    1
                ));
            }
        }
    }

    TypeInfo arr;
    arr.kind = TypeInfo::Kind::Array;
    arr.name = elemTy.toString();
    arr.isArray = true;
    arr.hasArraySize = true;
    arr.arraySize = node.elements.size();
    arr.isMutable = false;
    arr.elementType = std::make_shared<TypeInfo>(elemTy);
    lastExprType = arr;
    lastExprIsLValue = false;
    lastExprIsMutable = false;
}

void SemanticAnalyzer::visit(StructLiteralASTNode& node) {
    StructInfo* info = findCompositeInfo(node.typeName);
    if (!info) {
        const uint32_t len = (node.span.isValid() && node.span.end.offset > node.span.start.offset)
            ? (node.span.end.offset - node.span.start.offset) : 1u;
        recordDiagnostic(CodeGenDiag::makeStageDiagnostic(
            "C002", "semantic", "unknown struct type '" + node.typeName + "'",
            currentFile, node.span.isValid() ? node.span.start.line : 1,
            node.span.isValid() ? node.span.start.column : 1, len,
            CodeGenSeverity::Error, {}, {}, {}, currentSource
        ));
        lastExprType = makeErrorType();
        lastExprIsLValue = false;
        lastExprIsMutable = false;
        return;
    }

    ensureStructFieldsResolved(info->name, node.span);

    for (const auto& f : node.fields) {
        auto idxIt = info->fieldIndex.find(f.name);
        if (idxIt == info->fieldIndex.end()) {
            const uint32_t len = (f.span.isValid() && f.span.end.offset > f.span.start.offset)
                ? (f.span.end.offset - f.span.start.offset) : 1u;
            recordDiagnostic(CodeGenDiag::makeStageDiagnostic(
                "C004", "semantic", "struct '" + info->name + "' has no field named '" + f.name + "'",
                currentFile, f.span.isValid() ? f.span.start.line : 1,
                f.span.isValid() ? f.span.start.column : 1, len,
                CodeGenSeverity::Error, {}, {}, {}, currentSource
            ));
            if (f.value) evalExpr(f.value.get());
            continue;
        }
        const TypeInfo& expectedTy = info->fieldTypes[idxIt->second];
        TypeInfo valTy = f.value ? evalExpr(f.value.get(), &expectedTy) : makeErrorType();
        if (!expectedTy.isError() && !valTy.isError() && !isImplicitlyConvertible(expectedTy, valTy)) {
            recordDiagnostic(CodeGenDiag::makeTypeMismatch(
                currentFile, expectedTy.toString(), valTy.toString(),
                f.span.isValid() ? f.span.start.line : 1,
                f.span.isValid() ? f.span.start.column : 1,
                currentSource, 1
            ));
        }
    }

    TypeInfo res;
        res.kind = info->isUnion ? TypeInfo::Kind::Union : TypeInfo::Kind::Struct;
    res.name = info->name;
    lastExprType = res;
    lastExprIsLValue = false;
    lastExprIsMutable = false;
}

void SemanticAnalyzer::visit(VariableASTNode& node) {
    if (SymbolInfo* sym = lookupSymbol(node.name)) {
        lastExprType = sym->type;
        lastExprIsLValue = !sym->isFunction;
        lastExprIsMutable = !sym->isFunction && !sym->isConst && sym->isMutable;
        return;
    }

    std::string fnKey;
    if (const auto* fn = findFunctionSignature(node.name, &fnKey)) {
        TypeInfo fnTy;
        fnTy.kind = TypeInfo::Kind::Function;
        fnTy.name = fn->name;
        fnTy.bitWidth = 64;
        fnTy.pointerDepth = 1;
        fnTy.elementType = std::make_shared<TypeInfo>(fn->returnType);
        lastExprType = fnTy;
        lastExprIsLValue = false;
        lastExprIsMutable = false;
        return;
    }

    std::vector<std::string> cands;
    collectCandidateNames(cands);
    recordDiagnostic(CodeGenDiag::makeUndefinedVariable(
        currentFile,
        node.name,
        cands,
        node.span.isValid() ? node.span.start.line : 1,
        node.span.isValid() ? node.span.start.column : 1,
        currentSource,
        false
    ));
    lastExprType = makeErrorType("undefined " + node.name);
    lastExprIsLValue = false;
    lastExprIsMutable = false;
}

void SemanticAnalyzer::visit(ScopeResolutionASTNode& node) {
    if (node.path.size() >= 2) {
        std::vector<std::string> enumPrefix(node.path.begin(), node.path.end() - 1);
        const std::string variant = node.path.back();
        const auto cands = buildPathCandidates(enumPrefix);
        for (const auto& ec : cands) {
            if (const auto* ei = findEnumInfo(ec)) {
                if (ei->values.count(variant) != 0) {
                    TypeInfo et;
                    et.kind = TypeInfo::Kind::Enum;
                    et.name = ei->name;
                    et.bitWidth = 32;
                    et.isSigned = false;
                    lastExprType = et;
                    lastExprIsLValue = false;
                    lastExprIsMutable = false;
                    return;
                }
            }
        }
    }

    const auto cands = buildPathCandidates(node.path);
    for (const auto& c : cands) {
        if (SymbolInfo* sym = lookupSymbol(c)) {
            lastExprType = sym->type;
            lastExprIsLValue = !sym->isFunction;
            lastExprIsMutable = !sym->isFunction && !sym->isConst && sym->isMutable;
            return;
        }
        const auto fnIt = functions.find(c);
        if (fnIt != functions.end()) {
            TypeInfo fnTy;
            fnTy.kind = TypeInfo::Kind::Function;
            fnTy.name = fnIt->second.name;
            fnTy.bitWidth = 64;
            fnTy.pointerDepth = 1;
            fnTy.elementType = std::make_shared<TypeInfo>(fnIt->second.returnType);
            lastExprType = fnTy;
            lastExprIsLValue = false;
            lastExprIsMutable = false;
            return;
        }
    }

    std::string joined;
    for (size_t i = 0; i < node.path.size(); ++i) {
        if (i > 0) joined += "::";
        joined += node.path[i];
    }
    recordDiagnostic(CodeGenDiag::makeStageDiagnostic(
        "C001",
        "semantic",
        "unresolved path '" + joined + "'",
        currentFile,
        node.span.isValid() ? node.span.start.line : 1,
        node.span.isValid() ? node.span.start.column : 1,
        joined.empty() ? 1 : static_cast<uint32_t>(CodeGenDiag::utf8CodepointCount(joined)),
        CodeGenSeverity::Error,
        {},
        {},
        {},
        currentSource
    ));
    lastExprType = makeErrorType("unresolved path");
    lastExprIsLValue = false;
    lastExprIsMutable = false;
}

void SemanticAnalyzer::visit(FieldAccessASTNode& node) {
    bool objLVal = false;
    bool objMut = false;
    TypeInfo objTy = evalExpr(node.object.get(), nullptr, &objLVal, &objMut);
    if (objTy.isError()) {
        lastExprType = makeErrorType();
        return;
    }

    TypeInfo targetTy = objTy;
    bool bindingWritable = objMut;

    if (objTy.isPointer()) {
        if (objTy.pointerDepth > 1) {
            recordDiagnostic(CodeGenDiag::makeStageDiagnostic(
                "C007",
                "semantic",
                "automatic dereference only supports single pointer to struct/union; dereference explicitly first",
                currentFile,
                node.span.isValid() ? node.span.start.line : 1,
                node.span.isValid() ? node.span.start.column : 1,
                1,
                CodeGenSeverity::Error,
                {},
                {},
                {},
                currentSource
            ));
            lastExprType = makeErrorType();
            return;
        }
        targetTy = objTy.derefOnce();
        bindingWritable = objTy.isMutable;
    }

    if (targetTy.kind != TypeInfo::Kind::Struct && targetTy.kind != TypeInfo::Kind::Union) {
        recordDiagnostic(CodeGenDiag::makeStageDiagnostic(
            "C007",
            "semantic",
            "member access on non-struct/union type '" + targetTy.toString() + "'",
            currentFile,
            node.span.isValid() ? node.span.start.line : 1,
            node.span.isValid() ? node.span.start.column : 1,
            1,
            CodeGenSeverity::Error,
            {},
            {},
            {},
            currentSource
        ));
        lastExprType = makeErrorType();
        return;
    }

    ensureStructFieldsResolved(targetTy.name, node.span);
    StructInfo* si = findCompositeInfo(targetTy.name);
    if (!si) {
        lastExprType = makeErrorType();
        return;
    }

    const auto fIt = si->fieldIndex.find(node.field);
    if (fIt == si->fieldIndex.end()) {
        recordDiagnostic(CodeGenDiag::makeInvalidFieldAccess(
            currentFile,
            si->name,
            node.field,
            si->fieldNames,
            node.span.isValid() ? node.span.start.line : 1,
            node.span.isValid() ? node.span.start.column : 1,
            currentSource,
            node.field.empty() ? 1 : static_cast<uint32_t>(CodeGenDiag::utf8CodepointCount(node.field))
        ));
        lastExprType = makeErrorType();
        return;
    }

    TypeInfo ft = si->fieldTypes[fIt->second];
    const bool fieldWritable = bindingWritable;
    lastExprType = ft;
    lastExprIsLValue = objLVal || objTy.isPointer();
    lastExprIsMutable = fieldWritable;
}

void SemanticAnalyzer::visit(IndexASTNode& node) {
    bool baseLVal = false;
    bool baseMut = false;
    TypeInfo baseTy = evalExpr(node.target.get(), nullptr, &baseLVal, &baseMut);
    TypeInfo idxTy = evalExpr(node.index.get());

    if (!idxTy.isError() && (!idxTy.isIntegerLike() || idxTy.isBool())) {
        recordDiagnostic(CodeGenDiag::makeTypeMismatch(
            currentFile,
            "integer index",
            idxTy.toString(),
            node.index && node.index->span.isValid() ? node.index->span.start.line : 1,
            node.index && node.index->span.isValid() ? node.index->span.start.column : 1,
            currentSource,
            1
        ));
    }

    if (baseTy.isError()) {
        lastExprType = makeErrorType();
        return;
    }
    TypeInfo _derefBase = baseTy;
    if (_derefBase.pointerDepth == 1) {
        _derefBase.pointerDepth = 0;
        if (_derefBase.isList() && _derefBase.elementType) {
            lastExprType = *_derefBase.elementType;
            lastExprIsLValue = true;
            lastExprIsMutable = baseMut || baseTy.isMutable;
            return;
        }
    }
    if (baseTy.isList() && baseTy.elementType) {
        lastExprType = *baseTy.elementType;
        lastExprIsLValue = baseLVal;
        lastExprIsMutable = baseMut;
        return;
    }
    
    if (baseTy.isString()) {
        TypeInfo ch = makeCharType();
        ch.isMutable = false;
        lastExprType = ch;
        lastExprIsLValue = false;
        lastExprIsMutable = false;
        return;
    }

    if (baseTy.isArrayType() && baseTy.pointerDepth == 0) {
        int64_t sIdx = 0;
        uint64_t uIdx = 0;
        bool isU = false;
        if (baseTy.hasArraySize && tryEvaluateConstInt(node.index.get(), sIdx, uIdx, isU)) {
            if ((!isU && sIdx < 0) ||
                (isU && uIdx >= baseTy.arraySize) ||
                (!isU && static_cast<uint64_t>(sIdx) >= baseTy.arraySize)) {
                recordDiagnostic(CodeGenDiag::makeStageDiagnostic(
                    "C011",
                    "semantic",
                    "constant array index out of bounds for size " + std::to_string(baseTy.arraySize),
                    currentFile,
                    node.span.isValid() ? node.span.start.line : 1,
                    node.span.isValid() ? node.span.start.column : 1,
                    1,
                    CodeGenSeverity::Error,
                    {},
                    {},
                    {},
                    currentSource
                ));
            }
        }
        TypeInfo elem = baseTy.elementType ? *baseTy.elementType : makeBuiltinType("i64");
        lastExprType = elem;
        lastExprIsLValue = baseLVal;
        lastExprIsMutable = baseMut;
        return;
    }

    if (baseTy.isPointer()) {
        TypeInfo elem = baseTy.derefOnce();
        if (elem.isList() && elem.elementType) {
            lastExprType = *elem.elementType;
            lastExprIsLValue = true;
            lastExprIsMutable = baseTy.isMutable || baseMut;
            return;
        }
        if (elem.isVoid()) {
            elem = makeBuiltinType("u8");
        }
        lastExprType = elem;
        lastExprIsLValue = true;
        lastExprIsMutable = baseTy.isMutable;
        return;
    }

    recordDiagnostic(CodeGenDiag::makeStageDiagnostic(
        "C011",
        "semantic",
        "cannot index value of type '" + baseTy.toString() + "'",
        currentFile,
        node.span.isValid() ? node.span.start.line : 1,
        node.span.isValid() ? node.span.start.column : 1,
        1,
        CodeGenSeverity::Error,
        {},
        {},
        {},
        currentSource
    ));
    lastExprType = makeErrorType();
}

void SemanticAnalyzer::visit(AwaitASTNode& node) {
    lastExprType = evalExpr(node.operand.get());
    lastExprIsLValue = false;
    lastExprIsMutable = false;
}

void SemanticAnalyzer::visit(TryASTNode& node) {
    TypeInfo opTy = evalExpr(node.operand.get());
    if (opTy.isError()) {
        lastExprType = makeErrorType();
        return;
    }
    if (!opTy.isPointer() && !opTy.isString()) {
        if (opTy.kind == TypeInfo::Kind::Struct) {
            if (StructInfo* si = findCompositeInfo(opTy.name)) {
                bool hasFlag = false;
                bool hasVal = false;
                TypeSpec valSpec;
                for (const auto& f : si->rawFields) {
                    if (f.name == "is_ok" || f.name == "is_some") hasFlag = true;
                    if (f.name == "value") { hasVal = true; valSpec = f.type; }
                }
                if (hasFlag && hasVal) {
                    lastExprType = resolveTypeSpec(valSpec, valSpec.name, node.span);
                    lastExprIsLValue = false;
                    lastExprIsMutable = false;
                    return;
                }
            }
        }
        recordDiagnostic(CodeGenDiag::makeUnsupportedOperator(
            currentFile,
            "?",
            opTy.toString(),
            {},
            node.span.isValid() ? node.span.start.line : 1,
            node.span.isValid() ? node.span.start.column : 1,
            {},
            currentSource,
            1
        ));
        lastExprType = makeErrorType();
        return;
    }
    if (inFunction && !currentFunctionReturnType.isVoid() &&
        !currentFunctionReturnType.isPointer() && !currentFunctionReturnType.isString()) {
        recordDiagnostic(CodeGenDiag::makeTypeMismatch(
            currentFile,
            "pointer or string return type",
            currentFunctionReturnType.toString(),
            node.span.isValid() ? node.span.start.line : 1,
            node.span.isValid() ? node.span.start.column : 1,
            currentSource,
            1,
            "operator '?' early-returns null on pointer/string operands"
        ));
    }
    lastExprType = opTy;
    lastExprIsLValue = false;
    lastExprIsMutable = false;
}

void SemanticAnalyzer::visit(FunctionCallASTNode& node) {
    std::string fnName = node.name;
        bool hasImplicitSelf = false;
       
    if ( node.callee) {
        if (auto* sc = dynamic_cast<ScopeResolutionASTNode*>(node.callee.get())) {
                        if (sc->path.size() == 2 && sc->path[0] == "List" && sc->path[1] == "new") {
                for (const auto& arg : node.arguments) {
                    evalExpr(arg.get());
                }
                TypeInfo listTy;
                listTy.kind = TypeInfo::Kind::List;
                listTy.elementType = std::make_shared<TypeInfo>(makeVoidType());
                listTy.name = "List<void>";
                lastExprType = listTy;
                lastExprIsLValue = false;
                lastExprIsMutable = false;
                return;
            }

            if (sc->path.size() == 2) {
                auto _eit = enums.find(sc->path[0]);
                if (_eit != enums.end() && _eit->second.hasPayload && _eit->second.values.count(sc->path[1])) {
                    auto _pit = _eit->second.payloadTypes.find(sc->path[1]);
                    if (_pit != _eit->second.payloadTypes.end() && node.arguments.size() == 1) {
                        evalExpr(node.arguments[0].get(), &_pit->second);
                    }
                    TypeInfo _et;
                    _et.kind = TypeInfo::Kind::Enum;
                    _et.name = _eit->second.name;
                    _et.bitWidth = 32;
                    _et.isSigned = false;
                    lastExprType = _et;
                    lastExprIsLValue = false;
                    lastExprIsMutable = false;
                    return;
                }
            }
            const auto cands = buildPathCandidates(sc->path);
            for (const auto& c : cands) {
                if (functions.count(c) != 0) {
                    fnName = c;
                    break;
                }
            }
            if (fnName.empty() && !sc->path.empty()) {
                for (size_t i = 0; i < sc->path.size(); ++i) {
                    if (i > 0) fnName += "__";
                    fnName += sc->path[i];
                }
            }
        } else if (auto* v = dynamic_cast<VariableASTNode*>(node.callee.get())) {
            fnName = v->name;
        
                } else if (auto* fld = dynamic_cast<FieldAccessASTNode*>(node.callee.get())) {
            TypeInfo objTy = evalExpr(fld->object.get());
            TypeInfo ownerTy = objTy.isPointer() ? objTy.derefOnce() : objTy;

                        if (ownerTy.isList() && ownerTy.elementType) {
                const std::string& m = fld->field;
                if (m == "push") {
                    if (node.arguments.size() == 1) {
                        evalExpr(node.arguments[0].get(), ownerTy.elementType.get());
                    }
                    lastExprType = makeVoidType();
                    lastExprIsLValue = false;
                    lastExprIsMutable = false;
                    return;
                }
                if (m == "pop") {
                    lastExprType = *ownerTy.elementType;
                    lastExprIsLValue = false;
                    lastExprIsMutable = false;
                    return;
                }
                if (m == "len") {
                    lastExprType = makeBuiltinType("u64");
                    lastExprIsLValue = false;
                    lastExprIsMutable = false;
                    return;
                }
                if (m == "free") {
                    lastExprType = makeVoidType();
                    lastExprIsLValue = false;
                    lastExprIsMutable = false;
                    return;
                }
            }

            if (!ownerTy.name.empty()) {
                const std::string mSym = methodSymbolName(ownerTy.name, fld->field);
                if (functions.count(mSym) != 0) {
                    fnName = mSym;
                    hasImplicitSelf = true;
                }
            }
            if (fnName.empty()) {
                fnName = fld->field;
            }

    }

        if (!hasImplicitSelf && fnName == "len" && node.arguments.size() == 1) {
        TypeInfo argTy = evalExpr(node.arguments[0].get());
        if (!argTy.isError() && !argTy.isString() && !argTy.isList()) {
            recordDiagnostic(CodeGenDiag::makeTypeMismatch(
                currentFile, "string or List", argTy.toString(),
                node.arguments[0] && node.arguments[0]->span.isValid() ? node.arguments[0]->span.start.line : 1,
                node.arguments[0] && node.arguments[0]->span.isValid() ? node.arguments[0]->span.start.column : 1,
                currentSource, 1
            ));
        }
        lastExprType = makeBuiltinType("u64");
        lastExprIsLValue = false;
        lastExprIsMutable = false;
        return;
    }

    if (!hasImplicitSelf && fnName == "slice" && node.arguments.size() == 3) {
        TypeInfo strTy = evalExpr(node.arguments[0].get());
        TypeInfo startTy = evalExpr(node.arguments[1].get());
        TypeInfo endTy = evalExpr(node.arguments[2].get());
        if (!strTy.isError() && !strTy.isString()) {
            recordDiagnostic(CodeGenDiag::makeTypeMismatch(
                currentFile, "string", strTy.toString(),
                node.arguments[0] && node.arguments[0]->span.isValid() ? node.arguments[0]->span.start.line : 1,
                node.arguments[0] && node.arguments[0]->span.isValid() ? node.arguments[0]->span.start.column : 1,
                currentSource, 1
            ));
        }
        if (!startTy.isError() && (!startTy.isIntegerLike() || startTy.isBool())) {
            recordDiagnostic(CodeGenDiag::makeTypeMismatch(
                currentFile, "integer", startTy.toString(),
                node.arguments[1] && node.arguments[1]->span.isValid() ? node.arguments[1]->span.start.line : 1,
                node.arguments[1] && node.arguments[1]->span.isValid() ? node.arguments[1]->span.start.column : 1,
                currentSource, 1
            ));
        }
        if (!endTy.isError() && (!endTy.isIntegerLike() || endTy.isBool())) {
            recordDiagnostic(CodeGenDiag::makeTypeMismatch(
                currentFile, "integer", endTy.toString(),
                node.arguments[2] && node.arguments[2]->span.isValid() ? node.arguments[2]->span.start.line : 1,
                node.arguments[2] && node.arguments[2]->span.isValid() ? node.arguments[2]->span.start.column : 1,
                currentSource, 1
            ));
        }
        lastExprType = makeBuiltinType("string");
        lastExprIsLValue = false;
        lastExprIsMutable = false;
        return;
    }

    if (!hasImplicitSelf) {
        if (SymbolInfo* varSym = lookupSymbol(fnName)) {
            if (varSym->type.kind == TypeInfo::Kind::Function) {
                const FunctionSignature* targetSig = findFunctionSignature(varSym->type.name);
                for (size_t _ci = 0; _ci < node.arguments.size(); ++_ci) {
                    const TypeInfo* _cexp = (targetSig && _ci < targetSig->paramTypes.size()) ? &targetSig->paramTypes[_ci] : nullptr;
                    if (_cexp && _cexp->pointerDepth == 1 && node.arguments[_ci] &&
                        !dynamic_cast<UnaryASTNode*>(node.arguments[_ci].get())) {
                        bool _cL = false, _cM = false;
                        TypeInfo _cP = evalExpr(node.arguments[_ci].get(), nullptr, &_cL, &_cM);
                        if (!_cP.isError() && _cP.pointerDepth == 0 && _cL && (!_cexp->isMutable || _cM)) {
                            const Span _csp = node.arguments[_ci]->span;
                            auto _cw = std::make_unique<UnaryASTNode>(_cexp->isMutable ? "&mut" : "&", std::move(node.arguments[_ci]));
                            _cw->span = _csp;
                            node.arguments[_ci] = std::move(_cw);
                        }
                    }
                    evalExpr(node.arguments[_ci].get(), _cexp);
                }
                if (targetSig) {
                    lastExprType = targetSig->returnType;
                } else if (varSym->type.elementType) {
                    lastExprType = *varSym->type.elementType;
                } else {
                    lastExprType = makeBuiltinType("i32");
                }
                lastExprIsLValue = false;
                lastExprIsMutable = false;
                return;
            }
        }
    }
    const FunctionSignature* sig = findFunctionSignature(fnName);
    if (!sig) {
        const auto it = functions.find(fnName);
        if (it != functions.end()) {
            sig = &it->second;
        }
    }
    if (!sig) {
        auto gIt = genericFunctions.find(mangleName(fnName));
        if (gIt == genericFunctions.end()) gIt = genericFunctions.find(fnName);
        if (gIt != genericFunctions.end() && gIt->second) {
            FunctionASTNode* gFn = gIt->second;
            std::vector<TypeInfo> argTypes;
            argTypes.reserve(node.arguments.size());
            for (const auto& arg : node.arguments) {
                argTypes.push_back(evalExpr(arg.get()));
            }
            auto savedBindings = activeGenericBindings;
            activeGenericBindings.clear();
            for (const std::string& gp : gFn->genericParams) {
                TypeInfo boundTy = makeBuiltinType("i64");
                for (size_t i = 0; i < gFn->parameters.size() && i < argTypes.size(); ++i) {
                    const auto& p = gFn->parameters[i];
                    if (p && (p->typeSpec.name == gp || p->type == gp)) {
                        boundTy = argTypes[i];
                        break;
                    }
                }
                activeGenericBindings[gp] = boundTy;
            }
            TypeInfo retTy = resolveTypeSpec(gFn->returnTypeSpec, gFn->returnType, gFn->span);
            activeGenericBindings = std::move(savedBindings);
            lastExprType = retTy;
            lastExprIsLValue = false;
            lastExprIsMutable = false;
            return;
        }
    }

    if (!sig) {
        std::vector<std::string> fnCands;
        for (const auto& kv : functions) {
            fnCands.push_back(stripMangledPrefixForDisplay(kv.first));
        }
        recordDiagnostic(CodeGenDiag::makeUndefinedFunction(
            currentFile,
            fnName,
            fnCands,
            node.span.isValid() ? node.span.start.line : 1,
            node.span.isValid() ? node.span.start.column : 1,
            currentSource,
            false
        ));
        for (const auto& arg : node.arguments) {
            evalExpr(arg.get());
        }
        lastExprType = makeErrorType("undefined fn " + fnName);
        return;
    }
    const size_t paramOffset = (hasImplicitSelf && sig->isMethod && !sig->paramTypes.empty()) ? 1u : 0u;
    const size_t expectedCount = sig->paramTypes.size() - paramOffset;
    const size_t actualCount = node.arguments.size();

    if (sig->isVariadic) {
        if (actualCount < expectedCount) {
            recordDiagnostic(CodeGenDiag::makeArgumentCountMismatch(
                currentFile,
                sig->name,
                expectedCount,
                actualCount,
                true,
                node.span.isValid() ? node.span.start.line : 1,
                node.span.isValid() ? node.span.start.column : 1,
                currentSource,
                1
            ));
        }
    } else if (actualCount != expectedCount) {
        recordDiagnostic(CodeGenDiag::makeArgumentCountMismatch(
            currentFile,
            sig->name,
            expectedCount,
            actualCount,
            false,
            node.span.isValid() ? node.span.start.line : 1,
            node.span.isValid() ? node.span.start.column : 1,
            currentSource,
            1
        ));
    }

    for (size_t i = 0; i < actualCount; ++i) {
                const TypeInfo* exp = (i < expectedCount) ? &sig->paramTypes[i + paramOffset] : nullptr;

        if (exp && exp->pointerDepth == 1 && node.arguments[i] &&
                !dynamic_cast<UnaryASTNode*>(node.arguments[i].get())) {
                bool _abLval = false, _abMut = false;
                TypeInfo _probeTy = evalExpr(node.arguments[i].get(), nullptr, &_abLval, &_abMut);
                if (!_probeTy.isError() && _probeTy.pointerDepth == 0 && _abLval && (!exp->isMutable || _abMut)) {
                    const Span _sp = node.arguments[i]->span;
                    auto _w = std::make_unique<UnaryASTNode>(exp->isMutable ? "&mut" : "&", std::move(node.arguments[i]));
                    _w->span = _sp;
                    node.arguments[i] = std::move(_w);
                }
            }
            TypeInfo argTy = evalExpr(node.arguments[i].get(), exp);
        if (exp && !exp->isError() && !argTy.isError()) {
            if (!isImplicitlyConvertible(*exp, argTy)) {
                recordDiagnostic(CodeGenDiag::makeTypeMismatch(
                    currentFile,
                    exp->toString(),
                    argTy.toString(),
                    node.arguments[i] && node.arguments[i]->span.isValid() ? node.arguments[i]->span.start.line : 1,
                    node.arguments[i] && node.arguments[i]->span.isValid() ? node.arguments[i]->span.start.column : 1,
                    currentSource,
                    1
                ));
            }
        }
    }

    lastExprType = sig->returnType;
    lastExprIsLValue = false;
    lastExprIsMutable = false;
}
}
void SemanticAnalyzer::visit(UnaryASTNode& node) {
    if (node.op == "&" || node.op == "&mut") {
        bool opLVal = false;
        bool opMut = false;
        TypeInfo opTy = evalExpr(node.operand.get(), nullptr, &opLVal, &opMut);
        if (opTy.isError()) {
            lastExprType = makeErrorType();
            return;
        }
        if (!opLVal) {
            recordDiagnostic(CodeGenDiag::makeStageDiagnostic(
                "C010",
                "semantic",
                "cannot take address of a temporary/rvalue expression",
                currentFile,
                node.span.isValid() ? node.span.start.line : 1,
                node.span.isValid() ? node.span.start.column : 1,
                1,
                CodeGenSeverity::Error,
                "bind the expression to a variable first",
                {},
                {},
                currentSource
            ));
            lastExprType = makeErrorType();
            return;
        }
        lastExprType = opTy.pointerTo(opMut);
        lastExprIsLValue = false;
        lastExprIsMutable = false;
        return;
    }
       TypeInfo opTy = evalExpr(node.operand.get());
    if (opTy.isError()) {
        lastExprType = makeErrorType();
        lastExprIsLValue = false;
        lastExprIsMutable = false;
        return;
    }

    if (node.op == "*") {
        if (!opTy.isPointer()) {
            recordDiagnostic(CodeGenDiag::makeStageDiagnostic(
                "C012",
                "semantic",
                "cannot dereference non-pointer type '" + opTy.toString() + "'",
                currentFile,
                node.span.isValid() ? node.span.start.line : 1,
                node.span.isValid() ? node.span.start.column : 1,
                1,
                CodeGenSeverity::Error,
                {},
                {},
                {},
                currentSource
            ));
            lastExprType = makeErrorType();
            lastExprIsLValue = false;
            lastExprIsMutable = false;
            return;
        }
        lastExprType = opTy.derefOnce();
        lastExprIsLValue = true;
        lastExprIsMutable = lastExprType.isMutable;
        return;
    }

    if (node.op == "!") {
        lastExprType = makeBoolType();
        lastExprIsLValue = false;
        lastExprIsMutable = false;
        return;
    }

    lastExprType = opTy;
    lastExprIsLValue = false;
    lastExprIsMutable = false;
 
}

void SemanticAnalyzer::visit(CastASTNode& node) {
    TypeInfo dstTy = resolveTypeSpec(node.targetType, {}, node.span);
    TypeInfo srcTy = evalExpr(node.expression.get(), dstTy.isError() ? nullptr : &dstTy);

    if (dstTy.isError() || srcTy.isError()) {
        lastExprType = makeErrorType();
        lastExprIsLValue = false;
        lastExprIsMutable = false;
        return;
    }

    const bool validCast =
        dstTy.equals(srcTy) ||
        isImplicitlyConvertible(dstTy, srcTy) ||
        ((dstTy.isNumeric() || dstTy.isIntegerLike()) && (srcTy.isNumeric() || srcTy.isIntegerLike())) ||
        (dstTy.isPointer() && (srcTy.isPointer() || srcTy.isIntegerLike())) ||
        (dstTy.isIntegerLike() && srcTy.isPointer());

    if (!validCast) {
            const uint32_t len = (node.span.isValid() && node.span.end.offset > node.span.start.offset)
        ? (node.span.end.offset - node.span.start.offset)
        : 1u;

        recordDiagnostic(CodeGenDiag::makeStageDiagnostic(
            "C012",
            "semantic",
            "cannot cast from '" + srcTy.toString() + "' to '" + dstTy.toString() + "'",
            currentFile,
            node.span.isValid() ? node.span.start.line : 1,
            node.span.isValid() ? node.span.start.column : 1,
            len,
            CodeGenSeverity::Error,
            {},
            {},
            {},
            currentSource
        ));
        lastExprType = makeErrorType();
        lastExprIsLValue = false;
        lastExprIsMutable = false;
        return;
    }

    lastExprType = dstTy;
    lastExprIsLValue = false;
    lastExprIsMutable = false;
}

void SemanticAnalyzer::visit(SizeOfASTNode& node) {
    if (node.isTypeTarget) {
        TypeInfo ty = resolveTypeSpec(node.targetType, {}, node.span);
        if (!ty.isError() && (ty.isStruct() || ty.isUnion())) {
            ensureStructFieldsResolved(ty.name, node.span);
        }
    } else if (node.targetExpr) {
        TypeInfo exprTy = evalExpr(node.targetExpr.get());
        if (!exprTy.isError() && (exprTy.isStruct() || exprTy.isUnion())) {
            ensureStructFieldsResolved(exprTy.name, node.span);
        }
    }

    lastExprType = makeBuiltinType("usize");
    lastExprIsLValue = false;
    lastExprIsMutable = false;
}

void SemanticAnalyzer::visit(BinaryASTNode& node) {
    TypeInfo lhsTy = evalExpr(node.left.get());
    TypeInfo rhsTy = evalExpr(node.right.get(), lhsTy.isError() ? nullptr : &lhsTy);

    if (lhsTy.isError() || rhsTy.isError()) {
        lastExprType = makeErrorType();
        lastExprIsLValue = false;
        lastExprIsMutable = false;
        return;
    }

    const uint32_t len = (node.span.isValid() && node.span.end.offset > node.span.start.offset)
        ? (node.span.end.offset - node.span.start.offset)
        : 1u;

    if (node.op == "and" || node.op == "or" || node.op == "&&" || node.op == "||") {
        if ((!lhsTy.isBool() && !lhsTy.isIntegerLike()) ||
            (!rhsTy.isBool() && !rhsTy.isIntegerLike())) {
            recordDiagnostic(CodeGenDiag::makeStageDiagnostic(
                "C012",
                "semantic",
                "logical operator '" + node.op + "' requires boolean operands, got '" +
                    lhsTy.toString() + "' and '" + rhsTy.toString() + "'",
                currentFile,
                node.span.isValid() ? node.span.start.line : 1,
                node.span.isValid() ? node.span.start.column : 1,
                len,
                CodeGenSeverity::Error,
                {},
                {},
                {},
                currentSource
            ));
            lastExprType = makeErrorType();
        } else {
            lastExprType = makeBoolType();
        }
        lastExprIsLValue = false;
        lastExprIsMutable = false;
        return;
    }

    if (node.op == "==" || node.op == "!=" ||
        node.op == "<" || node.op == "<=" ||
        node.op == ">" || node.op == ">=") {
        if (!areTypesComparable(lhsTy, rhsTy)) {
            recordDiagnostic(CodeGenDiag::makeStageDiagnostic(
                "C012",
                "semantic",
                "cannot compare '" + lhsTy.toString() + "' and '" + rhsTy.toString() + "'",
                currentFile,
                node.span.isValid() ? node.span.start.line : 1,
                node.span.isValid() ? node.span.start.column : 1,
                len,
                CodeGenSeverity::Error,
                {},
                {},
                {},
                currentSource
            ));
            lastExprType = makeErrorType();
        } else {
            lastExprType = makeBoolType();
        }
        lastExprIsLValue = false;
        lastExprIsMutable = false;
        return;
    }

    if (node.op == "+" && lhsTy.isString() && rhsTy.isString()) {
        lastExprType = makeStringType();
        lastExprIsLValue = false;
        lastExprIsMutable = false;
        return;
    }

    if (node.op == "/" || node.op == "%") {
        checkDivisionByZero(node.op, node.right.get(), rhsTy, node.span);
    }

    TypeInfo resTy = usualArithmeticConversions(lhsTy, rhsTy);
    if (resTy.isError()) {
        recordDiagnostic(CodeGenDiag::makeStageDiagnostic(
            "C012",
            "semantic",
            "invalid operands to binary '" + node.op + "': '" +
                lhsTy.toString() + "' and '" + rhsTy.toString() + "'",
            currentFile,
            node.span.isValid() ? node.span.start.line : 1,
            node.span.isValid() ? node.span.start.column : 1,
            len,
            CodeGenSeverity::Error,
            {},
            {},
            {},
            currentSource
        ));
        lastExprType = makeErrorType();
    } else {
        lastExprType = resTy;
    }

    lastExprIsLValue = false;
    lastExprIsMutable = false;
}


    void SemanticAnalyzer::visit(PrintASTNode& node) {
    TypeInfo valTy = evalExpr(node.expression.get());
    if (!valTy.isError() && (valTy.isStruct() || valTy.isUnion() || valTy.isArrayType() || valTy.isVoid())) {
        recordDiagnostic(CodeGenDiag::makeStageDiagnostic(
            "C012",
            "semantic",
            "cannot print value of type '" + valTy.toString() + "' directly",
            currentFile,
            node.span.isValid() ? node.span.start.line : 1,
            node.span.isValid() ? node.span.start.column : 1,
            1,
            CodeGenSeverity::Error,
            "print a primitive or string value instead",
            {},
            {},
            currentSource
        ));
    }
    lastExprType = makeVoidType();
    lastExprIsLValue = false;
    lastExprIsMutable = false;
}

void SemanticAnalyzer::visit(AssignmentASTNode& node) {
    bool targetLVal = false;
    bool targetMut = false;
    TypeInfo targetTy;
    std::string targetName = node.name;
    bool hasLet = false;
    uint32_t dLine = node.span.isValid() ? node.span.start.line : 1;
    uint32_t dCol = node.span.isValid() ? node.span.start.column : 1;
    uint32_t dLen = 1;

    if (node.target) {
        targetTy = evalExpr(node.target.get(), nullptr, &targetLVal, &targetMut);
        if (auto* v = dynamic_cast<VariableASTNode*>(node.target.get())) {
            targetName = v->name;
            if (SymbolInfo* s = lookupSymbol(targetName)) {
                hasLet = s->hasLetKeyword;
                dLine = s->declLine;
                dCol = s->declColumn;
                dLen = s->declLength;
            }
        }
    } else {
        SymbolInfo* s = lookupSymbol(node.name);
        if (!s) {
            std::vector<std::string> cands;
            collectCandidateNames(cands);
            recordDiagnostic(CodeGenDiag::makeUndefinedVariable(
                currentFile, node.name, cands, dLine, dCol, currentSource, false
            ));
            lastExprType = makeErrorType();
            return;
        }
        targetTy = s->type;
        targetLVal = true;
        targetMut = !s->isConst && s->isMutable;
        hasLet = s->hasLetKeyword;
        dLine = s->declLine;
        dCol = s->declColumn;
        dLen = s->declLength;
    }

    if (!targetTy.isError() && !targetLVal) {
        recordDiagnostic(CodeGenDiag::makeStageDiagnostic(
            "C002",
            "semantic",
            "assignment target is not an lvalue",
            currentFile,
            node.span.isValid() ? node.span.start.line : 1,
            node.span.isValid() ? node.span.start.column : 1,
            1,
            CodeGenSeverity::Error,
            {},
            {},
            {},
            currentSource
        ));
    }

    const bool isDerefAssign = (dynamic_cast<UnaryASTNode*>(node.target.get()) &&
                              static_cast<UnaryASTNode*>(node.target.get())->op == "*");
    if (!targetTy.isError() && !targetMut && !(isDerefAssign && targetName.empty())) {
        recordDiagnostic(CodeGenDiag::makeAssignToConst(
            currentFile,
            targetName.empty() ? "target" : targetName,
            dLine,
            dCol,
            dLen,
            currentSource,
            hasLet
        ));
    }

    TypeInfo rhsTy = evalExpr(node.value.get(), &targetTy);
    if (targetTy.isError() || rhsTy.isError()) {
        lastExprType = makeErrorType();
        return;
    }

    if (node.op == "=") {
        if (!isImplicitlyConvertible(targetTy, rhsTy)) {
            recordDiagnostic(CodeGenDiag::makeTypeMismatch(
                currentFile,
                targetTy.toString(),
                rhsTy.toString(),
                node.span.isValid() ? node.span.start.line : 1,
                node.span.isValid() ? node.span.start.column : 1,
                currentSource,
                1
            ));
        }
        lastExprType = targetTy;
        lastExprIsLValue = false;
        lastExprIsMutable = false;
        return;
    }

    std::string baseOp = node.op.substr(0, node.op.size() - 1);
    if (targetTy.isPointer() && (baseOp == "+" || baseOp == "-")) {
        if (!rhsTy.isIntegerLike() || rhsTy.isBool()) {
            recordDiagnostic(CodeGenDiag::makeUnsupportedOperator(
                currentFile, node.op, targetTy.toString(), rhsTy.toString(),
                node.span.isValid() ? node.span.start.line : 1,
                node.span.isValid() ? node.span.start.column : 1,
                {}, currentSource, 1
            ));
        }
        lastExprType = targetTy;
        lastExprIsLValue = false;
        lastExprIsMutable = false;
        return;
    }

    if (baseOp == "&" || baseOp == "|" || baseOp == "^" || baseOp == "<<" || baseOp == ">>") {
        if (!targetTy.isIntegerLike() || targetTy.isBool() || !rhsTy.isIntegerLike() || rhsTy.isBool()) {
            recordDiagnostic(CodeGenDiag::makeUnsupportedOperator(
                currentFile, node.op, targetTy.toString(), rhsTy.toString(),
                node.span.isValid() ? node.span.start.line : 1,
                node.span.isValid() ? node.span.start.column : 1,
                {}, currentSource, 1
            ));
            lastExprType = makeErrorType();
            return;
        }
        if (baseOp != "<<" && baseOp != ">>" && !isImplicitlyConvertible(targetTy, rhsTy)) {
            recordDiagnostic(CodeGenDiag::makeTypeMismatch(
                currentFile, targetTy.toString(), rhsTy.toString(),
                node.span.isValid() ? node.span.start.line : 1,
                node.span.isValid() ? node.span.start.column : 1,
                currentSource, 1
            ));
        }
        lastExprType = targetTy;
        lastExprIsLValue = false;
        lastExprIsMutable = false;
        return;
    }

    if (!targetTy.isNumeric() || !rhsTy.isNumeric()) {
        recordDiagnostic(CodeGenDiag::makeUnsupportedOperator(
            currentFile, node.op, targetTy.toString(), rhsTy.toString(),
            node.span.isValid() ? node.span.start.line : 1,
            node.span.isValid() ? node.span.start.column : 1,
            {}, currentSource, 1
        ));
        lastExprType = makeErrorType();
        return;
    }

    checkDivisionByZero(baseOp, node.value.get(), rhsTy, node.span);
    if (!isImplicitlyConvertible(targetTy, rhsTy)) {
        recordDiagnostic(CodeGenDiag::makeTypeMismatch(
            currentFile, targetTy.toString(), rhsTy.toString(),
            node.span.isValid() ? node.span.start.line : 1,
            node.span.isValid() ? node.span.start.column : 1,
            currentSource, 1
        ));
    }

    lastExprType = targetTy;
    lastExprIsLValue = false;
    lastExprIsMutable = false;
}

void SemanticAnalyzer::visit(ModuleDeclASTNode& node) {
    currentModulePrefix.clear();
    for (size_t i = 0; i < node.path.size(); ++i) {
        if (i > 0) currentModulePrefix += "__";
        currentModulePrefix += node.path[i];
    }
}

void SemanticAnalyzer::visit(ImportDeclASTNode& node) {
    if (node.path.empty()) return;
    std::string joined;
    for (size_t i = 0; i < node.path.size(); ++i) {
        if (i > 0) joined += "__";
        joined += node.path[i];
    }
    importedAliases[node.path.back()] = joined;
    importedDirectSymbols.insert(joined);
}

void SemanticAnalyzer::visit(TypeAliasASTNode& node) {
    if (node.name.empty()) return;
    typeAliases[node.name] = node.targetType;
    if (!currentModulePrefix.empty()) {
        typeAliases[currentModulePrefix + "__" + node.name] = node.targetType;
    }
}

void SemanticAnalyzer::visit(StructDeclASTNode& node) {
    const std::string fullName = currentModulePrefix.empty() ? node.name : (currentModulePrefix + "__" + node.name);
    if (compositeTypes.count(fullName) != 0) {
        recordDiagnostic(CodeGenDiag::makeStageDiagnostic(
            "C013",
            "semantic",
            "duplicate struct declaration '" + node.name + "'",
            currentFile,
            node.span.isValid() ? node.span.start.line : 1,
            node.span.isValid() ? node.span.start.column : 1,
            node.name.empty() ? 1 : static_cast<uint32_t>(CodeGenDiag::utf8CodepointCount(node.name)),
            CodeGenSeverity::Error,
            "rename one of the struct declarations",
            {},
            {},
            currentSource
        ));
        return;
    }
    StructInfo info;
    info.name = fullName;
    info.isUnion = false;
    info.rawFields = node.fields;
    compositeTypes[fullName] = std::move(info);
    if (fullName != node.name && compositeAliases.count(node.name) == 0) {
        compositeAliases[node.name] = fullName;
    }
}

void SemanticAnalyzer::visit(UnionDeclASTNode& node) {
    const std::string fullName = currentModulePrefix.empty() ? node.name : (currentModulePrefix + "__" + node.name);
    if (compositeTypes.count(fullName) != 0) {
        recordDiagnostic(CodeGenDiag::makeStageDiagnostic(
            "C013",
            "semantic",
            "duplicate union declaration '" + node.name + "'",
            currentFile,
            node.span.isValid() ? node.span.start.line : 1,
            node.span.isValid() ? node.span.start.column : 1,
            node.name.empty() ? 1 : static_cast<uint32_t>(CodeGenDiag::utf8CodepointCount(node.name)),
            CodeGenSeverity::Error,
            "rename one of the union declarations",
            {},
            {},
            currentSource
        ));
        return;
    }
    StructInfo info;
    info.name = fullName;
    info.isUnion = true;
    info.rawFields = node.fields;
    compositeTypes[fullName] = std::move(info);
    if (fullName != node.name && compositeAliases.count(node.name) == 0) {
        compositeAliases[node.name] = fullName;
    }
}

void SemanticAnalyzer::visit(EnumDeclASTNode& node) {
    const std::string fullName = currentModulePrefix.empty() ? node.name : (currentModulePrefix + "__" + node.name);
    if (enums.count(fullName) != 0) {
        recordDiagnostic(CodeGenDiag::makeStageDiagnostic(
            "C013",
            "semantic",
            "duplicate enum declaration '" + node.name + "'",
            currentFile,
            node.span.isValid() ? node.span.start.line : 1,
            node.span.isValid() ? node.span.start.column : 1,
            node.name.empty() ? 1 : static_cast<uint32_t>(CodeGenDiag::utf8CodepointCount(node.name)),
            CodeGenSeverity::Error,
            "rename one of the enum declarations",
            {},
            {},
            currentSource
        ));
        return;
    }
    EnumInfo info;
    info.name = fullName;
    info.variants = node.variants;
    for (size_t i = 0; i < node.variants.size(); ++i) {
        info.values[node.variants[i]] = static_cast<int64_t>(i);
        if (i < node.variantHasPayload.size() && node.variantHasPayload[i] && i < node.variantPayloadTypes.size()) {
            info.hasPayload = true;
            info.payloadTypes[node.variants[i]] = resolveTypeSpec(node.variantPayloadTypes[i], "", node.span);
        }
    }
    enums[fullName] = std::move(info);
    if (fullName != node.name && enumAliases.count(node.name) == 0) {
        enumAliases[node.name] = fullName;
    }
}

void SemanticAnalyzer::visit(WildcardPatternASTNode&) {}

void SemanticAnalyzer::visit(LiteralPatternASTNode& node) {
    TypeInfo t = evalExpr(node.literal.get(), &currentMatchType);
    if (!isImplicitlyConvertible(currentMatchType, t)) {
        recordDiagnostic(CodeGenDiag::makeTypeMismatch(
            currentFile, currentMatchType.toString(), t.toString(),
            node.span.isValid() ? node.span.start.line : 1,
            node.span.isValid() ? node.span.start.column : 1,
            currentSource));
    }
}

void SemanticAnalyzer::visit(IdentifierPatternASTNode& node) {
    if (node.name == "_") return;
    SymbolInfo sym;
    sym.name = node.name;
    sym.mangledName = node.name;
    sym.type = currentMatchType.isError() ? makeBuiltinType("i64") : currentMatchType;
    sym.isMutable = node.isMutable;
    sym.isConst = !node.isMutable;
    sym.hasLetKeyword = false;
    sym.declLine = node.span.isValid() ? node.span.start.line : 1;
    sym.declColumn = node.span.isValid() ? node.span.start.column : 1;
    sym.declLength = node.name.empty() ? 1 : static_cast<uint32_t>(CodeGenDiag::utf8CodepointCount(node.name));
    declareSymbol(node.name, std::move(sym), node.span);
}

void SemanticAnalyzer::visit(PathPatternASTNode& node) {
    if (currentMatchType.isEnum() && !node.bindingName.empty() && node.bindingName != "_" && node.path.size() >= 2) {
        auto _eit = enums.find(currentMatchType.name);
        if (_eit != enums.end()) {
            const std::string& _vn = node.path.back();
            auto _pit = _eit->second.payloadTypes.find(_vn);
            if (_pit != _eit->second.payloadTypes.end()) {
                SymbolInfo _bs;
                _bs.name = node.bindingName;
                _bs.mangledName = node.bindingName;
                _bs.type = _pit->second;
                _bs.isMutable = false;
                _bs.isConst = true;
                declareSymbol(node.bindingName, _bs, node.span, "");
            }
        }
    }
    if (!currentMatchType.isEnum()) {
        if (currentMatchType.isError()) return;
        for (const auto& c : buildPathCandidates(node.path)) {
            if (SymbolInfo* s = lookupSymbol(c)) {
                if (areTypesComparable(currentMatchType, s->type)) return;
                break;
            }
        }
        recordDiagnostic(CodeGenDiag::makeTypeMismatch(
            currentFile, currentMatchType.toString(), "path pattern",
            node.span.isValid() ? node.span.start.line : 1,
            node.span.isValid() ? node.span.start.column : 1,
            currentSource));
        return;
    }

    if (node.path.size() >= 2 && currentMatchType.isEnum()) {
        std::vector<std::string> enumPrefix(node.path.begin(), node.path.end() - 1);
        const std::string variant = node.path.back();
        const auto cands = buildPathCandidates(enumPrefix);
        bool matchedEnum = false;
        for (const auto& ec : cands) {
            if (const auto* ei = findEnumInfo(ec)) {
                if (ei->name != currentMatchType.name) {
                    recordDiagnostic(CodeGenDiag::makeTypeMismatch(
                        currentFile,
                        currentMatchType.name,
                        ei->name,
                        node.span.isValid() ? node.span.start.line : 1,
                        node.span.isValid() ? node.span.start.column : 1,
                        currentSource,
                        1
                    ));
                }
                if (ei->values.count(variant) == 0) {
                    recordDiagnostic(CodeGenDiag::makeStageDiagnostic(
                        "C001",
                        "semantic",
                        "unknown enum variant '" + variant + "' in '" + ei->name + "'",
                        currentFile,
                        node.span.isValid() ? node.span.start.line : 1,
                        node.span.isValid() ? node.span.start.column : 1,
                        variant.empty() ? 1 : static_cast<uint32_t>(CodeGenDiag::utf8CodepointCount(variant)),
                        CodeGenSeverity::Error,
                        {},
                        {},
                        {},
                        currentSource
                    ));
                }
                matchedEnum = true;
                break;
            }
        }
        if (!matchedEnum) {
            recordDiagnostic(CodeGenDiag::makeTypeMismatch(
                currentFile,
                currentMatchType.name,
                "unknown enum pattern",
                node.span.isValid() ? node.span.start.line : 1,
                node.span.isValid() ? node.span.start.column : 1,
                currentSource,
                1
            ));
        }
    }
}

void SemanticAnalyzer::visit(MatchArmASTNode& node) {
    pushScope();
    if (node.pattern) {
        const Span prevSpan = currentSpan;
        if (node.pattern->span.isValid()) currentSpan = node.pattern->span;
        node.pattern->accept(*this);
        currentSpan = prevSpan;
    }
    if (node.hasBlockBody) {
        analyzeBlock(node.bodyStatements, false);
    } else if (node.bodyExpr) {
        (void)evalExpr(node.bodyExpr.get());
    }
    popScope();
}

void SemanticAnalyzer::checkMatchExhaustiveness(MatchASTNode& node, const TypeInfo& scrutineeType) {
    if (scrutineeType.isError()) return;
    bool hasWildcardOrIdent = false;
    bool sawTrue = false;
    bool sawFalse = false;
    std::unordered_set<std::string> seenVariants;

    const EnumInfo* ei = scrutineeType.isEnum() ? findEnumInfo(scrutineeType.name) : nullptr;

    for (const auto& arm : node.arms) {
        if (!arm || !arm->pattern) continue;
        if (dynamic_cast<WildcardPatternASTNode*>(arm->pattern.get()) ||
            dynamic_cast<IdentifierPatternASTNode*>(arm->pattern.get())) {
            hasWildcardOrIdent = true;
            break;
        }
        if (auto* lit = dynamic_cast<LiteralPatternASTNode*>(arm->pattern.get())) {
            if (auto* bl = dynamic_cast<BoolLiteralASTNode*>(lit->literal.get())) {
                if (bl->value) sawTrue = true;
                else sawFalse = true;
            }
        } else if (auto* pp = dynamic_cast<PathPatternASTNode*>(arm->pattern.get())) {
            if (ei && pp->path.size() >= 2) {
                std::vector<std::string> enumPrefix(pp->path.begin(), pp->path.end() - 1);
                const std::string& variant = pp->path.back();
                const auto cands = buildPathCandidates(enumPrefix);
                for (const auto& ec : cands) {
                    if (const auto* patEi = findEnumInfo(ec)) {
                        if (patEi->name == ei->name && ei->values.count(variant) != 0) {
                            seenVariants.insert(variant);
                        }
                        break;
                    }
                }
            }
        }
    }

    if (hasWildcardOrIdent) return;
    if (scrutineeType.isBool() && sawTrue && sawFalse) return;
    if (ei) {
        bool allCovered = !ei->variants.empty();
        for (const auto& v : ei->variants) {
            if (seenVariants.count(v) == 0) {
                allCovered = false;
                break;
            }
        }
        if (allCovered) return;
    }

    recordDiagnostic(CodeGenDiag::makeNonExhaustiveMatch(
        currentFile,
        scrutineeType.toString(),
        {},
        node.span.isValid() ? node.span.start.line : 1,
        node.span.isValid() ? node.span.start.column : 1,
        currentSource,
        1
    ));
}

void SemanticAnalyzer::visit(MatchASTNode& node) {
    TypeInfo scrTy = evalExpr(node.scrutinee.get());
    const TypeInfo prevTy = currentMatchType;
    const bool prevInMatch = inMatch;
    currentMatchType = scrTy;
    inMatch = true;

    for (const auto& arm : node.arms) {
        analyzeStmt(arm.get());
    }
    checkMatchExhaustiveness(node, scrTy);

    currentMatchType = prevTy;
    inMatch = prevInMatch;
}

void SemanticAnalyzer::visit(IfASTNode& node) {
    checkCondition(node.condition.get());
    analyzeBlock(node.statements, true);
    if (!node.elseStatements.empty()) {
        analyzeBlock(node.elseStatements, true);
    }
}

void SemanticAnalyzer::visit(WhileASTNode& node) {
    checkCondition(node.condition.get());
    ++loopDepth;
    analyzeBlock(node.statements, true);
    --loopDepth;
}

void SemanticAnalyzer::visit(ForASTNode& node) {
    pushScope();
    if (node.initialization) {
        analyzeStmt(node.initialization.get());
    }
    if (node.condition) {
        checkCondition(node.condition.get());
    }
    ++loopDepth;
    analyzeBlock(node.statements, true);
    --loopDepth;
    if (node.update) {
        analyzeStmt(node.update.get());
    }
    popScope();
}

void SemanticAnalyzer::visit(UnsafeBlockASTNode& node) {
 pushScope();
 for (auto& s : node.statements) if (s) s->accept(*this);
 popScope();
}

void SemanticAnalyzer::visit(LoopASTNode& node) {
    ++loopDepth;
    analyzeBlock(node.statements, true);
    --loopDepth;
}

void SemanticAnalyzer::visit(BreakASTNode& node) {
    if (loopDepth <= 0) {
        recordDiagnostic(CodeGenDiag::makeStageDiagnostic(
            "C008",
            "semantic",
            "'break' statement outside of loop",
            currentFile,
            node.span.isValid() ? node.span.start.line : 1,
            node.span.isValid() ? node.span.start.column : 1,
            5,
            CodeGenSeverity::Error,
            {},
            {},
            {},
            currentSource
        ));
    }
}

void SemanticAnalyzer::visit(ContinueASTNode& node) {
    if (loopDepth <= 0) {
        recordDiagnostic(CodeGenDiag::makeStageDiagnostic(
            "C008",
            "semantic",
            "'continue' statement outside of loop",
            currentFile,
            node.span.isValid() ? node.span.start.line : 1,
            node.span.isValid() ? node.span.start.column : 1,
            8,
            CodeGenSeverity::Error,
            {},
            {},
            {},
            currentSource
        ));
    }
}

void SemanticAnalyzer::visit(ParameterASTNode&) {}

void SemanticAnalyzer::checkMainFunctionSignature(FunctionASTNode& fn) {
    if (fn.name != "main") return;
    if (!fn.parameters.empty()) {
        recordDiagnostic(CodeGenDiag::makeBadMainSignature(
            currentFile,
            "'main' cannot take parameters",
            fn.span.isValid() ? fn.span.start.line : 1,
            fn.span.isValid() ? fn.span.start.column : 1,
            currentSource,
            4
        ));
    }
    TypeInfo retTy = resolveTypeSpec(fn.returnTypeSpec, fn.returnType, fn.span);
    if (!retTy.isVoid() && !(retTy.isInt() && retTy.bitWidth == 32)) {
        recordDiagnostic(CodeGenDiag::makeBadMainSignature(
            currentFile,
            "'main' must return 'i32' or 'void'",
            fn.span.isValid() ? fn.span.start.line : 1,
            fn.span.isValid() ? fn.span.start.column : 1,
            currentSource,
            4
        ));
    }
}

void SemanticAnalyzer::registerFunctionSignature(FunctionASTNode& fn, bool isMethod, const std::string& ownerType) {
    const std::string symName = isMethod
        ? methodSymbolName(ownerType, fn.name)
        : ((fn.name == "main" || fn.isExtern) ? fn.name : mangleName(fn.name));

    FunctionSignature sig;
    sig.name = fn.name;
    sig.mangledName = symName;
    sig.returnType = resolveTypeSpec(fn.returnTypeSpec, fn.returnType, fn.span);
    sig.isVariadic = false;
    sig.isExtern = fn.isExtern;
    sig.isMethod = isMethod;
    sig.ownerType = ownerType;
    sig.declLine = fn.span.isValid() ? fn.span.start.line : 1;
    sig.declColumn = fn.span.isValid() ? fn.span.start.column : 1;

    if (isMethod && !ownerType.empty()) {
        TypeInfo selfTy = resolveTypeSpec(TypeSpec{}, ownerType, fn.span).pointerTo(true);
        sig.paramTypes.push_back(std::move(selfTy));
    }

    for (const auto& p : fn.parameters) {
        if (!p) continue;
                if (isMethod && p->name == "self") continue;
        sig.paramTypes.push_back(resolveTypeSpec(p->typeSpec, p->type, p->span));
    }

    auto existingIt = functions.find(symName);
    if (existingIt != functions.end()) {
        const auto& prev = existingIt->second;
        bool sameSig = (prev.isVariadic == sig.isVariadic) &&
                       (prev.paramTypes.size() == sig.paramTypes.size()) &&
                       prev.returnType.equals(sig.returnType);
        if (sameSig) {
            for (size_t i = 0; i < prev.paramTypes.size(); ++i) {
                if (!prev.paramTypes[i].equals(sig.paramTypes[i])) {
                    sameSig = false;
                    break;
                }
            }
        }
        if (sameSig && (prev.isExtern || sig.isExtern)) {
            if (!prev.isExtern && sig.isExtern) {
                existingIt->second.isExtern = true;
            }
            return;
        }
        recordDiagnostic(CodeGenDiag::makeStageDiagnostic(
            "C013",
            "semantic",
            "duplicate function/method declaration '" + symName + "'",
            currentFile,
            fn.span.isValid() ? fn.span.start.line : 1,
            fn.span.isValid() ? fn.span.start.column : 1,
            fn.name.empty() ? 1 : static_cast<uint32_t>(CodeGenDiag::utf8CodepointCount(fn.name)),
            CodeGenSeverity::Error,
            "rename one of the declarations",
            {},
            {},
            currentSource
        ));
        return;
    }

    functions[symName] = std::move(sig);
    if (!isMethod && fn.name == "main") {
        checkMainFunctionSignature(fn);
    }
}

void SemanticAnalyzer::analyzeFunctionBody(FunctionASTNode& fn, bool isMethod, const std::string& ownerType) {
    if (fn.isExtern) return;

    const TypeInfo prevRet = currentFunctionReturnType;
    const bool prevInFn = inFunction;
    const bool prevMain = currentFunctionIsMain;

    TypeInfo retTy = resolveTypeSpec(fn.returnTypeSpec, fn.returnType, fn.span);
    currentFunctionReturnType = retTy;
    inFunction = true;
    currentFunctionIsMain = (!isMethod && fn.name == "main");

    pushScope();
    if (isMethod && !ownerType.empty()) {
        SymbolInfo selfSym;
        selfSym.name = "self";
        selfSym.mangledName = "self";
        selfSym.type = resolveTypeSpec(TypeSpec{}, ownerType, fn.span).pointerTo(true);
        selfSym.isMutable = true;
        selfSym.isConst = false;
        selfSym.declLine = fn.span.isValid() ? fn.span.start.line : 1;
        selfSym.declColumn = fn.span.isValid() ? fn.span.start.column : 1;
        selfSym.declLength = 4;
        declareSymbol("self", std::move(selfSym), fn.span);
    }

    for (const auto& p : fn.parameters) {
        if (!p) continue;
                if (isMethod && p->name == "self") continue;
        SymbolInfo psym;
        psym.name = p->name;
        psym.mangledName = p->name;
        psym.type = resolveTypeSpec(p->typeSpec, p->type, p->span);
        psym.isMutable = p->isMutable || p->typeSpec.isMutable;
        psym.isConst = !psym.isMutable;
        psym.isString = psym.type.isString();
        psym.declLine = p->span.isValid() ? p->span.start.line : 1;
        psym.declColumn = p->span.isValid() ? p->span.start.column : 1;
        psym.declLength = p->name.empty() ? 1 : static_cast<uint32_t>(CodeGenDiag::utf8CodepointCount(p->name));
        declareSymbol(p->name, std::move(psym), p->span);
    }

    analyzeBlock(fn.statements, false);

    if (!retTy.isVoid() && !currentFunctionIsMain && !blockGuaranteesExit(fn.statements, false)) {
        recordDiagnostic(CodeGenDiag::makeStageDiagnostic(
            "C009",
            "semantic",
            "not all control paths return a value in function '" + fn.name + "'",
            currentFile,
            fn.span.isValid() ? fn.span.start.line : 1,
            fn.span.isValid() ? fn.span.start.column : 1,
            fn.name.empty() ? 1 : static_cast<uint32_t>(CodeGenDiag::utf8CodepointCount(fn.name)),
            CodeGenSeverity::Error,
            "add a `return` statement on all paths",
            {},
            {},
            currentSource
        ));
    }

    popScope();
    currentFunctionReturnType = prevRet;
    inFunction = prevInFn;
    currentFunctionIsMain = prevMain;
}

void SemanticAnalyzer::visit(FunctionASTNode& node) {
    analyzeFunctionBody(node, false, {});
}

void SemanticAnalyzer::visit(TraitDeclASTNode& node) { (void)node; }

void SemanticAnalyzer::visit(ImplBlockASTNode& node) {
    const std::string targetName = currentModulePrefix.empty()
        ? node.targetType
        : (currentModulePrefix + "__" + node.targetType);
    for (const auto& m : node.methods) {
        if (!m) continue;
        analyzeFunctionBody(*m, true, targetName);
    }
}

void SemanticAnalyzer::visit(VariableDeclarationASTNode& node) {
    const bool hasExplicitType = !node.type.empty() || !node.typeSpec.name.empty() ||
                                   node.typeSpec.pointerDepth > 0 || node.typeSpec.elementType != nullptr;
    TypeInfo declaredTy = hasExplicitType
        ? resolveTypeSpec(node.typeSpec, node.type, node.span)
        : makeVoidType();

    TypeInfo initTy = makeVoidType();
    if (node.value) {
        initTy = evalExpr(node.value.get(), hasExplicitType ? &declaredTy : nullptr);
    }

    if (!hasExplicitType) {
        if (node.value && !initTy.isError()) {
            declaredTy = initTy;
            if (declaredTy.isIntLiteral) {
                declaredTy = makeBuiltinType(declaredTy.constIsUnsigned ? "u64" : "i64");
            } else if (declaredTy.isFloatLiteral) {
                declaredTy = makeBuiltinType("f64");
            }
            declaredTy.isNullLiteral = false;
            declaredTy.isIntLiteral = false;
            declaredTy.isFloatLiteral = false;
            declaredTy.isConstExpr = false;
        } else {
            declaredTy = makeBuiltinType("i64");
        }
    } else if (node.value && !declaredTy.isError() && !initTy.isError()) {
        if (!isImplicitlyConvertible(declaredTy, initTy)) {
            recordDiagnostic(CodeGenDiag::makeTypeMismatch(
                currentFile,
                declaredTy.toString(),
                initTy.toString(),
                node.span.isValid() ? node.span.start.line : 1,
                node.span.isValid() ? node.span.start.column : 1,
                currentSource,
                node.name.empty() ? 1 : static_cast<uint32_t>(CodeGenDiag::utf8CodepointCount(node.name))
            ));
        }
    }

    const bool isMut = (!node.isConst) && 
                       (node.isMutable || node.typeSpec.isMutable || node.isStatic);
    if (!declaredTy.isPointer()) {
        declaredTy.isMutable = isMut;
    }

    SymbolInfo sym;
    sym.name = node.name;
    sym.mangledName = mangleName(node.name);
    sym.type = declaredTy;
    sym.isMutable = isMut;
    sym.isConst = node.isConst;
    sym.isStatic = node.isStatic;
    sym.isExtern = false;
    sym.isString = declaredTy.isString();
    sym.hasLetKeyword = !node.isConst && !node.isStatic;
    sym.declLine = node.span.isValid() ? node.span.start.line : 1;
    sym.declColumn = node.span.isValid() ? node.span.start.column : 1;
    sym.declLength = node.name.empty() ? 1 : static_cast<uint32_t>(CodeGenDiag::utf8CodepointCount(node.name));

    const bool isGlobalScope = (scopes.size() <= 1);
    const std::string globalKey = isGlobalScope ? sym.mangledName : std::string();
    declareSymbol(node.name, std::move(sym), node.span, globalKey);
}

void SemanticAnalyzer::visit(ReturnASTNode& node) {
    if (!inFunction) return;
    if (currentFunctionReturnType.isVoid()) {
        if (node.value) {
            TypeInfo vTy = evalExpr(node.value.get());
            if (!vTy.isError() && !vTy.isVoid()) {
                recordDiagnostic(CodeGenDiag::makeTypeMismatch(
                    currentFile,
                    "void",
                    vTy.toString(),
                    node.span.isValid() ? node.span.start.line : 1,
                    node.span.isValid() ? node.span.start.column : 1,
                    currentSource,
                    6
                ));
            }
        }
        return;
    }

    if (!node.value) {
        recordDiagnostic(CodeGenDiag::makeTypeMismatch(
            currentFile,
            currentFunctionReturnType.toString(),
            "void",
            node.span.isValid() ? node.span.start.line : 1,
            node.span.isValid() ? node.span.start.column : 1,
            currentSource,
            6
        ));
        return;
    }

    TypeInfo rTy = evalExpr(node.value.get(), &currentFunctionReturnType);
    if (!rTy.isError() && !isImplicitlyConvertible(currentFunctionReturnType, rTy)) {
        recordDiagnostic(CodeGenDiag::makeTypeMismatch(
            currentFile,
            currentFunctionReturnType.toString(),
            rTy.toString(),
            node.span.isValid() ? node.span.start.line : 1,
            node.span.isValid() ? node.span.start.column : 1,
            currentSource,
            6
        ));
    }
}

static bool hasBreak(const std::vector<std::unique_ptr<ASTNode>>& v) {
    for (const auto& s : v) {
        if (!s) continue;
        if (dynamic_cast<BreakASTNode*>(s.get())) return true;
        if (auto* i = dynamic_cast<IfASTNode*>(s.get())) {
            if (hasBreak(i->statements) || hasBreak(i->elseStatements)) return true;
        }
        if (auto* m = dynamic_cast<MatchASTNode*>(s.get())) {
            for (const auto& a : m->arms) {
                if (a && hasBreak(a->bodyStatements)) return true;
            }
        }
    }
    return false;
}

bool SemanticAnalyzer::stmtGuaranteesExit(ASTNode* stmt, bool insideInnerLoop) const {
    if (!stmt) return false;
    if (dynamic_cast<ReturnASTNode*>(stmt)) {
        return true;
    }
    if ((dynamic_cast<BreakASTNode*>(stmt) || dynamic_cast<ContinueASTNode*>(stmt)) && !insideInnerLoop) {
        return true;
    }
    if (auto* lp = dynamic_cast<LoopASTNode*>(stmt)) {
        return !lp->statements.empty() && !hasBreak(lp->statements);
    }
    if (auto* wh = dynamic_cast<WhileASTNode*>(stmt)) {
        if (auto* bl = dynamic_cast<BoolLiteralASTNode*>(wh->condition.get())) {
            if (bl->value) {
                return !wh->statements.empty() && !hasBreak(wh->statements);
            }
        }
        return false;
    }
    if (auto* ifn = dynamic_cast<IfASTNode*>(stmt)) {
        return blockGuaranteesExit(ifn->statements, insideInnerLoop) &&
               !ifn->elseStatements.empty() &&
               blockGuaranteesExit(ifn->elseStatements, insideInnerLoop);
    }
    if (auto* mn = dynamic_cast<MatchASTNode*>(stmt)) {
        if (mn->arms.empty()) return false;
        for (const auto& arm : mn->arms) {
            if (!arm || !arm->hasBlockBody || !blockGuaranteesExit(arm->bodyStatements, insideInnerLoop)) {
                return false;
            }
        }
        return true;
    }
    return false;
}

bool SemanticAnalyzer::blockGuaranteesExit(const std::vector<std::unique_ptr<ASTNode>>& stmts, bool insideInnerLoop) const {
    for (const auto& s : stmts) {
        if (s && stmtGuaranteesExit(s.get(), insideInnerLoop)) {
            return true;
        }
    }
    return false;
}

void SemanticAnalyzer::collectCandidateNames(std::vector<std::string>& out) const {
    out.clear();
    for (const auto& sc : scopes) {
        for (const auto& kv : sc) {
            out.push_back(stripMangledPrefixForDisplay(kv.first));
        }
    }
    for (const auto& kv : functions) {
        out.push_back(stripMangledPrefixForDisplay(kv.first));
    }
}

void SemanticAnalyzer::visit(ProgramASTNode& node) {
    resetState();
        genericFunctions.clear();
    activeGenericBindings.clear();

    pushScope();

    for (const auto& st : node.statements) {
        if (auto* m = dynamic_cast<ModuleDeclASTNode*>(st.get())) {
            analyzeStmt(m);
        } else if (auto* imp = dynamic_cast<ImportDeclASTNode*>(st.get())) {
            analyzeStmt(imp);
        } else if (auto* al = dynamic_cast<TypeAliasASTNode*>(st.get())) {
            analyzeStmt(al);
        } else if (auto* en = dynamic_cast<EnumDeclASTNode*>(st.get())) {
            analyzeStmt(en);
        }
    }
    currentModulePrefix.clear();

    for (const auto& st : node.statements) {
        if (auto* m = dynamic_cast<ModuleDeclASTNode*>(st.get())) {
            analyzeStmt(m);
        } else if (auto* s = dynamic_cast<StructDeclASTNode*>(st.get())) {
            analyzeStmt(s);
        } else if (auto* u = dynamic_cast<UnionDeclASTNode*>(st.get())) {
            analyzeStmt(u);
        }
    }
    currentModulePrefix.clear();

    for (auto& kv : compositeTypes) {
        ensureStructFieldsResolved(kv.first, Span{});
    }

    for (const auto& st : node.statements) {
        if (auto* m = dynamic_cast<ModuleDeclASTNode*>(st.get())) {
            analyzeStmt(m);
        } else if (auto* fn = dynamic_cast<FunctionASTNode*>(st.get())) {
                        if (!fn->genericParams.empty()) {
                genericFunctions[mangleName(fn->name)] = fn;
                genericFunctions[fn->name] = fn;
                continue;
            }

            registerFunctionSignature(*fn, false, {});
        } else if (auto* impl = dynamic_cast<ImplBlockASTNode*>(st.get())) {
            const std::string targetName = currentModulePrefix.empty()
                ? impl->targetType
                : (currentModulePrefix + "__" + impl->targetType);
            for (const auto& method : impl->methods) {
                if (method) {
                    registerFunctionSignature(*method, true, targetName);
                }
            }
        }
    }
    currentModulePrefix.clear();

    for (const auto& st : node.statements) {
        if (auto* m = dynamic_cast<ModuleDeclASTNode*>(st.get())) {
            analyzeStmt(m);
            continue;
        }
        if (dynamic_cast<ImportDeclASTNode*>(st.get()) ||
            dynamic_cast<TypeAliasASTNode*>(st.get()) ||
            dynamic_cast<EnumDeclASTNode*>(st.get()) ||
            dynamic_cast<StructDeclASTNode*>(st.get()) ||
            dynamic_cast<UnionDeclASTNode*>(st.get())) {
            continue;
        }
                if (auto* fn = dynamic_cast<FunctionASTNode*>(st.get())) {
            if (!fn->genericParams.empty()) continue;
        }

        analyzeStmt(st.get());
    }

    currentModulePrefix.clear();
    popScope();
}

void SemanticAnalyzer::analyze(ProgramASTNode* program, const std::string& fileName, const std::string& sourceText) {
    currentFile = fileName.empty() ? "main.stobx" : fileName;
    currentSource = sourceText;
    if (!program) {
        recordDiagnostic(CodeGenDiag::makeStageDiagnostic(
            "C000",
            "semantic",
            "cannot run semantic analysis on a null program AST",
            currentFile,
            1,
            1,
            1,
            CodeGenSeverity::Error,
            {},
            {},
            {},
            currentSource
        ));
        return;
    }
    program->accept(*this);
}

} // namespace stobx
