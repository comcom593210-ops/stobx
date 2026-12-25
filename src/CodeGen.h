#ifndef CODEGEN_H
#define CODEGEN_H

#include "CodeGenDiag.h"
#include "Parser.h"

#include <llvm/Config/llvm-config.h>
#include <llvm/IR/BasicBlock.h>
#include <llvm/IR/CFG.h>
#include <llvm/IR/Constant.h>
#include <llvm/IR/DIBuilder.h>
#include <llvm/IR/DataLayout.h>
#include <llvm/IR/DerivedTypes.h>
#include <llvm/IR/Function.h>
#include <llvm/IR/GlobalVariable.h>
#include <llvm/IR/IRBuilder.h>
#include <llvm/IR/LLVMContext.h>
#include <llvm/IR/Module.h>
#include <llvm/IR/Type.h>
#include <llvm/IR/Value.h>
#include <llvm/Target/TargetMachine.h>

#include <cstdint>
#include <map>
#include <memory>
#include <set>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

class CodeGen : public stobx::ASTVisitor {
public:
    struct TypeId {
        uint32_t id = 0;

        constexpr bool isValid() const noexcept { return id != 0; }
        constexpr bool operator==(const TypeId& other) const noexcept { return id == other.id; }
        constexpr bool operator!=(const TypeId& other) const noexcept { return id != other.id; }
        constexpr bool operator<(const TypeId& other) const noexcept { return id < other.id; }
    };

    struct TypeInfo {
        enum class Kind {
            Void,
            Bool,
            Char,
            SignedInt,
            UnsignedInt,
            Float,
            String,
            Pointer,
            Array,
            Struct,
            Union,
            Enum,
            Function,
      
            List

        };

        TypeId id;
        Kind kind = Kind::Void;
        std::string name;
        unsigned bitWidth = 0;
        int pointerDepth = 0;
        bool isArray = false;
        bool hasArraySize = false;
        uint64_t arraySize = 0;
        bool isMutable = false;
        std::vector<bool> innerMut;
        std::shared_ptr<TypeInfo> elementType;

        bool hasFnSignature = false;
        bool fnIsVariadic = false;
        std::shared_ptr<TypeInfo> fnReturnType;
        std::vector<TypeInfo> fnParamTypes;

        bool isPointer() const noexcept {
            return pointerDepth > 0 || kind == Kind::Pointer;
        }
                bool isListType() const noexcept {
            return kind == Kind::List && pointerDepth == 0 && !isArray;
        }

        bool isStringType() const noexcept {
            return kind == Kind::String && pointerDepth == 0 && !isArray;
        }
        bool isSignedIntType() const noexcept {
            return kind == Kind::SignedInt && pointerDepth == 0 && !isArray;
        }
        bool isUnsignedIntType() const noexcept {
            return kind == Kind::UnsignedInt && pointerDepth == 0 && !isArray;
        }
        bool isIntegerLike() const noexcept {
            return isSignedIntType() || isUnsignedIntType() ||
                   (kind == Kind::Bool && pointerDepth == 0 && !isArray) ||
                   (kind == Kind::Char && pointerDepth == 0 && !isArray);
        }
        bool isFloatType() const noexcept {
            return kind == Kind::Float && pointerDepth == 0 && !isArray;
        }

        TypeInfo pointerTo(bool mutPtr = false) const {
            TypeInfo p = *this;
            p.id = TypeId{};
            if (pointerDepth > 0 || kind == Kind::Pointer) {
                p.innerMut.push_back(isMutable);
            }
            p.isMutable = mutPtr;
            if (p.kind == Kind::Void && p.pointerDepth == 0 && !p.isArray) {
                p.kind = Kind::Pointer;
                p.pointerDepth = 1;
                p.elementType = std::make_shared<TypeInfo>(*this);
                return p;
            }
            p.pointerDepth += 1;
            if (!p.elementType) {
                TypeInfo inner = *this;
                inner.id = TypeId{};
                inner.pointerDepth = 0;
                inner.isArray = false;
                inner.isMutable = false;
                inner.innerMut.clear();
                p.elementType = std::make_shared<TypeInfo>(std::move(inner));
            }
            return p;
        }

        TypeInfo derefOnce() const {
            if (pointerDepth == 1 && (isArray || kind == Kind::List)) {

                TypeInfo d = *this;
                d.id = TypeId{};
                d.pointerDepth = 0;
                return d;
            }
            if (pointerDepth > 1) {
                TypeInfo d = *this;
                d.id = TypeId{};
                d.pointerDepth -= 1;
                if (!d.innerMut.empty()) {
                    d.isMutable = d.innerMut.back();
                    d.innerMut.pop_back();
                } else {
                    d.isMutable = false;
                }
                return d;
            }
            if (pointerDepth == 1) {
                if (elementType) {
                    TypeInfo d = *elementType;
                    return d;
                }
                if (isArray) {
                    TypeInfo d = *this;
                    d.id = TypeId{};
                    d.pointerDepth = 0;
                    return d;
                }
                TypeInfo d;
                if (kind == Kind::Pointer) {
                    d.kind = Kind::Void;
                    d.name = "void";
                    d.bitWidth = 0;
                } else {
                    d.kind = kind;
                    d.name = name;
                    d.bitWidth = bitWidth;
                }
                d.pointerDepth = 0;
                d.isArray = false;
                d.isMutable = false;
                return d;
            }
            if (isArray && elementType) {
                TypeInfo d = *elementType;
                return d;
            }
            return *this;
        }

        std::string toString() const {
            std::string base;
            if (isArray) {
                std::string elemStr = elementType ? elementType->toString() : name;
                base = hasArraySize
                    ? ("[" + elemStr + "; " + std::to_string(arraySize) + "]")
                    : ("[" + elemStr + "]");
            } else if (pointerDepth > 0 && elementType) {
                base = elementType->toString();
            } else {
                base = name.empty() ? "void" : name;
            }
            if (pointerDepth > 0) {
                std::string prefix;
                if (pointerDepth == 1) {
                    prefix += isMutable ? "*mut " : "*";
                } else {
                    for (int i = 0; i < pointerDepth - 1; ++i) {
                        const bool m = (i < static_cast<int>(innerMut.size())) ? innerMut[i] : false;
                        prefix += m ? "*mut " : "*";
                    }
                    prefix += isMutable ? "*mut " : "*";
                }
                return prefix + base;
            }
            return base;
        }
    };

    explicit CodeGen(const std::string& moduleName = "stobx_module", const std::string& cpuName = "");
    ~CodeGen() override;

    void configureTarget(const std::string& cpuName = "");
    void generate(stobx::ProgramASTNode* program, const std::string& fileName = "main.stobx", const std::string& sourceText = {});
    void setEmitDebugInfo(bool enable) noexcept { emitDebugInfoFlag = enable; }
    bool getEmitDebugInfo() const noexcept { return emitDebugInfoFlag; }

    void dumpIR() const;
    bool emitIRToFile(const std::string& filename);
    bool emitObjectToFile(const std::string& filename, const std::string& cpuName = "");
    bool runOptimizationPipeline(unsigned optLevel = 2);

    bool hasErrors() const noexcept;
    bool hasWarnings() const noexcept;
    const std::vector<std::string>& getErrors() const;
    const std::vector<stobx::CodeGenDiagnostic>& getDiagnostics() const noexcept { return diagnostics; }
    std::string getDiagnosticsJson() const { return stobx::CodeGenDiag::toJson(diagnostics); }
    std::string getFormattedDiagnostics(bool useColor = false) const {
        return stobx::CodeGenDiag::formatAll(diagnostics, useColor, false, sourceText);
    }

    llvm::Module* getModule() const noexcept { return module.get(); }
    llvm::LLVMContext& getContext() noexcept { return context; }

    void visit(stobx::NumberASTNode& node) override;
    void visit(stobx::StringASTNode& node) override;
    void visit(stobx::CharLiteralASTNode& node) override;
    void visit(stobx::BoolLiteralASTNode& node) override;
    void visit(stobx::NullLiteralASTNode& node) override;
        void visit(stobx::StructLiteralASTNode& node) override;
    void visit(stobx::ArrayLiteralASTNode& node) override;


    void visit(stobx::VariableASTNode& node) override;
    void visit(stobx::ScopeResolutionASTNode& node) override;
    void visit(stobx::FieldAccessASTNode& node) override;
    void visit(stobx::IndexASTNode& node) override;
    void visit(stobx::TryASTNode& node) override;
 void visit(stobx::AwaitASTNode& node) override;
    void visit(stobx::FunctionCallASTNode& node) override;
    void visit(stobx::UnaryASTNode& node) override;
    void visit(stobx::CastASTNode& node) override;
    void visit(stobx::SizeOfASTNode& node) override;
    void visit(stobx::BinaryASTNode& node) override;
    void visit(stobx::PrintASTNode& node) override;
    void visit(stobx::AssignmentASTNode& node) override;
    void visit(stobx::ProgramASTNode& node) override;
    void visit(stobx::ModuleDeclASTNode& node) override;
    void visit(stobx::ImportDeclASTNode& node) override;
    void visit(stobx::TypeAliasASTNode& node) override;
    void visit(stobx::StructDeclASTNode& node) override;
    void visit(stobx::UnionDeclASTNode& node) override;
    void visit(stobx::EnumDeclASTNode& node) override;
    void visit(stobx::WildcardPatternASTNode& node) override;
    void visit(stobx::LiteralPatternASTNode& node) override;
    void visit(stobx::IdentifierPatternASTNode& node) override;
    void visit(stobx::PathPatternASTNode& node) override;
    void visit(stobx::MatchArmASTNode& node) override;
    void visit(stobx::MatchASTNode& node) override;
    void visit(stobx::IfASTNode& node) override;
    void visit(stobx::WhileASTNode& node) override;
    void visit(stobx::ForASTNode& node) override;
    void visit(stobx::LoopASTNode& node) override;
 void visit(stobx::UnsafeBlockASTNode& node) override;
    void visit(stobx::BreakASTNode& node) override;
    void visit(stobx::ContinueASTNode& node) override;
    void visit(stobx::ParameterASTNode& node) override;
    void visit(stobx::FunctionASTNode& node) override;
    void visit(stobx::TraitDeclASTNode& node) override;
 void visit(stobx::ImplBlockASTNode& node) override;
    void visit(stobx::VariableDeclarationASTNode& node) override;
    void visit(stobx::ReturnASTNode& node) override;

private:
    static constexpr int kMaxRecursionDepth = 2048;
    static constexpr int kMaxConstEvalDepth = 256;
    static constexpr int kMaxTypeAliasDepth = 64;
    static constexpr uint64_t kMaxArrayElements = 1ULL << 32;
    static constexpr uint64_t kMaxStackAllocBytes = 1024ULL * 1024ULL;
    static constexpr uint64_t kLargeAggregateThresholdBytes = 64ULL;

    struct VarBinding {
        llvm::Value* pointer = nullptr;
        llvm::Type* llvmType = nullptr;
        TypeInfo typeInfo;
        bool isMutable = false;
        bool isConst = false;
        bool isStatic = false;
        bool isExtern = false;
        bool isString = false;
        bool isStackLocal = false;
        llvm::DILocalVariable* debugVar = nullptr;
        uint32_t declLine = 1;
        uint32_t declColumn = 1;
        uint32_t declLength = 1;
    };

    struct StructLayoutInfo {
        TypeId typeId;
        std::string name;
        std::string modulePrefix;
        bool isUnion = false;
        bool bodyFinalized = false;
        bool finalizing = false;
        llvm::StructType* llvmStructType = nullptr;
        std::vector<std::string> fieldNames;
        std::vector<TypeInfo> fieldTypes;
        std::unordered_map<std::string, unsigned> fieldIndexMap;
        std::vector<stobx::StructFieldDecl> rawFields;
    };

    struct FunctionMeta {
        llvm::Function* fn = nullptr;
        TypeInfo returnType;
        std::vector<TypeInfo> paramTypes;
        bool isVoid = false;
        bool isExtern = false;
        bool isVariadic = false;
        bool isMethod = false;
        uint32_t declLine = 1;
        uint32_t declColumn = 1;
    };

    struct LoopContext {
        llvm::BasicBlock* continueBlock = nullptr;
        llvm::BasicBlock* breakBlock = nullptr;
    };

    struct PendingRuntimeGlobalInit {
        llvm::GlobalVariable* globalVar = nullptr;
        TypeInfo varType;
        stobx::VariableDeclarationASTNode* declNode = nullptr;
        std::string modulePrefix;
    };

    struct CachedAddressEntry {
        llvm::Value* addr = nullptr;
        TypeInfo typeInfo;
        bool isMutable = false;
    };

    struct DecayedArrayRecord {
        TypeInfo arrayType;
        bool valid = false;
        uint64_t generation = 0;
    };

    static TypeInfo cloneNestedArrayType(const TypeInfo& src);
    static constexpr bool isStructFieldWritable(bool baseMutable, bool /*fieldMutable*/) noexcept {
        return baseMutable;
    }

    TypeInfo realArrayType(llvm::Value* v, const TypeInfo& ty) const;
    void registerDecayedArrayEntry(llvm::Value* addr, const TypeInfo& arrTy);
    void invalidateDecayedArrayEntry(const llvm::Value* addr);
    void clearDecayedArrayState();

    TypeInfo typeOfExprNoEmit(stobx::ASTNode* expr);
    llvm::Value* requireValue(llvm::Value* v, TypeInfo& t, const stobx::Span& s);
    std::string fullTypeCacheKey(const TypeInfo& info) const;
    bool isReservedLibcSymbol(const std::string& sym) const noexcept;
    bool isTargetWindows() const noexcept;
    bool isBlockReachable(llvm::BasicBlock* bb) const;
    bool computeCheckedArrayElements(const TypeInfo& arrTy, uint64_t& outElements, const stobx::Span& span);
    bool checkedByteSize(llvm::Type* llvmTy, uint64_t& outBytes, const stobx::Span& span);
    bool validateArrayAllocationSize(const TypeInfo& arrTy, bool stackAlloc, const stobx::Span& span);
    void emitAggregateZero(llvm::Value* dstPtr, llvm::Type* llvmTy, const stobx::Span& span);
    void emitAggregateCopy(llvm::Value* dstPtr, llvm::Value* srcPtr, llvm::Type* llvmTy, const stobx::Span& span);
    void emitSignedIntegerLiteral(uint64_t mag, bool neg, const stobx::Span& span);
    void registerImplMethods(stobx::ImplBlockASTNode& node, bool emitBodies);
    void declareTopLevelVariable(stobx::VariableDeclarationASTNode& node);
    void applyFunctionSecurityAttributes(llvm::Function* fn, bool isMain = false);
    bool canEscapedLocalPointer(llvm::Value* val, const TypeInfo& ty) const;

    uint32_t nextTypeIdCounter = 1;
    std::unordered_map<std::string, uint32_t> canonicalTypeIds;

    llvm::LLVMContext context;
    std::unique_ptr<llvm::Module> module;
    std::unique_ptr<llvm::IRBuilder<>> builder;
    std::unique_ptr<llvm::TargetMachine> targetMachine;
    std::string targetTripleStr;
    std::string configuredCPU;

    std::unique_ptr<llvm::DIBuilder> diBuilder;
    llvm::DICompileUnit* diCompileUnit = nullptr;
    llvm::DIFile* diMainFile = nullptr;
    std::vector<llvm::DIScope*> diScopeStack;
    std::unordered_map<std::string, llvm::DIType*> diTypeCache;
    bool debugInfoEnabled = false;
    bool debugInfoFinalized = false;
    bool emitDebugInfoFlag = false;
    bool strictTypeCheckPhase = false;
    bool isGeneratingProgram = false;
    bool speculativeMode = false;

    std::string sourceFileName = "main.stobx";
    std::string sourceText;
    stobx::ProgramASTNode* currentProgramAST = nullptr;
    int recursionDepth = 0;
    int constEvalDepth = 0;

    std::vector<std::unordered_map<std::string, VarBinding>> scopes;
    std::unordered_map<std::string, StructLayoutInfo> structLayouts;
    std::unordered_map<std::string, std::string> structLayoutAliases;
    std::unordered_map<std::string, std::unordered_map<std::string, int64_t>> enumValues;
    std::unordered_map<std::string, std::string> enumValueAliases;
    std::unordered_map<std::string, TypeId> enumTypeIds;
    std::unordered_map<std::string, llvm::StructType*> enumTaggedTypes;
    std::unordered_map<std::string, std::unordered_map<std::string, TypeInfo>> enumPayloadTypes;
    std::unordered_map<std::string, uint64_t> enumPayloadMaxBytes;
    std::unordered_map<std::string, FunctionMeta> functionTable;
    std::unordered_map<std::string, stobx::TypeSpec> typeAliases;
        std::unordered_map<std::string, stobx::FunctionASTNode*> genericFunctions;
    std::unordered_map<std::string, TypeInfo> activeGenericBindings;

    std::unordered_map<std::string, std::string> importedModules;
    std::unordered_set<std::string> declaredModules;
    std::unordered_set<const stobx::VariableDeclarationASTNode*> declaredTopLevelVars;
    std::unordered_set<const llvm::Value*> localStackAllocas;
    std::unordered_set<const llvm::Value*> localPointerHolders;
    std::unordered_set<llvm::Value*> tempAllocatedStrings;
    std::string currentModulePrefix;

    std::vector<LoopContext> loopStack;
    std::vector<PendingRuntimeGlobalInit> pendingRuntimeGlobalInits;
    std::unordered_map<const stobx::ASTNode*, CachedAddressEntry> evalAddressCache;
    uint64_t decayedArrayGeneration = 0;
    std::unordered_map<const llvm::Value*, DecayedArrayRecord> decayedArrayMap;
    std::unordered_set<const llvm::Value*> activeDecayedArrayKeys;
    std::vector<std::vector<const llvm::Value*>> scopeDecayedArrayKeys;
    llvm::Function* currentFunction = nullptr;
    TypeInfo currentFunctionReturnType;
    bool currentFunctionIsVoid = false;
    llvm::BasicBlock* currentMatchDoneBB = nullptr;

    struct MatchArmResult {
        llvm::BasicBlock* block = nullptr;
        llvm::Value* value = nullptr;
        TypeInfo type;
    };
    std::vector<MatchArmResult>* currentMatchResults = nullptr;


    llvm::Value* lastValue = nullptr;
    TypeInfo lastTypeInfo;
    bool lastValueIsPointer = false;
    bool lastValueIsLValue = false;
    bool lastValueIsMutable = false;

    bool lastValueIsDecayedArray = false;
    TypeInfo lastDecayType;

    const TypeInfo* activeExpectedType = nullptr;
    TypeInfo currentMatchType;
    llvm::Value* currentMatchValue = nullptr;
    bool currentMatchIsString = false;

    stobx::Span currentSpan;
    std::vector<stobx::CodeGenDiagnostic> diagnostics;
    mutable std::vector<std::string> cachedLegacyErrors;
    mutable bool legacyErrorsDirty = true;
    std::unordered_map<std::string, unsigned> staticCounter;
    std::unordered_map<std::string, llvm::GlobalVariable*> formatStrings;
    std::unordered_map<std::string, llvm::GlobalVariable*> stringLiteralCache;

    TypeId assignTypeId(const TypeInfo& info);
    bool isStackLocalAddress(llvm::Value* addr) const;

    void reportErrorAt(
        const std::string& code,
        const std::string& msg,
        const stobx::Span& span = {},
        const std::string& suggestion = {},
        const std::string& note = {},
        const std::string& help = {}
    );
    void reportWarningAt(
        const std::string& code,
        const std::string& msg,
        const stobx::Span& span = {},
        const std::string& suggestion = {},
        const std::string& note = {},
        const std::string& help = {}
    );
    bool verifyModuleWithDiagnostics(const std::string& phaseLabel);
    bool requireInsertBlock(const stobx::Span& span, const char* contextName);

    void initializeDebugInfo(const std::string& filePath, bool isOptimized = false);
    void finalizeDebugInfo();
    llvm::DIType* getDebugType(const TypeInfo& ty);
    llvm::DIScope* currentDIScope() const noexcept;
    void setDebugLocation(const stobx::Span& span);
    void setDebugLocation(uint32_t line, uint32_t column);
    void emitVariableDebugInfo(VarBinding& binding, const std::string& name, uint32_t line, uint32_t column, bool isParam = false, unsigned argNo = 1);

    void pushScope();
    void popScope();
 void emitRecursiveDropValue(llvm::Value* valPtr, const TypeInfo& ty, std::unordered_set<std::string>& visiting, const char* tagPrefix);
    void emitMoveZeroValue(llvm::Value* valPtr, const TypeInfo& ty, std::unordered_set<std::string>& visiting);
    bool declareVariable(const std::string& name, VarBinding binding, const std::string& globalKey = {});
    VarBinding* lookupVariable(const std::string& name);

    llvm::Type* getVoidType();
    llvm::Type* getBoolType();
    llvm::Type* getCharType();
    llvm::Type* getInt8Type();
    llvm::Type* getInt16Type();
    llvm::Type* getInt32Type();
    llvm::Type* getInt64Type();
    llvm::IntegerType* getIntPtrType();
    llvm::Type* getFloatType();
    llvm::Type* getDoubleType();
    llvm::Type* getStringType();
    llvm::PointerType* getPtrType(llvm::Type* elemTy = nullptr); 

    bool isBuiltinTypeName(const std::string& typeName) const;
    TypeInfo makeBuiltinTypeInfo(const std::string& typeName, const stobx::Span& span = {});
    stobx::TypeSpec expandTypeAlias(const stobx::TypeSpec& spec, std::unordered_set<std::string>& visited, const stobx::Span& span, int depth = 0);
    TypeInfo resolveTypeSpec(const stobx::TypeSpec& spec, const std::string& fallbackName, const stobx::Span& span, int depth = 0);
    llvm::Type* resolveLLVMType(const TypeInfo& info);

    bool isSignedIntType(const TypeInfo& info) const noexcept;
    bool isUnsignedIntType(const TypeInfo& info) const noexcept;
    bool isFloatingType(const TypeInfo& info) const noexcept;
    bool isNumericType(const TypeInfo& info) const noexcept;
    bool arePointerQualifiersCompatible(const TypeInfo& fromPtr, const TypeInfo& toPtr, const stobx::Span& span, bool allowExplicitCast);
    bool areArrayTypesCompatible(const TypeInfo& dstArr, const TypeInfo& srcArr, const stobx::Span& span);
    bool areFunctionSignaturesCompatible(const TypeInfo& fromFn, const TypeInfo& toFn, const stobx::Span& span);
    bool checkStructForRecursiveValue(const std::string& rootStructName, const TypeInfo& fieldTy, std::unordered_set<std::string>& visited, const stobx::Span& span);

    llvm::Value* createEntryAlloca(llvm::Function* fn, llvm::Type* ty, const std::string& name);
    void emitZeroArray(llvm::Value* arrayPtr, const TypeInfo& arrTy, const stobx::Span& span);
    llvm::Value* ensureRValue(llvm::Value* val, TypeInfo& info, bool isLValue, const stobx::Span& span);
    void emitArrayCopy(llvm::Value* dstArrayPtr, llvm::Value* srcArrayPtr, const TypeInfo& dstArrTy, const TypeInfo* srcArrTy, const stobx::Span& span);
    llvm::Value* castValueToType(llvm::Value* val, const TypeInfo& fromInfo, const TypeInfo& toInfo, const stobx::Span& span, bool allowExplicitCast = false);
    llvm::Value* promoteVariadicArg(llvm::Value* val, const TypeInfo& argTy, const stobx::Span& span);
    llvm::Constant* getNullConstantForType(const TypeInfo& info);
    llvm::Constant* getDefaultZeroConstant(const TypeInfo& info);
    llvm::Value* getPoisonOrFallback(const TypeInfo& info);

    llvm::FunctionCallee getPrintfCallee();
    llvm::GlobalVariable* getOrCreateFormatString(const std::string& key, const std::string& fmt);
    llvm::GlobalVariable* getOrCreateStringLiteral(const std::string& text);
    void ensureStringHelpersDeclared();
    llvm::Value* emitSafeStrLen(llvm::Value* strPtr);
    void emitStringIndexBoundsCheck(llvm::Value* strPtr, llvm::Value* idxVal, const stobx::Span& span);
    void emitFreeIfTempString(llvm::Value* val);
    void consumeTempString(llvm::Value* val);
    llvm::Value* emitStringConcat(llvm::Value* lhs, llvm::Value* rhs);
    llvm::Value* emitStringEquals(llvm::Value* lhs, llvm::Value* rhs, bool negate = false);
    llvm::Value* emitStringCompare(llvm::Value* lhs, llvm::Value* rhs, const std::string& op);
    void emitPrintValue(llvm::Value* val, const TypeInfo& info);

    void emitRuntimePanicTrap(const std::string& msg, const char* blockPrefix);
    void emitNullCheck(llvm::Value* ptrVal, const stobx::Span& span);
    void emitBoundsCheck(llvm::Value* idxVal, uint64_t arraySize, const stobx::Span& span);
    void emitDivRemSafetyChecks(const std::string& op, llvm::Value* lhs, llvm::Value* rhs, bool isSigned, const stobx::Span& span);
    llvm::Value* emitAddOverflowCheck(llvm::Value* lhs, llvm::Value* rhs, bool isSigned, const stobx::Span& span);
    llvm::Value* emitSubOverflowCheck(llvm::Value* lhs, llvm::Value* rhs, bool isSigned, const stobx::Span& span);
    llvm::Value* emitMulOverflowCheck(llvm::Value* lhs, llvm::Value* rhs, bool isSigned, const stobx::Span& span);
    llvm::Value* maskShiftAmount(llvm::Value* shiftAmt, llvm::Type* targetIntTy);
    llvm::Value* emitCompoundAssignmentOp(
        const std::string& op,
        llvm::Value* lhsVal,
        const TypeInfo& lhsTy,
        llvm::Value* rhsVal,
        const TypeInfo& rhsTy,
        const stobx::Span& span
    );

    std::string mangleSymbolName(const std::string& baseName) const;
    std::string methodSymbolName(const std::string& ownerType, const std::string& methodName) const;
    std::string applyModulePrefix(const std::string& name) const;
    std::vector<std::string> getPathCandidates(const std::vector<std::string>& path) const;
    bool resolvePathValue(const std::vector<std::string>& path, const stobx::Span& span, TypeInfo& outTy, llvm::Value*& outVal, bool& outIsPtr, bool& outIsLVal, bool& outIsMut);

    StructLayoutInfo* findStructLayout(const std::string& rawName);
    const StructLayoutInfo* findStructLayout(const std::string& rawName) const;
    void registerStructOrUnionStub(const std::string& rawName, bool isUnion, const std::vector<stobx::StructFieldDecl>& fields, const stobx::Span& span = {});
    void finalizeStructOrUnionBody(const std::string& rawName, const stobx::Span& span);
    void registerEnumDecl(const stobx::EnumDeclASTNode& node);

    llvm::Constant* evaluateConstantExpr(stobx::ASTNode* expr, const TypeInfo& targetHint, TypeInfo* outTy = nullptr, bool allowExplicitCast = false);
    void emitGlobalInitCTORIfNeeded();

    llvm::Function* declareFunctionPrototype(
        const std::string& symbolName,
        const TypeInfo& retType,
        const std::vector<TypeInfo>& paramTypes,
        const std::vector<std::string>& paramNames,
        bool isVariadic,
        bool isExtern,

        bool isMethod = false,
        const stobx::Span& declSpan = {}
    );
        std::string instantiateGenericFunction(
                    stobx::FunctionASTNode* fnNode,
        const std::string& rawName,
        const std::vector<TypeInfo>& typeArgs,
        const stobx::Span& callSpan
    );
    void emitFunctionBody(
        stobx::FunctionASTNode& node,
        const std::string& symbolName,
        const TypeInfo& retType,
        const std::vector<TypeInfo>& paramTypes,
        bool isMethod,
        const TypeInfo* selfType
    );

    bool blockHasTerminator(llvm::BasicBlock* bb) const noexcept;
    void emitBranchIfNotTerminated(llvm::BasicBlock* target);

    llvm::Value* getObjectAddress(stobx::ASTNode* obj, TypeInfo& ty, bool& mut);
    llvm::Value* generateAddressOfExpression(stobx::ASTNode* expr, TypeInfo* outType = nullptr, bool* outMutable = nullptr);
    llvm::Value* generateExpression(stobx::ASTNode* expr, TypeInfo* outType = nullptr, bool* outIsLValue = nullptr, bool* outIsMutable = nullptr, const TypeInfo* expectedType = nullptr);
    void generateStatement(stobx::ASTNode* stmt);
    void collectAllCandidateNames(std::vector<std::string>& out) const;
};

#endif
