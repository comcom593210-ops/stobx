
#ifndef STOBX_PARSER_H
#define STOBX_PARSER_H

#include "Lexer.h"
#include "Diagnostic.h"
#include "DiagnosticEngine.h"
#include "ParserDiag.h"

#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <memory>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace stobx {

struct SourceLocation {
    uint32_t line = 1;
    uint32_t column = 1;
    uint32_t offset = 0;
};

struct Span {
    SourceLocation start;
    SourceLocation end;

    static Span fromToken(const Token& tok, std::string_view tokenText = {}) noexcept {
        Span s;
        s.start = SourceLocation{tok.line, tok.column, tok.offset};
        uint32_t endLine = tok.line;
        uint32_t endCol = tok.column + tok.length;

        if (!tokenText.empty()) {
            const std::size_t scanLen = tokenText.size() < static_cast<std::size_t>(tok.length)
                ? tokenText.size()
                : static_cast<std::size_t>(tok.length);
            uint32_t colAfterNewline = 1u;
            bool sawNewline = false;
            for (std::size_t i = 0; i < scanLen; ++i) {
                const unsigned char b = static_cast<unsigned char>(tokenText[i]);
                if (tokenText[i] == '\n') {
                    ++endLine;
                    colAfterNewline = 1u;
                    sawNewline = true;
                } else if (sawNewline && (b & 0xC0u) != 0x80u) {
                    ++colAfterNewline;
                }
            }
            if (sawNewline) {
                endCol = colAfterNewline;
            }
        }

        s.end = SourceLocation{
            endLine,
            endCol,
            tok.offset + tok.length
        };
        return s;
    }

    static Span merge(const Span& first, const Span& last) noexcept {
        return Span{first.start, last.end};
    }

    constexpr bool isValid() const noexcept {
        return start.offset <= end.offset;
    }

    constexpr bool contains(const Span& child) const noexcept {
        return start.offset <= child.start.offset && child.end.offset <= end.offset;
    }
};

struct TypeSpec {
    std::string name;
    bool isMutable = false;
    uint32_t pointerDepth = 0;
    bool hasArraySize = false;
    uint64_t arraySize = 0;
    std::unique_ptr<TypeSpec> elementType;
    std::vector<TypeSpec> genericArgs;
    std::vector<TypeSpec> fnParams;
    std::unique_ptr<TypeSpec> fnReturn;
    bool isFunctionType = false;
 std::string lifetime;

    TypeSpec() = default;
    explicit TypeSpec(std::string n) : name(std::move(n)) {}

    TypeSpec(const TypeSpec& other)
        : name(other.name),
          isMutable(other.isMutable),
          pointerDepth(other.pointerDepth),
          hasArraySize(other.hasArraySize),
          arraySize(other.arraySize),
          elementType(other.elementType ? std::make_unique<TypeSpec>(*other.elementType) : nullptr),
          genericArgs(other.genericArgs),
          fnParams(other.fnParams),
          fnReturn(other.fnReturn ? std::make_unique<TypeSpec>(*other.fnReturn) : nullptr),
          isFunctionType(other.isFunctionType),
 lifetime(other.lifetime) {}

    TypeSpec& operator=(const TypeSpec& other) {
        if (this != &other) {
            name = other.name;
            isMutable = other.isMutable;
            pointerDepth = other.pointerDepth;
            hasArraySize = other.hasArraySize;
            arraySize = other.arraySize;
            elementType = other.elementType ? std::make_unique<TypeSpec>(*other.elementType) : nullptr;
            genericArgs = other.genericArgs;
            fnParams = other.fnParams;
            fnReturn = other.fnReturn ? std::make_unique<TypeSpec>(*other.fnReturn) : nullptr;
            isFunctionType = other.isFunctionType;
 lifetime = other.lifetime;
        }
        return *this;
    }

    TypeSpec(TypeSpec&&) noexcept = default;
    TypeSpec& operator=(TypeSpec&&) noexcept = default;
};


enum class NodeKind {
    Number,
    String,
    CharLiteral,
    BoolLiteral,
    NullLiteral,
    StructLiteral,
    ArrayLiteral,
    Variable,
    ScopeResolution,
    FieldAccess,
    Index,
    Try,
    FunctionCall,
    Unary,
    Cast,
    SizeOf,
    Binary,
    Print,
    Assignment,
    Program,
    ModuleDecl,
    ImportDecl,
    TypeAlias,
    StructDecl,
    UnionDecl,
    EnumDecl,
    WildcardPattern,
    LiteralPattern,
    IdentifierPattern,
    PathPattern,
    MatchArm,
    Match,
    If,
    While,
    For,
    Loop,
    UnsafeBlock,
 TraitDecl,
 Await,
    Break,
    Continue,
    Parameter,
    Function,
    ImplBlock,
    VariableDeclaration,
    Return
};

class ASTVisitor;

class ASTNode {
public:
    Span span;

    virtual ~ASTNode() = default;
    virtual NodeKind kind() const noexcept = 0;
    virtual void accept(ASTVisitor& visitor) = 0;
};

class NumberASTNode : public ASTNode {
public:
    std::string value;
    TokenType literalKind = TokenType::NUMBER;

    explicit NumberASTNode(std::string value, TokenType kind = TokenType::NUMBER)
        : value(std::move(value)),
          literalKind(kind) {}

    NodeKind kind() const noexcept override { return NodeKind::Number; }
    void accept(ASTVisitor& visitor) override;
};

class StringASTNode : public ASTNode {
public:
    std::string value;

    explicit StringASTNode(std::string value)
        : value(std::move(value)) {}

    NodeKind kind() const noexcept override { return NodeKind::String; }
    void accept(ASTVisitor& visitor) override;
};

class CharLiteralASTNode : public ASTNode {
public:
    std::string value;

    explicit CharLiteralASTNode(std::string value)
        : value(std::move(value)) {}

    NodeKind kind() const noexcept override { return NodeKind::CharLiteral; }
    void accept(ASTVisitor& visitor) override;
};

class BoolLiteralASTNode : public ASTNode {
public:
    bool value;

    explicit BoolLiteralASTNode(bool value)
        : value(value) {}

    NodeKind kind() const noexcept override { return NodeKind::BoolLiteral; }
    void accept(ASTVisitor& visitor) override;
};

class NullLiteralASTNode : public ASTNode {
public:
    NullLiteralASTNode() = default;

    NodeKind kind() const noexcept override { return NodeKind::NullLiteral; }
    void accept(ASTVisitor& visitor) override;
};



struct StructLiteralField {
    std::string name;
    std::unique_ptr<ASTNode> value;
    Span span;
};

class StructLiteralASTNode : public ASTNode {
public:
    std::string typeName;
    std::vector<TypeSpec> genericArgs;
    std::vector<StructLiteralField> fields;

    StructLiteralASTNode(
        std::string typeName,
        std::vector<TypeSpec> genericArgs,
        std::vector<StructLiteralField> fields
    )
        : typeName(std::move(typeName)),
          genericArgs(std::move(genericArgs)),
          fields(std::move(fields)) {}

    NodeKind kind() const noexcept override { return NodeKind::StructLiteral; }
    void accept(ASTVisitor& visitor) override;
};

class ArrayLiteralASTNode : public ASTNode {
public:
    std::vector<std::unique_ptr<ASTNode>> elements;

    explicit ArrayLiteralASTNode(std::vector<std::unique_ptr<ASTNode>> elements)
        : elements(std::move(elements)) {}

    NodeKind kind() const noexcept override { return NodeKind::ArrayLiteral; }
    void accept(ASTVisitor& visitor) override;
};

class VariableASTNode : public ASTNode {
public:
    std::string name;

    explicit VariableASTNode(std::string name)
        : name(std::move(name)) {}

    NodeKind kind() const noexcept override { return NodeKind::Variable; }
    void accept(ASTVisitor& visitor) override;
};

class ScopeResolutionASTNode : public ASTNode {
public:
    std::vector<std::string> path;
    std::vector<TypeSpec> genericArgs;

    explicit ScopeResolutionASTNode(
        std::vector<std::string> path,
        std::vector<TypeSpec> genericArgs = {}
    )
        : path(std::move(path)),
          genericArgs(std::move(genericArgs)) {}

    NodeKind kind() const noexcept override { return NodeKind::ScopeResolution; }
    void accept(ASTVisitor& visitor) override;
};

class FieldAccessASTNode : public ASTNode {
public:
    std::unique_ptr<ASTNode> object;
    std::string field;

    FieldAccessASTNode(std::unique_ptr<ASTNode> object, std::string field)
        : object(std::move(object)),
          field(std::move(field)) {}

    NodeKind kind() const noexcept override { return NodeKind::FieldAccess; }
    void accept(ASTVisitor& visitor) override;
};

class IndexASTNode : public ASTNode {
public:
    std::unique_ptr<ASTNode> target;
    std::unique_ptr<ASTNode> index;

    IndexASTNode(std::unique_ptr<ASTNode> target, std::unique_ptr<ASTNode> index)
        : target(std::move(target)),
          index(std::move(index)) {}

    NodeKind kind() const noexcept override { return NodeKind::Index; }
    void accept(ASTVisitor& visitor) override;
};

class AwaitASTNode : public ASTNode {
public:
    std::unique_ptr<ASTNode> operand;

    explicit AwaitASTNode(std::unique_ptr<ASTNode> operand)
        : operand(std::move(operand)) {}

    NodeKind kind() const noexcept override { return NodeKind::Await; }
    void accept(ASTVisitor& visitor) override;
};

class TryASTNode : public ASTNode {
public:
    std::unique_ptr<ASTNode> operand;

    explicit TryASTNode(std::unique_ptr<ASTNode> operand)
        : operand(std::move(operand)) {}

    NodeKind kind() const noexcept override { return NodeKind::Try; }
    void accept(ASTVisitor& visitor) override;
};

class FunctionCallASTNode : public ASTNode {
public:
    std::unique_ptr<ASTNode> callee;
    std::string name;
    std::vector<TypeSpec> genericArgs;
    std::vector<std::unique_ptr<ASTNode>> arguments;

    FunctionCallASTNode(
        std::string name,
        std::vector<std::unique_ptr<ASTNode>> arguments,
        std::vector<TypeSpec> genericArgs = {},
        std::unique_ptr<ASTNode> callee = nullptr
    )
        : callee(std::move(callee)),
          name(std::move(name)),
          genericArgs(std::move(genericArgs)),
          arguments(std::move(arguments)) {}

    NodeKind kind() const noexcept override { return NodeKind::FunctionCall; }
    void accept(ASTVisitor& visitor) override;
};

class UnaryASTNode : public ASTNode {
public:
    std::string op;
    std::unique_ptr<ASTNode> operand;

    UnaryASTNode(std::string op, std::unique_ptr<ASTNode> operand)
        : op(std::move(op)),
          operand(std::move(operand)) {}

    NodeKind kind() const noexcept override { return NodeKind::Unary; }
    void accept(ASTVisitor& visitor) override;
};

class CastASTNode : public ASTNode {
public:
    std::unique_ptr<ASTNode> expression;
    TypeSpec targetType;

    CastASTNode(std::unique_ptr<ASTNode> expression, TypeSpec targetType)
        : expression(std::move(expression)),
          targetType(std::move(targetType)) {}

    NodeKind kind() const noexcept override { return NodeKind::Cast; }
    void accept(ASTVisitor& visitor) override;
};

class SizeOfASTNode : public ASTNode {
public:
    bool isTypeTarget = false;
    TypeSpec targetType;
    std::unique_ptr<ASTNode> targetExpr;

    explicit SizeOfASTNode(TypeSpec type)
        : isTypeTarget(true),
          targetType(std::move(type)) {}

    explicit SizeOfASTNode(std::unique_ptr<ASTNode> expr)
        : isTypeTarget(false),
          targetExpr(std::move(expr)) {}

    NodeKind kind() const noexcept override { return NodeKind::SizeOf; }
    void accept(ASTVisitor& visitor) override;
};

class BinaryASTNode : public ASTNode {
public:
    std::string op;
    std::unique_ptr<ASTNode> left;
    std::unique_ptr<ASTNode> right;

    BinaryASTNode(
        std::string op,
        std::unique_ptr<ASTNode> left,
        std::unique_ptr<ASTNode> right
    )
        : op(std::move(op)),
          left(std::move(left)),
          right(std::move(right)) {}

    NodeKind kind() const noexcept override { return NodeKind::Binary; }
    void accept(ASTVisitor& visitor) override;
};

class PrintASTNode : public ASTNode {
public:
    std::unique_ptr<ASTNode> expression;

    explicit PrintASTNode(std::unique_ptr<ASTNode> expression)
        : expression(std::move(expression)) {}

    NodeKind kind() const noexcept override { return NodeKind::Print; }
    void accept(ASTVisitor& visitor) override;
};

class AssignmentASTNode : public ASTNode {
public:
    std::unique_ptr<ASTNode> target;
    std::string name;
    std::string op;
    std::unique_ptr<ASTNode> value;

    AssignmentASTNode(
        std::string name,
        std::unique_ptr<ASTNode> value,
        std::string op = "=",
        std::unique_ptr<ASTNode> target = nullptr
    )
        : target(std::move(target)),
          name(std::move(name)),
          op(std::move(op)),
          value(std::move(value)) {}

    NodeKind kind() const noexcept override { return NodeKind::Assignment; }
    void accept(ASTVisitor& visitor) override;
};

class ProgramASTNode : public ASTNode {
public:
    std::vector<std::unique_ptr<ASTNode>> statements;

    NodeKind kind() const noexcept override { return NodeKind::Program; }
    void accept(ASTVisitor& visitor) override;
};

class ModuleDeclASTNode : public ASTNode {
public:
    std::vector<std::string> path;

    explicit ModuleDeclASTNode(std::vector<std::string> path)
        : path(std::move(path)) {}

    NodeKind kind() const noexcept override { return NodeKind::ModuleDecl; }
    void accept(ASTVisitor& visitor) override;
};

class ImportDeclASTNode : public ASTNode {
public:
    std::vector<std::string> path;

    explicit ImportDeclASTNode(std::vector<std::string> path)
        : path(std::move(path)) {}

    NodeKind kind() const noexcept override { return NodeKind::ImportDecl; }
    void accept(ASTVisitor& visitor) override;
};

class TypeAliasASTNode : public ASTNode {
public:
    std::string name;
    std::vector<std::string> genericParams;
    TypeSpec targetType;

    TypeAliasASTNode(
        std::string name,
        TypeSpec targetType,
        std::vector<std::string> genericParams = {}
    )
        : name(std::move(name)),
          genericParams(std::move(genericParams)),
          targetType(std::move(targetType)) {}

    NodeKind kind() const noexcept override { return NodeKind::TypeAlias; }
    void accept(ASTVisitor& visitor) override;
};

struct StructFieldDecl {
    std::string name;
    TypeSpec type;
};

class StructDeclASTNode : public ASTNode {
public:
    std::string name;
    std::vector<std::string> genericParams;
    std::vector<StructFieldDecl> fields;

    StructDeclASTNode(
        std::string name,
        std::vector<std::string> genericParams,
        std::vector<StructFieldDecl> fields
    )
        : name(std::move(name)),
          genericParams(std::move(genericParams)),
          fields(std::move(fields)) {}

    NodeKind kind() const noexcept override { return NodeKind::StructDecl; }
    void accept(ASTVisitor& visitor) override;
};

class UnionDeclASTNode : public ASTNode {
public:
    std::string name;
    std::vector<std::string> genericParams;
    std::vector<StructFieldDecl> fields;

    UnionDeclASTNode(
        std::string name,
        std::vector<std::string> genericParams,
        std::vector<StructFieldDecl> fields
    )
        : name(std::move(name)),
          genericParams(std::move(genericParams)),
          fields(std::move(fields)) {}

    NodeKind kind() const noexcept override { return NodeKind::UnionDecl; }
    void accept(ASTVisitor& visitor) override;
};

class EnumDeclASTNode : public ASTNode {
public:
    std::string name;
    std::vector<std::string> genericParams;
    std::vector<std::string> variants;
    std::vector<bool> variantHasPayload;
    std::vector<TypeSpec> variantPayloadTypes;

    EnumDeclASTNode(
        std::string name,
        std::vector<std::string> genericParams,
        std::vector<std::string> variants
    )
        : name(std::move(name)),
          genericParams(std::move(genericParams)),
          variants(std::move(variants)) {}

    NodeKind kind() const noexcept override { return NodeKind::EnumDecl; }
    void accept(ASTVisitor& visitor) override;
};

class PatternASTNode : public ASTNode {
public:
    ~PatternASTNode() override = default;
};

class WildcardPatternASTNode : public PatternASTNode {
public:
    WildcardPatternASTNode() = default;

    NodeKind kind() const noexcept override { return NodeKind::WildcardPattern; }
    void accept(ASTVisitor& visitor) override;
};

class LiteralPatternASTNode : public PatternASTNode {
public:
    std::unique_ptr<ASTNode> literal;

    explicit LiteralPatternASTNode(std::unique_ptr<ASTNode> literal)
        : literal(std::move(literal)) {}

    NodeKind kind() const noexcept override { return NodeKind::LiteralPattern; }
    void accept(ASTVisitor& visitor) override;
};

class IdentifierPatternASTNode : public PatternASTNode {
public:
    std::string name;
    bool isMutable = false;

    explicit IdentifierPatternASTNode(std::string name, bool isMutable = false)
        : name(std::move(name)),
          isMutable(isMutable) {}

    NodeKind kind() const noexcept override { return NodeKind::IdentifierPattern; }
    void accept(ASTVisitor& visitor) override;
};

class PathPatternASTNode : public PatternASTNode {
public:
    std::vector<std::string> path;
    std::string bindingName;

    explicit PathPatternASTNode(std::vector<std::string> path)
        : path(std::move(path)) {}

    NodeKind kind() const noexcept override { return NodeKind::PathPattern; }
    void accept(ASTVisitor& visitor) override;
};

class MatchArmASTNode : public ASTNode {
public:
    std::unique_ptr<ASTNode> pattern;
    bool hasBlockBody = false;
    std::unique_ptr<ASTNode> bodyExpr;
    std::vector<std::unique_ptr<ASTNode>> bodyStatements;

    MatchArmASTNode(
        std::unique_ptr<ASTNode> pattern,
        std::unique_ptr<ASTNode> bodyExpr
    )
        : pattern(std::move(pattern)),
          hasBlockBody(false),
          bodyExpr(std::move(bodyExpr)) {}

    MatchArmASTNode(
        std::unique_ptr<ASTNode> pattern,
        std::vector<std::unique_ptr<ASTNode>> bodyStatements
    )
        : pattern(std::move(pattern)),
          hasBlockBody(true),
          bodyStatements(std::move(bodyStatements)) {}

    NodeKind kind() const noexcept override { return NodeKind::MatchArm; }
    void accept(ASTVisitor& visitor) override;
};

class MatchASTNode : public ASTNode {
public:
    std::unique_ptr<ASTNode> scrutinee;
    std::vector<std::unique_ptr<MatchArmASTNode>> arms;

    MatchASTNode(
        std::unique_ptr<ASTNode> scrutinee,
        std::vector<std::unique_ptr<MatchArmASTNode>> arms
    )
        : scrutinee(std::move(scrutinee)),
          arms(std::move(arms)) {}

    NodeKind kind() const noexcept override { return NodeKind::Match; }
    void accept(ASTVisitor& visitor) override;
};

class IfASTNode : public ASTNode {
public:
    std::unique_ptr<ASTNode> condition;
    std::vector<std::unique_ptr<ASTNode>> statements;
    std::vector<std::unique_ptr<ASTNode>> elseStatements;

    IfASTNode(
        std::unique_ptr<ASTNode> condition,
        std::vector<std::unique_ptr<ASTNode>> statements,
        std::vector<std::unique_ptr<ASTNode>> elseStatements
    )
        : condition(std::move(condition)),
          statements(std::move(statements)),
          elseStatements(std::move(elseStatements)) {}

    NodeKind kind() const noexcept override { return NodeKind::If; }
    void accept(ASTVisitor& visitor) override;
};

class WhileASTNode : public ASTNode {
public:
    std::unique_ptr<ASTNode> condition;
    std::vector<std::unique_ptr<ASTNode>> statements;

    WhileASTNode(
        std::unique_ptr<ASTNode> condition,
        std::vector<std::unique_ptr<ASTNode>> statements
    )
        : condition(std::move(condition)),
          statements(std::move(statements)) {}

    NodeKind kind() const noexcept override { return NodeKind::While; }
    void accept(ASTVisitor& visitor) override;
};

class ForASTNode : public ASTNode {
public:
    std::unique_ptr<ASTNode> initialization;
    std::unique_ptr<ASTNode> condition;
    std::unique_ptr<ASTNode> update;
    std::vector<std::unique_ptr<ASTNode>> statements;

    ForASTNode(
        std::unique_ptr<ASTNode> initialization,
        std::unique_ptr<ASTNode> condition,
        std::unique_ptr<ASTNode> update,
        std::vector<std::unique_ptr<ASTNode>> statements
    )
        : initialization(std::move(initialization)),
          condition(std::move(condition)),
          update(std::move(update)),
          statements(std::move(statements)) {}

    NodeKind kind() const noexcept override { return NodeKind::For; }
    void accept(ASTVisitor& visitor) override;
};

class LoopASTNode : public ASTNode {
public:
    std::vector<std::unique_ptr<ASTNode>> statements;

    explicit LoopASTNode(std::vector<std::unique_ptr<ASTNode>> statements)
        : statements(std::move(statements)) {}

    NodeKind kind() const noexcept override { return NodeKind::Loop; }
    void accept(ASTVisitor& visitor) override;
};

class UnsafeBlockASTNode : public ASTNode {
public:
    std::vector<std::unique_ptr<ASTNode>> statements;

    explicit UnsafeBlockASTNode(std::vector<std::unique_ptr<ASTNode>> statements)
        : statements(std::move(statements)) {}

    NodeKind kind() const noexcept override { return NodeKind::UnsafeBlock; }
    void accept(ASTVisitor& visitor) override;
};
class BreakASTNode : public ASTNode {
public:
    BreakASTNode() = default;

    NodeKind kind() const noexcept override { return NodeKind::Break; }
    void accept(ASTVisitor& visitor) override;
};

class ContinueASTNode : public ASTNode {
public:
    ContinueASTNode() = default;

    NodeKind kind() const noexcept override { return NodeKind::Continue; }
    void accept(ASTVisitor& visitor) override;
};

class ParameterASTNode : public ASTNode {
public:
    std::string name;
    TypeSpec typeSpec;
    std::string type;
    bool isSelf = false;
    bool isMutable = false;

    ParameterASTNode(std::string name, TypeSpec typeSpec, bool isSelf = false, bool isMutable = false)
        : name(std::move(name)),
          typeSpec(std::move(typeSpec)),
          type(this->typeSpec.name),
          isSelf(isSelf),
          isMutable(isMutable) {}

    NodeKind kind() const noexcept override { return NodeKind::Parameter; }
    void accept(ASTVisitor& visitor) override;
};

enum IntentFlag : uint8_t {
    INTENT_NONE = 0,
    INTENT_READ = 1 << 0,
    INTENT_EDIT = 1 << 1,
    INTENT_OWN = 1 << 2,
    INTENT_AUTO = 1 << 3,
    INTENT_TASK = 1 << 4,
    INTENT_RAW = 1 << 5
};
class FunctionASTNode : public ASTNode {
public:
    std::string name;
    std::vector<std::string> genericParams;
    TypeSpec returnTypeSpec;
    std::string returnType;
    bool isExtern = false;
    bool isMethod = false;
    bool isUnsafe = false;
 bool isAsync = false;
 uint8_t intentFlags = 0;
 std::vector<std::pair<std::string, std::string>> traitBounds;

    std::vector<std::unique_ptr<ParameterASTNode>> parameters;
    std::vector<std::unique_ptr<ASTNode>> statements;

    FunctionASTNode(
        std::string name,
        TypeSpec returnTypeSpec,
        std::vector<std::unique_ptr<ParameterASTNode>> parameters,
        std::vector<std::unique_ptr<ASTNode>> statements,
        std::vector<std::string> genericParams = {},
        bool isExtern = false,
        bool isMethod = false
    )
        : name(std::move(name)),
          genericParams(std::move(genericParams)),
          returnTypeSpec(std::move(returnTypeSpec)),
          returnType(this->returnTypeSpec.name),
          isExtern(isExtern),
          isMethod(isMethod),
          parameters(std::move(parameters)),
          statements(std::move(statements)) {}

    NodeKind kind() const noexcept override { return NodeKind::Function; }
    void accept(ASTVisitor& visitor) override;
};

class TraitDeclASTNode : public ASTNode {
public:
    std::string name;
    std::vector<std::string> genericParams;
    std::vector<std::unique_ptr<FunctionASTNode>> methods;

    TraitDeclASTNode(
        std::string name,
        std::vector<std::string> genericParams,
        std::vector<std::unique_ptr<FunctionASTNode>> methods
    )
        : name(std::move(name)),
          genericParams(std::move(genericParams)),
          methods(std::move(methods)) {}

    NodeKind kind() const noexcept override { return NodeKind::TraitDecl; }
    void accept(ASTVisitor& visitor) override;
};

class ImplBlockASTNode : public ASTNode {
public:
    std::string targetType;
    std::string traitName;
    std::vector<std::string> genericParams;
    std::vector<std::unique_ptr<FunctionASTNode>> methods;

    ImplBlockASTNode(
        std::string targetType,
        std::vector<std::string> genericParams,
        std::vector<std::unique_ptr<FunctionASTNode>> methods
    )
        : targetType(std::move(targetType)),
          genericParams(std::move(genericParams)),
          methods(std::move(methods)) {}

    NodeKind kind() const noexcept override { return NodeKind::ImplBlock; }
    void accept(ASTVisitor& visitor) override;
};

class VariableDeclarationASTNode : public ASTNode {
public:
    std::string name;
    TypeSpec typeSpec;
    std::string type;
    std::unique_ptr<ASTNode> value;
    bool isMutable = false;
    bool isConst = false;
    bool isStatic = false;

    VariableDeclarationASTNode(
        std::string name,
        TypeSpec typeSpec,
        std::unique_ptr<ASTNode> value,
        bool isMutable = false,
        bool isConst = false,
        bool isStatic = false
    )
        : name(std::move(name)),
          typeSpec(std::move(typeSpec)),
          type(this->typeSpec.name),
          value(std::move(value)),
          isMutable(isMutable),
          isConst(isConst),
          isStatic(isStatic) {}

    NodeKind kind() const noexcept override { return NodeKind::VariableDeclaration; }
    void accept(ASTVisitor& visitor) override;
};

class ReturnASTNode : public ASTNode {
public:
    std::unique_ptr<ASTNode> value;

    explicit ReturnASTNode(std::unique_ptr<ASTNode> value)
        : value(std::move(value)) {}

    NodeKind kind() const noexcept override { return NodeKind::Return; }
    void accept(ASTVisitor& visitor) override;
};

class ASTVisitor {
public:
    virtual ~ASTVisitor() = default;

    virtual void visit(NumberASTNode& node) = 0;
        virtual void visit(StructLiteralASTNode& node) = 0;
            virtual void visit(ArrayLiteralASTNode& node) = 0;
    virtual void visit(StringASTNode& node) = 0;
    virtual void visit(CharLiteralASTNode& node) = 0;
    virtual void visit(BoolLiteralASTNode& node) = 0;
    virtual void visit(NullLiteralASTNode& node) = 0;
    virtual void visit(VariableASTNode& node) = 0;
    virtual void visit(ScopeResolutionASTNode& node) = 0;
    virtual void visit(FieldAccessASTNode& node) = 0;
    virtual void visit(IndexASTNode& node) = 0;
    virtual void visit(TryASTNode& node) = 0;
 virtual void visit(AwaitASTNode& node) = 0;
    virtual void visit(FunctionCallASTNode& node) = 0;
    virtual void visit(UnaryASTNode& node) = 0;
    virtual void visit(CastASTNode& node) = 0;
    virtual void visit(SizeOfASTNode& node) = 0;
    virtual void visit(BinaryASTNode& node) = 0;
    virtual void visit(PrintASTNode& node) = 0;
    virtual void visit(AssignmentASTNode& node) = 0;
    virtual void visit(ProgramASTNode& node) = 0;
    virtual void visit(ModuleDeclASTNode& node) = 0;
    virtual void visit(ImportDeclASTNode& node) = 0;
    virtual void visit(TypeAliasASTNode& node) = 0;
    virtual void visit(StructDeclASTNode& node) = 0;
    virtual void visit(UnionDeclASTNode& node) = 0;
    virtual void visit(EnumDeclASTNode& node) = 0;
    virtual void visit(WildcardPatternASTNode& node) = 0;
    virtual void visit(LiteralPatternASTNode& node) = 0;
    virtual void visit(IdentifierPatternASTNode& node) = 0;
    virtual void visit(PathPatternASTNode& node) = 0;
    virtual void visit(MatchArmASTNode& node) = 0;
    virtual void visit(MatchASTNode& node) = 0;
    virtual void visit(IfASTNode& node) = 0;
    virtual void visit(WhileASTNode& node) = 0;
    virtual void visit(ForASTNode& node) = 0;
    virtual void visit(LoopASTNode& node) = 0;
    virtual void visit(UnsafeBlockASTNode& node) = 0;
    virtual void visit(BreakASTNode& node) = 0;
    virtual void visit(ContinueASTNode& node) = 0;
    virtual void visit(ParameterASTNode& node) = 0;
    virtual void visit(FunctionASTNode& node) = 0;
    virtual void visit(TraitDeclASTNode& node) = 0;
 virtual void visit(ImplBlockASTNode& node) = 0;
    virtual void visit(VariableDeclarationASTNode& node) = 0;
    virtual void visit(ReturnASTNode& node) = 0;
};

class SpanValidatorVisitor : public ASTVisitor {
public:
    std::vector<std::string> issues;

    bool validate(ASTNode& root);

    void visit(NumberASTNode& node) override;
    void visit(StringASTNode& node) override;
    void visit(CharLiteralASTNode& node) override;
    void visit(BoolLiteralASTNode& node) override;
    void visit(NullLiteralASTNode& node) override;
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
    void checkNode(const ASTNode& node, const char* kind);
    void checkChild(const ASTNode& parent, const ASTNode* child, const char* relation);
};

class Parser {
public:
    Parser(
        std::vector<Token> tokens,
        std::string_view source,
        std::string filePath = "<source>"
    );

    Parser(const Parser&) = delete;
    Parser& operator=(const Parser&) = delete;

    std::unique_ptr<ProgramASTNode> parse();

    const std::vector<std::string>& getErrors() const noexcept;
    const std::vector<Diagnostic>& getDiagnostics() const noexcept;
    const ParserDiag& getParserDiag() const noexcept;

private:
    std::vector<Token> tokens;
    std::string_view source;
    std::string filePath;
    std::size_t cursor = 0;
    uint32_t pendingGreaterCount = 0;
    uint32_t depth = 0;
    bool speculativeParse = false;

    static constexpr uint32_t kMaxDepth = 200;
    static constexpr uint32_t kMaxChain = 1000;
    static constexpr std::size_t kMaxErrors = 200u;

    DiagnosticEngine diagnosticEngine;
    ParserDiag parserDiag;
    std::vector<std::string> errors;
    std::vector<Diagnostic> diagnostics;

    static constexpr bool isPrimitiveTypeToken(TokenType type) noexcept {
        return isPrimitiveType(type);
    }

    static constexpr bool isCompoundAssignToken(TokenType type) noexcept {
        return type == TokenType::PLUS_EQUAL ||
               type == TokenType::MINUS_EQUAL ||
               type == TokenType::MULTIPLY_EQUAL ||
               type == TokenType::DIVIDE_EQUAL ||
               type == TokenType::MODULO_EQUAL ||
               type == TokenType::SHIFT_LEFT_EQUAL ||
               type == TokenType::SHIFT_RIGHT_EQUAL ||
               type == TokenType::AMPERSAND_EQUAL ||
               type == TokenType::PIPE_EQUAL ||
               type == TokenType::CARET_EQUAL;
    }

    static constexpr bool isTypeArgAllowedToken(TokenType type) noexcept {
        return isPrimitiveType(type) ||
               type == TokenType::IDENTIFIER ||
               type == TokenType::COMMA ||
               type == TokenType::MUT ||
               type == TokenType::MULTIPLY ||
               type == TokenType::NUMBER ||
               type == TokenType::HEX_LITERAL ||
               type == TokenType::BINARY_LITERAL ||
               type == TokenType::FN ||
               type == TokenType::DO ||
               type == TokenType::ARROW ||
               type == TokenType::SCOPE_RESOLUTION ||
               type == TokenType::LESS ||
               type == TokenType::GREATER ||
               type == TokenType::SHIFT_RIGHT;
    }

    static constexpr int getBinaryPrecedence(TokenType type) noexcept {
        switch (type) {
            case TokenType::OR:
                return 1;
            case TokenType::AND:
                return 2;
            case TokenType::PIPE:
                return 3;
            case TokenType::CARET:
                return 4;
            case TokenType::AMPERSAND:
                return 5;
            case TokenType::EQUAL_EQUAL:
            case TokenType::NOT_EQUAL:
                return 6;
            case TokenType::GREATER:
            case TokenType::LESS:
            case TokenType::GREATER_EQUAL:
            case TokenType::LESS_EQUAL:
                return 7;
            case TokenType::SHIFT_LEFT:
            case TokenType::SHIFT_RIGHT:
                return 8;
            case TokenType::PLUS:
            case TokenType::MINUS:
                return 9;
            case TokenType::MULTIPLY:
            case TokenType::DIVIDE:
            case TokenType::MODULO:
                return 10;
            default:
                return 0;
        }
    }

    std::string_view lexeme(const Token& tok) const noexcept {
        return tok.text(source);
    }

    Span tokenSpan(const Token& tok) const noexcept {
        return Span::fromToken(tok, lexeme(tok));
    }

    Token peek(std::size_t lookahead = 0) const noexcept;
    Token previousToken() const noexcept;
    Token advance() noexcept;
    bool match(TokenType type) noexcept;
    Token consume(TokenType type, const std::string& errorMessage);
    void consumeExpectedSemicolon(const char* contextMessage, const Span* anchorSpan = nullptr);
    bool consumeGenericClose();
    bool canStartGenericArgs() const noexcept;

    void consumeClosingParenthesis(const char* contextMessage = nullptr, int diagId = 1);
    void consumeOpeningParenthesis(int diagId = 4);

    std::size_t diagnosticSnapshotSize() const noexcept;
    void rollbackDiagnostics(
        std::size_t savedErrors,
        std::size_t savedDiagnostics,
        std::size_t savedParserDiag
    );

    void addError(uint32_t line, const std::string& message, const Token* nearToken = nullptr, int diagId = 0);
    void addErrorWithSecondary(
        uint32_t line,
        const std::string& message,
        const Token* nearToken,
        uint32_t secondaryLine,
        uint32_t secondaryColumn,
        const std::string& secondaryMessage,
        int diagId = 0
    );
    void addDiagnostic(int id, uint32_t line, uint32_t column, uint32_t offset);
    void reportMissingBrace(const Token& anchorTok, const Token& prevTok, const char* message, Span& outSpan);

    void synchronize() noexcept;
    void skipUntil(TokenType stop) noexcept;
    void skipUntil(TokenType stopA, TokenType stopB) noexcept;
    void recoverToStatementEnd() noexcept;

    std::vector<std::string> parseGenericParams();
    std::vector<TypeSpec> parseGenericArgs();
    TypeSpec parseTypeSpec();
    std::vector<std::string> parseScopedPath();
    std::unique_ptr<PatternASTNode> parsePattern();

    std::vector<std::unique_ptr<ASTNode>> parseBlock(const char* missingCloseMsg, Span* outSpan = nullptr);
    std::unique_ptr<FunctionCallASTNode> parseFunctionCall(
        std::string name,
        std::vector<TypeSpec> genericArgs = {},
        std::unique_ptr<ASTNode> callee = nullptr
    );

    std::unique_ptr<ASTNode> parseExpression();
    std::unique_ptr<ASTNode> parseAssignment();
    std::unique_ptr<ASTNode> parseBinaryExpression(int minPrecedence = 1);
    std::unique_ptr<ASTNode> parseCast();
    std::unique_ptr<ASTNode> parseUnary();
    std::unique_ptr<ASTNode> parseNot();
    std::unique_ptr<ASTNode> parsePostfix();
    std::unique_ptr<ASTNode> parsePrimary();

    std::unique_ptr<ASTNode> parseStatement();
    std::unique_ptr<ASTNode> parseModuleDecl();
    std::unique_ptr<ASTNode> parseImportDecl();
    std::unique_ptr<ASTNode> parseTypeAlias();
    std::vector<StructFieldDecl> parseRecordFields(const char* missingCloseMsg);
    std::unique_ptr<ASTNode> parseStructDecl();
    std::unique_ptr<ASTNode> parseUnionDecl();
    std::unique_ptr<ASTNode> parseEnumDecl();
    std::unique_ptr<ASTNode> parseTraitDecl();
 std::unique_ptr<ASTNode> parseImplBlock();
 std::vector<std::pair<std::string, std::string>> lastTraitBounds;
    std::vector<std::unique_ptr<ASTNode>> hoistedClosures_;
    uint32_t closureCounter_ = 0;
    std::unique_ptr<ASTNode> parseExternFunction();
    std::unique_ptr<ASTNode> parseMatchStatement();
    
        bool canStartStructLiteral() const;
    std::unique_ptr<ASTNode> parseStructLiteral(
        std::string typeName,
        std::vector<TypeSpec> genericArgs,
        const Token& startTok
    );
    std::unique_ptr<ASTNode> parseArrayLiteral();

    std::unique_ptr<ASTNode> parseIfStatement();
    std::unique_ptr<ASTNode> parsePrintStatement();
    std::unique_ptr<ASTNode> parseIdentifierStatement();
    std::unique_ptr<FunctionASTNode> parseFunction(bool isMethod = false, bool allowForwardDecl = false);
    std::unique_ptr<ASTNode> parseVariableDeclaration(bool isConst = false, bool isStatic = false);
    std::unique_ptr<ASTNode> parseReturn();
    std::unique_ptr<ASTNode> parseWhile();
    std::unique_ptr<ASTNode> parseFor();
    std::unique_ptr<ASTNode> parseLoop();
    std::unique_ptr<ASTNode> parseBreak();
    std::unique_ptr<ASTNode> parseContinue();
};

} // namespace stobx

#endif

