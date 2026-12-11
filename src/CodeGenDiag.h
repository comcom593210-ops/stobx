#ifndef STOBX_CODEGEN_DIAG_H
#define STOBX_CODEGEN_DIAG_H

#include <cstddef>
#include <cstdint>
#include <functional>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

namespace stobx {

enum class CodeGenSeverity {
    Error,
    Warning,
    Note,
    Help
};

struct FixItHint {
    std::string filePath;
    uint32_t line = 1;
    uint32_t column = 1;
    uint32_t length = 0; // Measured in Unicode codepoints
    std::string replacement;
    std::string description;
    bool safeAutoApply = false;
};

struct CodeGenSecondaryLabel {
    std::string filePath;
    uint32_t line = 1;
    uint32_t column = 1;
    uint32_t length = 1;
    std::string message;
};

struct TraceStep {
    std::string stage;
    std::string detail;
    std::string filePath;
    uint32_t line = 0;
    uint32_t column = 0;
};

struct CodeGenDiagnostic {
    std::string code;
    std::string stage = "codegen";
    std::string message;
    std::string filePath;
    uint32_t line = 1;
    uint32_t column = 1;
    uint32_t length = 1;
    CodeGenSeverity severity = CodeGenSeverity::Error;
    std::string suggestion;
    std::string note;
    std::string help;
    std::string sourceLine;
    std::string sourceText;
    std::string rootCauseSymbol;
    std::string fromPoisonType;
    std::string counterexample;
    std::vector<FixItHint> fixIts;
    std::vector<CodeGenSecondaryLabel> secondaryLabels;
    std::vector<TraceStep> trace;
};

struct FixItVerifyResult {
    bool applied = false;
    bool reducedDiagnosticCount = false;
    bool introducedNewErrors = false;
    std::size_t beforeErrors = 0;
    std::size_t afterErrors = 0;
    std::string patchedSource;
    std::string summary;
};

class CodeGenDiag {
public:
    using DiagnosticRevalidator = std::function<std::vector<CodeGenDiagnostic>(const std::string& sourceText)>;

    static std::string severityLabel(CodeGenSeverity sev);
    static std::string severityColor(CodeGenSeverity sev);
    static std::string explainCode(const std::string& code);
    static std::string docUrlForCode(const std::string& code);

    static std::size_t utf8CodepointCount(const std::string& s);
    static std::size_t utf8CodepointToByteOffset(const std::string& s, std::size_t cpIndex);
    static std::string sanitizeUtf8ForDisplay(const std::string& s);

    static std::string extractLineFromSource(const std::string& sourceText, uint32_t targetLine);
    static void populateContextLines(CodeGenDiagnostic& diag, const std::string& sourceText = {});
    static void finalizeDefaults(CodeGenDiagnostic& diag, const std::string& sourceText = {});

    static CodeGenDiagnostic makeStageDiagnostic(
        const std::string& code,
        const std::string& stage,
        const std::string& message,
        const std::string& filePath,
        uint32_t line,
        uint32_t column,
        uint32_t length = 1,
        CodeGenSeverity severity = CodeGenSeverity::Error,
        const std::string& suggestion = {},
        const std::string& note = {},
        const std::string& help = {},
        const std::string& sourceText = {}
    );

    static CodeGenDiagnostic makeUndefinedVariable(
        const std::string& filePath,
        const std::string& name,
        const std::vector<std::string>& candidates,
        uint32_t line = 1,
        uint32_t column = 1,
        const std::string& sourceText = {},
        bool allowAutoFixIt = false
    );

    static CodeGenDiagnostic makeUndefinedFunction(
        const std::string& filePath,
        const std::string& name,
        const std::vector<std::string>& candidates,
        uint32_t line = 1,
        uint32_t column = 1,
        const std::string& sourceText = {},
        bool allowAutoFixIt = false
    );

    static CodeGenDiagnostic makeTypeMismatch(
        const std::string& filePath,
        const std::string& expected,
        const std::string& actual,
        uint32_t line = 1,
        uint32_t column = 1,
        const std::string& sourceText = {},
        uint32_t length = 1,
        const std::string& note = {}
    );

    static CodeGenDiagnostic makeArgumentCountMismatch(
        const std::string& filePath,
        const std::string& fnName,
        std::size_t expected,
        std::size_t actual,
        bool isVariadic = false,
        uint32_t line = 1,
        uint32_t column = 1,
        const std::string& sourceText = {},
        uint32_t length = 1
    );

    static CodeGenDiagnostic makeAssignToConst(
        const std::string& filePath,
        const std::string& name,
        uint32_t line = 1,
        uint32_t column = 1,
        uint32_t length = 1,
        const std::string& sourceText = {},
        bool hasLetKeyword = false
    );

    static CodeGenDiagnostic makeInvalidFieldAccess(
        const std::string& filePath,
        const std::string& structName,
        const std::string& fieldName,
        const std::vector<std::string>& availableFields,
        uint32_t line = 1,
        uint32_t column = 1,
        const std::string& sourceText = {},
        uint32_t length = 1
    );

    static CodeGenDiagnostic makeUnsupportedOperator(
        const std::string& filePath,
        const std::string& op,
        const std::string& lhsType,
        const std::string& rhsType = {},
        uint32_t line = 1,
        uint32_t column = 1,
        const std::string& exprText = {},
        const std::string& sourceText = {},
        uint32_t length = 1
    );

    static CodeGenDiagnostic makeDivisionByZero(
        const std::string& filePath,
        uint32_t line = 1,
        uint32_t column = 1,
        const std::string& sourceText = {},
        uint32_t length = 1
    );

    static CodeGenDiagnostic makeNonExhaustiveMatch(
        const std::string& filePath,
        const std::string& scrutineeType,
        const std::string& missingCase = {},
        uint32_t line = 1,
        uint32_t column = 1,
        const std::string& sourceText = {},
        uint32_t length = 1
    );

    static CodeGenDiagnostic makeCyclicAlias(
        const std::string& filePath,
        const std::string& aliasName,
        uint32_t line = 1,
        uint32_t column = 1,
        const std::string& sourceText = {},
        uint32_t length = 1
    );

    static CodeGenDiagnostic makeBadMainSignature(
        const std::string& filePath,
        const std::string& reason,
        uint32_t line = 1,
        uint32_t column = 1,
        const std::string& sourceText = {},
        uint32_t length = 1
    );

    static std::string format(
        const CodeGenDiagnostic& diag,
        bool useColor = false,
        bool showExplanations = false,
        const std::string& sourceText = {}
    );

    static std::string formatAll(
        const std::vector<CodeGenDiagnostic>& diags,
        bool useColor = false,
        bool showExplanations = false,
        const std::string& sourceText = {},
        std::size_t maxErrorsShown = 100
    );

    static std::string toJson(const CodeGenDiagnostic& diag);
    static std::string toJson(const std::vector<CodeGenDiagnostic>& diags);

    static bool applyFixItToSource(
        const std::string& source,
        const FixItHint& hint,
        std::string& outPatched,
        std::string* outError = nullptr
    );

    static FixItVerifyResult verifyFixItWithDiagnostics(
        const std::string& source,
        const FixItHint& hint,
        const std::vector<CodeGenDiagnostic>& currentDiagnostics,
        const DiagnosticRevalidator& revalidator
    );

    static std::vector<FixItVerifyResult> verifyAllFixItsWithDiagnostics(
        const std::string& source,
        const std::vector<CodeGenDiagnostic>& diagnostics,
        const DiagnosticRevalidator& revalidator,
        std::size_t maxFixItsToCheck = 32
    );

private:
    static std::size_t boundedEditDistance(const std::string& a, const std::string& b, std::size_t maxDist = 4);
    static std::string findClosestMatch(const std::string& target, const std::vector<std::string>& candidates);
    static std::string jsonEscape(const std::string& s);
    static std::string rewriteOperator(const std::string& exprText, const std::string& op);
    static std::string suggestStobxOperator(const std::string& op);
    static std::size_t countErrors(const std::vector<CodeGenDiagnostic>& diags);
};

} // namespace stobx

#endif
