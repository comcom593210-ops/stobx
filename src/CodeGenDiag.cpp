#include "CodeGenDiag.h"

#include <algorithm>
#include <cctype>
#include <iomanip>
#include <limits>
#include <sstream>

namespace stobx {

namespace {

constexpr std::size_t kMaxCaretWidth = 256;
constexpr std::size_t kMaxCandidateScan = 256;
constexpr std::size_t kMaxIdentifierScanLen = 64;

std::vector<std::size_t> buildLineOffsets(const std::string& text) {
    std::vector<std::size_t> offsets;
    offsets.push_back(0);
    for (std::size_t i = 0; i < text.size(); ++i) {
        if (text[i] == '\n') {
            offsets.push_back(i + 1);
        }
    }
    return offsets;
}

std::string trimLineEndings(const std::string& raw) {
    std::string s = raw;
    while (!s.empty() && (s.back() == '\r' || s.back() == '\n')) {
        s.pop_back();
    }
    return s;
}

bool isValidUtf8Seq(const std::string& s, std::size_t i, std::size_t& outLen) {
    const unsigned char c0 = static_cast<unsigned char>(s[i]);
    if (c0 < 0x80) {
        outLen = 1;
        return true;
    }
    if (c0 >= 0xC2 && c0 <= 0xDF) {
        if (i + 1 < s.size()) {
            const unsigned char c1 = static_cast<unsigned char>(s[i + 1]);
            if ((c1 & 0xC0) == 0x80) {
                outLen = 2;
                return true;
            }
        }
        return false;
    }
    if (c0 >= 0xE0 && c0 <= 0xEF) {
        if (i + 2 < s.size()) {
            const unsigned char c1 = static_cast<unsigned char>(s[i + 1]);
            const unsigned char c2 = static_cast<unsigned char>(s[i + 2]);
            if ((c1 & 0xC0) == 0x80 && (c2 & 0xC0) == 0x80) {
                if (c0 == 0xE0 && c1 < 0xA0) return false;
                if (c0 == 0xED && c1 >= 0xA0) return false;
                outLen = 3;
                return true;
            }
        }
        return false;
    }
    if (c0 >= 0xF0 && c0 <= 0xF4) {
        if (i + 3 < s.size()) {
            const unsigned char c1 = static_cast<unsigned char>(s[i + 1]);
            const unsigned char c2 = static_cast<unsigned char>(s[i + 2]);
            const unsigned char c3 = static_cast<unsigned char>(s[i + 3]);
            if ((c1 & 0xC0) == 0x80 && (c2 & 0xC0) == 0x80 && (c3 & 0xC0) == 0x80) {
                if (c0 == 0xF0 && c1 < 0x90) return false;
                if (c0 == 0xF4 && c1 > 0x8F) return false;
                outLen = 4;
                return true;
            }
        }
        return false;
    }
    return false;
}

} // namespace

std::string CodeGenDiag::severityLabel(CodeGenSeverity sev) {
    switch (sev) {
        case CodeGenSeverity::Error: return "error";
        case CodeGenSeverity::Warning: return "warning";
        case CodeGenSeverity::Note: return "note";
        case CodeGenSeverity::Help: return "help";
    }
    return "error";
}

std::string CodeGenDiag::severityColor(CodeGenSeverity sev) {
    switch (sev) {
        case CodeGenSeverity::Error: return "\033[1;31m";
        case CodeGenSeverity::Warning: return "\033[1;33m";
        case CodeGenSeverity::Note: return "\033[1;36m";
        case CodeGenSeverity::Help: return "\033[1;32m";
    }
    return "\033[0m";
}

std::string CodeGenDiag::explainCode(const std::string& code) {
    static const std::unordered_map<std::string, std::string> kExplanations = {
        {"C000", "Internal compiler or LLVM IR verification error."},
        {"C001", "Undefined or out-of-scope variable/identifier referenced."},
        {"C002", "Assignment attempted to an immutable or constant binding."},
        {"C003", "Undefined function or method name."},
        {"C004", "Function call argument count or type mismatch."},
        {"C005", "Type mismatch between expected and actual expression types."},
        {"C006", "Unknown or unresolved type name or alias."},
        {"C007", "Invalid struct/union field access or unknown field name."},
        {"C008", "Loop control statement ('break'/'continue') used outside a loop."},
        {"C009", "Function may reach end without returning a value."},
        {"C010", "Invalid pointer dereference or address-of operation."},
        {"C011", "Array indexing error or out-of-bounds constant index."},
        {"C012", "Unsupported or invalid operator for the given operand types."},
        {"C013", "Duplicate declaration in the same lexical scope."},
        {"C014", "Division or remainder by zero."},
        {"C015", "Match expression is not exhaustive."},
        {"C016", "Cyclic type alias definition detected."},
        {"C017", "Invalid signature for 'main' entry function."}
    };
    const auto it = kExplanations.find(code);
    return (it != kExplanations.end()) ? it->second : "Compiler diagnostic.";
}

std::string CodeGenDiag::docUrlForCode(const std::string& code) {
    return "https://stobx-lang.org/docs/diagnostics#" + code;
}

std::size_t CodeGenDiag::utf8CodepointCount(const std::string& s) {
    std::size_t count = 0;
    for (std::size_t i = 0; i < s.size();) {
        std::size_t step = 1;
        if (!isValidUtf8Seq(s, i, step)) {
            step = 1;
        }
        i += step;
        ++count;
    }
    return count;
}

std::size_t CodeGenDiag::utf8CodepointToByteOffset(const std::string& s, std::size_t cpIndex) {
    std::size_t curCp = 0;
    std::size_t i = 0;
    while (i < s.size() && curCp < cpIndex) {
        std::size_t step = 1;
        if (!isValidUtf8Seq(s, i, step)) {
            step = 1;
        }
        i += step;
        ++curCp;
    }
    return i;
}

std::string CodeGenDiag::sanitizeUtf8ForDisplay(const std::string& s) {
    std::string out;
    out.reserve(s.size());
    for (std::size_t i = 0; i < s.size();) {
        std::size_t step = 1;
        if (isValidUtf8Seq(s, i, step)) {
            out.append(s, i, step);
            i += step;
        } else {
            out.append("\xEF\xBF\xBD"); // U+FFFD
            ++i;
        }
    }
    return out;
}

std::string CodeGenDiag::extractLineFromSource(const std::string& sourceText, uint32_t targetLine) {
    if (sourceText.empty() || targetLine == 0) {
        return {};
    }
    const auto offsets = buildLineOffsets(sourceText);
    const std::size_t idx = static_cast<std::size_t>(targetLine - 1);
    if (idx >= offsets.size()) {
        return {};
    }
    const std::size_t start = offsets[idx];
    const std::size_t end = (idx + 1 < offsets.size()) ? offsets[idx + 1] : sourceText.size();
    return trimLineEndings(sourceText.substr(start, end - start));
}

void CodeGenDiag::populateContextLines(CodeGenDiagnostic& diag, const std::string& sourceText) {
    const std::string& src = !sourceText.empty() ? sourceText : diag.sourceText;
    if (!src.empty()) {
        diag.sourceText = src;
        if (diag.sourceLine.empty()) {
            diag.sourceLine = extractLineFromSource(src, diag.line);
        }
    }
    diag.sourceLine = sanitizeUtf8ForDisplay(trimLineEndings(diag.sourceLine));
}

void CodeGenDiag::finalizeDefaults(CodeGenDiagnostic& diag, const std::string& sourceText) {
    if (diag.line == 0) diag.line = 1;
    if (diag.column == 0) diag.column = 1;
    if (diag.length == 0) diag.length = 1;
    if (diag.stage.empty()) diag.stage = "codegen";
    populateContextLines(diag, sourceText);
    if (diag.help.empty() && diag.severity == CodeGenSeverity::Error) {
        diag.help = explainCode(diag.code);
    }
}

CodeGenDiagnostic CodeGenDiag::makeStageDiagnostic(
    const std::string& code,
    const std::string& stage,
    const std::string& message,
    const std::string& filePath,
    uint32_t line,
    uint32_t column,
    uint32_t length,
    CodeGenSeverity severity,
    const std::string& suggestion,
    const std::string& note,
    const std::string& help,
    const std::string& sourceText
) {
    CodeGenDiagnostic d;
    d.code = code;
    d.stage = stage.empty() ? "codegen" : stage;
    d.message = message;
    d.filePath = filePath;
    d.line = line == 0 ? 1 : line;
    d.column = column == 0 ? 1 : column;
    d.length = length == 0 ? 1 : length;
    d.severity = severity;
    d.suggestion = suggestion;
    d.note = note;
    d.help = help;
    d.sourceText = sourceText;
    finalizeDefaults(d, sourceText);
    return d;
}

std::size_t CodeGenDiag::boundedEditDistance(const std::string& a, const std::string& b, std::size_t maxDist) {
    if (a.size() > b.size() + maxDist || b.size() > a.size() + maxDist) {
        return maxDist + 1;
    }
    const std::size_t n = std::min(a.size(), kMaxIdentifierScanLen);
    const std::size_t m = std::min(b.size(), kMaxIdentifierScanLen);
    if (n == 0) return m;
    if (m == 0) return n;

    std::vector<std::size_t> prev(m + 1, maxDist + 1);
    std::vector<std::size_t> cur(m + 1, maxDist + 1);

    for (std::size_t j = 0; j <= std::min(m, maxDist); ++j) {
        prev[j] = j;
    }

    for (std::size_t i = 1; i <= n; ++i) {
        std::fill(cur.begin(), cur.end(), maxDist + 1);
        const std::size_t jStart = (i > maxDist) ? (i - maxDist) : 1;
        const std::size_t jEnd = std::min(m, i + maxDist);
        if (i <= maxDist) {
            cur[0] = i;
        }
        for (std::size_t j = jStart; j <= jEnd; ++j) {
            const std::size_t cost = (a[i - 1] == b[j - 1]) ? 0 : 1;
            const std::size_t del = prev[j] + 1;
            const std::size_t ins = cur[j - 1] + 1;
            const std::size_t sub = prev[j - 1] + cost;
            cur[j] = std::min({del, ins, sub});
        }
        prev.swap(cur);
    }

    return prev[m];
}

std::string CodeGenDiag::findClosestMatch(const std::string& target, const std::vector<std::string>& candidates) {
    std::string best;
    std::size_t bestDist = 4;
    const std::size_t limit = std::min(candidates.size(), kMaxCandidateScan);
    for (std::size_t i = 0; i < limit; ++i) {
        const auto& cand = candidates[i];
        if (cand.empty() || cand == target) {
            continue;
        }
        const std::size_t d = boundedEditDistance(target, cand, bestDist - 1);
        if (d < bestDist) {
            bestDist = d;
            best = cand;
        }
    }
    return best;
}

std::string CodeGenDiag::jsonEscape(const std::string& s) {
    const std::string clean = sanitizeUtf8ForDisplay(s);
    std::ostringstream oss;
    for (unsigned char c : clean) {
        switch (c) {
            case '"': oss << "\\\""; break;
            case '\\': oss << "\\\\"; break;
            case '\b': oss << "\\b"; break;
            case '\f': oss << "\\f"; break;
            case '\n': oss << "\\n"; break;
            case '\r': oss << "\\r"; break;
            case '\t': oss << "\\t"; break;
            default:
                if (c < 0x20) {
                    oss << "\\u" << std::hex << std::setw(4) << std::setfill('0')
                        << static_cast<unsigned int>(c) << std::dec;
                } else {
                    oss << static_cast<char>(c);
                }
                break;
        }
    }
    return oss.str();
}

std::string CodeGenDiag::rewriteOperator(const std::string& exprText, const std::string& op) {
    if (exprText.empty() || op.empty()) {
        return {};
    }
    const std::string repl = suggestStobxOperator(op);
    if (repl.empty()) {
        return {};
    }
    const std::size_t pos = exprText.find(op);
    if (pos == std::string::npos) {
        return {};
    }
    std::string out = exprText;
    out.replace(pos, op.size(), repl);
    return out;
}

std::string CodeGenDiag::suggestStobxOperator(const std::string& op) {
    if (op == "&&") return "and";
    if (op == "||") return "or";
    if (op == "!") return "not";
    return {};
}

std::size_t CodeGenDiag::countErrors(const std::vector<CodeGenDiagnostic>& diags) {
    std::size_t n = 0;
    for (const auto& d : diags) {
        if (d.severity == CodeGenSeverity::Error) {
            ++n;
        }
    }
    return n;
}
CodeGenDiagnostic CodeGenDiag::makeUndefinedVariable(
    const std::string& filePath,
    const std::string& name,
    const std::vector<std::string>& candidates,
    uint32_t line,
    uint32_t column,
    const std::string& sourceText,
    bool allowAutoFixIt
) {
    const std::string closest = findClosestMatch(name, candidates);
    const uint32_t cpLen = name.empty() ? 1u : static_cast<uint32_t>(utf8CodepointCount(name));
    std::string sugg;
    std::vector<FixItHint> fixes;
    if (!closest.empty()) {
        sugg = "did you mean '" + closest + "'?";
        if (allowAutoFixIt) {
            FixItHint h;
            h.filePath = filePath;
            h.line = line == 0 ? 1 : line;
            h.column = column == 0 ? 1 : column;
            h.length = cpLen;
            h.replacement = closest;
            h.description = "replace '" + name + "' with '" + closest + "'";
            h.safeAutoApply = true;
            fixes.push_back(std::move(h));
        }
    } else {
        sugg = "declare '" + name + "' with `let " + name + " = ...` before use";
    }

    CodeGenDiagnostic d = makeStageDiagnostic(
        "C001",
        "semantic",
        "use of undeclared identifier '" + name + "'",
        filePath,
        line,
        column,
        cpLen,
        CodeGenSeverity::Error,
        sugg,
        "identifier '" + name + "' was not found in active scopes",
        explainCode("C001"),
        sourceText
    );
    d.rootCauseSymbol = name;
    d.fixIts = std::move(fixes);
    return d;
}

CodeGenDiagnostic CodeGenDiag::makeUndefinedFunction(
    const std::string& filePath,
    const std::string& name,
    const std::vector<std::string>& candidates,
    uint32_t line,
    uint32_t column,
    const std::string& sourceText,
    bool allowAutoFixIt
) {
    const std::string closest = findClosestMatch(name, candidates);
    const uint32_t cpLen = name.empty() ? 1u : static_cast<uint32_t>(utf8CodepointCount(name));
    std::string sugg;
    std::vector<FixItHint> fixes;
    if (!closest.empty()) {
        sugg = "did you mean function '" + closest + "'?";
        if (allowAutoFixIt) {
            FixItHint h;
            h.filePath = filePath;
            h.line = line == 0 ? 1 : line;
            h.column = column == 0 ? 1 : column;
            h.length = cpLen;
            h.replacement = closest;
            h.description = "replace '" + name + "' with '" + closest + "'";
            h.safeAutoApply = true;
            fixes.push_back(std::move(h));
        }
    } else {
        sugg = "define `fn " + name + "(...)` before calling it";
    }

    CodeGenDiagnostic d = makeStageDiagnostic(
        "C003",
        "semantic",
        "call to undeclared function '" + name + "'",
        filePath,
        line,
        column,
        cpLen,
        CodeGenSeverity::Error,
        sugg,
        "no function named '" + name + "' is visible in current scope",
        explainCode("C003"),
        sourceText
    );
    d.rootCauseSymbol = name;
    d.fixIts = std::move(fixes);
    return d;
}

CodeGenDiagnostic CodeGenDiag::makeTypeMismatch(
    const std::string& filePath,
    const std::string& expected,
    const std::string& actual,
    uint32_t line,
    uint32_t column,
    const std::string& sourceText,
    uint32_t length,
    const std::string& note
) {
    std::string sugg = "cast value using `as " + expected + "` if conversion is intended";
    CodeGenDiagnostic d = makeStageDiagnostic(
        "C005",
        "semantic",
        "type mismatch: expected '" + expected + "', found '" + actual + "'",
        filePath,
        line,
        column,
        length == 0 ? 1u : length,
        CodeGenSeverity::Error,
        sugg,
        note.empty() ? ("expected type '" + expected + "' does not match '" + actual + "'") : note,
        explainCode("C005"),
        sourceText
    );
    d.fromPoisonType = actual;
    return d;
}

CodeGenDiagnostic CodeGenDiag::makeArgumentCountMismatch(
    const std::string& filePath,
    const std::string& fnName,
    std::size_t expected,
    std::size_t actual,
    bool isVariadic,
    uint32_t line,
    uint32_t column,
    const std::string& sourceText,
    uint32_t length
) {
    const std::string msg = isVariadic
        ? ("function '" + fnName + "' expects at least " + std::to_string(expected) +
           " argument(s), but got " + std::to_string(actual))
        : ("function '" + fnName + "' expects " + std::to_string(expected) +
           " argument(s), but got " + std::to_string(actual));

    CodeGenDiagnostic d = makeStageDiagnostic(
        "C004",
        "semantic",
        msg,
        filePath,
        line,
        column,
        length == 0 ? 1u : length,
        CodeGenSeverity::Error,
        isVariadic
            ? ("supply at least " + std::to_string(expected) + " argument(s)")
            : ("supply " + std::to_string(expected) + " argument(s)"),
        "argument count mismatch at call site",
        explainCode("C004"),
        sourceText
    );
    d.rootCauseSymbol = fnName;
    return d;
}

CodeGenDiagnostic CodeGenDiag::makeAssignToConst(
    const std::string& filePath,
    const std::string& name,
    uint32_t line,
    uint32_t column,
    uint32_t length,
    const std::string& sourceText,
    bool hasLetKeyword
) {
    std::string sugg = hasLetKeyword
        ? ("insert `mut ` after `let` at declaration of '" + name + "' to allow mutation")
        : ("declare '" + name + "' as mutable if mutation is intended");

    CodeGenDiagnostic d = makeStageDiagnostic(
        "C002",
        "semantic",
        "cannot assign to immutable binding '" + name + "'",
        filePath,
        line,
        column,
        length == 0 ? 1u : length,
        CodeGenSeverity::Error,
        sugg,
        "bindings are immutable unless declared mutable",
        explainCode("C002"),
        sourceText
    );
    d.rootCauseSymbol = name;
    return d;
}

CodeGenDiagnostic CodeGenDiag::makeInvalidFieldAccess(
    const std::string& filePath,
    const std::string& structName,
    const std::string& fieldName,
    const std::vector<std::string>& availableFields,
    uint32_t line,
    uint32_t column,
    const std::string& sourceText,
    uint32_t length
) {
    const std::string closest = findClosestMatch(fieldName, availableFields);
    std::string sugg = !closest.empty()
        ? ("did you mean field '" + closest + "'?")
        : ("check fields defined on '" + structName + "'");

    CodeGenDiagnostic d = makeStageDiagnostic(
        "C007",
        "semantic",
        "no field '" + fieldName + "' on type '" + structName + "'",
        filePath,
        line,
        column,
        length == 0 ? 1u : length,
        CodeGenSeverity::Error,
        sugg,
        "field lookup failed on aggregate type '" + structName + "'",
        explainCode("C007"),
        sourceText
    );
    d.rootCauseSymbol = structName + "." + fieldName;
    return d;
}

CodeGenDiagnostic CodeGenDiag::makeUnsupportedOperator(
    const std::string& filePath,
    const std::string& op,
    const std::string& lhsType,
    const std::string& rhsType,
    uint32_t line,
    uint32_t column,
    const std::string& exprText,
    const std::string& sourceText,
    uint32_t length
) {
    const std::string msg = rhsType.empty()
        ? ("unsupported unary operator '" + op + "' for type '" + lhsType + "'")
        : ("unsupported binary operator '" + op + "' for types '" + lhsType + "' and '" + rhsType + "'");

    std::string sugg;
    const std::string rewritten = rewriteOperator(exprText, op);
    if (!rewritten.empty()) {
        sugg = "try '" + rewritten + "'";
    } else {
        const std::string alt = suggestStobxOperator(op);
        if (!alt.empty()) {
            sugg = "use keyword '" + alt + "' instead of '" + op + "'";
        } else {
            sugg = "check operand types or add an explicit `as` cast";
        }
    }

    return makeStageDiagnostic(
        "C012",
        "semantic",
        msg,
        filePath,
        line,
        column,
        length == 0 ? 1u : length,
        CodeGenSeverity::Error,
        sugg,
        "operator type constraints were not satisfied",
        explainCode("C012"),
        sourceText
    );
}

CodeGenDiagnostic CodeGenDiag::makeDivisionByZero(
    const std::string& filePath,
    uint32_t line,
    uint32_t column,
    const std::string& sourceText,
    uint32_t length
) {
    return makeStageDiagnostic(
        "C014",
        "semantic",
        "attempt to divide or take remainder by zero",
        filePath,
        line,
        column,
        length == 0 ? 1u : length,
        CodeGenSeverity::Error,
        "ensure divisor is non-zero before division or remainder",
        "division by zero is undefined at runtime",
        explainCode("C014"),
        sourceText
    );
}

CodeGenDiagnostic CodeGenDiag::makeNonExhaustiveMatch(
    const std::string& filePath,
    const std::string& scrutineeType,
    const std::string& missingCase,
    uint32_t line,
    uint32_t column,
    const std::string& sourceText,
    uint32_t length
) {
    std::string msg = "non-exhaustive match on type '" + scrutineeType + "'";
    if (!missingCase.empty()) {
        msg += " (missing '" + missingCase + "')";
    }
    return makeStageDiagnostic(
        "C015",
        "semantic",
        msg,
        filePath,
        line,
        column,
        length == 0 ? 1u : length,
        CodeGenSeverity::Error,
        "add remaining arms or a wildcard arm `_ => ...`",
        "all possible values of '" + scrutineeType + "' must be covered",
        explainCode("C015"),
        sourceText
    );
}

CodeGenDiagnostic CodeGenDiag::makeCyclicAlias(
    const std::string& filePath,
    const std::string& aliasName,
    uint32_t line,
    uint32_t column,
    const std::string& sourceText,
    uint32_t length
) {
    CodeGenDiagnostic d = makeStageDiagnostic(
        "C016",
        "semantic",
        "cyclic type alias definition involving '" + aliasName + "'",
        filePath,
        line,
        column,
        length == 0 ? 1u : length,
        CodeGenSeverity::Error,
        "break the cycle by referencing a concrete or struct type",
        "type aliases cannot expand infinitely into themselves",
        explainCode("C016"),
        sourceText
    );
    d.rootCauseSymbol = aliasName;
    return d;
}

CodeGenDiagnostic CodeGenDiag::makeBadMainSignature(
    const std::string& filePath,
    const std::string& reason,
    uint32_t line,
    uint32_t column,
    const std::string& sourceText,
    uint32_t length
) {
    return makeStageDiagnostic(
        "C017",
        "semantic",
        "invalid signature for 'main': " + reason,
        filePath,
        line,
        column,
        length == 0 ? 1u : length,
        CodeGenSeverity::Error,
        "define `fn main() -> i32` (or `fn main()`)",
        "entry point 'main' has signature restrictions",
        explainCode("C017"),
        sourceText
    );
}
 std::string CodeGenDiag::format(
    const CodeGenDiagnostic& diag,
    bool useColor,
    bool showExplanations,
    const std::string& sourceText
) {
    CodeGenDiagnostic copy = diag;
    finalizeDefaults(copy, sourceText);

    const std::string reset = useColor ? "\033[0m" : "";
    const std::string sevCol = useColor ? severityColor(copy.severity) : "";
    const std::string boldCol = useColor ? "\033[1m" : "";

    std::ostringstream oss;
    const std::string locPrefix =
        (copy.filePath.empty() ? "<input>" : sanitizeUtf8ForDisplay(copy.filePath)) +
        ":" + std::to_string(copy.line) + ":" + std::to_string(copy.column) + ": ";

    oss << locPrefix
        << sevCol << severityLabel(copy.severity) << "[" << copy.code << "]" << reset
        << boldCol << ": " << sanitizeUtf8ForDisplay(copy.message) << reset << "\n";

    const std::string lineStr = std::to_string(copy.line);
    const std::string pad(lineStr.size(), ' ');

    if (!copy.sourceLine.empty()) {
        oss << " " << pad << " | " << copy.sourceLine << "\n";
        const std::size_t cpCol = (copy.column > 0) ? static_cast<std::size_t>(copy.column - 1) : 0;
        const std::size_t totalCp = utf8CodepointCount(copy.sourceLine);
        const std::size_t safeCol = std::min(cpCol, totalCp);
        const std::size_t remainingCp = (safeCol <= totalCp) ? (totalCp - safeCol) : 0;
        const std::size_t caretLen = std::min<std::size_t>(
            std::max<std::size_t>(1, copy.length),
            std::min<std::size_t>(kMaxCaretWidth, std::max<std::size_t>(1, remainingCp))
        );

        oss << " " << pad << " | "
            << std::string(safeCol, ' ')
            << sevCol << std::string(caretLen, '^') << reset << "\n";
    }

    if (!copy.note.empty()) {
        oss << " " << pad << " = note: " << sanitizeUtf8ForDisplay(copy.note) << "\n";
    }
    if (!copy.suggestion.empty()) {
        oss << " " << pad << " = suggestion: " << sanitizeUtf8ForDisplay(copy.suggestion) << "\n";
    }
    if (!copy.help.empty()) {
        oss << " " << pad << " = help: " << sanitizeUtf8ForDisplay(copy.help) << "\n";
    }
    for (const auto& sec : copy.secondaryLabels) {
        oss << " " << pad << " = label ("
            << (sec.filePath.empty() ? copy.filePath : sanitizeUtf8ForDisplay(sec.filePath))
            << ":" << sec.line << ":" << sec.column << "): "
            << sanitizeUtf8ForDisplay(sec.message) << "\n";
    }
    if (showExplanations) {
        oss << " " << pad << " = explain: " << explainCode(copy.code)
            << " (" << docUrlForCode(copy.code) << ")\n";
    }

    return oss.str();
}

std::string CodeGenDiag::formatAll(
    const std::vector<CodeGenDiagnostic>& diags,
    bool useColor,
    bool showExplanations,
    const std::string& sourceText,
    std::size_t maxErrorsShown
) {
    std::ostringstream oss;
    const std::size_t limit = std::min(diags.size(), maxErrorsShown);
    for (std::size_t i = 0; i < limit; ++i) {
        oss << format(diags[i], useColor, showExplanations, sourceText);
    }
    if (diags.size() > limit) {
        oss << "... (" << (diags.size() - limit) << " more diagnostic(s) omitted)\n";
    }
    return oss.str();
}

std::string CodeGenDiag::toJson(const CodeGenDiagnostic& diag) {
    std::ostringstream oss;
    oss << "{"
        << "\"code\":\"" << jsonEscape(diag.code) << "\","
        << "\"stage\":\"" << jsonEscape(diag.stage) << "\","
        << "\"severity\":\"" << jsonEscape(severityLabel(diag.severity)) << "\","
        << "\"message\":\"" << jsonEscape(diag.message) << "\","
        << "\"file\":\"" << jsonEscape(diag.filePath) << "\","
        << "\"line\":" << diag.line << ","
        << "\"column\":" << diag.column << ","
        << "\"length\":" << diag.length << ","
        << "\"sourceLine\":\"" << jsonEscape(diag.sourceLine) << "\","
        << "\"suggestion\":\"" << jsonEscape(diag.suggestion) << "\","
        << "\"note\":\"" << jsonEscape(diag.note) << "\","
        << "\"help\":\"" << jsonEscape(diag.help) << "\","
        << "\"rootCauseSymbol\":\"" << jsonEscape(diag.rootCauseSymbol) << "\","
        << "\"fromPoisonType\":\"" << jsonEscape(diag.fromPoisonType) << "\","
        << "\"counterexample\":\"" << jsonEscape(diag.counterexample) << "\","
        << "\"fixIts\":[";

    for (std::size_t i = 0; i < diag.fixIts.size(); ++i) {
        const auto& f = diag.fixIts[i];
        if (i > 0) oss << ",";
        oss << "{"
            << "\"file\":\"" << jsonEscape(f.filePath) << "\","
            << "\"line\":" << f.line << ","
            << "\"column\":" << f.column << ","
            << "\"length\":" << f.length << ","
            << "\"replacement\":\"" << jsonEscape(f.replacement) << "\","
            << "\"description\":\"" << jsonEscape(f.description) << "\","
            << "\"safeAutoApply\":" << (f.safeAutoApply ? "true" : "false")
            << "}";
    }

    oss << "],\"secondaryLabels\":[";
    for (std::size_t i = 0; i < diag.secondaryLabels.size(); ++i) {
        const auto& s = diag.secondaryLabels[i];
        if (i > 0) oss << ",";
        oss << "{"
            << "\"file\":\"" << jsonEscape(s.filePath) << "\","
            << "\"line\":" << s.line << ","
            << "\"column\":" << s.column << ","
            << "\"length\":" << s.length << ","
            << "\"message\":\"" << jsonEscape(s.message) << "\""
            << "}";
    }

    oss << "],\"trace\":[";
    for (std::size_t i = 0; i < diag.trace.size(); ++i) {
        const auto& t = diag.trace[i];
        if (i > 0) oss << ",";
        oss << "{"
            << "\"stage\":\"" << jsonEscape(t.stage) << "\","
            << "\"detail\":\"" << jsonEscape(t.detail) << "\","
            << "\"file\":\"" << jsonEscape(t.filePath) << "\","
            << "\"line\":" << t.line << ","
            << "\"column\":" << t.column
            << "}";
    }
    oss << "]}";
    return oss.str();
}

std::string CodeGenDiag::toJson(const std::vector<CodeGenDiagnostic>& diags) {
    std::ostringstream oss;
    oss << "[";
    for (std::size_t i = 0; i < diags.size(); ++i) {
        if (i > 0) oss << ",";
        oss << toJson(diags[i]);
    }
    oss << "]";
    return oss.str();
}

bool CodeGenDiag::applyFixItToSource(
    const std::string& source,
    const FixItHint& hint,
    std::string& outPatched,
    std::string* outError
) {
    if (hint.line == 0 || hint.column == 0) {
        if (outError) *outError = "invalid 1-based line/column in FixItHint";
        return false;
    }

    const auto offsets = buildLineOffsets(source);
    const std::size_t lineIdx = static_cast<std::size_t>(hint.line - 1);
    if (lineIdx >= offsets.size()) {
        if (outError) *outError = "line out of bounds in source";
        return false;
    }

    const std::size_t lineStart = offsets[lineIdx];
    const std::size_t lineEndWithNewline =
        (lineIdx + 1 < offsets.size()) ? offsets[lineIdx + 1] : source.size();

    std::size_t lineContentEnd = lineEndWithNewline;
    if (lineContentEnd > lineStart && source[lineContentEnd - 1] == '\n') {
        --lineContentEnd;
        if (lineContentEnd > lineStart && source[lineContentEnd - 1] == '\r') {
            --lineContentEnd;
        }
    }

    const std::string lineContent = source.substr(lineStart, lineContentEnd - lineStart);
    const std::size_t totalCp = utf8CodepointCount(lineContent);
    const std::size_t targetCp = static_cast<std::size_t>(hint.column - 1);
    if (targetCp > totalCp) {
        if (outError) *outError = "column out of bounds on line";
        return false;
    }

    const std::size_t byteCol = utf8CodepointToByteOffset(lineContent, targetCp);
    const std::size_t startByte = lineStart + byteCol;
    const std::size_t endCp = std::min(totalCp, targetCp + static_cast<std::size_t>(hint.length));
    const std::size_t endByte = lineStart + utf8CodepointToByteOffset(lineContent, endCp);

    if (startByte > endByte || endByte > source.size()) {
        if (outError) *outError = "computed byte span out of range";
        return false;
    }

    outPatched.clear();
    outPatched.reserve(source.size() + hint.replacement.size());
    outPatched.append(source, 0, startByte);
    outPatched.append(hint.replacement);
    outPatched.append(source, endByte, source.size() - endByte);
    return true;
}

FixItVerifyResult CodeGenDiag::verifyFixItWithDiagnostics(
    const std::string& source,
    const FixItHint& hint,
    const std::vector<CodeGenDiagnostic>& currentDiagnostics,
    const DiagnosticRevalidator& revalidator
) {
    FixItVerifyResult res;
    res.beforeErrors = countErrors(currentDiagnostics);

    std::string patched;
    std::string err;
    if (!applyFixItToSource(source, hint, patched, &err)) {
        res.summary = "failed to apply fix-it: " + err;
        return res;
    }

    res.applied = true;
    res.patchedSource = patched;

    if (!revalidator) {
        res.summary = "applied fix-it (no revalidator provided)";
        return res;
    }

    const auto afterDiags = revalidator(patched);
    res.afterErrors = countErrors(afterDiags);
    res.introducedNewErrors = (res.afterErrors > res.beforeErrors);
    res.reducedDiagnosticCount = (res.afterErrors < res.beforeErrors) && !res.introducedNewErrors;
    res.summary = "errors before: " + std::to_string(res.beforeErrors) +
                  ", after: " + std::to_string(res.afterErrors);
    return res;
}

std::vector<FixItVerifyResult> CodeGenDiag::verifyAllFixItsWithDiagnostics(
    const std::string& source,
    const std::vector<CodeGenDiagnostic>& diagnostics,
    const DiagnosticRevalidator& revalidator,
    std::size_t maxFixItsToCheck
) {
    std::vector<FixItVerifyResult> out;
    std::size_t checked = 0;
    for (const auto& d : diagnostics) {
        for (const auto& f : d.fixIts) {
            if (checked >= maxFixItsToCheck) {
                return out;
            }
            out.push_back(verifyFixItWithDiagnostics(source, f, diagnostics, revalidator));
            ++checked;
        }
    }
    return out;
}

} // namespace stobx

