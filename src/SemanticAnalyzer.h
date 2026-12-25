#ifndef STOBX_SEMANTIC_ANALYZER_H
#define STOBX_SEMANTIC_ANALYZER_H

#include "CodeGenDiag.h"
#include "Parser.h"

#include <cstdint>
#include <memory>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace stobx {

class SemanticAnalyzer : public ASTVisitor {
public:
    struct TypeInfo {
        enum class Kind {
            Void,
            Bool,
            Char,
            Int,
            UInt,
            Float,
            String,
            Struct,
            Union,
            Enum,
            Pointer,
            Array,
            List,
            Function,
            Error
        };

        Kind kind = Kind::Void;
        std::string name;
        int bitWidth = 0;
        bool isSigned = false;
        bool isMutable = false; // True if mutable binding/field or mutable pointee (*mut T)
        int pointerDepth = 0;
        bool isArray = false;
        bool hasArraySize = false;
        uint64_t arraySize = 0;
        std::shared_ptr<TypeInfo> elementType;

        // Literal & constant-folding metadata
        bool isIntLiteral = false;
        bool isFloatLiteral = false;
        bool isNullLiteral = false;
        bool isConstExpr = false;
        int64_t constIntVal = 0;
        uint64_t constUIntVal = 0;
        bool constIsUnsigned = false;
        double constFloatVal = 0.0;

        bool isError() const { return kind == Kind::Error; }
        bool isVoid() const { return kind == Kind::Void && pointerDepth == 0 && !isArray; }
        bool isBool() const { return kind == Kind::Bool && pointerDepth == 0 && !isArray; }
        bool isChar() const { return kind == Kind::Char && pointerDepth == 0 && !isArray; }
        bool isString() const { return kind == Kind::String && pointerDepth == 0 && !isArray; }
        bool isInt() const { return kind == Kind::Int && pointerDepth == 0 && !isArray; }
        bool isUInt() const { return kind == Kind::UInt && pointerDepth == 0 && !isArray; }
        bool isFloat() const { return kind == Kind::Float && pointerDepth == 0 && !isArray; }
        bool isPointer() const { return pointerDepth > 0 || kind == Kind::Pointer; }
        bool isArrayType() const { return isArray; }
        bool isStruct() const { return kind == Kind::Struct && pointerDepth == 0 && !isArray; }
        bool isUnion() const { return kind == Kind::Union && pointerDepth == 0 && !isArray; }
        bool isEnum() const { return kind == Kind::Enum && pointerDepth == 0 && !isArray; }

        bool isIntegerLike() const {
            return isInt() || isUInt() || isChar() || isBool() || isEnum();
        }

        bool isNumeric() const {
            return isInt() || isUInt() || isFloat() || isChar();
        }
        bool isList() const { return kind == Kind::List && pointerDepth == 0 && !isArray; }

        bool equals(const TypeInfo& other) const {
            if (kind != other.kind || pointerDepth != other.pointerDepth || isArray != other.isArray) {
                return false;
            }
            if (bitWidth != other.bitWidth || isSigned != other.isSigned || hasArraySize != other.hasArraySize) {
                return false;
            }
            if (hasArraySize && arraySize != other.arraySize) {
                return false;
            }
            if (kind == Kind::Struct || kind == Kind::Union || kind == Kind::Enum) {
                if (name != other.name) {
                    return false;
                }
            }
            if (elementType || other.elementType) {
                if (!elementType || !other.elementType) {
                    return false;
                }
                return elementType->equals(*other.elementType);
            }
            return true;
        }

        // N2: derefOnce() returns the pointee/element type with its OWN mutability (never granting *mut T to *T)
        TypeInfo derefOnce() const {
            if (isArray && elementType) {
                TypeInfo elem = *elementType;
                return elem;
            }
            if (pointerDepth > 1) {
                TypeInfo next = *this;
                next.pointerDepth -= 1;
                if (elementType) {
                    next.isMutable = elementType->isMutable;
                }
                return next;
            }
                    if (pointerDepth == 1 && kind == Kind::List) {
            TypeInfo res = *this;
            res.pointerDepth = 0;
            return res;
        }
            if (pointerDepth == 1) {
                if (elementType) {
                    return *elementType;
                }
                TypeInfo res;
                res.kind = Kind::Void;
                res.name = "void";
                res.isMutable = false;
                return res;
            }
            if (kind == Kind::String) {
                TypeInfo ch;
                ch.kind = Kind::Char;
                ch.name = "char";
                ch.bitWidth = 8;
                ch.isSigned = false;
                ch.isMutable = false;
                return ch;
            }
            TypeInfo err;
            err.kind = Kind::Error;
            err.name = "<error>";
            return err;
        }

        TypeInfo pointerTo(bool mutPtr = false) const {
            TypeInfo ptr;
            ptr.kind = Kind::Pointer;
            ptr.name = "*" + toString();
            ptr.bitWidth = 64;
            ptr.isSigned = false;
            ptr.pointerDepth = 1;
            ptr.isArray = false;
            ptr.isMutable = mutPtr;
            TypeInfo inner = *this;
            inner.isIntLiteral = false;
            inner.isFloatLiteral = false;
            inner.isNullLiteral = false;
            inner.isConstExpr = false;
            ptr.elementType = std::make_shared<TypeInfo>(std::move(inner));
            return ptr;
        }

        std::string toString() const {
            std::string base;
                        if (kind == Kind::List && pointerDepth == 0 && !isArray) {
                std::string elemStr = elementType ? elementType->toString() : "i64";
                return "List<" + elemStr + ">";
            }
            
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
                for (int i = 0; i < pointerDepth; ++i) {
                    prefix += isMutable ? "*mut " : "*";
                }
                return prefix + base;
            }
            return base;
        }
    };

    struct SymbolInfo {
        std::string name;
        std::string mangledName;
        TypeInfo type;
        bool isMutable = false;
        bool isConst = false;
        bool isStatic = false;
        bool isExtern = false;
        bool isFunction = false;
        bool isString = false;
        bool hasLetKeyword = false;
        uint32_t declLine = 1;
        uint32_t declColumn = 1;
        uint32_t declLength = 1;
    };

    struct FunctionSignature {
        std::string name;
        std::string mangledName;
        TypeInfo returnType;
        std::vector<TypeInfo> paramTypes;
        bool isVariadic = false;
        bool isExtern = false;
        bool isMethod = false;
        std::string ownerType;
        uint32_t declLine = 1;
        uint32_t declColumn = 1;
    };

    struct StructInfo {
        std::string name;
        bool isUnion = false;
        bool fieldsResolved = false;
        bool resolving = false;
        std::vector<std::string> fieldNames;
        std::vector<TypeInfo> fieldTypes;
        std::unordered_map<std::string, size_t> fieldIndex;
        std::vector<StructFieldDecl> rawFields;
    };

    struct EnumInfo {
        std::string name;
        std::vector<std::string> variants;
        std::unordered_map<std::string, int64_t> values;
        bool hasPayload = false;
        std::unordered_map<std::string, TypeInfo> payloadTypes;
    };

    SemanticAnalyzer();
    ~SemanticAnalyzer() override = default;

    void analyze(ProgramASTNode* program, const std::string& fileName = "main.stobx", const std::string& sourceText = {});
    bool hasErrors() const;
    bool hasWarnings() const;
    const std::vector<CodeGenDiagnostic>& getDiagnostics() const { return diagnostics; }
    const std::vector<std::string>& getErrors() const { return legacyErrors; }

    void visit(NumberASTNode& node) override;
    void visit(StringASTNode& node) override;
        void visit(ArrayLiteralASTNode& node) override;
    void visit(CharLiteralASTNode& node) override;
    void visit(BoolLiteralASTNode& node) override;
    void visit(NullLiteralASTNode& node) override;
        void visit(StructLiteralASTNode& node) override;
    void visit(VariableASTNode& node) override;
    void visit(ScopeResolutionASTNode& node) override;
    void visit(FieldAccessASTNode& node) override;
    void visit(IndexASTNode& node) override;
    void visit(TryASTNode& node) override;
 void visit(AwaitASTNode& node) override;
    void visit(FunctionCallASTNode& node) override;
    void visit(UnaryASTNode& node) override;
    void visit(CastASTNode& node) override;
    void visit(SizeOfASTNode& node) override;
    void visit(BinaryASTNode& node) override;
    void visit(PrintASTNode& node) override;
    void visit(AssignmentASTNode& node) override;
    void visit(ProgramASTNode& node) override;
    void visit(ModuleDeclASTNode& node) override;
    void visit(ImportDeclASTNode& node) override;
    void visit(TypeAliasASTNode& node) override;
    void visit(StructDeclASTNode& node) override;
    void visit(UnionDeclASTNode& node) override;
    void visit(EnumDeclASTNode& node) override;
    void visit(WildcardPatternASTNode& node) override;
    void visit(LiteralPatternASTNode& node) override;
    void visit(IdentifierPatternASTNode& node) override;
    void visit(PathPatternASTNode& node) override;
    void visit(MatchArmASTNode& node) override;
    void visit(MatchASTNode& node) override;
    void visit(IfASTNode& node) override;
    void visit(WhileASTNode& node) override;
    void visit(ForASTNode& node) override;
    void visit(LoopASTNode& node) override;
 void visit(UnsafeBlockASTNode& node) override;
    void visit(BreakASTNode& node) override;
    void visit(ContinueASTNode& node) override;
    void visit(ParameterASTNode& node) override;
    void visit(FunctionASTNode& node) override;
    void visit(TraitDeclASTNode& node) override;
 void visit(ImplBlockASTNode& node) override;
    void visit(VariableDeclarationASTNode& node) override;
    void visit(ReturnASTNode& node) override;

private:
    static constexpr int kMaxRecursionDepth = 256;
    static constexpr uint64_t kMaxArrayElements = 1ULL << 32;

    std::string currentFile = "main.stobx";
    std::string currentSource;
    Span currentSpan;
    int recursionDepth = 0;

    std::string currentModulePrefix;
    std::unordered_map<std::string, std::string> importedAliases;
    std::unordered_set<std::string> importedDirectSymbols;

    std::vector<std::unordered_map<std::string, SymbolInfo>> scopes;
    std::unordered_map<std::string, FunctionSignature> functions;
    std::unordered_map<std::string, StructInfo> compositeTypes;
    std::unordered_map<std::string, std::string> compositeAliases; // shortName -> fullName
    std::unordered_map<std::string, EnumInfo> enums;
    std::unordered_map<std::string, std::string> enumAliases;      // shortName -> fullName
    std::unordered_map<std::string, TypeSpec> typeAliases;
    std::unordered_map<std::string, FunctionASTNode*> genericFunctions;
    std::unordered_map<std::string, TypeInfo> activeGenericBindings;

    TypeInfo lastExprType;
    bool lastExprIsLValue = false;
    bool lastExprIsMutable = false;

    TypeInfo currentFunctionReturnType;
    bool inFunction = false;
    bool currentFunctionIsMain = false;
    int loopDepth = 0;

    TypeInfo currentMatchType;
    bool inMatch = false;

    std::vector<CodeGenDiagnostic> diagnostics;
    std::vector<std::string> legacyErrors;

    void resetState();
    void recordDiagnostic(const CodeGenDiagnostic& diag);
    void refreshLegacyErrors();

    void pushScope();
    void popScope();
    bool declareSymbol(const std::string& name, SymbolInfo info, const Span& span, const std::string& globalKey = {});
    SymbolInfo* lookupSymbol(const std::string& name);

    std::string mangleName(const std::string& baseName) const;
    std::string methodSymbolName(const std::string& ownerType, const std::string& methodName) const;
    std::vector<std::string> buildPathCandidates(const std::vector<std::string>& path) const;
    const FunctionSignature* findFunctionSignature(const std::string& rawName, std::string* resolvedKey = nullptr) const;
    StructInfo* findCompositeInfo(const std::string& name);
    const EnumInfo* findEnumInfo(const std::string& name) const;

    TypeInfo makeErrorType(const std::string& msg = "error") const;
    TypeInfo makeVoidType() const;
    TypeInfo makeBoolType() const;
    TypeInfo makeCharType() const;
    TypeInfo makeStringType() const;
    bool isBuiltinTypeName(const std::string& typeName) const;
    TypeInfo makeBuiltinType(const std::string& typeName) const;

    TypeSpec expandAliasSpec(const TypeSpec& spec, std::unordered_set<std::string>& visited, const Span& span);
    TypeInfo resolveTypeSpec(const TypeSpec& spec, const std::string& fallbackName, const Span& span);
    void ensureStructFieldsResolved(const std::string& name, const Span& span);

    bool checkLiteralFitsType(const TypeInfo& literalInfo, const TypeInfo& targetType) const;
    bool isImplicitlyConvertible(const TypeInfo& target, const TypeInfo& source) const;
    bool areTypesComparable(const TypeInfo& lhs, const TypeInfo& rhs) const;
    TypeInfo usualArithmeticConversions(const TypeInfo& lhs, const TypeInfo& rhs) const;

    bool tryEvaluateConstInt(ASTNode* expr, int64_t& outSigned, uint64_t& outUnsigned, bool& outIsUnsigned) const;
    bool isConstantZeroExpr(ASTNode* expr) const;
    void checkDivisionByZero(const std::string& op, ASTNode* rhs, const TypeInfo& rhsType, const Span& span);
    void checkCondition(ASTNode* e);

    TypeInfo evalExpr(ASTNode* expr, const TypeInfo* expectedType = nullptr, bool* outLValue = nullptr, bool* outMutable = nullptr);
    void analyzeStmt(ASTNode* stmt);
    void analyzeBlock(const std::vector<std::unique_ptr<ASTNode>>& stmts, bool createScope = true);

    void registerFunctionSignature(FunctionASTNode& fn, bool isMethod = false, const std::string& ownerType = {});
    void analyzeFunctionBody(FunctionASTNode& fn, bool isMethod = false, const std::string& ownerType = {});
    void checkMainFunctionSignature(FunctionASTNode& fn);

    bool stmtGuaranteesExit(ASTNode* stmt, bool insideInnerLoop = false) const;
    bool blockGuaranteesExit(const std::vector<std::unique_ptr<ASTNode>>& stmts, bool insideInnerLoop = false) const;
    void checkMatchExhaustiveness(MatchASTNode& node, const TypeInfo& scrutineeType);
    void collectCandidateNames(std::vector<std::string>& out) const;
};

} // namespace stobx

#endif
