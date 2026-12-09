#ifndef CODEGENDIAG_H
#define CODEGENDIAG_H

#include <cstddef>
#include <cstdint>
#include <functional>
#include <string>
#include <string_view>
#include <vector>

namespace stobx {

enum class CodeGenSeverity {
    Error,
    Warning,
    Note
};

enum class FixApplicability {
    Safe,
    MaybeIncorrect,
    HasPlaceholders
};

enum class HabitDomain {
    Type,
    Value,
    Function
};

using ReanalyzeFn = std::function<std::size_t(const std::string& patchedSource)>;
using DiagnoseFn = std::function<std::vector<struct CodeGenDiagnostic>(const std::string& patchedSource)>;

struct DiagSecondaryLabel {
    std::string filePath;
    uint32_t line = 1;
    uint32_t column = 1;
    uint32_t length = 1;
    std::string label;
};

struct DiagFixIt {
    std::string filePath;
    uint32_t line = 1;
    uint32_t column = 1;
    uint32_t length = 1;
    std::string replacement;
    FixApplicability applicability = FixApplicability::Safe;
    bool verified = false;
    bool hasImpactMeasured = false;
    std::size_t errorsBefore = 0;
    std::size_t errorsAfter = 0;
};

struct DryRunResult {
    bool applied = false;
    std::string patchedSource;
    std::size_t errorsBefore = 0;
    std::size_t errorsAfter = 0;
    std::size_t introducedErrors = 0;
    std::size_t resolvedErrors = 0;
};

struct CodeGenDiagnostic {
    std::string code;
    std::string message;
    std::string filePath;
    uint32_t line = 1;
    uint32_t column = 1;
    uint32_t length = 1;
    CodeGenSeverity severity = CodeGenSeverity::Error;

    std::string sourceLine;
    std::string prevLine;
    std::string nextLine;

    std::string suggestion;
    std::string previewBefore;
    std::string previewAfter;
    std::string trace;
    std::string note;
    std::string help;
    std::string whyChain;
    std::string counterexample;

    std::string rootCauseSymbol;
    bool fromPoisonType = false;

    std::vector<DiagSecondaryLabel> secondaryLabels;
    std::vector<DiagFixIt> fixIts;
};

class CodeGenDiag {
public:
    static std::string errorUrl(std::string_view code);
    static std::string explainCode(std::string_view code);

    static const std::vector<std::string>& builtinKeywords() noexcept;
    static const std::vector<std::string>& builtinPrimitiveTypes() noexcept;
    static const std::vector<std::string>& builtinValueKeywords() noexcept;

    static bool isPoisonType(std::string_view typeName) noexcept;
    static std::size_t utf8Length(std::string_view text) noexcept;
    static std::string suggestStobxOperator(std::string_view op) noexcept;
    static std::string rewriteOperator(std::string_view op, std::string_view exprText);
    static std::string suggestCrossLanguageHabit(std::string_view tokenOrExpr, HabitDomain domain) noexcept;
    static std::string formatTypeDiff(std::string_view expectedType, std::string_view actualType);

    static std::string traceConstantZeroDivisor(std::string_view exprText);
    static std::string traceLiteralRangeAndType(std::string_view rawLiteral, std::string_view targetType = {});

    static DryRunResult dryRunPatch(
        std::string_view source,
        const DiagFixIt& fixIt,
        const DiagnoseFn& diagnose
    );

    static void verifyFixIts(
        std::string_view sourcePath,
        std::string_view source,
        std::vector<CodeGenDiagnostic>& diags,
        const ReanalyzeFn& reanalyze
    );

    static void verifyFixItsWithDiagnostics(
        std::string_view sourcePath,
        std::string_view source,
        std::vector<CodeGenDiagnostic>& diags,
        const DiagnoseFn& diagnose
    );

    static CodeGenDiagnostic makeUndefinedVariable(
        std::string_view filePath,
        std::string_view varName,
        const std::vector<std::string>& candidates = {},
        uint32_t line = 1,
        uint32_t column = 1,
        std::string_view sourceOrLine = {}
    );

    static CodeGenDiagnostic makeAssignToConst(
        std::string_view filePath,
        std::string_view varName,
        uint32_t line = 1,
        uint32_t column = 1,
        std::string_view sourceOrLine = {},
        uint32_t declLine = 0,
        uint32_t declColumn = 0,
        uint32_t declLength = 0
    );

    static CodeGenDiagnostic makeUndefinedFunction(
        std::string_view filePath,
        std::string_view fnName,
        const std::vector<std::string>& candidates = {},
        uint32_t line = 1,
        uint32_t column = 1,
        std::string_view sourceOrLine = {}
    );

    static CodeGenDiagnostic makeArgCountMismatch(
        std::string_view filePath,
        std::string_view fnName,
        std::size_t expected,
        std::size_t got,
        uint32_t line = 1,
        uint32_t column = 1,
        std::string_view sourceOrLine = {},
        uint32_t fnDeclLine = 0,
        uint32_t fnDeclColumn = 0
    );

    // Note: `column` should point to the start of `exprText` (not the operator or cast target).
    static CodeGenDiagnostic makeIncompatibleCast(
        std::string_view filePath,
        std::string_view fromType,
        std::string_view toType,
        std::string_view exprText = {},
        uint32_t line = 1,
        uint32_t column = 1,
        std::string_view sourceOrLine = {}
    );

    static CodeGenDiagnostic makeUnknownType(
        std::string_view filePath,
        std::string_view typeName,
        const std::vector<std::string>& candidates = {},
        uint32_t line = 1,
        uint32_t column = 1,
        std::string_view sourceOrLine = {}
    );

    static CodeGenDiagnostic makeInvalidFieldAccess(
        std::string_view filePath,
        std::string_view structName,
        std::string_view fieldName,
        const std::vector<std::string>& availableFields = {},
        uint32_t line = 1,
        uint32_t column = 1,
        std::string_view sourceOrLine = {}
    );

    static CodeGenDiagnostic makeLoopControlOutsideLoop(
        std::string_view filePath,
        std::string_view keyword,
        uint32_t line = 1,
        uint32_t column = 1,
        std::string_view sourceOrLine = {}
    );

    static CodeGenDiagnostic makeMissingReturnPaths(
        std::string_view filePath,
        std::string_view fnName,
        std::string_view returnType,
        uint32_t line = 1,
        uint32_t column = 1,
        std::string_view sourceOrLine = {},
        std::string_view cfgCounterexample = {}
    );

    // Note: `column` should point to the start of `condText` (not the enclosing keyword).
    static CodeGenDiagnostic makeNonBoolCondition(
        std::string_view filePath,
        std::string_view constructName,
        std::string_view actualType,
        std::string_view condText = {},
        uint32_t line = 1,
        uint32_t column = 1,
        std::string_view sourceOrLine = {}
    );

    static CodeGenDiagnostic makeInvalidLiteral(
        std::string_view filePath,
        std::string_view literalKindLabel,
        std::string_view rawLiteral,
        uint32_t line = 1,
        uint32_t column = 1,
        std::string_view sourceOrLine = {},
        std::string_view targetType = {}
    );

    // Note: `column` should point to the start of `exprText` (not the operator).
    static CodeGenDiagnostic makeUnsupportedOperator(
        std::string_view filePath,
        std::string_view op,
        std::string_view contextType,
        std::string_view exprText = {},
        uint32_t line = 1,
        uint32_t column = 1,
        std::string_view sourceOrLine = {}
    );

    static CodeGenDiagnostic makeDuplicateSymbol(
        std::string_view filePath,
        std::string_view symbolKind,
        std::string_view symbolName,
        uint32_t line = 1,
        uint32_t column = 1,
        std::string_view sourceOrLine = {},
        uint32_t firstDeclLine = 0,
        uint32_t firstDeclColumn = 0
    );

    static CodeGenDiagnostic makeDivideByZero(
        std::string_view filePath,
        std::string_view op,
        std::string_view exprText = {},
        uint32_t line = 1,
        uint32_t column = 1,
        std::string_view sourceOrLine = {},
        std::string_view divisorWitness = {}
    );

    static std::string format(const CodeGenDiagnostic& diag, bool useColor = false);
    static std::string formatAll(
        const std::vector<CodeGenDiagnostic>& diags,
        bool useColor = false,
        bool includePoisonDiagnostics = false
    );
    static std::string toJson(const std::vector<CodeGenDiagnostic>& diags);

private:
    static std::size_t editDistance(std::string_view a, std::string_view b);
    static std::string findClosestMatch(std::string_view target, const std::vector<std::string>& candidates);
    static std::vector<std::string> mergeWithPool(
        const std::vector<std::string>& primary,
        const std::vector<std::string>& fallbackPool
    );
    static std::string extractLineFromSource(std::string_view source, uint32_t targetLine);
    static std::string expandTabs(std::string_view lineText, std::size_t tabWidth = 4);
    static void populateContextLines(CodeGenDiagnostic& d, std::string_view sourceOrLine);
    static std::size_t displayColumnIndex(std::string_view lineText, uint32_t column1Based, std::size_t tabWidth = 4);
    static bool applyFixItToSource(std::string_view source, const DiagFixIt& fixIt, std::string& outPatched);
    static std::string escapeInlinePreview(std::string_view text);
    static const char* severityLabel(CodeGenSeverity sev) noexcept;
    static const char* applicabilityLabel(FixApplicability app) noexcept;
    static void finalizeDefaults(CodeGenDiagnostic& d);
};

} // namespace stobx

#endif
