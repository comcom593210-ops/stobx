#include "CodeGenDiag.h"

#include <algorithm>
#include <cctype>
#include <cerrno>
#include <cstdlib>
#include <iomanip>
#include <limits>
#include <sstream>
#include <unordered_map>
#include <unordered_set>
#include <utility>

namespace stobx {

namespace {

bool equalsIgnoreCase(std::string_view a, std::string_view b) noexcept {
    if (a.size() != b.size()) {
        return false;
    }
    for (std::size_t i = 0; i < a.size(); ++i) {
        if (std::tolower(static_cast<unsigned char>(a[i])) !=
            std::tolower(static_cast<unsigned char>(b[i]))) {
            return false;
        }
    }
    return true;
}

bool containsExact(std::string_view target, const std::vector<std::string>& items) noexcept {
    for (const auto& item : items) {
        if (item == target) {
            return true;
        }
    }
    return false;
}

bool containsCaseInsensitive(std::string_view target, const std::vector<std::string>& items) noexcept {
    for (const auto& item : items) {
        if (equalsIgnoreCase(target, item)) {
            return true;
        }
    }
    return false;
}

std::string trimView(std::string_view sv) noexcept {
    while (!sv.empty() && (sv.front() == ' ' || sv.front() == '\t')) {
        sv.remove_prefix(1);
    }
    while (!sv.empty() && (sv.back() == ' ' || sv.back() == '\t')) {
        sv.remove_suffix(1);
    }
    return std::string(sv);
}

std::string stripOuterParens(std::string_view sv) {
    std::string s = trimView(sv);
    while (s.size() >= 2 && s.front() == '(' && s.back() == ')') {
        int depth = 0;
        bool wrapsAll = true;
        for (std::size_t i = 0; i < s.size(); ++i) {
            if (s[i] == '(') {
                ++depth;
            } else if (s[i] == ')') {
                --depth;
            }
            if (depth == 0 && i + 1 < s.size()) {
                wrapsAll = false;
                break;
            }
        }
        if (!wrapsAll || depth != 0) {
            break;
        }
        s = trimView(std::string_view(s).substr(1, s.size() - 2));
    }
    return s;
}

bool isSelfSubtraction(std::string_view sv) {
    const std::string inner = stripOuterParens(sv);
    const std::size_t minusPos = inner.find('-');
    if (minusPos == std::string::npos || minusPos == 0 || minusPos + 1 >= inner.size()) {
        return false;
    }
    if (inner.find('-', minusPos + 1) != std::string::npos) {
        return false;
    }
    const std::string lhs = trimView(std::string_view(inner).substr(0, minusPos));
    const std::string rhs = trimView(std::string_view(inner).substr(minusPos + 1));
    if (lhs.empty() || lhs != rhs) {
        return false;
    }
    for (unsigned char c : lhs) {
        if (!std::isalnum(c) && c != '_') {
            return false;
        }
    }
    return true;
}

std::vector<uint32_t> decodeUtf8Codepoints(std::string_view text) {
    std::vector<uint32_t> cps;
    cps.reserve(text.size());
    std::size_t i = 0;
    while (i < text.size()) {
        const unsigned char c = static_cast<unsigned char>(text[i]);
        if ((c & 0x80) == 0) {
            cps.push_back(c);
            ++i;
        } else if ((c & 0xE0) == 0xC0 && i + 1 < text.size()) {
            cps.push_back(((c & 0x1Fu) << 6) | (static_cast<unsigned char>(text[i + 1]) & 0x3Fu));
            i += 2;
        } else if ((c & 0xF0) == 0xE0 && i + 2 < text.size()) {
            cps.push_back(((c & 0x0Fu) << 12) |
                          ((static_cast<unsigned char>(text[i + 1]) & 0x3Fu) << 6) |
                          (static_cast<unsigned char>(text[i + 2]) & 0x3Fu));
            i += 3;
        } else if ((c & 0xF8) == 0xF0 && i + 3 < text.size()) {
            cps.push_back(((c & 0x07u) << 18) |
                          ((static_cast<unsigned char>(text[i + 1]) & 0x3Fu) << 12) |
                          ((static_cast<unsigned char>(text[i + 2]) & 0x3Fu) << 6) |
                          (static_cast<unsigned char>(text[i + 3]) & 0x3Fu));
            i += 4;
        } else {
            cps.push_back(c);
            ++i;
        }
    }
    return cps;
}

bool parseSignedDecimal(std::string_view sv, long long& outVal) noexcept {
    std::string s = trimView(sv);
    if (s.empty()) {
        return false;
    }
    std::size_t idx = 0;
    bool neg = false;
    if (s[idx] == '-' || s[idx] == '+') {
        neg = (s[idx] == '-');
        ++idx;
    }
    if (idx == s.size()) {
        return false;
    }
    long long acc = 0;
    for (; idx < s.size(); ++idx) {
        if (s[idx] == '_') {
            continue;
        }
        if (!std::isdigit(static_cast<unsigned char>(s[idx]))) {
            return false;
        }
        const int digit = s[idx] - '0';
        if (acc > (std::numeric_limits<long long>::max() - digit) / 10) {
            return false;
        }
        acc = acc * 10 + digit;
    }
    outVal = neg ? -acc : acc;
    return true;
}

bool parseUnsignedAnyBase(std::string_view sv, unsigned long long& outVal) noexcept {
    std::string s = trimView(sv);
    if (s.empty() || s.front() == '-') {
        return false;
    }
    if (s.front() == '+') {
        s.erase(s.begin());
    }
    std::string digitsOnly;
    digitsOnly.reserve(s.size());
    for (char c : s) {
        if (c != '_') {
            digitsOnly.push_back(c);
        }
    }
    if (digitsOnly.empty()) {
        return false;
    }

    int base = 10;
    std::size_t start = 0;
    if (digitsOnly.size() > 2 && digitsOnly[0] == '0') {
        if (digitsOnly[1] == 'x' || digitsOnly[1] == 'X') {
            base = 16;
            start = 2;
        } else if (digitsOnly[1] == 'o' || digitsOnly[1] == 'O') {
            base = 8;
            start = 2;
        } else if (digitsOnly[1] == 'b' || digitsOnly[1] == 'B') {
            base = 2;
            start = 2;
        }
    }
    if (start >= digitsOnly.size()) {
        return false;
    }

    errno = 0;
    char* endPtr = nullptr;
    const unsigned long long val = std::strtoull(digitsOnly.c_str() + start, &endPtr, base);
    if (errno == ERANGE || endPtr == nullptr || *endPtr != '\0') {
        return false;
    }
    outVal = val;
    return true;
}

bool tryEvalSimpleBinOp(std::string_view expr, long long& result) noexcept {
    const std::string s = trimView(expr);
    if (s.empty()) {
        return false;
    }

    for (int pass = 0; pass < 2; ++pass) {
        const char opA = (pass == 0) ? '+' : '*';
        const char opB = (pass == 0) ? '-' : '/';
        int depth = 0;
        for (std::size_t i = s.size(); i-- > 1;) {
            const char c = s[i];
            if (c == ')') {
                ++depth;
                continue;
            }
            if (c == '(') {
                --depth;
                continue;
            }
            if (depth != 0 || (c != opA && c != opB)) {
                continue;
            }
            std::size_t p = i;
            while (p > 0 && s[p - 1] == ' ') {
                --p;
            }
            if (p == 0 || std::string_view("+-*/(").find(s[p - 1]) != std::string_view::npos) {
                continue;
            }
            long long lhs = 0;
            long long rhs = 0;
            if (!tryEvalSimpleBinOp(std::string_view(s).substr(0, i), lhs) ||
                !tryEvalSimpleBinOp(std::string_view(s).substr(i + 1), rhs)) {
                return false;
            }
            switch (c) {
                case '+':
                    result = lhs + rhs;
                    return true;
                case '-':
                    result = lhs - rhs;
                    return true;
                case '*':
                    result = lhs * rhs;
                    return true;
                default:
                    if (rhs == 0) {
                        return false;
                    }
                    result = lhs / rhs;
                    return true;
            }
        }
    }

    if (s.front() == '(' && s.back() == ')') {
        int depth = 0;
        bool wrapsAll = true;
        for (std::size_t i = 0; i < s.size(); ++i) {
            if (s[i] == '(') {
                ++depth;
            } else if (s[i] == ')') {
                --depth;
            }
            if (depth == 0 && i + 1 < s.size()) {
                wrapsAll = false;
                break;
            }
        }
        if (wrapsAll && depth == 0) {
            return tryEvalSimpleBinOp(std::string_view(s).substr(1, s.size() - 2), result);
        }
    }

    return parseSignedDecimal(s, result);
}

std::string smallestUnsignedFittingType(unsigned long long val) {
    if (val <= static_cast<unsigned long long>(std::numeric_limits<uint8_t>::max())) {
        return "u8";
    }
    if (val <= static_cast<unsigned long long>(std::numeric_limits<uint16_t>::max())) {
        return "u16";
    }
    if (val <= static_cast<unsigned long long>(std::numeric_limits<uint32_t>::max())) {
        return "u32";
    }
    return "u64";
}

std::string diagnosticFingerprint(const CodeGenDiagnostic& d) {
    return d.code + "|" + d.rootCauseSymbol + "|" + d.message;
}

std::string jsonEscape(std::string_view s) {
    std::ostringstream o;
    for (unsigned char c : s) {
        switch (c) {
            case '\"': o << "\\\""; break;
            case '\\': o << "\\\\"; break;
            case '\n': o << "\\n"; break;
            case '\r': o << "\\r"; break;
            case '\t': o << "\\t"; break;
            default:
                if (c < 0x20) {
                    o << "\\u00" << std::hex << std::setw(2) << std::setfill('0')
                      << static_cast<int>(c) << std::dec;
                } else {
                    o << static_cast<char>(c);
                }
        }
    }
    return o.str();
}

} // namespace

std::string CodeGenDiag::errorUrl(std::string_view code) {
    return "https://stobx.dev/errors/" + std::string(code);
}

std::string CodeGenDiag::explainCode(std::string_view code) {
    if (code == "C001") {
        return "C001 occurs when an identifier is referenced in IR lowering without an active declaration in scope.";
    }
    if (code == "C002") {
        return "C002 occurs when attempting to assign or mutate a binding declared as constant/immutable.";
    }
    if (code == "C003") {
        return "C003 occurs when calling a function that has not been declared with 'fn' or 'extern'.";
    }
    if (code == "C004") {
        return "C004 occurs when the number of call arguments does not match the function parameter count.";
    }
    if (code == "C005") {
        return "C005 occurs when converting or assigning incompatible types without a valid explicit 'as' cast.";
    }
    if (code == "C006") {
        return "C006 occurs when a type name is not a built-in primitive or registered user type.";
    }
    if (code == "C007") {
        return "C007 occurs when accessing a field name that does not exist on the target struct or union.";
    }
    if (code == "C008") {
        return "C008 occurs when 'break' or 'continue' is placed outside 'while', 'for', or 'loop'.";
    }
    if (code == "C009") {
        return "C009 occurs when a non-void function can exit along a path without returning a value.";
    }
    if (code == "C010") {
        return "C010 occurs when a condition or logical operand does not evaluate to boolean ('bool' / i1).";
    }
    if (code == "C011") {
        return "C011 occurs when a numeric or literal token overflows its target type or has invalid digits.";
    }
    if (code == "C012") {
        return "C012 occurs when applying an operator to a type or syntax form unsupported in stobx.";
    }
    if (code == "C013") {
        return "C013 occurs when declaring a symbol whose name already exists in the same scope.";
    }
    if (code == "C014") {
        return "C014 occurs when dividing or taking remainder by a constant zero divisor.";
    }
    return "General stobx CodeGen diagnostic during LLVM IR lowering.";
}

const std::vector<std::string>& CodeGenDiag::builtinKeywords() noexcept {
    static const std::vector<std::string> kw = {
        "let", "mut", "const", "static", "type", "do", "fn", "extern",
        "struct", "union", "enum", "impl", "self", "module", "import",
        "return", "if", "else", "match", "while", "for", "loop",
        "break", "continue", "pri", "and", "or", "not", "as", "sizeof"
    };
    return kw;
}

const std::vector<std::string>& CodeGenDiag::builtinPrimitiveTypes() noexcept {
    static const std::vector<std::string> types = {
        "u8", "u16", "u32", "u64", "usize",
        "i8", "i16", "i32", "i64", "isize",
        "f32", "f64", "bool", "char", "void", "string", "str"
    };
    return types;
}

const std::vector<std::string>& CodeGenDiag::builtinValueKeywords() noexcept {
    static const std::vector<std::string> vals = {
        "true", "false", "null", "self"
    };
    return vals;
}

bool CodeGenDiag::isPoisonType(std::string_view typeName) noexcept {
    return typeName == "<error>";
}

std::size_t CodeGenDiag::utf8Length(std::string_view text) noexcept {
    return decodeUtf8Codepoints(text).size();
}

std::string CodeGenDiag::suggestStobxOperator(std::string_view op) noexcept {
    if (op == "&&") {
        return "and";
    }
    if (op == "||") {
        return "or";
    }
    if (op == "!") {
        return "not";
    }
    return {};
}

std::string CodeGenDiag::rewriteOperator(std::string_view op, std::string_view exprText) {
    if (exprText.empty()) {
        return std::string(suggestStobxOperator(op));
    }

    const std::string alt = suggestStobxOperator(op);
    if (alt.empty()) {
        return std::string(exprText);
    }

    std::string out;
    out.reserve(exprText.size() + 8);

    bool inDoubleQuote = false;
    bool inSingleQuote = false;
    bool inLineComment = false;

    std::size_t i = 0;
    while (i < exprText.size()) {
        const char c = exprText[i];

        if (inLineComment) {
            out.push_back(c);
            if (c == '\n') {
                inLineComment = false;
            }
            ++i;
            continue;
        }

        if (inDoubleQuote) {
            out.push_back(c);
            if (c == '\\' && i + 1 < exprText.size()) {
                out.push_back(exprText[i + 1]);
                i += 2;
                continue;
            }
            if (c == '"') {
                inDoubleQuote = false;
            }
            ++i;
            continue;
        }

        if (inSingleQuote) {
            out.push_back(c);
            if (c == '\\' && i + 1 < exprText.size()) {
                out.push_back(exprText[i + 1]);
                i += 2;
                continue;
            }
            if (c == '\'') {
                inSingleQuote = false;
            }
            ++i;
            continue;
        }

        if (c == '/' && i + 1 < exprText.size() && exprText[i + 1] == '/') {
            inLineComment = true;
            out.append("//");
            i += 2;
            continue;
        }
        if (c == '"') {
            inDoubleQuote = true;
            out.push_back(c);
            ++i;
            continue;
        }
        if (c == '\'') {
            inSingleQuote = true;
            out.push_back(c);
            ++i;
            continue;
        }

        if (op == "!") {
            if (c == '!') {
                if (i + 1 < exprText.size() && exprText[i + 1] == '=') {
                    out.append("!=");
                    i += 2;
                    continue;
                }
                out.append("not");
                if (i + 1 < exprText.size() && exprText[i + 1] != ' ' && exprText[i + 1] != '\t') {
                    out.push_back(' ');
                }
                ++i;
                continue;
            }
            out.push_back(c);
            ++i;
            continue;
        }

        if (exprText.substr(i).rfind(op, 0) == 0) {
            while (!out.empty() && (out.back() == ' ' || out.back() == '\t')) {
                out.pop_back();
            }
            if (!out.empty() && out.back() != ' ' && out.back() != '(') {
                out.push_back(' ');
            }
            out.append(alt);
            std::size_t rightStart = i + op.size();
            while (rightStart < exprText.size() && (exprText[rightStart] == ' ' || exprText[rightStart] == '\t')) {
                ++rightStart;
            }
            if (rightStart < exprText.size() && exprText[rightStart] != ')') {
                out.push_back(' ');
            }
            i = rightStart;
            continue;
        }

        out.push_back(c);
        ++i;
    }

    return out;
}

std::string CodeGenDiag::suggestCrossLanguageHabit(std::string_view tokenOrExpr, HabitDomain domain) noexcept {
    if (domain == HabitDomain::Function) {
        if (tokenOrExpr == "print" || tokenOrExpr == "println" || tokenOrExpr == "printf") {
            return "pri";
        }
        return {};
    }

    if (domain == HabitDomain::Type) {
        if (tokenOrExpr == "int") {
            return "i32";
        }
        if (tokenOrExpr == "float" || tokenOrExpr == "double") {
            return "f64";
        }
        if (tokenOrExpr == "boolean") {
            return "bool";
        }
        return {};
    }

    if (tokenOrExpr == "nil" || tokenOrExpr == "nullptr" || tokenOrExpr == "None") {
        return "null";
    }
    if (tokenOrExpr == "var") {
        return "let mut";
    }
    if (tokenOrExpr == "elif") {
        return "else if";
    }
    return {};
}

std::string CodeGenDiag::formatTypeDiff(std::string_view expectedType, std::string_view actualType) {
    if (expectedType == actualType) {
        return std::string(expectedType);
    }
    return "expected '" + std::string(expectedType) + "', found '" + std::string(actualType) + "'";
}

std::string CodeGenDiag::traceConstantZeroDivisor(std::string_view exprText) {
    const std::string expr = trimView(exprText);
    if (expr.empty()) {
        return {};
    }

    const std::size_t slashPos = expr.rfind('/');
    const std::size_t pctPos = expr.rfind('%');
    const std::size_t divPos = (slashPos == std::string::npos) ? pctPos
                             : (pctPos == std::string::npos) ? slashPos
                             : std::max(slashPos, pctPos);
    if (divPos == std::string::npos || divPos + 1 >= expr.size()) {
        return {};
    }

    const std::string lhs = trimView(std::string_view(expr).substr(0, divPos));
    const std::string rhs = trimView(std::string_view(expr).substr(divPos + 1));
    const std::string prefix = lhs.empty() ? "lhs" : lhs;

    long long foldedRhs = 0;
    if (tryEvalSimpleBinOp(rhs, foldedRhs)) {
        if (foldedRhs != 0) {
            return {};
        }
        const std::string step1 = prefix + " / " + rhs;
        const std::string step2 = prefix + " / 0";
        if (step1 == step2) {
            return step2;
        }
        return step1 + "  ->  " + step2;
    }

    if (isSelfSubtraction(rhs)) {
        return prefix + " / " + rhs + "  ->  " + prefix + " / 0";
    }

    return {};
}

std::string CodeGenDiag::traceLiteralRangeAndType(std::string_view rawLiteral, std::string_view targetType) {
    unsigned long long uval = 0;
    if (!parseUnsignedAnyBase(rawLiteral, uval)) {
        return {};
    }

    const std::string fitting = smallestUnsignedFittingType(uval);
    if (targetType == "u8" && uval > 255ULL) {
        return std::to_string(uval) + " > 255 (max of u8), smallest fitting type: " + fitting;
    }
    if (targetType == "u16" && uval > 65535ULL) {
        return std::to_string(uval) + " > 65535 (max of u16), smallest fitting type: " + fitting;
    }
    if (targetType == "u32" && uval > 4294967295ULL) {
        return std::to_string(uval) + " > 4294967295 (max of u32), smallest fitting type: " + fitting;
    }
    if (targetType == "i8" && uval > 127ULL) {
        return std::to_string(uval) + " > 127 (max of i8), smallest fitting type: " + fitting;
    }
    if (targetType == "i16" && uval > 32767ULL) {
        return std::to_string(uval) + " > 32767 (max of i16), smallest fitting type: " + fitting;
    }
    if (targetType == "i32" && uval > 2147483647ULL) {
        return std::to_string(uval) + " > 2147483647 (max of i32), smallest fitting type: " + fitting;
    }
    return "value=" + std::to_string(uval) + ", smallest unsigned fitting type: " + fitting;
}

bool CodeGenDiag::applyFixItToSource(std::string_view source, const DiagFixIt& fixIt, std::string& outPatched) {
    if (fixIt.line == 0 || fixIt.column == 0) {
        return false;
    }

    uint32_t curLine = 1;
    std::size_t lineStartByte = 0;
    bool foundLine = false;

    for (std::size_t i = 0; i < source.size(); ++i) {
        if (curLine == fixIt.line) {
            lineStartByte = i;
            foundLine = true;
            break;
        }
        if (source[i] == '\n') {
            ++curLine;
        }
    }

    if (!foundLine && fixIt.line != 1) {
        return false;
    }
    if (!foundLine) {
        lineStartByte = 0;
    }

    std::size_t lineEndByte = source.find('\n', lineStartByte);
    if (lineEndByte == std::string_view::npos) {
        lineEndByte = source.size();
    }

    const std::string_view lineSlice = source.substr(lineStartByte, lineEndByte - lineStartByte);
    const std::size_t targetCharIdx = static_cast<std::size_t>(fixIt.column - 1);

    std::size_t byteIdx = 0;
    std::size_t charIdx = 0;
    while (byteIdx < lineSlice.size() && charIdx < targetCharIdx) {
        const unsigned char c = static_cast<unsigned char>(lineSlice[byteIdx]);
        std::size_t step = 1;
        if ((c & 0xE0) == 0xC0) step = 2;
        else if ((c & 0xF0) == 0xE0) step = 3;
        else if ((c & 0xF8) == 0xF0) step = 4;
        if (byteIdx + step > lineSlice.size()) {
            step = 1;
        }
        byteIdx += step;
        ++charIdx;
    }

    std::size_t remByteEnd = byteIdx;
    std::size_t remChars = 0;
    while (remByteEnd < lineSlice.size() && remChars < static_cast<std::size_t>(fixIt.length)) {
        const unsigned char c = static_cast<unsigned char>(lineSlice[remByteEnd]);
        std::size_t step = 1;
        if ((c & 0xE0) == 0xC0) step = 2;
        else if ((c & 0xF0) == 0xE0) step = 3;
        else if ((c & 0xF8) == 0xF0) step = 4;
        if (remByteEnd + step > lineSlice.size()) {
            step = 1;
        }
        remByteEnd += step;
        ++remChars;
    }

    const std::size_t absStart = lineStartByte + byteIdx;
    const std::size_t absEnd = lineStartByte + remByteEnd;

    outPatched.clear();
    outPatched.reserve(source.size() + fixIt.replacement.size());
    outPatched.append(source.substr(0, absStart));
    outPatched.append(fixIt.replacement);
    outPatched.append(source.substr(absEnd));
    return true;
}

DryRunResult CodeGenDiag::dryRunPatch(
    std::string_view source,
    const DiagFixIt& fixIt,
    const DiagnoseFn& diagnose
) {
    DryRunResult res;
    if (!diagnose || source.empty()) {
        return res;
    }

    const std::string orig(source);
    if (!applyFixItToSource(orig, fixIt, res.patchedSource)) {
        return res;
    }
    res.applied = true;

    const auto beforeDiags = diagnose(orig);
    const auto afterDiags = diagnose(res.patchedSource);
    res.errorsBefore = beforeDiags.size();
    res.errorsAfter = afterDiags.size();

    std::unordered_multiset<std::string> beforeBag;
    beforeBag.reserve(beforeDiags.size());
    for (const auto& d : beforeDiags) {
        beforeBag.insert(diagnosticFingerprint(d));
    }

    std::unordered_multiset<std::string> afterBag;
    afterBag.reserve(afterDiags.size());
    for (const auto& d : afterDiags) {
        afterBag.insert(diagnosticFingerprint(d));
    }

    for (const auto& fp : beforeBag) {
        const auto it = afterBag.find(fp);
        if (it != afterBag.end()) {
            afterBag.erase(it);
        } else {
            ++res.resolvedErrors;
        }
    }
    res.introducedErrors = afterBag.size();

    return res;
}

void CodeGenDiag::verifyFixIts(
    std::string_view sourcePath,
    std::string_view source,
    std::vector<CodeGenDiagnostic>& diags,
    const ReanalyzeFn& reanalyze
) {
    if (!reanalyze || source.empty() || diags.empty()) {
        return;
    }

    const std::string fullSource(source);
    std::unordered_map<std::string, std::size_t> countCache;
    const std::size_t baselineErrors = reanalyze(fullSource);
    countCache[fullSource] = baselineErrors;

    for (auto& diag : diags) {
        std::vector<DiagFixIt> keptFixes;
        keptFixes.reserve(diag.fixIts.size());

        for (auto& fx : diag.fixIts) {
            if (!fx.filePath.empty() && !sourcePath.empty() && fx.filePath != sourcePath) {
                continue;
            }
            std::string patched;
            if (!applyFixItToSource(fullSource, fx, patched)) {
                continue;
            }

            std::size_t afterErrors = 0;
            const auto cached = countCache.find(patched);
            if (cached != countCache.end()) {
                afterErrors = cached->second;
            } else {
                afterErrors = reanalyze(patched);
                countCache[patched] = afterErrors;
            }

            fx.hasImpactMeasured = true;
            fx.errorsBefore = baselineErrors;
            fx.errorsAfter = afterErrors;

            if (afterErrors < baselineErrors) {
                fx.verified = true;
                keptFixes.push_back(fx);
            } else if (afterErrors == baselineErrors && fx.applicability != FixApplicability::Safe) {
                fx.verified = false;
                keptFixes.push_back(fx);
            }
        }

        diag.fixIts.swap(keptFixes);
    }
}

void CodeGenDiag::verifyFixItsWithDiagnostics(
    std::string_view sourcePath,
    std::string_view source,
    std::vector<CodeGenDiagnostic>& diags,
    const DiagnoseFn& diagnose
) {
    if (!diagnose || source.empty() || diags.empty()) {
        return;
    }

    const std::string fullSource(source);
    std::unordered_map<std::string, std::vector<CodeGenDiagnostic>> diagCache;

    const auto baselineList = diagnose(fullSource);
    const std::size_t baselineErrors = baselineList.size();
    diagCache[fullSource] = baselineList;

    for (auto& diag : diags) {
        std::vector<DiagFixIt> keptFixes;
        keptFixes.reserve(diag.fixIts.size());

        for (auto& fx : diag.fixIts) {
            if (!fx.filePath.empty() && !sourcePath.empty() && fx.filePath != sourcePath) {
                continue;
            }
            std::string patched;
            if (!applyFixItToSource(fullSource, fx, patched)) {
                continue;
            }

            auto cached = diagCache.find(patched);
            if (cached == diagCache.end()) {
                cached = diagCache.emplace(patched, diagnose(patched)).first;
            }

            const auto& afterList = cached->second;
            const std::size_t afterErrors = afterList.size();

            std::unordered_multiset<std::string> beforeBag;
            beforeBag.reserve(baselineList.size());
            for (const auto& d : baselineList) {
                beforeBag.insert(diagnosticFingerprint(d));
            }
            for (const auto& d : afterList) {
                const auto it = beforeBag.find(diagnosticFingerprint(d));
                if (it != beforeBag.end()) {
                    beforeBag.erase(it);
                }
            }

            std::unordered_multiset<std::string> afterBag;
            afterBag.reserve(afterList.size());
            for (const auto& d : afterList) {
                afterBag.insert(diagnosticFingerprint(d));
            }
            for (const auto& d : baselineList) {
                const auto it = afterBag.find(diagnosticFingerprint(d));
                if (it != afterBag.end()) {
                    afterBag.erase(it);
                }
            }
            const std::size_t introduced = afterBag.size();

            fx.hasImpactMeasured = true;
            fx.errorsBefore = baselineErrors;
            fx.errorsAfter = afterErrors;

            if (introduced > 0) {
                continue;
            }
            if (afterErrors < baselineErrors) {
                fx.verified = true;
                keptFixes.push_back(fx);
            } else if (afterErrors == baselineErrors && fx.applicability != FixApplicability::Safe) {
                fx.verified = false;
                keptFixes.push_back(fx);
            }
        }

        diag.fixIts.swap(keptFixes);
    }
}

std::size_t CodeGenDiag::editDistance(std::string_view a, std::string_view b) {
    const auto cpsA = decodeUtf8Codepoints(a);
    const auto cpsB = decodeUtf8Codepoints(b);
    const std::size_t m = cpsA.size();
    const std::size_t n = cpsB.size();
    std::vector<std::size_t> prev(n + 1, 0);
    std::vector<std::size_t> curr(n + 1, 0);

    for (std::size_t j = 0; j <= n; ++j) {
        prev[j] = j;
    }

    for (std::size_t i = 1; i <= m; ++i) {
        curr[0] = i;
        for (std::size_t j = 1; j <= n; ++j) {
            const std::size_t cost = (cpsA[i - 1] == cpsB[j - 1]) ? 0 : 1;
            curr[j] = std::min({
                prev[j] + 1,
                curr[j - 1] + 1,
                prev[j - 1] + cost
            });
        }
        prev.swap(curr);
    }

    return prev[n];
}

std::string CodeGenDiag::findClosestMatch(
    std::string_view target,
    const std::vector<std::string>& candidates
) {
    const std::size_t targetChars = utf8Length(target);
    if (targetChars < 2 || candidates.empty()) {
        return {};
    }

    std::string best;
    const std::size_t maxAllowedDist = std::max<std::size_t>(1, targetChars / 3);
    std::size_t bestDist = maxAllowedDist + 1;

    for (const auto& cand : candidates) {
        if (cand.empty()) {
            continue;
        }
        const std::size_t dist = editDistance(target, cand);
        if (dist <= maxAllowedDist && dist < bestDist) {
            bestDist = dist;
            best = cand;
        }
    }

    return best;
}

std::vector<std::string> CodeGenDiag::mergeWithPool(
    const std::vector<std::string>& primary,
    const std::vector<std::string>& fallbackPool
) {
    std::vector<std::string> merged = primary;
    merged.reserve(primary.size() + fallbackPool.size());
    for (const auto& item : fallbackPool) {
        if (std::find(merged.begin(), merged.end(), item) == merged.end()) {
            merged.push_back(item);
        }
    }
    return merged;
}

std::string CodeGenDiag::extractLineFromSource(std::string_view source, uint32_t targetLine) {
    if (source.empty() || targetLine == 0) {
        return {};
    }
    uint32_t currentLine = 1;
    std::size_t start = 0;
    bool found = false;

    for (std::size_t i = 0; i < source.size(); ++i) {
        if (currentLine == targetLine) {
            start = i;
            found = true;
            break;
        }
        if (source[i] == '\n') {
            ++currentLine;
        }
    }

    if (!found) {
        return {};
    }

    std::size_t end = source.find('\n', start);
    if (end == std::string_view::npos) {
        end = source.size();
    }
    if (end > start && source[end - 1] == '\r') {
        --end;
    }
    return std::string(source.substr(start, end - start));
}

std::string CodeGenDiag::expandTabs(std::string_view lineText, std::size_t tabWidth) {
    std::string out;
    out.reserve(lineText.size());
    std::size_t visualCol = 0;

    for (std::size_t i = 0; i < lineText.size(); ++i) {
        const unsigned char c = static_cast<unsigned char>(lineText[i]);
        if (c == '\t') {
            const std::size_t step = tabWidth - (visualCol % tabWidth);
            const std::size_t spaces = (step == 0 ? tabWidth : step);
            out.append(spaces, ' ');
            visualCol += spaces;
        } else if ((c & 0x80) == 0) {
            out.push_back(static_cast<char>(c));
            ++visualCol;
        } else {
            std::size_t seqLen = 1;
            if ((c & 0xE0) == 0xC0) seqLen = 2;
            else if ((c & 0xF0) == 0xE0) seqLen = 3;
            else if ((c & 0xF8) == 0xF0) seqLen = 4;

            if (i + seqLen > lineText.size()) {
                seqLen = 1;
            }
            out.append(lineText.substr(i, seqLen));
            ++visualCol;
            i += (seqLen - 1);
        }
    }

    return out;
}

void CodeGenDiag::populateContextLines(CodeGenDiagnostic& d, std::string_view sourceOrLine) {
    if (sourceOrLine.empty()) {
        return;
    }
    if (sourceOrLine.find('\n') == std::string_view::npos) {
        d.sourceLine = std::string(sourceOrLine);
        return;
    }
    d.sourceLine = extractLineFromSource(sourceOrLine, d.line);
    if (d.line > 1) {
        d.prevLine = extractLineFromSource(sourceOrLine, d.line - 1);
    }
    d.nextLine = extractLineFromSource(sourceOrLine, d.line + 1);
}

std::size_t CodeGenDiag::displayColumnIndex(
    std::string_view lineText,
    uint32_t column1Based,
    std::size_t tabWidth
) {
    if (column1Based <= 1 || lineText.empty()) {
        return 0;
    }
    const std::size_t targetChar = static_cast<std::size_t>(column1Based - 1);
    std::size_t byteIdx = 0;
    std::size_t charCount = 0;
    std::size_t visualCol = 0;

    while (byteIdx < lineText.size() && charCount < targetChar) {
        const unsigned char c = static_cast<unsigned char>(lineText[byteIdx]);
        if (c == '\t') {
            const std::size_t step = tabWidth - (visualCol % tabWidth);
            visualCol += (step == 0 ? tabWidth : step);
            ++byteIdx;
            ++charCount;
        } else if ((c & 0x80) == 0) {
            ++visualCol;
            ++byteIdx;
            ++charCount;
        } else {
            std::size_t seqLen = 1;
            if ((c & 0xE0) == 0xC0) seqLen = 2;
            else if ((c & 0xF0) == 0xE0) seqLen = 3;
            else if ((c & 0xF8) == 0xF0) seqLen = 4;

            if (byteIdx + seqLen > lineText.size()) {
                seqLen = 1;
            }
            ++visualCol;
            byteIdx += seqLen;
            ++charCount;
        }
    }

    return visualCol;
}

std::string CodeGenDiag::escapeInlinePreview(std::string_view text) {
    std::string out;
    out.reserve(text.size());
    for (char c : text) {
        if (c == '\n') {
            out.append("\\n");
        } else if (c == '\r') {
            out.append("\\r");
        } else if (c == '\t') {
            out.append("\\t");
        } else {
            out.push_back(c);
        }
    }
    return out;
}

const char* CodeGenDiag::severityLabel(CodeGenSeverity sev) noexcept {
    switch (sev) {
        case CodeGenSeverity::Error:
            return "error";
        case CodeGenSeverity::Warning:
            return "warning";
        case CodeGenSeverity::Note:
            return "note";
        default:
            return "error";
    }
}

const char* CodeGenDiag::applicabilityLabel(FixApplicability app) noexcept {
    switch (app) {
        case FixApplicability::Safe:
            return "Safe";
        case FixApplicability::MaybeIncorrect:
            return "MaybeIncorrect";
        case FixApplicability::HasPlaceholders:
            return "HasPlaceholders";
        default:
            return "Safe";
    }
}

void CodeGenDiag::finalizeDefaults(CodeGenDiagnostic& d) {
    if (d.code.empty()) {
        d.code = "C000";
    }
    if (d.filePath.empty()) {
        d.filePath = "<input>";
    }
    if (d.line == 0) {
        d.line = 1;
    }
    if (d.column == 0) {
        d.column = 1;
    }
    if (d.length == 0) {
        d.length = 1;
    }
    if (d.message.empty()) {
        d.message = "code generation error in stobx IR lowering";
    }
    if (d.suggestion.empty()) {
        d.suggestion = "this item does not exist at all — try declaring it or checking its name and type";
    }
    if (d.note.empty()) {
        d.note = "this diagnostic occurred while lowering stobx AST to LLVM IR";
    }
    if (d.help.empty()) {
        d.help = "review the surrounding declaration or expression and try again";
    }
}

CodeGenDiagnostic CodeGenDiag::makeUndefinedVariable(
    std::string_view filePath,
    std::string_view varName,
    const std::vector<std::string>& candidates,
    uint32_t line,
    uint32_t column,
    std::string_view sourceOrLine
) {
    CodeGenDiagnostic d;
    d.code = "C001";
    d.filePath = std::string(filePath);
    d.line = line;
    d.column = column;
    d.length = static_cast<uint32_t>(std::max<std::size_t>(1, utf8Length(varName)));
    d.severity = CodeGenSeverity::Error;
    d.rootCauseSymbol = std::string(varName);
    d.message = "use of undeclared variable '" + std::string(varName) + "'";
    d.note = "variable '" + std::string(varName) + "' is not visible in the current scope";
    d.help = "declare the variable before use or fix its spelling";
    d.whyChain = "identifier '" + std::string(varName) + "' failed scope lookup during IR lowering";

    const std::string habit = suggestCrossLanguageHabit(varName, HabitDomain::Value);
    if (!habit.empty()) {
        d.suggestion = "'" + std::string(varName) + "' looks like another language habit — in stobx try '" + habit + "'";
        d.previewBefore = std::string(varName);
        d.previewAfter = habit;
        d.fixIts.push_back(DiagFixIt{
            d.filePath, d.line, d.column, d.length, habit, FixApplicability::MaybeIncorrect, false, false, 0, 0
        });
    } else if (containsCaseInsensitive(varName, builtinPrimitiveTypes())) {
        d.suggestion = "'" + std::string(varName) + "' matches a type name — declare a variable with 'let' or choose another name";
        d.previewBefore = std::string(varName);
        d.previewAfter = "let " + std::string(varName) + "_var = 0";
    } else if (containsExact(varName, builtinKeywords())) {
        d.suggestion = "'" + std::string(varName) + "' is a reserved keyword — choose a non-keyword variable name";
        d.previewBefore = std::string(varName);
        d.previewAfter = "let value = 0";
    } else {
        std::string closest = findClosestMatch(varName, candidates);
        if (closest.empty()) {
            closest = findClosestMatch(varName, builtinValueKeywords());
        }
        if (!closest.empty()) {
            d.suggestion = "did you mean '" + closest + "'?";
            d.previewBefore = std::string(varName);
            d.previewAfter = closest;
            d.fixIts.push_back(DiagFixIt{
                d.filePath, d.line, d.column, d.length, closest, FixApplicability::MaybeIncorrect, false, false, 0, 0
            });
        } else {
           
d.previewBefore = std::string(varName);
d.previewAfter = "let " + std::string(varName) + " = 0; /* then use " + std::string(varName) + " */";
d.fixIts.push_back(DiagFixIt{
    d.filePath, d.line, 1u, 0u, "let " + std::string(varName) + " = 0;\n",
    FixApplicability::HasPlaceholders, false, false, 0, 0
});


        }
    }

    populateContextLines(d, sourceOrLine);
    finalizeDefaults(d);
    return d;
}

CodeGenDiagnostic CodeGenDiag::makeAssignToConst(
    std::string_view filePath,
    std::string_view varName,
    uint32_t line,
    uint32_t column,
    std::string_view sourceOrLine,
    uint32_t declLine,
    uint32_t declColumn,
    uint32_t declLength
) {
    CodeGenDiagnostic d;
    d.code = "C002";
    d.filePath = std::string(filePath);
    d.line = line;
    d.column = column;
    d.length = static_cast<uint32_t>(std::max<std::size_t>(1, utf8Length(varName)));
    d.severity = CodeGenSeverity::Error;
    d.rootCauseSymbol = std::string(varName);
    d.message = "cannot assign to constant variable '" + std::string(varName) + "'";
    d.suggestion = "this binding is constant — try declaring it with 'let mut' if mutation is intended";
    d.previewBefore = "const " + std::string(varName) + " = ...";
    d.previewAfter = "let mut " + std::string(varName) + " = ...";
    d.note = "'" + std::string(varName) + "' cannot be modified after initialization";
    d.help = "use 'let mut' on the declaration or remove the reassignment";
    d.whyChain = "reassignment targeted '" + std::string(varName) + "' which is marked immutable/const";

    if (declLine > 0) {
        const uint32_t safeDeclCol = (declColumn > 0 ? declColumn : 1u);
        const uint32_t safeDeclLen = (declLength > 0 ? declLength : 5u);
        d.secondaryLabels.push_back(DiagSecondaryLabel{
            d.filePath, declLine, safeDeclCol, safeDeclLen,
            "declared constant here"
        });
        if (declLength > 0) {
            d.fixIts.push_back(DiagFixIt{
                d.filePath, declLine, safeDeclCol, safeDeclLen, "let mut",
                FixApplicability::MaybeIncorrect, false, false, 0, 0
            });
        }
    }

    populateContextLines(d, sourceOrLine);
    finalizeDefaults(d);
    return d;
}

CodeGenDiagnostic CodeGenDiag::makeUndefinedFunction(
    std::string_view filePath,
    std::string_view fnName,
    const std::vector<std::string>& candidates,
    uint32_t line,
    uint32_t column,
    std::string_view sourceOrLine
) {
    CodeGenDiagnostic d;
    d.code = "C003";
    d.filePath = std::string(filePath);
    d.line = line;
    d.column = column;
    d.length = static_cast<uint32_t>(std::max<std::size_t>(1, utf8Length(fnName)));
    d.severity = CodeGenSeverity::Error;
    d.rootCauseSymbol = std::string(fnName);
    d.message = "call to undeclared function '" + std::string(fnName) + "'";
    d.note = "no function named '" + std::string(fnName) + "' exists in the current module or imports";
    d.help = "declare the function with 'fn' or check its module import";
    d.whyChain = "call expression invoked '" + std::string(fnName) + "' which has no LLVM function declaration";

    const std::string habit = suggestCrossLanguageHabit(fnName, HabitDomain::Function);
    std::string closest = !habit.empty() ? habit : findClosestMatch(fnName, candidates);
    if (closest.empty()) {
        closest = findClosestMatch(fnName, {"pri", "main"});
    }

    if (!closest.empty()) {
        d.suggestion = "did you mean function '" + closest + "'?";
        d.previewBefore = std::string(fnName) + "(...)";
        d.previewAfter = closest + "(...)";
        d.fixIts.push_back(DiagFixIt{
            d.filePath, d.line, d.column, d.length, closest, FixApplicability::MaybeIncorrect, false, false, 0, 0
        });
    } else {
        d.suggestion = "this function does not exist at all — try defining 'fn " +
                       std::string(fnName) + "() do ... end' first";
        d.previewBefore = std::string(fnName) + "()";
        d.previewAfter = "fn " + std::string(fnName) + "() do return 0; end";
        d.fixIts.push_back(DiagFixIt{
            d.filePath, d.line, 1u, 0u,
            "fn " + std::string(fnName) + "() do return 0; end\n",
            FixApplicability::HasPlaceholders, false, false, 0, 0
        });
    }

    populateContextLines(d, sourceOrLine);
    finalizeDefaults(d);
    return d;
}

CodeGenDiagnostic CodeGenDiag::makeArgCountMismatch(
    std::string_view filePath,
    std::string_view fnName,
    std::size_t expected,
    std::size_t got,
    uint32_t line,
    uint32_t column,
    std::string_view sourceOrLine,
    uint32_t fnDeclLine,
    uint32_t fnDeclColumn
) {
    CodeGenDiagnostic d;
    d.code = "C004";
    d.filePath = std::string(filePath);
    d.line = line;
    d.column = column;
    d.length = static_cast<uint32_t>(std::max<std::size_t>(1, utf8Length(fnName)));
    d.severity = CodeGenSeverity::Error;
    d.message = "argument count mismatch in call to '" + std::string(fnName) +
                "': expected " + std::to_string(expected) + ", got " + std::to_string(got);
    d.suggestion = "pass " + std::to_string(expected) + " argument(s) — try matching the function's parameter list";
    d.previewBefore = std::string(fnName) + "(... /* " + std::to_string(got) + " args */)";
    d.previewAfter = std::string(fnName) + "(... /* " + std::to_string(expected) + " args */)";
    d.note = "'" + std::string(fnName) + "' expects " + std::to_string(expected) + " argument(s)";
    d.help = "adjust the argument count at the call site";
    d.whyChain = "call site passed " + std::to_string(got) + " values while declaration requires " +
                 std::to_string(expected);

    if (fnDeclLine > 0) {
        d.secondaryLabels.push_back(DiagSecondaryLabel{
            d.filePath, fnDeclLine, (fnDeclColumn > 0 ? fnDeclColumn : 1u),
            static_cast<uint32_t>(std::max<std::size_t>(1, utf8Length(fnName))),
            "function defined with " + std::to_string(expected) + " parameter(s) here"
        });
    }

    populateContextLines(d, sourceOrLine);
    finalizeDefaults(d);
    return d;
}

CodeGenDiagnostic CodeGenDiag::makeIncompatibleCast(
    std::string_view filePath,
    std::string_view fromType,
    std::string_view toType,
    std::string_view exprText,
    uint32_t line,
    uint32_t column,
    std::string_view sourceOrLine
) {
    CodeGenDiagnostic d;
    d.code = "C005";
    d.filePath = std::string(filePath);
    d.line = line;
    d.column = column;
    d.length = static_cast<uint32_t>(std::max<std::size_t>(
        1, exprText.empty() ? utf8Length(toType) : utf8Length(exprText)
    ));
    d.severity = CodeGenSeverity::Error;
    d.fromPoisonType = isPoisonType(fromType) || isPoisonType(toType);
    d.message = "incompatible type conversion (" + formatTypeDiff(toType, fromType) + ")";
    d.suggestion = "direct conversion is not available — try casting explicitly with 'as " +
                   std::string(toType) + "'";
    d.note = "types '" + std::string(fromType) + "' and '" + std::string(toType) + "' are not directly compatible";
    d.help = "use 'as' when converting compatible numeric or pointer types";
    d.whyChain = "LLVM IR type check failed: " + formatTypeDiff(toType, fromType);

    if (!exprText.empty()) {
        const std::string targetExpr(exprText);
        d.previewBefore = targetExpr;
        d.previewAfter = "(" + targetExpr + " as " + std::string(toType) + ")";
        d.fixIts.push_back(DiagFixIt{
            d.filePath, d.line, d.column, d.length,
            "(" + targetExpr + " as " + std::string(toType) + ")",
            FixApplicability::MaybeIncorrect, false, false, 0, 0
        });
    } else {
        d.previewBefore = std::string(fromType);
        d.previewAfter = "as " + std::string(toType);
    }

    populateContextLines(d, sourceOrLine);
    finalizeDefaults(d);
    return d;
}

CodeGenDiagnostic CodeGenDiag::makeUnknownType(
    std::string_view filePath,
    std::string_view typeName,
    const std::vector<std::string>& candidates,
    uint32_t line,
    uint32_t column,
    std::string_view sourceOrLine
) {
    CodeGenDiagnostic d;
    d.code = "C006";
    d.filePath = std::string(filePath);
    d.line = line;
    d.column = column;
    d.length = static_cast<uint32_t>(std::max<std::size_t>(1, utf8Length(typeName)));
    d.severity = CodeGenSeverity::Error;
    d.rootCauseSymbol = std::string(typeName);
    d.message = "unknown data type '" + std::string(typeName) + "'";
    d.note = "'" + std::string(typeName) + "' is not a defined primitive, struct, union, or enum type";
    d.help = "use a valid type (i8..i64, u8..u64, usize, isize, f32, f64, bool, char, string) or declare it";
    d.whyChain = "type resolver could not map '" + std::string(typeName) + "' to an LLVM type";

    const std::string habit = suggestCrossLanguageHabit(typeName, HabitDomain::Type);
    const auto pool = mergeWithPool(candidates, builtinPrimitiveTypes());
    const std::string closest = !habit.empty() ? habit : findClosestMatch(typeName, pool);

    if (!closest.empty()) {
        d.suggestion = "did you mean type '" + closest + "'?";
        d.previewBefore = std::string(typeName);
        d.previewAfter = closest;
        d.fixIts.push_back(DiagFixIt{
            d.filePath, d.line, d.column, d.length, closest,
            FixApplicability::MaybeIncorrect, false, false, 0, 0
        });
    } else {
        d.suggestion = "this type does not exist at all — try declaring 'struct " +
                       std::string(typeName) + " do ... end' or use a valid type";
        d.previewBefore = std::string(typeName);
        d.previewAfter = "i64";
    }

    populateContextLines(d, sourceOrLine);
    finalizeDefaults(d);
    return d;
}

CodeGenDiagnostic CodeGenDiag::makeInvalidFieldAccess(
    std::string_view filePath,
    std::string_view structName,
    std::string_view fieldName,
    const std::vector<std::string>& availableFields,
    uint32_t line,
    uint32_t column,
    std::string_view sourceOrLine
) {
    CodeGenDiagnostic d;
    d.code = "C007";
    d.filePath = std::string(filePath);
    d.line = line;
    d.column = column;
    d.length = static_cast<uint32_t>(std::max<std::size_t>(1, utf8Length(fieldName)));
    d.severity = CodeGenSeverity::Error;
    d.fromPoisonType = isPoisonType(structName);
    d.message = "no field '" + std::string(fieldName) + "' on '" + std::string(structName) + "'";
    d.note = "field '" + std::string(fieldName) + "' is not declared in '" + std::string(structName) + "'";
    d.help = "check the fields declared in '" + std::string(structName) + "'";
    d.whyChain = "GEP field lookup failed on aggregate type '" + std::string(structName) + "'";

    const std::string closest = findClosestMatch(fieldName, availableFields);
    if (!closest.empty()) {
        d.suggestion = "did you mean field '" + closest + "'?";
        d.previewBefore = "." + std::string(fieldName);
        d.previewAfter = "." + closest;
        d.fixIts.push_back(DiagFixIt{
            d.filePath, d.line, d.column, d.length, closest, FixApplicability::MaybeIncorrect, false, false, 0, 0
        });
    } else {
        d.suggestion = "this field does not exist at all on '" + std::string(structName) +
                       "' — try adding it to the struct or using a declared field";
        d.previewBefore = "." + std::string(fieldName);
        d.previewAfter = "." + std::string(fieldName);
    }

    populateContextLines(d, sourceOrLine);
    finalizeDefaults(d);
    return d;
}

CodeGenDiagnostic CodeGenDiag::makeLoopControlOutsideLoop(
    std::string_view filePath,
    std::string_view keyword,
    uint32_t line,
    uint32_t column,
    std::string_view sourceOrLine
) {
    CodeGenDiagnostic d;
    d.code = "C008";
    d.filePath = std::string(filePath);
    d.line = line;
    d.column = column;
    d.length = static_cast<uint32_t>(std::max<std::size_t>(1, utf8Length(keyword)));
    d.severity = CodeGenSeverity::Error;
    d.message = "'" + std::string(keyword) + "' cannot be used outside a loop";
    d.suggestion = "no loop surrounds this statement — try wrapping it inside 'while', 'for', or 'loop'";
    d.previewBefore = std::string(keyword) + ";";
    d.previewAfter = "while cond do " + std::string(keyword) + "; end";
    d.note = "'" + std::string(keyword) + "' only targets an enclosing loop";
    d.help = "use 'return' to exit a function instead";
    d.whyChain = "loop exit stack is empty when lowering '" + std::string(keyword) + "'";

    populateContextLines(d, sourceOrLine);
    finalizeDefaults(d);
    return d;
}

CodeGenDiagnostic CodeGenDiag::makeMissingReturnPaths(
    std::string_view filePath,
    std::string_view fnName,
    std::string_view returnType,
    uint32_t line,
    uint32_t column,
    std::string_view sourceOrLine,
    std::string_view cfgCounterexample
) {
    CodeGenDiagnostic d;
    d.code = "C009";
    d.filePath = std::string(filePath);
    d.line = line;
    d.column = column;
    d.length = static_cast<uint32_t>(std::max<std::size_t>(1, utf8Length(fnName)));
    d.severity = CodeGenSeverity::Error;
    d.message = "not all control-flow paths return a value in '" + std::string(fnName) + "'";
    d.suggestion = "not all branches return '" + std::string(returnType) +
                   "' — try adding a 'return' at the end of every branch";
    d.previewBefore = "if cond do return 1; end";
    d.previewAfter = "if cond do return 1; else return 0; end";
    d.note = "function '" + std::string(fnName) + "' has return type '" + std::string(returnType) + "'";
    d.help = "ensure every reachable path returns a '" + std::string(returnType) + "' value";
    d.whyChain = "control-flow graph reached function exit without terminator returning '" +
                 std::string(returnType) + "'";
    if (!cfgCounterexample.empty()) {
        d.counterexample = std::string(cfgCounterexample);
    }

    populateContextLines(d, sourceOrLine);
    finalizeDefaults(d);
    return d;
}

CodeGenDiagnostic CodeGenDiag::makeNonBoolCondition(
    std::string_view filePath,
    std::string_view constructName,
    std::string_view actualType,
    std::string_view condText,
    uint32_t line,
    uint32_t column,
    std::string_view sourceOrLine
) {
    CodeGenDiagnostic d;
    d.code = "C010";
    d.filePath = std::string(filePath);
    d.line = line;
    d.column = column;
    d.length = static_cast<uint32_t>(std::max<std::size_t>(
        1, condText.empty() ? utf8Length(actualType) : utf8Length(condText)
    ));
    d.severity = CodeGenSeverity::Error;
    d.fromPoisonType = isPoisonType(actualType);
    d.message = "condition in '" + std::string(constructName) +
                "' must be 'bool' (" + formatTypeDiff("bool", actualType) + ")";
    d.suggestion = "expression is not 'bool' — try comparing with '!= 0' or using 'and', 'or', 'not'";
    d.note = "'" + std::string(constructName) + "' and logical operators require a boolean condition";
    d.help = "use ==, !=, <, >, <=, >=, and, or, or not";
    d.whyChain = "branch condition in '" + std::string(constructName) + "' has type '" +
                 std::string(actualType) + "' instead of i1/bool";

    if (!condText.empty()) {
        const std::string targetCond(condText);
        d.previewBefore = targetCond;
        d.previewAfter = "(" + targetCond + " != 0)";
        d.fixIts.push_back(DiagFixIt{
            d.filePath, d.line, d.column, d.length, "(" + targetCond + " != 0)",
            FixApplicability::MaybeIncorrect, false, false, 0, 0
        });
    } else {
        d.previewBefore = std::string(actualType);
        d.previewAfter = "bool";
    }

    populateContextLines(d, sourceOrLine);
    finalizeDefaults(d);
    return d;
}

CodeGenDiagnostic CodeGenDiag::makeInvalidLiteral(
    std::string_view filePath,
    std::string_view literalKindLabel,
    std::string_view rawLiteral,
    uint32_t line,
    uint32_t column,
    std::string_view sourceOrLine,
    std::string_view targetType
) {
    CodeGenDiagnostic d;
    d.code = "C011";
    d.filePath = std::string(filePath);
    d.line = line;
    d.column = column;
    d.length = static_cast<uint32_t>(std::max<std::size_t>(1, utf8Length(rawLiteral)));
    d.severity = CodeGenSeverity::Error;
    d.message = "invalid " + std::string(literalKindLabel) + " literal '" + std::string(rawLiteral) + "'";
    d.suggestion = "literal is out of range or malformed — try valid digits for its base (0x/0o/0b/decimal)";
    d.previewBefore = std::string(rawLiteral);
    d.previewAfter = "0";
    d.trace = traceLiteralRangeAndType(rawLiteral, targetType);
    d.note = "literal could not be represented cleanly in LLVM IR";
    d.help = "check prefix (0x, 0o, 0b), digits, and numeric width limits";
    d.whyChain = "literal parser/lowerer rejected '" + std::string(rawLiteral) + "' (" +
                 std::string(literalKindLabel) + ")";

    populateContextLines(d, sourceOrLine);
    finalizeDefaults(d);
    return d;
}

CodeGenDiagnostic CodeGenDiag::makeUnsupportedOperator(
    std::string_view filePath,
    std::string_view op,
    std::string_view contextType,
    std::string_view exprText,
    uint32_t line,
    uint32_t column,
    std::string_view sourceOrLine
) {
    CodeGenDiagnostic d;
    d.code = "C012";
    d.filePath = std::string(filePath);
    d.line = line;
    d.column = column;
    d.length = static_cast<uint32_t>(std::max<std::size_t>(
        1, exprText.empty() ? utf8Length(op) : utf8Length(exprText)
    ));
    d.severity = CodeGenSeverity::Error;
    d.fromPoisonType = isPoisonType(contextType);
    d.message = "unsupported operator '" + std::string(op) + "' for type '" +
                std::string(contextType) + "'";

    const std::string stobxAlt = suggestStobxOperator(op);
    d.whyChain = "no IR lowering rule for operator '" + std::string(op) + "' on type '" +
                 std::string(contextType) + "'";

    if (!stobxAlt.empty()) {
        d.suggestion = "in stobx use '" + stobxAlt + "' instead of '" + std::string(op) + "'";
        if (!exprText.empty()) {
            const std::string rewritten = rewriteOperator(op, exprText);
            d.previewBefore = std::string(exprText);
            d.previewAfter = rewritten;
            d.fixIts.push_back(DiagFixIt{
                d.filePath, d.line, d.column, d.length,
                rewritten,
                FixApplicability::MaybeIncorrect, false, false, 0, 0
            });
        } else {
            d.previewBefore = std::string(op);
            d.previewAfter = stobxAlt;
        }
    } else {
        d.suggestion = "operator '" + std::string(op) + "' does not apply to '" +
                       std::string(contextType) + "' — try casting with 'as' or using a valid operator";
        if (!exprText.empty()) {
            const std::string targetExpr(exprText);
            d.previewBefore = targetExpr;
            d.previewAfter = "(" + targetExpr + ")";
            d.fixIts.push_back(DiagFixIt{
                d.filePath, d.line, d.column, d.length,
                "(" + targetExpr + ")",
                FixApplicability::MaybeIncorrect, false, false, 0, 0
            });
        } else {
            d.previewBefore = std::string(op);
            d.previewAfter = "as " + std::string(contextType);
        }
    }

    d.note = "operator validity depends on operand type (integer, float, pointer, or bool)";
    d.help = "check operand types or cast explicitly with 'as'";

    populateContextLines(d, sourceOrLine);
    finalizeDefaults(d);
    return d;
}

CodeGenDiagnostic CodeGenDiag::makeDuplicateSymbol(
    std::string_view filePath,
    std::string_view symbolKind,
    std::string_view symbolName,
    uint32_t line,
    uint32_t column,
    std::string_view sourceOrLine,
    uint32_t firstDeclLine,
    uint32_t firstDeclColumn
) {
    CodeGenDiagnostic d;
    d.code = "C013";
    d.filePath = std::string(filePath);
    d.line = line;
    d.column = column;
    d.length = static_cast<uint32_t>(std::max<std::size_t>(1, utf8Length(symbolName)));
    d.severity = CodeGenSeverity::Error;
    d.rootCauseSymbol = std::string(symbolName);
    d.message = "duplicate " + std::string(symbolKind) + " '" + std::string(symbolName) + "'";
    d.suggestion = "'" + std::string(symbolName) + "' already exists in this scope — try renaming it";
    d.previewBefore = std::string(symbolName);
    d.previewAfter = std::string(symbolName) + "_alt";
    d.note = "another " + std::string(symbolKind) + " named '" + std::string(symbolName) +
             "' is already declared in this scope";
    d.help = "use a unique identifier or place it in another scope/module";
    d.whyChain = "symbol table already contains '" + std::string(symbolName) + "' in current scope";

    if (firstDeclLine > 0) {
        d.secondaryLabels.push_back(DiagSecondaryLabel{
            d.filePath, firstDeclLine, (firstDeclColumn > 0 ? firstDeclColumn : 1u), d.length,
            "first defined here"
        });
    }
    d.fixIts.push_back(DiagFixIt{
        d.filePath, d.line, d.column, d.length, std::string(symbolName) + "_alt",
        FixApplicability::HasPlaceholders, false, false, 0, 0
    });

    populateContextLines(d, sourceOrLine);
    finalizeDefaults(d);
    return d;
}

CodeGenDiagnostic CodeGenDiag::makeDivideByZero(
    std::string_view filePath,
    std::string_view op,
    std::string_view exprText,
    uint32_t line,
    uint32_t column,
    std::string_view sourceOrLine,
    std::string_view divisorWitness
) {
    CodeGenDiagnostic d;
    d.code = "C014";
    d.filePath = std::string(filePath);
    d.line = line;
    d.column = column;
    d.length = static_cast<uint32_t>(std::max<std::size_t>(1, utf8Length(op)));
    d.severity = CodeGenSeverity::Error;
    d.message = "attempt to use '" + std::string(op) + "' with constant zero divisor";
    d.suggestion = "divisor evaluates to zero — try guarding or replacing with a non-zero value";
    const std::string targetExpr = exprText.empty() ? ("x " + std::string(op) + " 0") : std::string(exprText);
    d.previewBefore = targetExpr;
    d.previewAfter = "if denom != 0 do " + targetExpr + " end";
    d.trace = traceConstantZeroDivisor(exprText);
    d.note = "division or remainder by zero causes undefined behavior in LLVM IR";
    d.help = "ensure the divisor is non-zero before executing '" + std::string(op) + "'";
    d.whyChain = "divisor folded to 0 before '" + std::string(op) + "' lowering";
    if (!divisorWitness.empty()) {
        d.counterexample = std::string(divisorWitness);
    }

    populateContextLines(d, sourceOrLine);
    finalizeDefaults(d);
    return d;
}

std::string CodeGenDiag::format(const CodeGenDiagnostic& diag, bool useColor) {
    CodeGenDiagnostic safeDiag = diag;
    finalizeDefaults(safeDiag);

    const char* noColorVal = std::getenv("NO_COLOR");
    const bool noColorEnv = (noColorVal != nullptr && noColorVal[0] != '\0');
    const bool activeColor = useColor && !noColorEnv;

    const char* reset = activeColor ? "\033[0m" : "";
    const char* boldRed = activeColor ? "\033[1;31m" : "";
    const char* boldYellow = activeColor ? "\033[1;33m" : "";
    const char* boldCyan = activeColor ? "\033[1;36m" : "";
    const char* boldGreen = activeColor ? "\033[1;32m" : "";
    const char* dim = activeColor ? "\033[2m" : "";

    const char* sevColor = (safeDiag.severity == CodeGenSeverity::Warning) ? boldYellow : boldRed;

    std::ostringstream out;
    out << sevColor << severityLabel(safeDiag.severity) << "[" << safeDiag.code << "]" << reset
        << ": " << safeDiag.message
        << " (" << errorUrl(safeDiag.code) << ")\n";

    out << "  " << boldCyan << "-->" << reset << " "
        << safeDiag.filePath
        << ":" << safeDiag.line << ":" << safeDiag.column << "\n";

    if (!safeDiag.sourceLine.empty()) {
        const uint32_t maxLineNum = safeDiag.line + (safeDiag.nextLine.empty() ? 0u : 1u);
        const std::size_t gutterWidth = std::to_string(maxLineNum).size();
        const std::string pad(gutterWidth + 2, ' ');
        const std::size_t caretCol = displayColumnIndex(safeDiag.sourceLine, safeDiag.column, 4);
        const std::string carets(std::max<uint32_t>(1, safeDiag.length), '^');

        const std::string prevExpanded = expandTabs(safeDiag.prevLine, 4);
        const std::string curExpanded = expandTabs(safeDiag.sourceLine, 4);
        const std::string nextExpanded = expandTabs(safeDiag.nextLine, 4);

        out << pad << boldCyan << "|" << reset << "\n";

        if (!prevExpanded.empty() && safeDiag.line > 1) {
            const std::string prevStr = std::to_string(safeDiag.line - 1);
            out << std::string(gutterWidth - prevStr.size() + 1, ' ')
                << dim << prevStr << " | " << prevExpanded << reset << "\n";
        }

        const std::string curStr = std::to_string(safeDiag.line);
        out << std::string(gutterWidth - curStr.size() + 1, ' ')
            << boldCyan << curStr << " |" << reset << " " << curExpanded << "\n";

        out << pad << boldCyan << "|" << reset << " "
            << std::string(caretCol, ' ')
            << sevColor << carets << reset << "\n";

        if (!nextExpanded.empty()) {
            const std::string nextStr = std::to_string(safeDiag.line + 1);
            out << std::string(gutterWidth - nextStr.size() + 1, ' ')
                << dim << nextStr << " | " << nextExpanded << reset << "\n";
        }
    }

    for (const auto& sec : safeDiag.secondaryLabels) {
        out << "  " << boldCyan << ":::" << reset << " "
            << (sec.filePath.empty() ? safeDiag.filePath : sec.filePath)
            << ":" << sec.line << ":" << sec.column
            << " — " << sec.label << "\n";
    }

    out << "   = suggestion: " << safeDiag.suggestion << "\n";
    out << "   = preview:\n";
    out << "     " << boldRed << "- before: "
        << escapeInlinePreview(safeDiag.previewBefore.empty() ? "<current>" : safeDiag.previewBefore)
        << reset << "\n";
    out << "     " << boldGreen << "+ after : "
        << escapeInlinePreview(safeDiag.previewAfter.empty() ? "<suggested>" : safeDiag.previewAfter)
        << reset << "\n";

    if (!safeDiag.trace.empty()) {
        out << "   = trace: " << safeDiag.trace << "\n";
    }

    if (!safeDiag.fixIts.empty()) {
        const auto& fx = safeDiag.fixIts.front();
        const std::string escapedRep = escapeInlinePreview(fx.replacement);
        if (fx.length == 0) {
            out << "   = fix-it [" << applicabilityLabel(fx.applicability)
                << (fx.verified ? ", verified" : "")
                << "]: insert at " << fx.line << ":" << fx.column
                << " '" << escapedRep << "'\n";
        } else {
            out << "   = fix-it [" << applicabilityLabel(fx.applicability)
                << (fx.verified ? ", verified" : "")
                << "]: replace len=" << fx.length << " at " << fx.line << ":" << fx.column
                << " with '" << escapedRep << "'\n";
        }
        if (fx.hasImpactMeasured && fx.errorsAfter < fx.errorsBefore) {
            const std::size_t removed = fx.errorsBefore - fx.errorsAfter;
            out << "   = impact: applying this fix removes " << removed
                << " error(s) (" << fx.errorsBefore << " -> " << fx.errorsAfter << ")\n";
        }
    }

    if (!safeDiag.counterexample.empty()) {
        out << "   = counterexample: " << safeDiag.counterexample << "\n";
    }
    if (!safeDiag.whyChain.empty()) {
        out << "   = why: " << safeDiag.whyChain << "\n";
    }

    out << "   = note: " << safeDiag.note << "\n";
    out << "   = help: " << safeDiag.help << "\n";

    return out.str();
}

std::string CodeGenDiag::formatAll(
    const std::vector<CodeGenDiagnostic>& diags,
    bool useColor,
    bool includePoisonDiagnostics
) {
    if (diags.empty()) {
        return {};
    }

    std::size_t totalErrorCount = 0;
    std::size_t totalWarningCount = 0;
    std::vector<const CodeGenDiagnostic*> visible;
    visible.reserve(diags.size());
    std::size_t filteredOutCount = 0;

    for (const auto& d : diags) {
        if (d.severity == CodeGenSeverity::Warning) {
            ++totalWarningCount;
        } else if (d.severity == CodeGenSeverity::Error) {
            ++totalErrorCount;
        }
        if (d.fromPoisonType && !includePoisonDiagnostics) {
            ++filteredOutCount;
            continue;
        }
        visible.push_back(&d);
    }

    std::ostringstream out;
    for (std::size_t i = 0; i < visible.size(); ++i) {
        if (i > 0) {
            out << "\n\n";
        }
        out << format(*visible[i], useColor);
    }

    out << "\nSUMMARY: " << totalErrorCount << " error(s), " << totalWarningCount << " warning(s) in codegen";
    if (filteredOutCount > 0) {
        out << " (" << filteredOutCount << " poison-derived hidden; pass --all to show)";
    }
    return out.str();
}

std::string CodeGenDiag::toJson(const std::vector<CodeGenDiagnostic>& diags) {
    std::ostringstream out;
    out << "[\n";
    for (std::size_t i = 0; i < diags.size(); ++i) {
        const auto& d = diags[i];
        out << "  {\n"
            << "    \"code\": \"" << jsonEscape(d.code) << "\",\n"
            << "    \"severity\": \"" << severityLabel(d.severity) << "\",\n"
            << "    \"message\": \"" << jsonEscape(d.message) << "\",\n"
            << "    \"file\": \"" << jsonEscape(d.filePath) << "\",\n"
            << "    \"line\": " << d.line << ",\n"
            << "    \"column\": " << d.column << ",\n"
            << "    \"length\": " << d.length << ",\n"
            << "    \"fromPoisonType\": " << (d.fromPoisonType ? "true" : "false") << ",\n"
            << "    \"rootCauseSymbol\": \"" << jsonEscape(d.rootCauseSymbol) << "\",\n"
            << "    \"suggestion\": \"" << jsonEscape(d.suggestion) << "\",\n"
            << "    \"previewBefore\": \"" << jsonEscape(d.previewBefore) << "\",\n"
            << "    \"previewAfter\": \"" << jsonEscape(d.previewAfter) << "\",\n"
            << "    \"trace\": \"" << jsonEscape(d.trace) << "\",\n"
            << "    \"whyChain\": \"" << jsonEscape(d.whyChain) << "\",\n"
            << "    \"counterexample\": \"" << jsonEscape(d.counterexample) << "\",\n"
            << "    \"note\": \"" << jsonEscape(d.note) << "\",\n"
            << "    \"help\": \"" << jsonEscape(d.help) << "\",\n"
            << "    \"secondaryLabels\": [";
        for (std::size_t j = 0; j < d.secondaryLabels.size(); ++j) {
            const auto& s = d.secondaryLabels[j];
            out << (j > 0 ? ", " : "")
                << "{\"file\":\"" << jsonEscape(s.filePath)
                << "\",\"line\":" << s.line
                << ",\"column\":" << s.column
                << ",\"length\":" << s.length
                << ",\"label\":\"" << jsonEscape(s.label) << "\"}";
        }
        out << "],\n"
            << "    \"fixIts\": [";
        for (std::size_t k = 0; k < d.fixIts.size(); ++k) {
            const auto& f = d.fixIts[k];
            out << (k > 0 ? ", " : "")
                << "{\"file\":\"" << jsonEscape(f.filePath)
                << "\",\"line\":" << f.line
                << ",\"column\":" << f.column
                << ",\"length\":" << f.length
                << ",\"replacement\":\"" << jsonEscape(f.replacement) << "\""
                << ",\"applicability\":\"" << applicabilityLabel(f.applicability) << "\""
                << ",\"verified\":" << (f.verified ? "true" : "false")
                << ",\"hasImpactMeasured\":" << (f.hasImpactMeasured ? "true" : "false")
                << ",\"errorsBefore\":" << f.errorsBefore
                << ",\"errorsAfter\":" << f.errorsAfter << "}";
        }
        out << "]\n"
            << "  }" << (i + 1 < diags.size() ? "," : "") << "\n";
    }
    out << "]\n";
    return out.str();
}

} // namespace stobx

