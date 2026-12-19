#pragma once

#include "BorrowChecker.h"
#include "MoveTracker.h"
#include "OwnershipDiagnostics.h"
#include "OwnershipTypes.h"
#include "Parser.h"

#include <string>
#include <unordered_map>
#include <vector>

namespace stobx::ownership {

class OwnershipChecker {
public:
    bool analyze(ProgramASTNode* root,
                 const std::string& filePath,
                 const std::string& sourceText);

    bool hasErrors() const { return diag_.hasErrors(); }
    bool hasWarnings() const { return diag_.hasWarnings(); }
    size_t errorCount() const { return diag_.errorCount(); }

    std::vector<std::string> getFormattedDiagnostics() const {
        return diag_.formatAll();
    }

    const TypeOwnershipRegistry& registry() const { return registry_; }

private:
    void collectDeclarations(ProgramASTNode* root);
    void collectTypeDecl(ASTNode* node);
    void collectFunctionSig(FunctionASTNode* fn);

    void checkFunction(FunctionASTNode* fn);
    void collectLastUses(ASTNode* node);
    void expireNLL(const Span& span);
    void checkStatement(ASTNode* node);
    void checkBlock(const std::vector<std::unique_ptr<ASTNode>>& stmts, bool createScope = true);

    void checkExprRead(ASTNode* node);
    void checkExprConsume(ASTNode* node, const std::string& reason);
    uint64_t checkBorrowExpr(UnaryASTNode* unNode, const std::string& holderVar);

    bool extractPlace(ASTNode* node, Place& outPlace) const;
    std::string inferTypeName(ASTNode* expr) const;
    OwnershipTrait classifyTypeSpec(const TypeSpec& ts) const;
    std::string formatTypeSpecName(const TypeSpec& ts) const;

    void validatePlaceRead(const Place& place, const Span& span);
    void validateAndMarkFree(ASTNode* receiver, const Span& span);
    void checkLoopMove(const Place& place, const TrackedBinding* binding, const Span& span);

    struct FnParamInfo {
        std::string name;
        std::string typeName;
 std::string lifetime;
 OwnershipTrait trait = OwnershipTrait::Copy;
 bool isSelf = false;
 bool isPointer = false;
    };

    struct FnSigInfo {
 std::string name;
 std::string returnLifetime;
 bool returnIsRef = false;
 std::vector<FnParamInfo> params;
 };

    TypeOwnershipRegistry registry_;
    OwnershipDiagnostics diag_;
    MoveTracker tracker_;
    BorrowChecker borrowChecker_;
    std::unordered_map<std::string, FnSigInfo> fnSigs_;
    std::string currentModulePrefix_;
    bool currentInLoop_ = false;
 int unsafeDepth_ = 0;
 bool currentInAsync_ = false;
 std::unordered_map<std::string, bool> externFns_;
    std::unordered_map<std::string, uint32_t> lastUseLine_;
 std::string currentFnReturnLifetime_;
 std::unordered_map<std::string, std::string> currentParamLifetimes_;
 struct ReturnedBorrow { std::string targetVar; int targetScopeDepth = 0; uint32_t borrowLine = 0; std::string fnName; };
 std::unordered_map<std::string, ReturnedBorrow> holderBorrowedFrom_;
    std::unordered_map<std::string, int> varPointerDepth_;
    std::unordered_map<std::string, std::vector<std::string>> traitMethods_;
    std::unordered_map<std::string, std::unordered_set<std::string>> traitImpls_;
    std::unordered_map<std::string, std::vector<std::pair<size_t, std::string>>> fnParamTraitBounds_;
};

} // namespace stobx::ownership
