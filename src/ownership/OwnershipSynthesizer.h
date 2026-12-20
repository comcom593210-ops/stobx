#pragma once
#include "../Parser.h"
#include <cstdint>
#include <string>
#include <unordered_map>
#include <vector>
namespace stobx::ownership {
enum class ParamMode : uint8_t { Read, Edit, Own };
struct ParamContract {
    std::string name, typeName;
    ParamMode mode = ParamMode::Read;
    bool returned = false, moved = false, mutated = false;
    uint32_t firstMutLine = 0, firstMoveLine = 0;
};
struct FunctionContract {
    std::string name;
    uint8_t intentFlags = 0;
    std::vector<ParamContract> params;
    bool returnsOwnedLocal = false, returnsParamRef = false, hasExternOrRaw = false, hasAwait = false;
    std::string returnLifetimeSource;
};
struct SynthesizerOptions { bool explain = false, strictIntent = false, autoFix = false; };
class OwnershipSynthesizer {
public:
    explicit OwnershipSynthesizer(SynthesizerOptions opts = {});
    void synthesize(ProgramASTNode* program, const std::string& filePath, const std::string& sourceCode);
    bool hasErrors() const { return hasErrors_; }
    const std::unordered_map<std::string, FunctionContract>& contracts() const { return contracts_; }
    void saveContracts(const std::string& path) const;
private:
    SynthesizerOptions opts_;
    std::string filePath_, sourceCode_;
    bool hasErrors_ = false;
    std::unordered_map<std::string, FunctionContract> contracts_;
    std::unordered_map<std::string, FunctionASTNode*> fnMap_;
    std::vector<FunctionASTNode*> topologicalOrder(const std::vector<FunctionASTNode*>& fns) const;
    void analyzeFunction(FunctionASTNode* fn);
    void collectCalls(ASTNode* node, std::vector<std::string>& out) const;
    void analyzeStmt(ASTNode* node, FunctionContract& fc, std::unordered_map<std::string, ParamContract*>& pm, const std::unordered_map<std::string, bool>& locals);
    void analyzeExpr(ASTNode* node, FunctionContract& fc, std::unordered_map<std::string, ParamContract*>& pm, bool isWrite);
    void emitIntentError(const std::string& code, const std::string& msg, uint32_t line, uint32_t col, const std::string& before, const std::string& after, const std::string& note);
    void printExplainReport() const;
    void applyAutoFixes();
    struct FixEdit { std::string before, after; };
    std::vector<FixEdit> pendingFixes_;
};
} // namespace stobx::ownership
