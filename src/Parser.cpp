#include "Parser.h"

#include <cerrno>
#include <cstddef>
#include <cstdlib>
#include <utility>
#include <vector>

namespace stobx {

namespace {

std::string clip(std::string_view s) {
    return s.size() <= 64u ? std::string(s) : (std::string(s.substr(0, 64u)) + "...");
}

bool extractAssignableTargetName(const ASTNode* node, std::string& outName) noexcept {
    if (!node) {
        return false;
    }
    switch (node->kind()) {
        case NodeKind::Variable:
            outName = static_cast<const VariableASTNode*>(node)->name;
            return true;
        case NodeKind::FieldAccess:
            outName = static_cast<const FieldAccessASTNode*>(node)->field;
            return true;
        case NodeKind::Index:
            outName.clear();
            return true;
        case NodeKind::ScopeResolution: {
            const auto* s = static_cast<const ScopeResolutionASTNode*>(node);
            if (!s->path.empty()) {
                outName = s->path.back();
            }
            return true;
        }
        case NodeKind::Unary: {
            const auto* un = static_cast<const UnaryASTNode*>(node);
            if (un->op == "*") {
                outName.clear();
                return true;
            }
            return false;
        }
        default:
            return false;
    }
}

std::string extractCallNameFromCallee(
    const ASTNode* callee,
    const std::vector<TypeSpec>& fallbackGenerics,
    std::vector<TypeSpec>& outGenerics
) {
    if (!callee) {
        return {};
    }
    switch (callee->kind()) {
        case NodeKind::Variable:
            return static_cast<const VariableASTNode*>(callee)->name;
        case NodeKind::ScopeResolution: {
            const auto* scopeNode = static_cast<const ScopeResolutionASTNode*>(callee);
            if (outGenerics.empty() && !scopeNode->genericArgs.empty()) {
                outGenerics = scopeNode->genericArgs;
            } else if (outGenerics.empty() && !fallbackGenerics.empty()) {
                outGenerics = fallbackGenerics;
            }
            return scopeNode->path.empty() ? std::string() : scopeNode->path.back();
        }
        case NodeKind::FieldAccess:
            return static_cast<const FieldAccessASTNode*>(callee)->field;
        default:
            return {};
    }
}

bool isStatementBoundaryToken(TokenType t) noexcept {
    switch (t) {
        case TokenType::END_OF_FILE:
        case TokenType::SEMICOLON:
        case TokenType::RBRACE:
        case TokenType::DO:
        case TokenType::IF:
        case TokenType::WHILE:
        case TokenType::FOR:
        case TokenType::LOOP:
        case TokenType::LET:
        case TokenType::MUT:
        case TokenType::CONST:
        case TokenType::STATIC:
        case TokenType::TYPE:
        case TokenType::STRUCT:
        case TokenType::UNION:
        case TokenType::ENUM:
        case TokenType::TRAIT:
 case TokenType::IMPL:
        case TokenType::EXTERN:
 case TokenType::READ:
 case TokenType::EDIT:
 case TokenType::OWN:
 case TokenType::AUTO:
 case TokenType::TASK:
 case TokenType::RAW:
 case TokenType::ASYNC:
 case TokenType::UNSAFE:
 case TokenType::MODULE:
        case TokenType::IMPORT:
        case TokenType::MATCH:
        case TokenType::RETURN:
        case TokenType::BREAK:
        case TokenType::CONTINUE:
        case TokenType::PRI:
            return true;
        default:
            return false;
    }
}

class SpeculativeGuard {
public:
    explicit SpeculativeGuard(bool& flag) noexcept
        : flag_(flag),
          prev_(flag) {
        flag_ = true;
    }

    ~SpeculativeGuard() noexcept { flag_ = prev_; }

    SpeculativeGuard(const SpeculativeGuard&) = delete;
    SpeculativeGuard& operator=(const SpeculativeGuard&) = delete;

private:
    bool& flag_;
    bool prev_;
};

struct DepthGuard {
    uint32_t& d;
    explicit DepthGuard(uint32_t& x) noexcept : d(x) { ++d; }
    ~DepthGuard() noexcept { --d; }
};

} // namespace

void NumberASTNode::accept(ASTVisitor& visitor) { visitor.visit(*this); }
void StringASTNode::accept(ASTVisitor& visitor) { visitor.visit(*this); }
void CharLiteralASTNode::accept(ASTVisitor& visitor) { visitor.visit(*this); }
void BoolLiteralASTNode::accept(ASTVisitor& visitor) { visitor.visit(*this); }
void NullLiteralASTNode::accept(ASTVisitor& visitor) { visitor.visit(*this); }
void StructLiteralASTNode::accept(ASTVisitor& visitor) { visitor.visit(*this); }
void ArrayLiteralASTNode::accept(ASTVisitor& visitor) { visitor.visit(*this); }
void VariableASTNode::accept(ASTVisitor& visitor) { visitor.visit(*this); }
void ScopeResolutionASTNode::accept(ASTVisitor& visitor) { visitor.visit(*this); }
void FieldAccessASTNode::accept(ASTVisitor& visitor) { visitor.visit(*this); }
void IndexASTNode::accept(ASTVisitor& visitor) { visitor.visit(*this); }
void TryASTNode::accept(ASTVisitor& visitor) { visitor.visit(*this); }
void AwaitASTNode::accept(ASTVisitor& visitor) { visitor.visit(*this); }
void FunctionCallASTNode::accept(ASTVisitor& visitor) { visitor.visit(*this); }
void UnaryASTNode::accept(ASTVisitor& visitor) { visitor.visit(*this); }
void CastASTNode::accept(ASTVisitor& visitor) { visitor.visit(*this); }
void SizeOfASTNode::accept(ASTVisitor& visitor) { visitor.visit(*this); }
void BinaryASTNode::accept(ASTVisitor& visitor) { visitor.visit(*this); }
void PrintASTNode::accept(ASTVisitor& visitor) { visitor.visit(*this); }
void AssignmentASTNode::accept(ASTVisitor& visitor) { visitor.visit(*this); }
void ProgramASTNode::accept(ASTVisitor& visitor) { visitor.visit(*this); }
void ModuleDeclASTNode::accept(ASTVisitor& visitor) { visitor.visit(*this); }
void ImportDeclASTNode::accept(ASTVisitor& visitor) { visitor.visit(*this); }
void TypeAliasASTNode::accept(ASTVisitor& visitor) { visitor.visit(*this); }
void StructDeclASTNode::accept(ASTVisitor& visitor) { visitor.visit(*this); }
void UnionDeclASTNode::accept(ASTVisitor& visitor) { visitor.visit(*this); }
void EnumDeclASTNode::accept(ASTVisitor& visitor) { visitor.visit(*this); }
void WildcardPatternASTNode::accept(ASTVisitor& visitor) { visitor.visit(*this); }
void LiteralPatternASTNode::accept(ASTVisitor& visitor) { visitor.visit(*this); }
void IdentifierPatternASTNode::accept(ASTVisitor& visitor) { visitor.visit(*this); }
void PathPatternASTNode::accept(ASTVisitor& visitor) { visitor.visit(*this); }
void MatchArmASTNode::accept(ASTVisitor& visitor) { visitor.visit(*this); }
void MatchASTNode::accept(ASTVisitor& visitor) { visitor.visit(*this); }
void IfASTNode::accept(ASTVisitor& visitor) { visitor.visit(*this); }
void WhileASTNode::accept(ASTVisitor& visitor) { visitor.visit(*this); }
void ForASTNode::accept(ASTVisitor& visitor) { visitor.visit(*this); }
void LoopASTNode::accept(ASTVisitor& visitor) { visitor.visit(*this); }
void UnsafeBlockASTNode::accept(ASTVisitor& visitor) { visitor.visit(*this); }
void BreakASTNode::accept(ASTVisitor& visitor) { visitor.visit(*this); }
void ContinueASTNode::accept(ASTVisitor& visitor) { visitor.visit(*this); }
void ParameterASTNode::accept(ASTVisitor& visitor) { visitor.visit(*this); }
void FunctionASTNode::accept(ASTVisitor& visitor) { visitor.visit(*this); }
void TraitDeclASTNode::accept(ASTVisitor& visitor) { visitor.visit(*this); }
void ImplBlockASTNode::accept(ASTVisitor& visitor) { visitor.visit(*this); }
void VariableDeclarationASTNode::accept(ASTVisitor& visitor) { visitor.visit(*this); }
void ReturnASTNode::accept(ASTVisitor& visitor) { visitor.visit(*this); }

void SpanValidatorVisitor::checkNode(const ASTNode& node, const char* kind) {
    if (!node.span.isValid()) {
        issues.push_back(
            std::string("Invalid span in ") + kind +
            " at line " + std::to_string(node.span.start.line)
        );
    }
}

void SpanValidatorVisitor::checkChild(const ASTNode& parent, const ASTNode* child, const char* relation) {
    if (!child) {
        return;
    }
    if (parent.span.isValid() && child->span.isValid() && !parent.span.contains(child->span)) {
        issues.push_back(
            std::string("Child span out of parent bounds (") + relation +
            ") at line " + std::to_string(child->span.start.line)
        );
    }
}

bool SpanValidatorVisitor::validate(ASTNode& root) {
    issues.clear();
    root.accept(*this);
    return issues.empty();
}

void SpanValidatorVisitor::visit(NumberASTNode& node) { checkNode(node, "NumberASTNode"); }
void SpanValidatorVisitor::visit(StringASTNode& node) { checkNode(node, "StringASTNode"); }
void SpanValidatorVisitor::visit(CharLiteralASTNode& node) { checkNode(node, "CharLiteralASTNode"); }
void SpanValidatorVisitor::visit(BoolLiteralASTNode& node) { checkNode(node, "BoolLiteralASTNode"); }
void SpanValidatorVisitor::visit(NullLiteralASTNode& node) { checkNode(node, "NullLiteralASTNode"); }
void SpanValidatorVisitor::visit(VariableASTNode& node) { checkNode(node, "VariableASTNode"); }
void SpanValidatorVisitor::visit(ScopeResolutionASTNode& node) { checkNode(node, "ScopeResolutionASTNode"); }
void SpanValidatorVisitor::visit(ModuleDeclASTNode& node) { checkNode(node, "ModuleDeclASTNode"); }
void SpanValidatorVisitor::visit(ImportDeclASTNode& node) { checkNode(node, "ImportDeclASTNode"); }
void SpanValidatorVisitor::visit(TypeAliasASTNode& node) { checkNode(node, "TypeAliasASTNode"); }
void SpanValidatorVisitor::visit(StructDeclASTNode& node) { checkNode(node, "StructDeclASTNode"); }
void SpanValidatorVisitor::visit(UnionDeclASTNode& node) { checkNode(node, "UnionDeclASTNode"); }
void SpanValidatorVisitor::visit(EnumDeclASTNode& node) { checkNode(node, "EnumDeclASTNode"); }
void SpanValidatorVisitor::visit(WildcardPatternASTNode& node) { checkNode(node, "WildcardPatternASTNode"); }
void SpanValidatorVisitor::visit(IdentifierPatternASTNode& node) { checkNode(node, "IdentifierPatternASTNode"); }
void SpanValidatorVisitor::visit(PathPatternASTNode& node) { checkNode(node, "PathPatternASTNode"); }
void SpanValidatorVisitor::visit(BreakASTNode& node) { checkNode(node, "BreakASTNode"); }
void SpanValidatorVisitor::visit(ContinueASTNode& node) { checkNode(node, "ContinueASTNode"); }
void SpanValidatorVisitor::visit(ParameterASTNode& node) { checkNode(node, "ParameterASTNode"); }

void SpanValidatorVisitor::visit(LiteralPatternASTNode& node) {
    checkNode(node, "LiteralPatternASTNode");
    if (node.literal) {
        checkChild(node, node.literal.get(), "LiteralPattern.literal");
        node.literal->accept(*this);
    }
}

void SpanValidatorVisitor::visit(FieldAccessASTNode& node) {
    checkNode(node, "FieldAccessASTNode");
    if (node.object) {
        checkChild(node, node.object.get(), "FieldAccess.object");
        node.object->accept(*this);
    }
}

void SpanValidatorVisitor::visit(IndexASTNode& node) {
    checkNode(node, "IndexASTNode");
    if (node.target) {
        checkChild(node, node.target.get(), "Index.target");
        node.target->accept(*this);
    }
    if (node.index) {
        checkChild(node, node.index.get(), "Index.index");
        node.index->accept(*this);
    }
}

void SpanValidatorVisitor::visit(AwaitASTNode& node) {
    checkNode(node, "AwaitASTNode");
    if (node.operand) {
        checkChild(node, node.operand.get(), "Await.operand");
        node.operand->accept(*this);
    }
}

void SpanValidatorVisitor::visit(TryASTNode& node) {
    checkNode(node, "TryASTNode");
    if (node.operand) {
        checkChild(node, node.operand.get(), "Try.operand");
        node.operand->accept(*this);
    }
}

void SpanValidatorVisitor::visit(FunctionCallASTNode& node) {
    checkNode(node, "FunctionCallASTNode");
    if (node.callee) {
        checkChild(node, node.callee.get(), "FunctionCall.callee");
        node.callee->accept(*this);
    }
    for (auto& arg : node.arguments) {
        if (arg) {
            checkChild(node, arg.get(), "FunctionCall.argument");
            arg->accept(*this);
        }
    }
}

void SpanValidatorVisitor::visit(UnaryASTNode& node) {
    checkNode(node, "UnaryASTNode");
    if (node.operand) {
        checkChild(node, node.operand.get(), "Unary.operand");
        node.operand->accept(*this);
    }
}

void SpanValidatorVisitor::visit(CastASTNode& node) {
    checkNode(node, "CastASTNode");
    if (node.expression) {
        checkChild(node, node.expression.get(), "Cast.expression");
        node.expression->accept(*this);
    }
}

void SpanValidatorVisitor::visit(SizeOfASTNode& node) {
    checkNode(node, "SizeOfASTNode");
    if (!node.isTypeTarget && node.targetExpr) {
        checkChild(node, node.targetExpr.get(), "SizeOf.targetExpr");
        node.targetExpr->accept(*this);
    }
}

void SpanValidatorVisitor::visit(BinaryASTNode& node) {
    checkNode(node, "BinaryASTNode");
    if (node.left) {
        checkChild(node, node.left.get(), "Binary.left");
        node.left->accept(*this);
    }
    if (node.right) {
        checkChild(node, node.right.get(), "Binary.right");
        node.right->accept(*this);
    }
}

void SpanValidatorVisitor::visit(PrintASTNode& node) {
    checkNode(node, "PrintASTNode");
    if (node.expression) {
        checkChild(node, node.expression.get(), "Print.expression");
        node.expression->accept(*this);
    }
}

void SpanValidatorVisitor::visit(AssignmentASTNode& node) {
    checkNode(node, "AssignmentASTNode");
    if (node.target) {
        checkChild(node, node.target.get(), "Assignment.target");
        node.target->accept(*this);
    }
    if (node.value) {
        checkChild(node, node.value.get(), "Assignment.value");
        node.value->accept(*this);
    }
}

void SpanValidatorVisitor::visit(ProgramASTNode& node) {
    checkNode(node, "ProgramASTNode");
    for (auto& stmt : node.statements) {
        if (stmt) {
            checkChild(node, stmt.get(), "Program.statement");
            stmt->accept(*this);
        }
    }
}

void SpanValidatorVisitor::visit(MatchArmASTNode& node) {
    checkNode(node, "MatchArmASTNode");
    if (node.pattern) {
        checkChild(node, node.pattern.get(), "MatchArm.pattern");
        node.pattern->accept(*this);
    }
    if (node.hasBlockBody) {
        for (auto& stmt : node.bodyStatements) {
            if (stmt) {
                checkChild(node, stmt.get(), "MatchArm.statement");
                stmt->accept(*this);
            }
        }
    } else if (node.bodyExpr) {
        checkChild(node, node.bodyExpr.get(), "MatchArm.bodyExpr");
        node.bodyExpr->accept(*this);
    }
}

void SpanValidatorVisitor::visit(MatchASTNode& node) {
    checkNode(node, "MatchASTNode");
    if (node.scrutinee) {
        checkChild(node, node.scrutinee.get(), "Match.scrutinee");
        node.scrutinee->accept(*this);
    }
    for (auto& arm : node.arms) {
        if (arm) {
            checkChild(node, arm.get(), "Match.arm");
            arm->accept(*this);
        }
    }
}

void SpanValidatorVisitor::visit(IfASTNode& node) {
    checkNode(node, "IfASTNode");
    if (node.condition) {
        checkChild(node, node.condition.get(), "If.condition");
        node.condition->accept(*this);
    }
    for (auto& stmt : node.statements) {
        if (stmt) {
            checkChild(node, stmt.get(), "If.statement");
            stmt->accept(*this);
        }
    }
    for (auto& stmt : node.elseStatements) {
        if (stmt) {
            checkChild(node, stmt.get(), "If.elseStatement");
            stmt->accept(*this);
        }
    }
}

void SpanValidatorVisitor::visit(WhileASTNode& node) {
    checkNode(node, "WhileASTNode");
    if (node.condition) {
        checkChild(node, node.condition.get(), "While.condition");
        node.condition->accept(*this);
    }
    for (auto& stmt : node.statements) {
        if (stmt) {
            checkChild(node, stmt.get(), "While.statement");
            stmt->accept(*this);
        }
    }
}

void SpanValidatorVisitor::visit(ForASTNode& node) {
    checkNode(node, "ForASTNode");
    if (node.initialization) {
        checkChild(node, node.initialization.get(), "For.initialization");
        node.initialization->accept(*this);
    }
    if (node.condition) {
        checkChild(node, node.condition.get(), "For.condition");
        node.condition->accept(*this);
    }
    if (node.update) {
        checkChild(node, node.update.get(), "For.update");
        node.update->accept(*this);
    }
    for (auto& stmt : node.statements) {
        if (stmt) {
            checkChild(node, stmt.get(), "For.statement");
            stmt->accept(*this);
        }
    }
}

void SpanValidatorVisitor::visit(UnsafeBlockASTNode& node) {
 checkNode(node, "UnsafeBlockASTNode");
 for (auto& s : node.statements) if (s) s->accept(*this);
}

void SpanValidatorVisitor::visit(LoopASTNode& node) {
    checkNode(node, "LoopASTNode");
    for (auto& stmt : node.statements) {
        if (stmt) {
            checkChild(node, stmt.get(), "Loop.statement");
            stmt->accept(*this);
        }
    }
}

void SpanValidatorVisitor::visit(FunctionASTNode& node) {
    checkNode(node, "FunctionASTNode");
    for (auto& param : node.parameters) {
        if (param) {
            checkChild(node, param.get(), "Function.parameter");
            param->accept(*this);
        }
    }
    for (auto& stmt : node.statements) {
        if (stmt) {
            checkChild(node, stmt.get(), "Function.statement");
            stmt->accept(*this);
        }
    }
}

void SpanValidatorVisitor::visit(TraitDeclASTNode& node) {
 checkNode(node, "TraitDeclASTNode");
 for (auto& m : node.methods) if (m) m->accept(*this);
}

void SpanValidatorVisitor::visit(ImplBlockASTNode& node) {
    checkNode(node, "ImplBlockASTNode");
    for (auto& method : node.methods) {
        if (method) {
            checkChild(node, method.get(), "ImplBlock.method");
            method->accept(*this);
        }
    }
}

void SpanValidatorVisitor::visit(VariableDeclarationASTNode& node) {
    checkNode(node, "VariableDeclarationASTNode");
    if (node.value) {
        checkChild(node, node.value.get(), "VariableDeclaration.value");
        node.value->accept(*this);
    }
}

void SpanValidatorVisitor::visit(ReturnASTNode& node) {
    checkNode(node, "ReturnASTNode");
    if (node.value) {
        checkChild(node, node.value.get(), "Return.value");
        node.value->accept(*this);
    }
}
Parser::Parser(std::vector<Token> tokens, std::string_view source, std::string filePath)
    : tokens(std::move(tokens)),
      source(source),
      filePath(filePath.empty() ? std::string("<source>") : std::move(filePath)),
      parserDiag(this->source, this->filePath) {}

const std::vector<std::string>& Parser::getErrors() const noexcept {
    return errors;
}

const std::vector<Diagnostic>& Parser::getDiagnostics() const noexcept {
    return diagnostics;
}

const ParserDiag& Parser::getParserDiag() const noexcept {
    return parserDiag;
}

Token Parser::peek(std::size_t lookahead) const noexcept {
    if (lookahead == 0u && pendingGreaterCount > 0u && cursor > 0u && cursor <= tokens.size()) {
        Token t = tokens[cursor - 1u];
        t.type = TokenType::GREATER;
        t.length = 1u;
        return t;
    }

    const std::size_t effectiveLookahead = (pendingGreaterCount > 0u && lookahead > 0u)
        ? (lookahead - 1u)
        : lookahead;

    if (cursor + effectiveLookahead >= tokens.size()) {
        const uint32_t line = tokens.empty() ? 1u : tokens.back().line;
        const uint32_t column = tokens.empty() ? 1u : tokens.back().column;
        const uint32_t offset = tokens.empty() ? 0u : (tokens.back().offset + tokens.back().length);
        return Token{TokenType::END_OF_FILE, offset, 0u, line, column};
    }
    return tokens[cursor + effectiveLookahead];
}

Token Parser::previousToken() const noexcept {
    if (cursor == 0 || tokens.empty()) {
        return peek();
    }
    const std::size_t idx = cursor <= tokens.size() ? cursor - 1 : tokens.size() - 1;
    return tokens[idx];
}

Token Parser::advance() noexcept {
    if (pendingGreaterCount > 0u && cursor > 0u && cursor <= tokens.size()) {
        --pendingGreaterCount;
        Token t = tokens[cursor - 1u];
        t.type = TokenType::GREATER;
        t.length = 1u;
        return t;
    }
    if (cursor >= tokens.size()) {
        return peek();
    }
    return tokens[cursor++];
}

bool Parser::match(TokenType type) noexcept {
    if (peek().type == type) {
        advance();
        return true;
    }
    return false;
}

std::size_t Parser::diagnosticSnapshotSize() const noexcept {
    return parserDiag.items().size();
}

void Parser::rollbackDiagnostics(
    std::size_t savedErrors,
    std::size_t savedDiagnostics,
    std::size_t savedParserDiag
) {
    errors.resize(savedErrors);
    diagnostics.resize(savedDiagnostics);
    if (parserDiag.items().size() > savedParserDiag) {
        std::vector<ParserDiagnosticItem> trimmed(
            parserDiag.items().begin(),
            parserDiag.items().begin() + static_cast<std::ptrdiff_t>(savedParserDiag)
        );
        const std::size_t maxErr = parserDiag.maxErrors();
        parserDiag.clear();
        parserDiag.setMaxErrors(maxErr);
        for (auto& item : trimmed) {
            parserDiag.reportError(
                Token{
                    TokenType::INVALID_CHAR,
                    static_cast<uint32_t>(item.byteOffset),
                    item.spanLength,
                    item.line,
                    item.column
                },
                {},
                std::move(item.message),
                std::move(item.note),
                std::move(item.help),
                std::move(item.code)
            );
        }
    }
}

void Parser::addError(uint32_t line, const std::string& message, const Token* nearToken, int diagId) {
    addErrorWithSecondary(line, message, nearToken, 0u, 0u, std::string(), diagId);
}

void Parser::addErrorWithSecondary(
    uint32_t line,
    const std::string& message,
    const Token* nearToken,
    uint32_t secondaryLine,
    uint32_t secondaryColumn,
    const std::string& secondaryMessage,
    int diagId
) {
    if (speculativeParse || errors.size() >= kMaxErrors) {
        return;
    }

    Token anchor = nearToken ? *nearToken : peek();
    if (anchor.line == 0u) {
        anchor.line = line == 0u ? 1u : line;
    }
    if (anchor.column == 0u) {
        anchor.column = 1u;
    }
    if (diagId > 0) {
        addDiagnostic(diagId, anchor.line, anchor.column, anchor.offset);
    }
    if (secondaryLine > 0u && !secondaryMessage.empty()) {
        parserDiag.reportErrorWithSecondary(
            anchor,
            lexeme(anchor),
            message,
            secondaryLine,
            secondaryColumn,
            secondaryMessage
        );
    } else {
        parserDiag.reportFromLegacyError(anchor.line, message, &anchor, lexeme(anchor));
    }
    errors.push_back(message);
}

void Parser::addDiagnostic(int id, uint32_t line, uint32_t column, uint32_t offset) {
    if (speculativeParse || diagnostics.size() >= kMaxErrors) {
        return;
    }
    diagnostics.push_back(
        diagnosticEngine.analyze(
            id,
            static_cast<int>(line),
            static_cast<int>(column),
            static_cast<std::size_t>(offset)
        )
    );
}

void Parser::reportMissingBrace(const Token& anchorTok, const Token& prevTok, const char* message, Span& outSpan) {
    parserDiag.reportMissingToken(anchorTok, &prevTok, lexeme(anchorTok), lexeme(prevTok), message);
    if (!speculativeParse && errors.size() < kMaxErrors) {
        errors.push_back(message);
    }
    outSpan = tokenSpan(anchorTok);
}

Token Parser::consume(TokenType type, const std::string& errorMessage) {
    const Token current = peek();
    if (current.type == type) {
        return advance();
    }

    int diagId = 0;
    if (type == TokenType::RPAREN) {
        diagId = 1;
    } else if (type == TokenType::LPAREN) {
        diagId = 4;
    }
    if (!speculativeParse && diagId > 0) {
        addDiagnostic(diagId, current.line, current.column, current.offset);
    }
    const Token prev = previousToken();
    const bool hasValidPrev = (cursor > 0u && !tokens.empty() && prev.line == current.line);
    if (!speculativeParse && errors.size() < kMaxErrors) {
        parserDiag.reportMissingToken(
            current,
            hasValidPrev ? &prev : nullptr,
            lexeme(current),
            hasValidPrev ? lexeme(prev) : std::string_view{},
            errorMessage
        );
        errors.push_back(errorMessage);
    }
    return Token{type, current.offset, 0u, current.line, current.column};
}

void Parser::consumeExpectedSemicolon(const char* contextMessage, const Span* anchorSpan) {
    if (match(TokenType::SEMICOLON)) {
        return;
    }

    const Token current = peek();
    const uint32_t errLine = (anchorSpan && current.line > anchorSpan->end.line)
        ? anchorSpan->end.line
        : current.line;

    bool hasSemicolonOnTargetLine = false;
    std::size_t i = cursor < tokens.size() ? cursor : tokens.size();
    while (i > 0u && tokens[i - 1u].line >= errLine) {
        --i;
    }
    for (; i < tokens.size() && tokens[i].line <= errLine; ++i) {
        if (tokens[i].type == TokenType::SEMICOLON) {
            hasSemicolonOnTargetLine = true;
            break;
        }
    }

    Token anchor = current;
    anchor.line = errLine;
    const Token prev = previousToken();
    const bool hasValidPrev = (cursor > 0u && !tokens.empty() && prev.line == anchor.line);
    const std::string ctx = contextMessage ? contextMessage : "statement";

    if (!speculativeParse) {
        if (hasSemicolonOnTargetLine || current.type == TokenType::INVALID_CHAR) {
            addError(errLine, "unexpected token in " + ctx, &current);
        } else if (errors.size() < kMaxErrors) {
            parserDiag.reportMissingToken(
                anchor,
                hasValidPrev ? &prev : nullptr,
                lexeme(anchor),
                hasValidPrev ? lexeme(prev) : std::string_view{},
                "expected ';' " + ctx
            );
            errors.push_back("expected ';' " + ctx);
        }
    }

    if (current.type != TokenType::END_OF_FILE &&
        current.type != TokenType::SEMICOLON &&
        current.type != TokenType::RBRACE &&
        !isStatementBoundaryToken(current.type) &&
        current.line == errLine) {
        recoverToStatementEnd();
    } else {
        match(TokenType::SEMICOLON);
    }
}

bool Parser::consumeGenericClose() {
    if (match(TokenType::GREATER)) {
        return true;
    }
    if (peek().type == TokenType::SHIFT_RIGHT) {
        advance();
        pendingGreaterCount = 1u;
        return true;
    }
    const Token cur = peek();
    addError(cur.line, "Expected '>' after generic type arguments", &cur);
    return false;
}

bool Parser::canStartGenericArgs() const noexcept {
    if (peek().type != TokenType::LESS) {
        return false;
    }
    int angle = 0;
    std::size_t i = 0;
    while (true) {
        if (i > 64) {
            return false;
        }
        const Token tok = peek(i++);
        if (tok.type == TokenType::END_OF_FILE || !isTypeArgAllowedToken(tok.type)) {
            return false;
        }
        if (tok.type == TokenType::LESS) {
            ++angle;
        } else if (tok.type == TokenType::GREATER) {
            --angle;
            if (angle == 0) {
                const TokenType after = peek(i).type;
                return after == TokenType::LPAREN || after == TokenType::SCOPE_RESOLUTION;
            }
        } else if (tok.type == TokenType::SHIFT_RIGHT) {
            angle -= 2;
            if (angle <= 0) {
                const TokenType after = peek(i).type;
                return after == TokenType::LPAREN || after == TokenType::SCOPE_RESOLUTION;
            }
        }
    }
}

void Parser::consumeClosingParenthesis(const char* contextMessage, int diagId) {
    const Token current = peek();
    if (current.type == TokenType::RPAREN) {
        advance();
        return;
    }

    const std::string msg = contextMessage
        ? (std::string("expected ')' ") + contextMessage)
        : std::string("expected ')'");

    if (!speculativeParse) {
        if (diagId > 0) {
            addDiagnostic(diagId, current.line, current.column, current.offset);
        }
        if (errors.size() < kMaxErrors) {
            const Token prev = previousToken();
            const bool hasValidPrev = (cursor > 0u && !tokens.empty() && prev.line == current.line);
            parserDiag.reportMissingToken(
                current,
                hasValidPrev ? &prev : nullptr,
                lexeme(current),
                hasValidPrev ? lexeme(prev) : std::string_view{},
                msg
            );
            errors.push_back(msg);
        }
    }

    while (peek().type != TokenType::RPAREN &&
           peek().type != TokenType::SEMICOLON &&
           peek().type != TokenType::LBRACE &&
           peek().type != TokenType::RBRACE &&
           peek().line == current.line &&
           !isStatementBoundaryToken(peek().type)) {
        advance();
    }
    match(TokenType::RPAREN);
}

void Parser::consumeOpeningParenthesis(int diagId) {
    const Token current = peek();
    if (current.type == TokenType::LPAREN) {
        advance();
        return;
    }

    if (!speculativeParse) {
        if (diagId > 0) {
            addDiagnostic(diagId, current.line, current.column, current.offset);
        }
        if (errors.size() < kMaxErrors) {
            const Token prev = previousToken();
            const bool hasValidPrev = (cursor > 0u && !tokens.empty() && prev.line == current.line);
            parserDiag.reportMissingToken(
                current,
                hasValidPrev ? &prev : nullptr,
                lexeme(current),
                hasValidPrev ? lexeme(prev) : std::string_view{},
                "Expected '('"
            );
            errors.push_back("Expected '('");
        }
    }
}

void Parser::synchronize() noexcept {
    if (peek().type == TokenType::SEMICOLON) {
        advance();
        return;
    }

    const uint32_t startLine = peek().line;
    while (peek().type != TokenType::END_OF_FILE) {
        const TokenType t = peek().type;
        if (t == TokenType::RBRACE) {
            break;
        }
        if (t == TokenType::SEMICOLON) {
            advance();
            break;
        }
        if (t == TokenType::DO ||
            t == TokenType::IF ||
            t == TokenType::WHILE ||
            t == TokenType::FOR ||
            t == TokenType::LOOP ||
            t == TokenType::LET ||
            t == TokenType::MUT ||
            t == TokenType::CONST ||
            t == TokenType::STATIC ||
            t == TokenType::TYPE ||
            t == TokenType::STRUCT ||
            t == TokenType::UNION ||
            t == TokenType::ENUM ||
            t == TokenType::TRAIT ||
 t == TokenType::IMPL ||
            t == TokenType::EXTERN ||
 t == TokenType::READ || t == TokenType::EDIT || t == TokenType::OWN || t == TokenType::AUTO || t == TokenType::TASK || t == TokenType::RAW || t == TokenType::ASYNC ||
 t == TokenType::UNSAFE ||
            t == TokenType::MODULE ||
            t == TokenType::IMPORT ||
            t == TokenType::MATCH ||
            t == TokenType::RETURN ||
            t == TokenType::BREAK ||
            t == TokenType::CONTINUE ||
            t == TokenType::PRI) {
            break;
        }
        if (peek().line > startLine && t == TokenType::IDENTIFIER) {
            break;
        }
        advance();
    }
}

void Parser::skipUntil(TokenType stop) noexcept {
    skipUntil(stop, stop);
}

void Parser::skipUntil(TokenType stopA, TokenType stopB) noexcept {
    const uint32_t startLine = peek().line;
    while (peek().type != stopA &&
           peek().type != stopB &&
           peek().type != TokenType::LBRACE &&
           peek().type != TokenType::END_OF_FILE) {
        const Token nextTok = peek();
        if (nextTok.line > startLine &&
            (isStatementBoundaryToken(nextTok.type) || nextTok.type == TokenType::IDENTIFIER)) {
            break;
        }
        advance();
    }
}

void Parser::recoverToStatementEnd() noexcept {
    skipUntil(TokenType::SEMICOLON, TokenType::RBRACE);
    match(TokenType::SEMICOLON);
}

std::vector<std::string> Parser::parseGenericParams() {
 lastTraitBounds.clear();
 std::vector<std::string> params;
    if (!match(TokenType::LESS)) {
        return params;
    }

    while (peek().type != TokenType::GREATER &&
           peek().type != TokenType::SHIFT_RIGHT &&
           peek().type != TokenType::END_OF_FILE) {
        if (peek().type == TokenType::LIFETIME) {
            advance();
            if (!match(TokenType::COMMA)) {
                break;
            }
            continue;
        }
        const Token paramTok = consume(TokenType::IDENTIFIER, "Expected generic type parameter name");
        if (paramTok.length > 0) {
            const std::string pName(lexeme(paramTok));
            params.push_back(pName);
            if (match(TokenType::COLON)) {
                const Token boundTok = consume(TokenType::IDENTIFIER, "Expected trait name after ':'");
                if (boundTok.length > 0) {
                    lastTraitBounds.emplace_back(pName, std::string(lexeme(boundTok)));
                }
            }
        }
        if (!match(TokenType::COMMA)) {
            break;
        }
    }
    consumeGenericClose();
    return params;
}

std::vector<TypeSpec> Parser::parseGenericArgs() {
    std::vector<TypeSpec> args;
    if (!match(TokenType::LESS)) {
        return args;
    }

    while (peek().type != TokenType::GREATER &&
           peek().type != TokenType::SHIFT_RIGHT &&
           peek().type != TokenType::END_OF_FILE) {
        args.push_back(parseTypeSpec());
        if (!match(TokenType::COMMA)) {
            break;
        }
    }

    consumeGenericClose();
    return args;
}

std::vector<std::string> Parser::parseScopedPath() {
    std::vector<std::string> path;
    const Token first = consume(TokenType::IDENTIFIER, "Expected identifier in path");
    if (first.length > 0) {
        path.emplace_back(lexeme(first));
    }
    while (match(TokenType::SCOPE_RESOLUTION)) {
        const Token seg = consume(TokenType::IDENTIFIER, "Expected identifier after '::'");
        if (seg.length > 0) {
            path.emplace_back(lexeme(seg));
        }
    }
    return path;
}

TypeSpec Parser::parseTypeSpec() {
    DepthGuard guard(depth);
    if (depth > kMaxDepth) {
        addError(peek().line, "nesting too deep");
        return TypeSpec{};
    }

    TypeSpec spec;

    if (match(TokenType::MUT)) {
        spec.isMutable = true;
    }

    if (match(TokenType::AMPERSAND)) {
        if (!std::getenv("STOBX_LEGACY")) {
            const Token _bt = previousToken();
            addError(_bt.line, "[I010] legacy '&' / '&mut' / lifetime type is disabled — use Intent Ownership (read / edit / own)", &_bt);
        }
        spec.pointerDepth = 1;
        if (peek().type == TokenType::LIFETIME) {
            spec.lifetime = std::string(lexeme(advance()));
        }
        if (match(TokenType::MUT)) {
            spec.isMutable = true;
        }
    }
    while (match(TokenType::MULTIPLY)) {
        ++spec.pointerDepth;
    }

    if (match(TokenType::LBRACKET)) {
        TypeSpec elemType = parseTypeSpec();
        if (match(TokenType::SEMICOLON)) {
            const Token sizeTok = peek();
            if (sizeTok.type == TokenType::NUMBER ||
                sizeTok.type == TokenType::HEX_LITERAL ||
                sizeTok.type == TokenType::BINARY_LITERAL) {
                advance();
                errno = 0;
                const std::string sizeStr(lexeme(sizeTok));
                char* endPtr = nullptr;
                const unsigned long long parsedSize = std::strtoull(sizeStr.c_str(), &endPtr, 0);
                if (errno == ERANGE || endPtr == sizeStr.c_str() || *endPtr != '\0') {
                    addError(sizeTok.line, "Invalid or out-of-range array length", &sizeTok);
                } else {
                    spec.hasArraySize = true;
                    spec.arraySize = static_cast<uint64_t>(parsedSize);
                }
            } else {
                addError(sizeTok.line, "Expected array length after ';'", &sizeTok);
            }
        }
        consume(TokenType::RBRACKET, "Expected ']' after array type");
        spec.name = "[" + elemType.name + "]";
        spec.elementType = std::make_unique<TypeSpec>(std::move(elemType));
        return spec;
    }

    if (match(TokenType::DO)) {
        spec.isFunctionType = true;
        spec.name = "do";
        consumeOpeningParenthesis();
        if (peek().type != TokenType::RPAREN) {
            while (true) {
                spec.fnParams.push_back(parseTypeSpec());
                if (!match(TokenType::COMMA)) {
                    break;
                }
            }
        }
        consumeClosingParenthesis("after function type parameters");
        if (match(TokenType::ARROW)) {
            spec.fnReturn = std::make_unique<TypeSpec>(parseTypeSpec());
        }
        return spec;
    }

    const Token tok = peek();
    if (isPrimitiveTypeToken(tok.type) || tok.type == TokenType::IDENTIFIER) {
        advance();
        spec.name = std::string(lexeme(tok));
        if (peek().type == TokenType::LESS) {
            spec.genericArgs = parseGenericArgs();
        }
    } else {
        addError(tok.line, "Expected a valid type", &tok);
        if (tok.type != TokenType::END_OF_FILE &&
            tok.type != TokenType::SEMICOLON &&
            tok.type != TokenType::RPAREN &&
            tok.type != TokenType::RBRACE &&
            tok.type != TokenType::COMMA &&
            tok.type != TokenType::EQUAL) {
            advance();
        }
    }

    return spec;
}

std::vector<std::unique_ptr<ASTNode>> Parser::parseBlock(const char* missingCloseMsg, Span* outSpan) {
    const Token openBrace = previousToken();
    std::vector<std::unique_ptr<ASTNode>> statements;

    while (peek().type != TokenType::RBRACE &&
           peek().type != TokenType::END_OF_FILE) {
        if (errors.size() >= kMaxErrors) {
            break;
        }
        const std::size_t previousCursor = cursor;
        auto statement = parseStatement();

        if (statement) {
            statements.push_back(std::move(statement));
        }

        if (cursor == previousCursor) {
            synchronize();
            if (cursor == previousCursor && peek().type != TokenType::END_OF_FILE) {
                advance();
            }
        }
    }

    const Token currentTok = peek();
    Token closeBrace;
    if (currentTok.type == TokenType::RBRACE) {
        closeBrace = advance();
    } else {
        const char* msg = missingCloseMsg ? missingCloseMsg : "expected '}' to close block";
        if (openBrace.type == TokenType::LBRACE && openBrace.line > 0u) {
            addErrorWithSecondary(
                currentTok.line,
                msg,
                &currentTok,
                openBrace.line,
                openBrace.column,
                "opening '{' is here"
            );
        } else {
            addError(currentTok.line, msg, &currentTok);
        }
        closeBrace = Token{TokenType::RBRACE, currentTok.offset, 0u, currentTok.line, currentTok.column};
    }

    if (outSpan) {
        const Span startSpan = tokenSpan(openBrace);
        const Span endSpan = closeBrace.length > 0 ? tokenSpan(closeBrace) : tokenSpan(previousToken());
        *outSpan = Span::merge(startSpan, endSpan);
    }
    return statements;
}

std::unique_ptr<FunctionCallASTNode> Parser::parseFunctionCall(
    std::string name,
    std::vector<TypeSpec> genericArgs,
    std::unique_ptr<ASTNode> callee
) {
    const Span startSpan = callee ? callee->span : tokenSpan(previousToken());
    std::vector<std::unique_ptr<ASTNode>> arguments;

    if (peek().type != TokenType::RPAREN) {
        while (true) {
            auto argument = parseExpression();
            if (!argument) {
                skipUntil(TokenType::COMMA, TokenType::RPAREN);
                if (match(TokenType::COMMA)) {
                    continue;
                }
                break;
            }
            arguments.push_back(std::move(argument));

            if (!match(TokenType::COMMA)) {
                break;
            }
        }
    }

    consumeClosingParenthesis("to close function call arguments");
    const Token afterCall = previousToken();
    auto callNode = std::make_unique<FunctionCallASTNode>(
        std::move(name),
        std::move(arguments),
        std::move(genericArgs),
        std::move(callee)
    );
    callNode->span = Span::merge(startSpan, tokenSpan(afterCall));
    return callNode;
}
std::unique_ptr<PatternASTNode> Parser::parsePattern() {
    const Token current = peek();

    if (current.type == TokenType::IDENTIFIER && lexeme(current) == "_") {
        const Token tok = advance();
        auto node = std::make_unique<WildcardPatternASTNode>();
        node->span = tokenSpan(tok);
        return node;
    }

    if (current.type == TokenType::NUMBER ||
        current.type == TokenType::FLOAT_LITERAL ||
        current.type == TokenType::HEX_LITERAL ||
        current.type == TokenType::BINARY_LITERAL) {
        const Token tok = advance();
        const Span sp = tokenSpan(tok);
        auto lit = std::make_unique<NumberASTNode>(std::string(lexeme(tok)), tok.type);
        lit->span = sp;
        auto pat = std::make_unique<LiteralPatternASTNode>(std::move(lit));
        pat->span = sp;
        return pat;
    }

    if (match(TokenType::MINUS)) {
        const Token minusTok = previousToken();
        const Token numTok = peek();
        if (numTok.type == TokenType::NUMBER ||
            numTok.type == TokenType::FLOAT_LITERAL ||
            numTok.type == TokenType::HEX_LITERAL ||
            numTok.type == TokenType::BINARY_LITERAL) {
            advance();
            const Span fullSpan = Span::merge(tokenSpan(minusTok), tokenSpan(numTok));
            auto numNode = std::make_unique<NumberASTNode>(std::string(lexeme(numTok)), numTok.type);
            numNode->span = tokenSpan(numTok);
            auto unNode = std::make_unique<UnaryASTNode>("-", std::move(numNode));
            unNode->span = fullSpan;
            auto pat = std::make_unique<LiteralPatternASTNode>(std::move(unNode));
            pat->span = fullSpan;
            return pat;
        }
        addError(minusTok.line, "Expected numeric literal after '-' in pattern", &numTok);
        return nullptr;
    }

    if (match(TokenType::STRING_LITERAL)) {
        const Token tok = previousToken();
        const Span sp = tokenSpan(tok);
        auto lit = std::make_unique<StringASTNode>(std::string(lexeme(tok)));
        lit->span = sp;
        auto pat = std::make_unique<LiteralPatternASTNode>(std::move(lit));
        pat->span = sp;
        return pat;
    }

    if (match(TokenType::CHAR_LITERAL)) {
        const Token tok = previousToken();
        const Span sp = tokenSpan(tok);
        auto lit = std::make_unique<CharLiteralASTNode>(std::string(lexeme(tok)));
        lit->span = sp;
        auto pat = std::make_unique<LiteralPatternASTNode>(std::move(lit));
        pat->span = sp;
        return pat;
    }

    if (match(TokenType::TRUE)) {
        const Token tok = previousToken();
        const Span sp = tokenSpan(tok);
        auto lit = std::make_unique<BoolLiteralASTNode>(true);
        lit->span = sp;
        auto pat = std::make_unique<LiteralPatternASTNode>(std::move(lit));
        pat->span = sp;
        return pat;
    }

    if (match(TokenType::FALSE)) {
        const Token tok = previousToken();
        const Span sp = tokenSpan(tok);
        auto lit = std::make_unique<BoolLiteralASTNode>(false);
        lit->span = sp;
        auto pat = std::make_unique<LiteralPatternASTNode>(std::move(lit));
        pat->span = sp;
        return pat;
    }

    if (match(TokenType::NULL_LITERAL)) {
        const Token tok = previousToken();
        const Span sp = tokenSpan(tok);
        auto lit = std::make_unique<NullLiteralASTNode>();
        lit->span = sp;
        auto pat = std::make_unique<LiteralPatternASTNode>(std::move(lit));
        pat->span = sp;
        return pat;
    }

    bool isMutBinding = match(TokenType::MUT);
    if (match(TokenType::IDENTIFIER)) {
        const Token identTok = previousToken();
        std::string name(lexeme(identTok));

        if (peek().type == TokenType::SCOPE_RESOLUTION) {
            if (isMutBinding) {
                const Token scopeTok = peek();
                addError(scopeTok.line, "'mut' is not allowed before a path pattern ('::')", &scopeTok);
                return nullptr;
            }
            std::vector<std::string> path;
            path.push_back(std::move(name));
            Token lastTok = previousToken();
            while (match(TokenType::SCOPE_RESOLUTION)) {
                const Token seg = consume(TokenType::IDENTIFIER, "Expected identifier after '::' in pattern");
                if (seg.length > 0) {
                    path.emplace_back(lexeme(seg));
                    lastTok = seg;
                }
            }
            auto pat = std::make_unique<PathPatternASTNode>(std::move(path));
            if (match(TokenType::LPAREN)) {
                if (peek().type == TokenType::IDENTIFIER) {
                    pat->bindingName = std::string(lexeme(advance()));
                    lastTok = previousToken();
                }
                consume(TokenType::RPAREN, "expected ')' after enum pattern binding");
                lastTok = previousToken();
            }
            pat->span = Span::merge(tokenSpan(identTok), tokenSpan(lastTok));
            return pat;
        }

        const Token startTok = (isMutBinding && cursor >= 2u) ? tokens[cursor - 2u] : identTok;
        auto pat = std::make_unique<IdentifierPatternASTNode>(std::move(name), isMutBinding);
        pat->span = Span::merge(tokenSpan(startTok), tokenSpan(identTok));
        return pat;
    }

    addError(peek().line, "Expected pattern in match arm", &current);
    return nullptr;
}

std::unique_ptr<ASTNode> Parser::parsePrimary() {
    if (peek().type == TokenType::PIPE || peek().type == TokenType::OR) {
        const Token startTok = advance();
        std::vector<std::unique_ptr<ParameterASTNode>> params;
        if (startTok.type == TokenType::PIPE) {
            while (peek().type != TokenType::PIPE && peek().type != TokenType::END_OF_FILE) {
                std::string cIntent;
                {
                    std::string _clw = std::string(lexeme(peek()));
                    if ((_clw == "read" || _clw == "edit" || _clw == "own" || _clw == "auto" || _clw == "task" || _clw == "raw") &&
                        peek(1).type == TokenType::IDENTIFIER) {
                        cIntent = _clw;
                        advance();
                    }
                }
                const Token pTok = consume(TokenType::IDENTIFIER, "expected parameter name in closure");
                TypeSpec pType("i64");
                if (match(TokenType::COLON)) {
                    pType = parseTypeSpec();
                }
                if (cIntent == "edit" && pType.pointerDepth == 0) {
                    pType.pointerDepth = 1; pType.isMutable = true;
                } else if (cIntent == "read" && pType.pointerDepth == 0) {
                    pType.pointerDepth = 1; pType.isMutable = false;
                }
                if (pTok.length > 0) {
                    auto paramNode = std::make_unique<ParameterASTNode>(std::string(lexeme(pTok)), std::move(pType), false, false);
                    paramNode->span = tokenSpan(pTok);
                    params.push_back(std::move(paramNode));
                }
                if (!match(TokenType::COMMA)) break;
            }
            consume(TokenType::PIPE, "expected '|' to close closure parameters");
        }
        bool explicitClosureRet = false;
        TypeSpec retType("i64");
        if (match(TokenType::ARROW)) {
            retType = parseTypeSpec();
            explicitClosureRet = true;
        }
        std::vector<std::unique_ptr<ASTNode>> body;
        if (match(TokenType::LBRACE)) {
            while (cursor < tokens.size() && peek().type != TokenType::RBRACE) {
                auto s = parseStatement();
                if (s) body.push_back(std::move(s));
            }
            consume(TokenType::RBRACE, "expected '}' to close closure body");
        } else {
            auto expr = parseExpression();
            if (expr) {
                const Span es = expr->span;
                auto retNode = std::make_unique<ReturnASTNode>(std::move(expr));
                retNode->span = es;
                body.push_back(std::move(retNode));
            }
        }
        if (!explicitClosureRet) {
            bool hasRet = false;
            for (const auto& _bs : body) {
                if (auto* _rn = dynamic_cast<ReturnASTNode*>(_bs.get())) {
                    if (_rn->value) {
                        hasRet = true;
                        if (auto* _bn = dynamic_cast<BinaryASTNode*>(_rn->value.get())) {
                            if (_bn->op == "==" || _bn->op == "!=" || _bn->op == "<" || _bn->op == "<=" ||
                                _bn->op == ">" || _bn->op == ">=" || _bn->op == "and" || _bn->op == "or") {
                                retType = TypeSpec("bool");
                            }
                        }
                    }
                }
            }
            if (!hasRet) {
                retType = TypeSpec("void");
            } else if (retType.name != "bool" && !params.empty()) {
                // Infer from first non-pointer numeric parameter type when all numeric params agree
                std::string _inf;
                for (const auto& _cp : params) {
                    if (_cp && _cp->typeSpec.pointerDepth == 0) {
                        const std::string& _pn = _cp->typeSpec.name;
                        if (_pn == "i32" || _pn == "i64" || _pn == "u32" || _pn == "u64" || _pn == "f32" || _pn == "f64") {
                            _inf = _pn;
                            break;
                        }
                    }
                }
                if (!_inf.empty()) retType = TypeSpec(_inf);
            }
        }
        const std::string cName = "__closure_" + std::to_string(closureCounter_++);
        auto fnNode = std::make_unique<FunctionASTNode>(cName, std::move(retType), std::move(params), std::move(body));
        fnNode->span = Span::merge(tokenSpan(startTok), tokenSpan(previousToken()));
        hoistedClosures_.push_back(std::move(fnNode));
        auto refNode = std::make_unique<VariableASTNode>(cName);
        refNode->span = tokenSpan(startTok);
        return refNode;
    }

    if (match(TokenType::LPAREN)) {
        const Token lparen = previousToken();
        auto node = parseExpression();
        consumeClosingParenthesis("to close parenthesized expression");
        const Token rparen = previousToken();
        if (node) {
            node->span = Span::merge(tokenSpan(lparen), tokenSpan(rparen));
        }
        return node;
    }

    const Token current = peek();
    if (current.type == TokenType::NUMBER ||
        current.type == TokenType::FLOAT_LITERAL ||
        current.type == TokenType::HEX_LITERAL ||
        current.type == TokenType::BINARY_LITERAL) {
        const Token tok = advance();
        auto node = std::make_unique<NumberASTNode>(std::string(lexeme(tok)), tok.type);
        node->span = tokenSpan(tok);
        return node;
    }

    if (match(TokenType::STRING_LITERAL)) {
        const Token tok = previousToken();
        auto node = std::make_unique<StringASTNode>(std::string(lexeme(tok)));
        node->span = tokenSpan(tok);
        return node;
    }

    if (match(TokenType::CHAR_LITERAL)) {
        const Token tok = previousToken();
        auto node = std::make_unique<CharLiteralASTNode>(std::string(lexeme(tok)));
        node->span = tokenSpan(tok);
        return node;
    }

    if (match(TokenType::TRUE)) {
        const Token tok = previousToken();
        auto node = std::make_unique<BoolLiteralASTNode>(true);
        node->span = tokenSpan(tok);
        return node;
    }

    if (match(TokenType::FALSE)) {
        const Token tok = previousToken();
        auto node = std::make_unique<BoolLiteralASTNode>(false);
        node->span = tokenSpan(tok);
        return node;
    }

    if (match(TokenType::NULL_LITERAL)) {
        const Token tok = previousToken();
        auto node = std::make_unique<NullLiteralASTNode>();
        node->span = tokenSpan(tok);
        return node;
    }
if (current.type == TokenType::MATCH) {
return parseMatchStatement();
}
    if (match(TokenType::SIZEOF)) {
        const Token sizeofTok = previousToken();
        consumeOpeningParenthesis();
        const Token afterLParen = peek();
        std::unique_ptr<SizeOfASTNode> node;
        if (isPrimitiveTypeToken(afterLParen.type) ||
            afterLParen.type == TokenType::MULTIPLY ||
            afterLParen.type == TokenType::LBRACKET ||
            afterLParen.type == TokenType::DO) {
            TypeSpec t = parseTypeSpec();
            node = std::make_unique<SizeOfASTNode>(std::move(t));
        } else {
            auto expr = parseExpression();
            node = std::make_unique<SizeOfASTNode>(std::move(expr));
        }
        consumeClosingParenthesis("after sizeof argument");
        node->span = Span::merge(tokenSpan(sizeofTok), tokenSpan(previousToken()));
        return node;
    }

    if (match(TokenType::SELF)) {
        const Token tok = previousToken();
        auto node = std::make_unique<VariableASTNode>("self");
        node->span = tokenSpan(tok);
        return node;
    }

    if (match(TokenType::IDENTIFIER)) {
        const Token identTok = previousToken();
        std::string name(lexeme(identTok));
        std::vector<TypeSpec> leadingGenerics;

        if (canStartGenericArgs()) {
            leadingGenerics = parseGenericArgs();
        }

        if (peek().type == TokenType::SCOPE_RESOLUTION) {
            std::vector<std::string> path;
            path.push_back(std::move(name));
            Token lastTok = previousToken();
            while (match(TokenType::SCOPE_RESOLUTION)) {
                const Token seg = consume(TokenType::IDENTIFIER, "Expected identifier after '::'");
                if (seg.length > 0) {
                    path.emplace_back(lexeme(seg));
                    lastTok = seg;
                }
            }
            auto node = std::make_unique<ScopeResolutionASTNode>(
                std::move(path),
                std::move(leadingGenerics)
            );
            node->span = Span::merge(tokenSpan(identTok), tokenSpan(lastTok));
            return node;
        }

        if (!leadingGenerics.empty() && match(TokenType::LPAREN)) {
            const Token afterGenTok = previousToken();
            auto calleeNode = std::make_unique<VariableASTNode>(name);
            calleeNode->span = Span::merge(tokenSpan(identTok), tokenSpan(afterGenTok));
            return parseFunctionCall(
                std::move(name),
                std::move(leadingGenerics),
                std::move(calleeNode)
            );
        }

        if (canStartStructLiteral()) {
            return parseStructLiteral(std::move(name), std::move(leadingGenerics), identTok);
        }

        auto node = std::make_unique<VariableASTNode>(std::move(name));
        node->span = tokenSpan(identTok);
        return node;
    }
    if (current.type == TokenType::LBRACKET) {
        return parseArrayLiteral();
    }

    if (current.type == TokenType::AT || lexeme(current) == "@") {
        advance();
        addError(current.line, "unexpected '@' in expression", &current);
        return nullptr;
    }

    addError(peek().line, "Expected expression", &current);
    return nullptr;
}

std::unique_ptr<ASTNode> Parser::parsePostfix() {
    auto node = parsePrimary();
    if (!node) {
        return nullptr;
    }

    uint32_t chain = 0;
    while (true) {
        if (++chain > kMaxChain) {
            addError(peek().line, "expression too long");
            return nullptr;
        }

        std::vector<TypeSpec> callGenerics;
        if (canStartGenericArgs()) {
            const std::size_t savedCursor = cursor;
            const uint32_t savedPendingGreater = pendingGreaterCount;
            const std::size_t savedErrors = errors.size();
            const std::size_t savedDiagnostics = diagnostics.size();
            const std::size_t savedParserDiag = diagnosticSnapshotSize();
            std::vector<TypeSpec> parsedGens;
            {
                SpeculativeGuard guard(speculativeParse);
                parsedGens = parseGenericArgs();
            }
            if (errors.size() == savedErrors &&
                diagnostics.size() == savedDiagnostics &&
                diagnosticSnapshotSize() == savedParserDiag &&
                peek().type == TokenType::LPAREN) {
                callGenerics = std::move(parsedGens);
                node->span = Span::merge(node->span, tokenSpan(previousToken()));
            } else {
                cursor = savedCursor;
                pendingGreaterCount = savedPendingGreater;
                rollbackDiagnostics(savedErrors, savedDiagnostics, savedParserDiag);
            }
        }

        if (match(TokenType::LPAREN)) {
            std::string callName = extractCallNameFromCallee(node.get(), callGenerics, callGenerics);
            node = parseFunctionCall(std::move(callName), std::move(callGenerics), std::move(node));
            if (!node) {
                return nullptr;
            }
        } else if (match(TokenType::LBRACKET)) {
            const Span baseSpan = node->span;
            auto idx = parseExpression();
            const Token rbrack = consume(TokenType::RBRACKET, "Expected ']' after index expression");
            if (!idx) {
                return nullptr;
            }
            const Span endSpan = rbrack.length > 0 ? tokenSpan(rbrack) : idx->span;
            auto idxNode = std::make_unique<IndexASTNode>(std::move(node), std::move(idx));
            idxNode->span = Span::merge(baseSpan, endSpan);
            node = std::move(idxNode);
        } else if (match(TokenType::DOT)) {
            const Span objSpan = node->span;
            const Token fieldTok = consume(TokenType::IDENTIFIER, "Expected field name after '.'");
            const Span endSpan = fieldTok.length > 0 ? tokenSpan(fieldTok) : objSpan;
            auto fieldNode = std::make_unique<FieldAccessASTNode>(std::move(node), std::string(lexeme(fieldTok)));
            fieldNode->span = Span::merge(objSpan, endSpan);
            node = std::move(fieldNode);
        } else if (match(TokenType::QUESTION)) {
            const Token qTok = previousToken();
            const Span opSpan = node->span;
            auto tryNode = std::make_unique<TryASTNode>(std::move(node));
            tryNode->span = Span::merge(opSpan, tokenSpan(qTok));
            node = std::move(tryNode);
        } else {
            break;
        }
    }

    return node;
}

std::unique_ptr<ASTNode> Parser::parseUnary() {
    DepthGuard guard(depth);
    if (depth > kMaxDepth) {
        addError(peek().line, "nesting too deep");
        return nullptr;
    }

    if (match(TokenType::MINUS)) {
        const Token opTok = previousToken();
        auto operand = parseUnary();
        if (!operand) {
            return nullptr;
        }
        const Span opSpan = operand->span;
        auto node = std::make_unique<UnaryASTNode>("-", std::move(operand));
        node->span = Span::merge(tokenSpan(opTok), opSpan);
        return node;
    }

    if (match(TokenType::PLUS)) {
        const Token opTok = previousToken();
        auto operand = parseUnary();
        if (!operand) {
            return nullptr;
        }
        const Span opSpan = operand->span;
        auto node = std::make_unique<UnaryASTNode>("+", std::move(operand));
        node->span = Span::merge(tokenSpan(opTok), opSpan);
        return node;
    }

    if (match(TokenType::TILDE)) {
        const Token opTok = previousToken();
        auto operand = parseUnary();
        if (!operand) {
            return nullptr;
        }
        const Span opSpan = operand->span;
        auto node = std::make_unique<UnaryASTNode>("~", std::move(operand));
        node->span = Span::merge(tokenSpan(opTok), opSpan);
        return node;
    }

    if (match(TokenType::AWAIT)) {
        const Token awTok = previousToken();
        auto operand = parseUnary();
        if (!operand) return nullptr;
        const Span opSpan = operand->span;
        auto node = std::make_unique<AwaitASTNode>(std::move(operand));
        node->span = Span::merge(tokenSpan(awTok), opSpan);
        return node;
    }

    if (match(TokenType::AMPERSAND)) {
        const Token opTok = previousToken();
        const bool isMutBorrow = match(TokenType::MUT);
        if (!std::getenv("STOBX_LEGACY")) {
            addError(opTok.line, isMutBorrow
                ? "[I010] legacy '&mut' borrow is disabled — use 'edit' parameter + Auto-borrow"
                : "[I010] legacy '&' borrow is disabled — use 'read' parameter + Auto-borrow", &opTok);
        }

        auto operand = parseUnary();
        if (!operand) {
            return nullptr;
        }
        const Span opSpan = operand->span;
        auto node = std::make_unique<UnaryASTNode>(isMutBorrow ? "&mut" : "&", std::move(operand));
        node->span = Span::merge(tokenSpan(opTok), opSpan);
        return node;
    }

    if (match(TokenType::MULTIPLY)) {
        const Token opTok = previousToken();
        auto operand = parseUnary();
        if (!operand) {
            return nullptr;
        }
        const Span opSpan = operand->span;
        if (!std::getenv("STOBX_LEGACY")) {
            addError(opTok.line, "[I010] legacy '*' dereference is disabled in Intent Ownership mode", &opTok);
        }
        auto node = std::make_unique<UnaryASTNode>("*", std::move(operand));
        node->span = Span::merge(tokenSpan(opTok), opSpan);
        return node;
    }

    return parsePostfix();
}

std::unique_ptr<ASTNode> Parser::parseNot() {
    DepthGuard guard(depth);
    if (depth > kMaxDepth) {
        addError(peek().line, "nesting too deep");
        return nullptr;
    }

    if (match(TokenType::NOT) || match(TokenType::BANG)) {
        const Token opTok = previousToken();
        auto operand = parseNot();
        if (!operand) {
            return nullptr;
        }
        const Span opSpan = operand->span;
        auto node = std::make_unique<UnaryASTNode>("not", std::move(operand));
        node->span = Span::merge(tokenSpan(opTok), opSpan);
        return node;
    }
    return parseUnary();
}

std::unique_ptr<ASTNode> Parser::parseCast() {
    auto node = parseNot();
    uint32_t chain = 0;
    while (match(TokenType::AS)) {
        if (++chain > kMaxChain) {
            addError(peek().line, "expression too long");
            return nullptr;
        }
        TypeSpec target = parseTypeSpec();
        if (!node) {
            return nullptr;
        }
        const Span exprSpan = node->span;
        const Span endSpan = tokenSpan(previousToken());
        auto castNode = std::make_unique<CastASTNode>(std::move(node), std::move(target));
        castNode->span = Span::merge(exprSpan, endSpan);
        node = std::move(castNode);
    }
    return node;
}

std::unique_ptr<ASTNode> Parser::parseBinaryExpression(int minPrecedence) {
    auto left = parseCast();
    if (!left) {
        return nullptr;
    }

    uint32_t chain = 0;
    while (true) {
        const Token op = peek();
        const int prec = getBinaryPrecedence(op.type);
        if (prec < minPrecedence) {
            break;
        }

        if (++chain > kMaxChain) {
            addError(peek().line, "expression too long");
            return nullptr;
        }

        advance();
        std::string opStr = (op.type == TokenType::AND)
            ? std::string("and")
            : (op.type == TokenType::OR ? std::string("or") : std::string(lexeme(op)));

        auto right = parseBinaryExpression(prec + 1);
        if (!right) {
            return nullptr;
        }

        const Span leftSpan = left->span;
        const Span rightSpan = right->span;
        auto bin = std::make_unique<BinaryASTNode>(
            std::move(opStr),
            std::move(left),
            std::move(right)
        );
        bin->span = Span::merge(leftSpan, rightSpan);
        left = std::move(bin);
    }

    return left;
}

std::unique_ptr<ASTNode> Parser::parseAssignment() {
    DepthGuard guard(depth);
    if (depth > kMaxDepth) {
        addError(peek().line, "nesting too deep");
        return nullptr;
    }

    auto lhs = parseBinaryExpression(1);
    if (!lhs) {
        return nullptr;
    }

    const TokenType t = peek().type;
    if (t == TokenType::EQUAL || isCompoundAssignToken(t)) {
        const Token opTok = advance();
        auto rhs = parseAssignment();
        if (!rhs) {
            return nullptr;
        }

        std::string targetName;
        if (!extractAssignableTargetName(lhs.get(), targetName)) {
            addError(opTok.line, "Invalid assignment target", &opTok);
            return nullptr;
        }

        const Span lhsSpan = lhs->span;
        const Span rhsSpan = rhs->span;
        auto assignNode = std::make_unique<AssignmentASTNode>(
            std::move(targetName),
            std::move(rhs),
            std::string(lexeme(opTok)),
            std::move(lhs)
        );
        assignNode->span = Span::merge(lhsSpan, rhsSpan);
        return assignNode;
    }

    return lhs;
}

std::unique_ptr<ASTNode> Parser::parseExpression() {
    DepthGuard guard(depth);
    if (depth > kMaxDepth) {
        addError(peek().line, "nesting too deep");
        return nullptr;
    }
    return parseAssignment();
}

std::unique_ptr<ProgramASTNode> Parser::parse() {
    cursor = 0u;
    pendingGreaterCount = 0u;
    depth = 0u;
    speculativeParse = false;
    errors.clear();
    diagnostics.clear();
    parserDiag.clear();

    auto program = std::make_unique<ProgramASTNode>();
    const Token firstTok = peek();
    Span lastSp = tokenSpan(firstTok);

    while (peek().type != TokenType::END_OF_FILE) {
        if (errors.size() >= kMaxErrors) {
            break;
        }
        const std::size_t before = cursor;
        auto stmt = parseStatement();
        if (stmt) {
            lastSp = stmt->span;
            program->statements.push_back(std::move(stmt));
        } else {
            synchronize();
            if (cursor == before && peek().type != TokenType::END_OF_FILE) {
                lastSp = tokenSpan(peek());
                advance();
            }
        }
    }

    const Token endTok = peek();
    program->span = program->statements.empty()
        ? Span::merge(tokenSpan(firstTok), tokenSpan(endTok))
        : Span::merge(program->statements.front()->span, lastSp);
    program->statements.insert(
        program->statements.begin(),
        std::make_move_iterator(hoistedClosures_.begin()),
        std::make_move_iterator(hoistedClosures_.end())
    );
    hoistedClosures_.clear();
    return program;
}

std::unique_ptr<ASTNode> Parser::parseStatement() {
    DepthGuard guard(depth);
    if (depth > kMaxDepth) {
        addError(peek().line, "nesting too deep");
        return nullptr;
    }

    switch (peek().type) {
        case TokenType::MODULE:
            return parseModuleDecl();
        case TokenType::IMPORT:
            return parseImportDecl();
        case TokenType::TYPE:
            return parseTypeAlias();
        case TokenType::STRUCT:
            return parseStructDecl();
        case TokenType::UNION:
            return parseUnionDecl();
        case TokenType::ENUM:
            return parseEnumDecl();
        case TokenType::IMPL:
            return parseImplBlock();
 case TokenType::TRAIT:
 return parseTraitDecl();
        case TokenType::EXTERN:
            return parseExternFunction();
        case TokenType::READ:
        case TokenType::EDIT:
        case TokenType::OWN:
        case TokenType::AUTO:
        case TokenType::TASK:
        case TokenType::RAW: {
            const Token firstTok = peek();
            uint8_t flags = 0;
            bool sawAsync = false;
            bool sawUnsafe = false;
            while (cursor < tokens.size()) {
                auto tt = peek().type;
                if (tt == TokenType::READ) { flags |= INTENT_READ; advance(); }
                else if (tt == TokenType::EDIT) { flags |= INTENT_EDIT; advance(); }
                else if (tt == TokenType::OWN) { flags |= INTENT_OWN; advance(); }
                else if (tt == TokenType::AUTO) { flags |= INTENT_AUTO; advance(); }
                else if (tt == TokenType::TASK) { flags |= INTENT_TASK; advance(); }
                else if (tt == TokenType::RAW) { flags |= INTENT_RAW; advance(); }
                else if (tt == TokenType::ASYNC) { sawAsync = true; advance(); }
                else if (tt == TokenType::UNSAFE) { sawUnsafe = true; advance(); }
                else break;
            }
            if (peek().type != TokenType::DO) {
                addError(firstTok.line, "expected 'do' after intent keyword(s)", &firstTok);
                return nullptr;
            }
            auto fn = parseFunction(false, true);
            if (fn) {
                fn->intentFlags = flags;
                if (sawAsync || (flags & INTENT_TASK)) fn->isAsync = true;
                if (sawUnsafe || (flags & INTENT_RAW)) fn->isUnsafe = true;
                fn->span = Span::merge(tokenSpan(firstTok), fn->span);
            }
            return fn;
        }
        case TokenType::ASYNC: {
            const Token kwTok = advance();
            if (peek().type == TokenType::DO) {
                auto fn = parseFunction(false, true);
                if (fn) {
                    fn->isAsync = true;
                    fn->span = Span::merge(tokenSpan(kwTok), fn->span);
                }
                return fn;
            }
            addError(kwTok.line, "expected 'do' after 'async'", &kwTok);
            return nullptr;
        }
        case TokenType::UNSAFE: {
            const Token kwTok = advance();
            if (peek().type == TokenType::EXTERN) {
                auto ext = parseExternFunction();
                if (auto* fn = dynamic_cast<FunctionASTNode*>(ext.get())) {
                    fn->isUnsafe = true;
                    fn->span = Span::merge(tokenSpan(kwTok), fn->span);
                }
                return ext;
            }
            if (peek().type == TokenType::DO) {
                auto fn = parseFunction(false, true);
                if (fn) {
                    fn->isUnsafe = true;
                    fn->span = Span::merge(tokenSpan(kwTok), fn->span);
                }
                return fn;
            }
            consume(TokenType::LBRACE, "expected '{' after 'unsafe'");
            std::vector<std::unique_ptr<ASTNode>> stmts;
            while (cursor < tokens.size() && peek().type != TokenType::RBRACE) {
                auto s = parseStatement();
                if (s) stmts.push_back(std::move(s));
            }
            consume(TokenType::RBRACE, "expected '}' to close unsafe block");
            auto node = std::make_unique<UnsafeBlockASTNode>(std::move(stmts));
            node->span = Span::merge(tokenSpan(kwTok), tokenSpan(previousToken()));
            return node;
        }
        case TokenType::DO:
            return parseFunction(false, true);
        case TokenType::LET:
        case TokenType::MUT: {
            const bool isMut = match(TokenType::MUT);
            if (isMut && peek().type != TokenType::IDENTIFIER) {
                cursor = cursor > 0u ? cursor - 1u : 0u;
                return parseVariableDeclaration(false, false);
            }
            if (!isMut) {
                match(TokenType::LET);
            }
            const bool mutFlag = isMut || match(TokenType::MUT);
            auto decl = std::make_unique<VariableDeclarationASTNode>(
                "",
                TypeSpec{},
                nullptr,
                mutFlag,
                false,
                false
            );
            const Token startTok = cursor > 0u ? tokens[cursor - 1u] : peek();
            if (peek().type == TokenType::IDENTIFIER) {
                decl->name = std::string(lexeme(advance()));
            } else {
                const Token cur = peek();
                addError(cur.line, "expected variable name after declaration keyword", &cur);
            }
            if (match(TokenType::COLON)) {
                decl->typeSpec = parseTypeSpec();
                decl->type = decl->typeSpec.name;
            }
            if (match(TokenType::EQUAL)) {
                decl->value = parseExpression();
            }
            const Span startSp = tokenSpan(startTok);
            consumeExpectedSemicolon("after variable declaration", &startSp);
            decl->span = Span::merge(startSp, tokenSpan(previousToken()));
            return decl;
        }
        case TokenType::CONST:
            return parseVariableDeclaration(true, false);
        case TokenType::STATIC:
            return parseVariableDeclaration(false, true);
        case TokenType::MATCH:
            return parseMatchStatement();
        case TokenType::IF:
            return parseIfStatement();
        case TokenType::WHILE:
            return parseWhile();
        case TokenType::FOR:
            return parseFor();
        case TokenType::LOOP:
            return parseLoop();
        case TokenType::RETURN:
            return parseReturn();
        case TokenType::BREAK:
            return parseBreak();
        case TokenType::CONTINUE:
            return parseContinue();
        case TokenType::PRI:
            return parsePrintStatement();
        case TokenType::IDENTIFIER:
            return parseIdentifierStatement();
        default: {
            const Token startTok = peek();
            auto expr = parseExpression();
            if (expr) {
                const Span startSp = tokenSpan(startTok);
                consumeExpectedSemicolon("after expression", &startSp);
                expr->span = Span::merge(startSp, tokenSpan(previousToken()));
                return expr;
            }
            if (startTok.type != TokenType::END_OF_FILE) {
                addError(startTok.line, "Unknown statement type at: " + clip(lexeme(startTok)), &startTok);
                recoverToStatementEnd();
            }
            return nullptr;
        }
    }
}

std::unique_ptr<ASTNode> Parser::parseModuleDecl() {
    const Token kwTok = advance();
    auto path = parseScopedPath();
    const Span startSp = tokenSpan(kwTok);
    consumeExpectedSemicolon("after module declaration", &startSp);
    auto node = std::make_unique<ModuleDeclASTNode>(std::move(path));
    node->span = Span::merge(startSp, tokenSpan(previousToken()));
    return node;
}

std::unique_ptr<ASTNode> Parser::parseImportDecl() {
    const Token kwTok = advance();
    auto path = parseScopedPath();
    const Span startSp = tokenSpan(kwTok);
    consumeExpectedSemicolon("after import declaration", &startSp);
    auto node = std::make_unique<ImportDeclASTNode>(std::move(path));
    node->span = Span::merge(startSp, tokenSpan(previousToken()));
    return node;
}

std::unique_ptr<ASTNode> Parser::parseTypeAlias() {
    const Token kwTok = advance();
    std::string name;
    if (peek().type == TokenType::IDENTIFIER) {
        name = std::string(lexeme(advance()));
    } else {
        const Token cur = peek();
        addError(cur.line, "expected type alias name after 'type'", &cur);
    }

    auto genParams = parseGenericParams();
    consume(TokenType::EQUAL, "expected '=' in type alias declaration");
    TypeSpec targetType = parseTypeSpec();

    const Span startSp = tokenSpan(kwTok);
    consumeExpectedSemicolon("after type alias declaration", &startSp);
    auto node = std::make_unique<TypeAliasASTNode>(
        std::move(name),
        std::move(targetType),
        std::move(genParams)
    );
    node->span = Span::merge(startSp, tokenSpan(previousToken()));
    return node;
}

std::vector<StructFieldDecl> Parser::parseRecordFields(const char* missingCloseMsg) {
    std::vector<StructFieldDecl> fields;
    if (match(TokenType::LBRACE)) {
        while (peek().type != TokenType::END_OF_FILE && peek().type != TokenType::RBRACE) {
            if (peek().type == TokenType::IDENTIFIER) {
                StructFieldDecl field;
                field.name = std::string(lexeme(advance()));
                consume(TokenType::COLON, "expected ':' after field name");
                field.type = parseTypeSpec();
                fields.push_back(std::move(field));
                if (!match(TokenType::COMMA) && !match(TokenType::SEMICOLON)) {
                    break;
                }
            } else {
                advance();
            }
        }
        consume(TokenType::RBRACE, missingCloseMsg);
    }
    match(TokenType::SEMICOLON);
    return fields;
}

std::unique_ptr<ASTNode> Parser::parseStructDecl() {
    const Token kwTok = advance();
    std::string name;
    if (peek().type == TokenType::IDENTIFIER) {
        name = std::string(lexeme(advance()));
    } else {
        const Token cur = peek();
        addError(cur.line, "expected struct name", &cur);
    }
    auto genParams = parseGenericParams();
    auto fields = parseRecordFields("expected '}' to close struct declaration");
    auto node = std::make_unique<StructDeclASTNode>(std::move(name), std::move(genParams), std::move(fields));
    node->span = Span::merge(tokenSpan(kwTok), tokenSpan(previousToken()));
    return node;
}

std::unique_ptr<ASTNode> Parser::parseUnionDecl() {
    const Token kwTok = advance();
    std::string name;
    if (peek().type == TokenType::IDENTIFIER) {
        name = std::string(lexeme(advance()));
    } else {
        const Token cur = peek();
        addError(cur.line, "expected union name", &cur);
    }
    auto genParams = parseGenericParams();
    auto fields = parseRecordFields("expected '}' to close union declaration");
    auto node = std::make_unique<UnionDeclASTNode>(std::move(name), std::move(genParams), std::move(fields));
    node->span = Span::merge(tokenSpan(kwTok), tokenSpan(previousToken()));
    return node;
}

std::unique_ptr<ASTNode> Parser::parseEnumDecl() {
    const Token kwTok = advance();
    std::string name;
    if (peek().type == TokenType::IDENTIFIER) {
        name = std::string(lexeme(advance()));
    } else {
        const Token cur = peek();
        addError(cur.line, "expected enum name", &cur);
    }
    auto genParams = parseGenericParams();
    std::vector<std::string> variants;
    std::vector<bool> variantHasPayload;
    std::vector<TypeSpec> variantPayloadTypes;
    if (match(TokenType::LBRACE)) {
        while (peek().type != TokenType::END_OF_FILE && peek().type != TokenType::RBRACE) {
            if (peek().type == TokenType::IDENTIFIER) {
                variants.push_back(std::string(lexeme(advance())));
                if (match(TokenType::LPAREN)) {
                    TypeSpec payTy = parseTypeSpec();
                    consume(TokenType::RPAREN, "expected ')' after enum variant payload type");
                    variantHasPayload.push_back(true);
                    variantPayloadTypes.push_back(std::move(payTy));
                } else {
                    variantHasPayload.push_back(false);
                    variantPayloadTypes.emplace_back();
                }
                if (!match(TokenType::COMMA)) {
                    break;
                }
            } else {
                advance();
            }
        }
        consume(TokenType::RBRACE, "expected '}' to close enum declaration");
    }
    match(TokenType::SEMICOLON);
    auto node = std::make_unique<EnumDeclASTNode>(std::move(name), std::move(genParams), std::move(variants));
    node->variantHasPayload = std::move(variantHasPayload);
    node->variantPayloadTypes = std::move(variantPayloadTypes);
    node->span = Span::merge(tokenSpan(kwTok), tokenSpan(previousToken()));
    return node;
}

std::unique_ptr<ASTNode> Parser::parseTraitDecl() {
    const Token kwTok = advance();
    const Token nameTok = consume(TokenType::IDENTIFIER, "expected trait name after 'trait'");
    std::string traitName = nameTok.length > 0 ? std::string(lexeme(nameTok)) : "";
    auto genParams = parseGenericParams();
    std::vector<std::unique_ptr<FunctionASTNode>> methods;
    if (match(TokenType::LBRACE)) {
        while (peek().type != TokenType::END_OF_FILE && peek().type != TokenType::RBRACE) {
            if (peek().type == TokenType::DO) {
                auto fn = parseFunction(true, true);
                if (fn) methods.push_back(std::move(fn));
            } else {
                advance();
            }
        }
        consume(TokenType::RBRACE, "expected '}' to close trait block");
    }
    auto node = std::make_unique<TraitDeclASTNode>(std::move(traitName), std::move(genParams), std::move(methods));
    node->span = Span::merge(tokenSpan(kwTok), tokenSpan(previousToken()));
    return node;
}

std::unique_ptr<ASTNode> Parser::parseImplBlock() {
    const Token kwTok = advance();
    auto genParams = parseGenericParams();
    std::string targetType;
    std::string traitName;
    if (peek().type == TokenType::IDENTIFIER || isPrimitiveTypeToken(peek().type)) {
        std::string first = std::string(lexeme(advance()));
        if (match(TokenType::FOR)) {
            traitName = std::move(first);
            if (peek().type == TokenType::IDENTIFIER || isPrimitiveTypeToken(peek().type)) {
                targetType = std::string(lexeme(advance()));
            } else {
                const Token cur = peek();
                addError(cur.line, "expected target type after 'for' in impl block", &cur);
            }
        } else {
            targetType = std::move(first);
        }
    } else {
        const Token cur = peek();
        addError(cur.line, "expected target type in impl block", &cur);
    }

    std::vector<std::unique_ptr<FunctionASTNode>> methods;
    if (match(TokenType::LBRACE)) {
        while (peek().type != TokenType::END_OF_FILE && peek().type != TokenType::RBRACE) {
            if (peek().type == TokenType::DO) {
                auto fn = parseFunction(true, true);
                if (fn) {
                    methods.push_back(std::move(fn));
                }
            } else {
                advance();
            }
        }
        consume(TokenType::RBRACE, "expected '}' to close impl block");
    }

    auto node = std::make_unique<ImplBlockASTNode>(std::move(targetType), std::move(genParams), std::move(methods));
 node->traitName = std::move(traitName);
    node->span = Span::merge(tokenSpan(kwTok), tokenSpan(previousToken()));
    return node;
}

std::unique_ptr<ASTNode> Parser::parseExternFunction() {
    const Token kwTok = advance();
    if (peek().type == TokenType::STRING_LITERAL) {
        advance();
    }
    auto fn = parseFunction(false, true);
    if (fn) {
        fn->isExtern = true;
        fn->span = Span::merge(tokenSpan(kwTok), fn->span);
    }
    return fn;
}
bool Parser::canStartStructLiteral() const {
    if (peek().type != TokenType::LBRACE) {
        return false;
    }
    const TokenType next1 = peek(1).type;
    if (next1 == TokenType::RBRACE) {
        return true;
    }
    return next1 == TokenType::IDENTIFIER && peek(2).type == TokenType::COLON;
}
std::unique_ptr<ASTNode> Parser::parseArrayLiteral() {
    const Token openBracket = consume(TokenType::LBRACKET, "Expected '[' to start array literal");
    std::vector<std::unique_ptr<ASTNode>> elements;
    while (!match(TokenType::RBRACKET)) {
        const Token cur = peek();
        if (cur.type == TokenType::END_OF_FILE) {
            addError(openBracket.line, "Expected ']' to close array literal", &openBracket);
            break;
        }
        elements.push_back(parseExpression());
        if (!match(TokenType::COMMA)) {
            consume(TokenType::RBRACKET, "Expected ']' or ',' in array literal");
            break;
        }
    }
    auto node = std::make_unique<ArrayLiteralASTNode>(std::move(elements));
    node->span = tokenSpan(openBracket);
    return node;
}

std::unique_ptr<ASTNode> Parser::parseStructLiteral(
    std::string typeName,
    std::vector<TypeSpec> genericArgs,
    const Token& startTok
) {
    const Token openBrace = consume(TokenType::LBRACE, "Expected '{' to start struct literal");
    std::vector<StructLiteralField> fields;

    while (!match(TokenType::RBRACE)) {
        const Token cur = peek();
        if (cur.type == TokenType::END_OF_FILE) {
            addError(openBrace.line, "Expected '}' to close struct literal", &openBrace);
            break;
        }
        const Token fieldTok = consume(TokenType::IDENTIFIER, "Expected field name in struct literal");
        if (fieldTok.length == 0) {
            recoverToStatementEnd();
            break;
        }
        consume(TokenType::COLON, "Expected ':' after field name in struct literal");
        auto valExpr = parseExpression();
        const Span fSpan = valExpr
            ? Span::merge(tokenSpan(fieldTok), valExpr->span)
            : tokenSpan(fieldTok);
        fields.push_back(StructLiteralField{
            std::string(lexeme(fieldTok)),
            std::move(valExpr),
            fSpan
        });
        if (match(TokenType::COMMA)) {
            if (peek().type == TokenType::RBRACE) {
                advance();
                break;
            }
            continue;
        }
        if (peek().type != TokenType::RBRACE) {
            const Token errTok = peek();
            addError(errTok.line, "Expected ',' or '}' in struct literal", &errTok);
            break;
        }
    }

    const Token endTok = previousToken();
    auto node = std::make_unique<StructLiteralASTNode>(
        std::move(typeName),
        std::move(genericArgs),
        std::move(fields)
    );
    node->span = Span::merge(tokenSpan(startTok), tokenSpan(endTok));
    return node;
}

std::unique_ptr<ASTNode> Parser::parseMatchStatement() {
    const Token kwTok = advance();
    auto scrutinee = parseExpression();
    const Token openBrace = peek();
    if (!match(TokenType::LBRACE)) {
        parserDiag.reportMissingToken(openBrace, &kwTok, lexeme(openBrace), lexeme(kwTok), "expected '{' to start match arms");
        if (!speculativeParse && errors.size() < kMaxErrors) {
            errors.push_back("expected '{' to start match arms");
        }
        recoverToStatementEnd();
        return nullptr;
    }

    std::vector<std::unique_ptr<MatchArmASTNode>> arms;
    while (peek().type != TokenType::END_OF_FILE && peek().type != TokenType::RBRACE) {
        const std::size_t armStart = cursor;
        auto pat = parsePattern();
        consume(TokenType::FAT_ARROW, "expected '=>' after match pattern");

        std::unique_ptr<MatchArmASTNode> armNode;
        if (match(TokenType::LBRACE)) {
            Span blkSp;
            auto blkStmts = parseBlock("expected '}' to close match arm block", &blkSp);
            const Span sp = pat ? Span::merge(pat->span, blkSp) : blkSp;
            armNode = std::make_unique<MatchArmASTNode>(std::move(pat), std::move(blkStmts));
            armNode->span = sp;
        } else {
            auto bodyExpr = parseExpression();
            const Span endSp = bodyExpr ? bodyExpr->span : tokenSpan(previousToken());
            const Span sp = pat ? Span::merge(pat->span, endSp) : endSp;
            armNode = std::make_unique<MatchArmASTNode>(std::move(pat), std::move(bodyExpr));
            armNode->span = sp;
        }

        if (armNode) {
            arms.push_back(std::move(armNode));
        }

        if (match(TokenType::COMMA)) {
            continue;
        }
        if (peek().type == TokenType::RBRACE) {
            break;
        }
        if (cursor == armStart && peek().type != TokenType::END_OF_FILE) {
            advance();
        }
    }

    consume(TokenType::RBRACE, "expected '}' to close match statement");
    auto matchNode = std::make_unique<MatchASTNode>(std::move(scrutinee), std::move(arms));
    matchNode->span = Span::merge(tokenSpan(kwTok), tokenSpan(previousToken()));
    return matchNode;
}

std::unique_ptr<ASTNode> Parser::parseIfStatement() {
    DepthGuard guard(depth);
    if (depth > kMaxDepth) {
        addError(peek().line, "nesting too deep");
        return nullptr;
    }

    const Token kwTok = advance();
    consumeOpeningParenthesis();
    auto cond = parseExpression();
    consumeClosingParenthesis("after if condition");

    Span thenSp;
    std::vector<std::unique_ptr<ASTNode>> thenStmts;
    if (match(TokenType::LBRACE)) {
        thenStmts = parseBlock("expected '}' to close if block", &thenSp);
    } else {
        reportMissingBrace(peek(), kwTok, "expected '{' to start if block", thenSp);
    }

    std::vector<std::unique_ptr<ASTNode>> elseStmts;
    Span endSp = thenSp;

    if (match(TokenType::ELSE)) {
        const Token elseTok = previousToken();
        if (peek().type == TokenType::IF) {
            auto elseIf = parseIfStatement();
            if (elseIf) {
                endSp = elseIf->span;
                elseStmts.push_back(std::move(elseIf));
            }
        } else if (match(TokenType::LBRACE)) {
            Span eSp;
            elseStmts = parseBlock("expected '}' to close else block", &eSp);
            endSp = eSp;
        } else {
            reportMissingBrace(peek(), elseTok, "expected '{' to start else block", endSp);
        }
    }

    auto node = std::make_unique<IfASTNode>(std::move(cond), std::move(thenStmts), std::move(elseStmts));
    node->span = Span::merge(tokenSpan(kwTok), endSp);
    return node;
}

std::unique_ptr<ASTNode> Parser::parsePrintStatement() {
    const Token kwTok = advance();
    std::unique_ptr<ASTNode> expr;
    if (match(TokenType::LPAREN)) {
        expr = parseExpression();
        consumeClosingParenthesis("after print argument");
    } else {
        expr = parseExpression();
    }
    const Span startSp = tokenSpan(kwTok);
    consumeExpectedSemicolon("after print statement", &startSp);
    auto node = std::make_unique<PrintASTNode>(std::move(expr));
    node->span = Span::merge(startSp, tokenSpan(previousToken()));
    return node;
}

std::unique_ptr<ASTNode> Parser::parseIdentifierStatement() {
    const std::size_t savedCursor = cursor;
    const uint32_t savedPendingGreater = pendingGreaterCount;
    const std::size_t savedErr = errors.size();
    const std::size_t savedDiag = diagnostics.size();
    const std::size_t savedPDiag = diagnosticSnapshotSize();

    auto expr = parseExpression();
    if (expr) {
        const Span startSp = tokenSpan(tokens[savedCursor]);
        consumeExpectedSemicolon("after expression statement", &startSp);
        expr->span = Span::merge(startSp, tokenSpan(previousToken()));
        return expr;
    }

    rollbackDiagnostics(savedErr, savedDiag, savedPDiag);
    cursor = savedCursor;
    pendingGreaterCount = savedPendingGreater;
    const Token tok = advance();
    addError(tok.line, "unexpected identifier '" + clip(lexeme(tok)) + "'", &tok);
    recoverToStatementEnd();
    return nullptr;
}

std::unique_ptr<FunctionASTNode> Parser::parseFunction(bool isMethod, bool allowForwardDecl) {
    const Token kwTok = advance();
    std::string fnName;
    if (peek().type == TokenType::IDENTIFIER) {
        fnName = std::string(lexeme(advance()));
    } else {
        const Token cur = peek();
        addError(cur.line, "expected function name after 'do'", &cur);
        recoverToStatementEnd();
        return nullptr;
    }

    auto genParams = parseGenericParams();
    consumeOpeningParenthesis();

    std::vector<std::unique_ptr<ParameterASTNode>> params;
    if (peek().type != TokenType::RPAREN) {
        do {
            std::string intentKw;
            {
                std::string _lw = std::string(lexeme(peek()));
                if ((_lw == "read" || _lw == "edit" || _lw == "own" || _lw == "auto" || _lw == "task" || _lw == "raw") &&
                    peek(1).type == TokenType::IDENTIFIER) {
                    intentKw = _lw;
                    advance();
                }
            }
            bool paramMut = match(TokenType::MUT);
            if (peek().type == TokenType::SELF || (peek().type == TokenType::IDENTIFIER && lexeme(peek()) == "self")) {
                const Token selfTok = advance();
                TypeSpec selfSpec("Self");
                selfSpec.isMutable = paramMut;
                auto pNode = std::make_unique<ParameterASTNode>("self", std::move(selfSpec), true, paramMut);
                pNode->span = tokenSpan(selfTok);
                params.push_back(std::move(pNode));
                continue;
            }

            std::string pName;
            Token nameTok = peek();
            if (peek().type == TokenType::IDENTIFIER) {
                nameTok = advance();
                pName = std::string(lexeme(nameTok));
            } else {
                addError(nameTok.line, "expected parameter name", &nameTok);
            }

            TypeSpec pType;
            if (match(TokenType::COLON)) {
                pType = parseTypeSpec();
            }
            if (intentKw == "edit" && pType.pointerDepth == 0) {
                pType.pointerDepth = 1;
                pType.isMutable = true;
                paramMut = true;
            } else if (intentKw == "read" && pType.pointerDepth == 0) {
                pType.pointerDepth = 1;
                pType.isMutable = false;
            }
            auto pNode = std::make_unique<ParameterASTNode>(std::move(pName), std::move(pType), false, paramMut);
            pNode->span = Span::merge(tokenSpan(nameTok), tokenSpan(previousToken()));
            params.push_back(std::move(pNode));
        } while (match(TokenType::COMMA));
    }

    consumeClosingParenthesis("after function parameters");

    TypeSpec retSpec("void");
    if (match(TokenType::ARROW)) {
        retSpec = parseTypeSpec();
    }

    std::vector<std::unique_ptr<ASTNode>> bodyStmts;
    Span endSp = tokenSpan(previousToken());

    if (match(TokenType::LBRACE)) {
        bodyStmts = parseBlock("expected '}' to close function body", &endSp);
    } else if (allowForwardDecl) {
        consumeExpectedSemicolon("after function declaration");
        endSp = tokenSpan(previousToken());
    } else {
        reportMissingBrace(peek(), kwTok, "expected '{' to start function body", endSp);
    }

    auto fn = std::make_unique<FunctionASTNode>(
        std::move(fnName),
        std::move(retSpec),
        std::move(params),
        std::move(bodyStmts),
        std::move(genParams),
        false,
        isMethod
    );
    fn->traitBounds = std::move(lastTraitBounds);
 fn->span = Span::merge(tokenSpan(kwTok), endSp);
    return fn;
}

std::unique_ptr<ASTNode> Parser::parseVariableDeclaration(bool isConst, bool isStatic) {
    const Token kwTok = advance();
    const bool isMut = match(TokenType::MUT);

    std::string varName;
    if (peek().type == TokenType::IDENTIFIER) {
        varName = std::string(lexeme(advance()));
    } else {
        const Token cur = peek();
        addError(cur.line, "expected identifier in variable declaration", &cur);
    }

    TypeSpec tSpec;
    if (match(TokenType::COLON)) {
        tSpec = parseTypeSpec();
    }

    std::unique_ptr<ASTNode> initVal;
    if (match(TokenType::EQUAL)) {
        initVal = parseExpression();
    }

    const Span startSp = tokenSpan(kwTok);
    consumeExpectedSemicolon("after variable declaration", &startSp);
    auto node = std::make_unique<VariableDeclarationASTNode>(
        std::move(varName),
        std::move(tSpec),
        std::move(initVal),
        isMut,
        isConst,
        isStatic
    );
    node->span = Span::merge(startSp, tokenSpan(previousToken()));
    return node;
}

std::unique_ptr<ASTNode> Parser::parseReturn() {
    const Token kwTok = advance();
    std::unique_ptr<ASTNode> val;
    if (peek().type != TokenType::SEMICOLON &&
        peek().type != TokenType::END_OF_FILE &&
        peek().type != TokenType::RBRACE) {
        val = parseExpression();
    }
    const Span startSp = tokenSpan(kwTok);
    consumeExpectedSemicolon("after return statement", &startSp);
    auto node = std::make_unique<ReturnASTNode>(std::move(val));
    node->span = Span::merge(startSp, tokenSpan(previousToken()));
    return node;
}

std::unique_ptr<ASTNode> Parser::parseWhile() {
    const Token kwTok = advance();
    consumeOpeningParenthesis();
    auto cond = parseExpression();
    consumeClosingParenthesis("after while condition");
    Span blkSp;
    std::vector<std::unique_ptr<ASTNode>> stmts;
    if (match(TokenType::LBRACE)) {
        stmts = parseBlock("expected '}' to close while loop body", &blkSp);
    } else {
        reportMissingBrace(peek(), kwTok, "expected '{' to start while loop body", blkSp);
    }
    auto node = std::make_unique<WhileASTNode>(std::move(cond), std::move(stmts));
    node->span = Span::merge(tokenSpan(kwTok), blkSp);
    return node;
}

std::unique_ptr<ASTNode> Parser::parseFor() {
    const Token kwTok = advance();
    consumeOpeningParenthesis();

    std::unique_ptr<ASTNode> initNode;
    if (peek().type != TokenType::SEMICOLON) {
        if (peek().type == TokenType::LET || peek().type == TokenType::MUT) {
            initNode = parseVariableDeclaration(false, false);
        } else {
            initNode = parseExpression();
            consumeExpectedSemicolon("after for loop initializer");
        }
    } else {
        match(TokenType::SEMICOLON);
    }

    std::unique_ptr<ASTNode> condNode;
    if (peek().type != TokenType::SEMICOLON) {
        condNode = parseExpression();
    }
    consumeExpectedSemicolon("after for loop condition");

    std::unique_ptr<ASTNode> updNode;
    if (peek().type != TokenType::RPAREN) {
        updNode = parseExpression();
    }
    consumeClosingParenthesis("after for loop clauses");

    Span blkSp;
    std::vector<std::unique_ptr<ASTNode>> stmts;
    if (match(TokenType::LBRACE)) {
        stmts = parseBlock("expected '}' to close for loop body", &blkSp);
    } else {
        reportMissingBrace(peek(), kwTok, "expected '{' to start for loop body", blkSp);
    }
    auto node = std::make_unique<ForASTNode>(
        std::move(initNode),
        std::move(condNode),
        std::move(updNode),
        std::move(stmts)
    );
    node->span = Span::merge(tokenSpan(kwTok), blkSp);
    return node;
}

std::unique_ptr<ASTNode> Parser::parseLoop() {
    const Token kwTok = advance();
    Span blkSp;
    std::vector<std::unique_ptr<ASTNode>> stmts;
    if (match(TokenType::LBRACE)) {
        stmts = parseBlock("expected '}' to close loop body", &blkSp);
    } else {
        reportMissingBrace(peek(), kwTok, "expected '{' to start loop body", blkSp);
    }
    auto node = std::make_unique<LoopASTNode>(std::move(stmts));
    node->span = Span::merge(tokenSpan(kwTok), blkSp);
    return node;
}

std::unique_ptr<ASTNode> Parser::parseBreak() {
    const Token kwTok = advance();
    const Span startSp = tokenSpan(kwTok);
    consumeExpectedSemicolon("after break statement", &startSp);
    auto node = std::make_unique<BreakASTNode>();
    node->span = Span::merge(startSp, tokenSpan(previousToken()));
    return node;
}

std::unique_ptr<ASTNode> Parser::parseContinue() {
    const Token kwTok = advance();
    const Span startSp = tokenSpan(kwTok);
    consumeExpectedSemicolon("after continue statement", &startSp);
    auto node = std::make_unique<ContinueASTNode>();
    node->span = Span::merge(startSp, tokenSpan(previousToken()));
    return node;
}

} // namespace stobx
