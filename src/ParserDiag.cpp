
#include "ParserDiag.h"

#include <algorithm>
#include <array>
#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <optional>
#include <sstream>
#include <utility>

#if defined(_WIN32)
    #include <io.h>
    #include <windows.h>
#else
    #include <unistd.h>
#endif

namespace stobx {

namespace {

constexpr std::size_t kRustDefaultMaxErrors = 100u;
constexpr uint32_t kMaxCaretWidth = 80u;
constexpr uint32_t kMaxDisplayedLineWidth = 120u;
constexpr uint32_t kContextBeforeCaret = 40u;
constexpr uint32_t kTruncatedWindowWidth = 100u;
constexpr std::string_view kEllipsis = "...";

constexpr const char* kColorReset = "\033[0m";
constexpr const char* kColorRed   = "\033[1;31m";
constexpr const char* kColorGreen = "\033[1;32m";
constexpr const char* kColorCyan  = "\033[1;36m";

constexpr std::array<std::string_view, 28> kKnownKeywordsAndBuiltins = {
    "module", "import", "struct", "union", "enum", "impl", "extern",
    "match", "if", "else", "while", "for", "break", "continue",
    "do", "let", "mut", "const", "static", "return", "pri", "fn",
    "self", "as", "sizeof", "true", "false", "null"
};

struct TypoEntry {
    std::string_view typo;
    std::string_view replacement;
};

constexpr std::array<TypoEntry, 24> kCommonTypos = {
    TypoEntry{"prit", "pri"},
    TypoEntry{"prnt", "pri"},
    TypoEntry{"print", "pri"},
    TypoEntry{"retrun", "return"},
    TypoEntry{"retrn", "return"},
    TypoEntry{"retun", "return"},
    TypoEntry{"whlie", "while"},
    TypoEntry{"wile", "while"},
    TypoEntry{"fro", "for"},
    TypoEntry{"rof", "for"},
    TypoEntry{"struc", "struct"},
    TypoEntry{"strcut", "struct"},
    TypoEntry{"improt", "import"},
    TypoEntry{"impot", "import"},
    TypoEntry{"moule", "module"},
    TypoEntry{"macth", "match"},
    TypoEntry{"ture", "true"},
    TypoEntry{"flase", "false"},
    TypoEntry{"nll", "null"},
    TypoEntry{"szieof", "sizeof"},
    TypoEntry{"sizeofe", "sizeof"},
    TypoEntry{"dofn", "do"},
    TypoEntry{"brek", "break"},
    TypoEntry{"contine", "continue"}
};

std::size_t normalizeErrorCap(std::size_t requested) noexcept {
    if (requested == 0u || requested > kRustDefaultMaxErrors) {
        return kRustDefaultMaxErrors;
    }
    return requested;
}

bool shouldUseColor() {
    const char* no_color = std::getenv("NO_COLOR");
    if (no_color != nullptr && no_color[0] != '\0') {
        return false;
    }

#if defined(_WIN32)
    const int fd = _fileno(stderr);
    if (fd < 0 || _isatty(fd) == 0) {
        return false;
    }
    HANDLE h_err = GetStdHandle(STD_ERROR_HANDLE);
    if (h_err != INVALID_HANDLE_VALUE && h_err != nullptr) {
        DWORD mode = 0;
        if (GetConsoleMode(h_err, &mode)) {
            SetConsoleMode(h_err, mode | ENABLE_VIRTUAL_TERMINAL_PROCESSING);
        }
    }
    return true;
#else
    const int fd = fileno(stderr);
    if (fd < 0 || isatty(fd) == 0) {
        return false;
    }
    return true;
#endif
}

std::string paint(std::string_view text, const char* ansi_code) {
    static const bool enabled = shouldUseColor();
    if (!enabled || ansi_code == nullptr || ansi_code[0] == '\0') {
        return std::string(text);
    }

    std::string out;
    out.reserve(std::char_traits<char>::length(ansi_code) +
                text.size() +
                std::char_traits<char>::length(kColorReset));
    out.append(ansi_code);
    out.append(text.data(), text.size());
    out.append(kColorReset);
    return out;
}

bool isUtf8ContinuationByte(unsigned char b) noexcept {
    return (b & 0xC0u) == 0x80u;
}

uint32_t countUtf8Codepoints(std::string_view text) noexcept {
    uint32_t count = 0u;
    for (unsigned char ch : text) {
        if (!isUtf8ContinuationByte(ch)) {
            ++count;
        }
    }
    return count;
}

std::string trimAsciiWhitespace(std::string_view sv) {
    std::size_t start = 0u;
    while (start < sv.size() && std::isspace(static_cast<unsigned char>(sv[start]))) {
        ++start;
    }
    std::size_t end = sv.size();
    while (end > start && std::isspace(static_cast<unsigned char>(sv[end - 1u]))) {
        --end;
    }
    return std::string(sv.substr(start, end - start));
}

std::string toLowerAscii(std::string_view sv) {
    std::string out;
    out.reserve(sv.size());
    for (unsigned char ch : sv) {
        out.push_back(static_cast<char>(std::tolower(ch)));
    }
    return out;
}

std::size_t editDistanceAscii(std::string_view a, std::string_view b) {
    const std::size_t n = a.size();
    const std::size_t m = b.size();
    if (n == 0u) {
        return m;
    }
    if (m == 0u) {
        return n;
    }

    std::vector<std::size_t> prev(m + 1u, 0u);
    std::vector<std::size_t> curr(m + 1u, 0u);
    for (std::size_t j = 0u; j <= m; ++j) {
        prev[j] = j;
    }

    for (std::size_t i = 1u; i <= n; ++i) {
        curr[0u] = i;
        const char ca = static_cast<char>(std::tolower(static_cast<unsigned char>(a[i - 1u])));
        for (std::size_t j = 1u; j <= m; ++j) {
            const char cb = static_cast<char>(std::tolower(static_cast<unsigned char>(b[j - 1u])));
            const std::size_t cost = (ca == cb) ? 0u : 1u;
            curr[j] = std::min({
                prev[j] + 1u,
                curr[j - 1u] + 1u,
                prev[j - 1u] + cost
            });
        }
        prev.swap(curr);
    }

    return prev[m];
}

std::size_t codepointColToByteOffset(std::string_view lineView, uint32_t targetCodepointCol) noexcept {
    if (targetCodepointCol <= 1u || lineView.empty()) {
        return 0u;
    }

    uint32_t currentCpCol = 1u;
    std::size_t byteIdx = 0u;

    while (byteIdx < lineView.size() && currentCpCol < targetCodepointCol) {
        const unsigned char ch = static_cast<unsigned char>(lineView[byteIdx]);
        if (!isUtf8ContinuationByte(ch)) {
            ++currentCpCol;
        }
        ++byteIdx;
    }

    while (byteIdx < lineView.size() &&
           isUtf8ContinuationByte(static_cast<unsigned char>(lineView[byteIdx]))) {
        ++byteIdx;
    }

    return byteIdx;
}

uint32_t countCodepointsInByteRange(
    std::string_view lineView,
    std::size_t startByte,
    uint32_t lengthBytes
) noexcept {
    if (lineView.empty() || startByte >= lineView.size()) {
        return 1u;
    }

    const std::size_t clampedStart = std::min(startByte, lineView.size());
    const std::size_t spanBytes = lengthBytes == 0u ? 1u : static_cast<std::size_t>(lengthBytes);
    const std::size_t clampedEnd = std::min(clampedStart + spanBytes, lineView.size());
    if (clampedEnd <= clampedStart) {
        return 1u;
    }

    const uint32_t cpCount = countUtf8Codepoints(lineView.substr(clampedStart, clampedEnd - clampedStart));
    return std::max<uint32_t>(1u, cpCount);
}

struct VisualChar {
    std::string text;
    uint32_t visualStart = 1u;
    uint32_t visualWidth = 1u;
};

std::vector<VisualChar> expandLineToVisualChars(
    std::string_view lineView,
    uint32_t tabWidth,
    uint32_t& outTotalVisualWidth
) {
    std::vector<VisualChar> result;
    result.reserve(lineView.size());

    uint32_t visualPos = 1u;
    std::size_t byteIdx = 0u;

    while (byteIdx < lineView.size()) {
        const unsigned char ch = static_cast<unsigned char>(lineView[byteIdx]);
        if (ch == '\t') {
            const uint32_t rem = (visualPos - 1u) % tabWidth;
            const uint32_t spaces = tabWidth - rem;
            result.push_back(VisualChar{
                std::string(spaces, ' '),
                visualPos,
                spaces
            });
            visualPos += spaces;
            ++byteIdx;
        } else if (ch == '\r') {
            ++byteIdx;
        } else {
            std::size_t charLen = 1u;
            while (byteIdx + charLen < lineView.size() &&
                   isUtf8ContinuationByte(static_cast<unsigned char>(lineView[byteIdx + charLen]))) {
                ++charLen;
            }
            const uint32_t w = isUtf8ContinuationByte(ch) ? 0u : 1u;
            result.push_back(VisualChar{
                std::string(lineView.substr(byteIdx, charLen)),
                visualPos,
                w
            });
            visualPos += w;
            byteIdx += charLen;
        }
    }

    outTotalVisualWidth = visualPos > 0u ? (visualPos - 1u) : 0u;
    return result;
}

std::string buildTruncatedWindow(
    const std::vector<VisualChar>& chars,
    uint32_t totalVisualWidth,
    uint32_t caretStartVisual,
    uint32_t caretLen,
    std::string& outCaretLine
) {
    const uint32_t ellipsisWidth = static_cast<uint32_t>(kEllipsis.size());
    const uint32_t caretEndVisual = caretStartVisual + caretLen;

    uint32_t winStart = 1u;
    if (caretStartVisual > kContextBeforeCaret) {
        winStart = caretStartVisual - kContextBeforeCaret;
    }
    if (caretEndVisual > winStart + kTruncatedWindowWidth) {
        winStart = (caretEndVisual > kTruncatedWindowWidth)
            ? (caretEndVisual - kTruncatedWindowWidth)
            : 1u;
    }
    if (winStart < 1u) {
        winStart = 1u;
    }

    uint32_t winEnd = winStart + kTruncatedWindowWidth;
    if (winEnd > totalVisualWidth + 1u) {
        winEnd = totalVisualWidth + 1u;
    }

    const bool hasLeadingCut = winStart > 1u;
    const bool hasTrailingCut = winEnd <= totalVisualWidth;

    std::string outLine;
    uint32_t renderedVisualWidth = 0u;

    if (hasLeadingCut) {
        outLine.append(kEllipsis);
        renderedVisualWidth += ellipsisWidth;
    }

    for (const auto& vc : chars) {
        const uint32_t vcEnd = vc.visualStart + vc.visualWidth;
        if (vcEnd <= winStart) {
            continue;
        }
        if (vc.visualStart >= winEnd) {
            break;
        }
        outLine.append(vc.text);
        renderedVisualWidth += vc.visualWidth;
    }

    if (hasTrailingCut) {
        outLine.append(kEllipsis);
        renderedVisualWidth += ellipsisWidth;
    }

    uint32_t adjustedCaretStart = 1u;
    if (caretStartVisual <= winStart) {
        adjustedCaretStart = hasLeadingCut ? (1u + ellipsisWidth) : 1u;
    } else {
        const uint32_t offsetInsideWindow = caretStartVisual - winStart;
        adjustedCaretStart = (hasLeadingCut ? (1u + ellipsisWidth) : 1u) + offsetInsideWindow;
    }

    if (renderedVisualWidth == 0u) {
        adjustedCaretStart = 1u;
    } else if (adjustedCaretStart > renderedVisualWidth) {
        adjustedCaretStart = renderedVisualWidth;
    }

    const uint32_t maxAvailableInWindow = renderedVisualWidth >= adjustedCaretStart
        ? (renderedVisualWidth - adjustedCaretStart + 1u)
        : 1u;
    const uint32_t clampedCaretLen = std::clamp<uint32_t>(
        caretLen,
        1u,
        std::min<uint32_t>(kMaxCaretWidth, maxAvailableInWindow)
    );

    const uint32_t leadingSpaces = adjustedCaretStart > 0u ? (adjustedCaretStart - 1u) : 0u;
    outCaretLine.clear();
    outCaretLine.append(leadingSpaces, ' ');
    outCaretLine.append(clampedCaretLen, '^');

    return outLine;
}

std::string joinDocsUrl(std::string_view baseUrl, std::string_view code) {
    if (baseUrl.empty()) {
        return std::string(code);
    }
    std::string url(baseUrl);
    if (url.back() != '/') {
        url.push_back('/');
    }
    url.append(code.data(), code.size());
    return url;
}

std::string stripTrailingCommentView(std::string_view line, std::string& outComment) {
    const std::size_t commentPos = line.find("//");
    if (commentPos == std::string_view::npos) {
        outComment.clear();
        return std::string(line);
    }
    outComment = std::string(line.substr(commentPos));
    std::size_t codeEnd = commentPos;
    while (codeEnd > 0u && std::isspace(static_cast<unsigned char>(line[codeEnd - 1u]))) {
        --codeEnd;
    }
    return std::string(line.substr(0u, codeEnd));
}

bool endsWithSemicolonBeforeComment(std::string_view line) {
    std::string comment;
    const std::string codePart = trimAsciiWhitespace(stripTrailingCommentView(line, comment));
    return !codePart.empty() && codePart.back() == ';';
}

bool canAppendSemicolonSafely(std::string_view line) {
    std::string comment;
    const std::string codePart = trimAsciiWhitespace(stripTrailingCommentView(line, comment));
    if (codePart.empty()) {
        return false;
    }
    const char last = codePart.back();
    if (last == ';' || last == '{' || last == '}' || last == ',' || last == ':') {
        return false;
    }
    if (codePart.size() >= 2u && codePart.substr(codePart.size() - 2u) == "=>") {
        return false;
    }
    return true;
}

std::string appendBeforeTrailingComment(const std::string& line, std::string_view insertion) {
    std::string comment;
    const std::string codePart = stripTrailingCommentView(line, comment);
    if (comment.empty()) {
        return codePart + std::string(insertion);
    }
    return codePart + std::string(insertion) + " " + comment;
}

std::string insertDelimiterBeforeSemicolonOrComment(const std::string& line, std::string_view delimiter) {
    std::string comment;
    std::string codePart = stripTrailingCommentView(line, comment);
    std::string trimmedCode = trimAsciiWhitespace(codePart);
    if (!trimmedCode.empty() && trimmedCode.back() == ';') {
        trimmedCode.pop_back();
        while (!trimmedCode.empty() && std::isspace(static_cast<unsigned char>(trimmedCode.back()))) {
            trimmedCode.pop_back();
        }
        const std::string updated = trimmedCode + std::string(delimiter) + ";";
        if (comment.empty()) {
            return updated;
        }
        return updated + " " + comment;
    }
    return appendBeforeTrailingComment(line, delimiter);
}

int countDelimiterDeltaOutsideQuotes(std::string_view codePart, char openCh, char closeCh) noexcept {
    bool inSingle = false;
    bool inDouble = false;
    int delta = 0;

    for (std::size_t i = 0u; i < codePart.size(); ++i) {
        const char ch = codePart[i];
        const bool escaped = (i > 0u && codePart[i - 1u] == '\\');
        if (ch == '"' && !inSingle && !escaped) {
            inDouble = !inDouble;
        } else if (ch == '\'' && !inDouble && !escaped) {
            inSingle = !inSingle;
        } else if (!inSingle && !inDouble) {
            if (ch == openCh) {
                ++delta;
            } else if (ch == closeCh) {
                --delta;
            }
        }
    }

    return delta;
}

bool isIdentifierChar(unsigned char ch) noexcept {
    return std::isalnum(ch) || ch == '_';
}

bool isKnownKeywordToken(std::string_view tok) noexcept {
    for (std::string_view kw : kKnownKeywordsAndBuiltins) {
        if (tok == kw) {
            return true;
        }
    }
    return false;
}

std::string formatFixItSpec(
    uint32_t line,
    uint32_t column,
    uint32_t length,
    std::string_view replacement
) {
    std::ostringstream oss;
    oss << "replace len=" << (length == 0u ? 1u : length)
        << " at " << (line == 0u ? 1u : line) << ":" << (column == 0u ? 1u : column)
        << " with '" << replacement << "'";
    return oss.str();
}

std::size_t findTokenInLineNearCol(
    std::string_view lineView,
    std::string_view token,
    uint32_t codepointCol
) noexcept {
    if (token.empty() || lineView.empty()) {
        return std::string_view::npos;
    }
    const std::size_t approxByte = codepointColToByteOffset(lineView, codepointCol);
    if (approxByte + token.size() <= lineView.size() &&
        lineView.substr(approxByte, token.size()) == token) {
        return approxByte;
    }
    return lineView.find(token);
}

} // namespace

std::string ParserDiag::inferCodeFromMessage(std::string_view msg, std::string_view fallbackCode) {
    if (!fallbackCode.empty() && fallbackCode != "P004") {
        return std::string(fallbackCode);
    }
    const std::string lower = toLowerAscii(msg);
    if (lower.find("';'") != std::string::npos || lower.find("semicolon") != std::string::npos) {
        return "P001";
    }
    if (lower.find("')'") != std::string::npos || lower.find("']'") != std::string::npos ||
        lower.find("parenthesis") != std::string::npos || lower.find("bracket") != std::string::npos) {
        return "P002";
    }
    if (lower.find("'}'") != std::string::npos || lower.find("'{'") != std::string::npos ||
        lower.find("brace") != std::string::npos || lower.find("block") != std::string::npos) {
        if (lower.find("expected '{'") != std::string::npos ||
            lower.find("expected '}'") != std::string::npos ||
            lower.find("unclosed") != std::string::npos) {
            return "P003";
        }
    }
    return fallbackCode.empty() ? std::string("P004") : std::string(fallbackCode);
}

std::string ParserDiag::inferWhy(const ParserDiagnosticItem& item, std::string_view lineView) {
    (void)lineView;
    if (item.code == "P001") {
        return "parser reached a token boundary before seeing a terminating ';' on the statement";
    }
    if (item.code == "P002") {
        return "parser encountered unbalanced or mismatched grouping delimiters '(' / ')' or '[' / ']'";
    }
    if (item.code == "P003") {
        return "parser expected a block delimiter '{' or '}' to frame a compound block or declaration";
    }
    if (item.code == "P098") {
        return "parser stopped collecting further diagnostics after reaching the configured error cap";
    }
    if (!item.highlightedToken.empty()) {
        return "parser encountered unexpected token '" + item.highlightedToken + "' while constructing the AST";
    }
    return "parser encountered an unexpected syntax construct while building the AST";
}

std::string ParserDiag::escapeJsonString(std::string_view input) {
    std::ostringstream oss;
    for (unsigned char ch : input) {
        switch (ch) {
            case '"':  oss << "\\\""; break;
            case '\\': oss << "\\\\"; break;
            case '\b': oss << "\\b";  break;
            case '\f': oss << "\\f";  break;
            case '\n': oss << "\\n";  break;
            case '\r': oss << "\\r";  break;
            case '\t': oss << "\\t";  break;
            default:
                if (ch < 0x20u) {
                    char buf[8];
                    std::snprintf(buf, sizeof(buf), "\\u%04x", static_cast<unsigned int>(ch));
                    oss << buf;
                } else {
                    oss << static_cast<char>(ch);
                }
                break;
        }
    }
    return oss.str();
}


ParserDiag::ParserDiag(
    std::string_view source,
    std::string filePath,
    uint32_t tabWidth,
    std::size_t maxErrors,
    std::string docsBaseUrl
)
    : source_(source),
      filePath_(filePath.empty() ? std::string("<source>") : std::move(filePath)),
      tabWidth_(tabWidth == 0u ? 4u : tabWidth),
      maxErrors_(normalizeErrorCap(maxErrors)),
      docsBaseUrl_(docsBaseUrl.empty() ? std::string("https://stobx.dev/errors/") : std::move(docsBaseUrl)) {}

void ParserDiag::setSource(std::string_view source, std::string filePath) {
    source_ = source;
    filePath_ = filePath.empty() ? std::string("<source>") : std::move(filePath);
}

void ParserDiag::setDocsBaseUrl(std::string docsBaseUrl) {
    docsBaseUrl_ = docsBaseUrl.empty() ? std::string("https://stobx.dev/errors/") : std::move(docsBaseUrl);
    for (auto& item : items_) {
        item.docsUrl = joinDocsUrl(docsBaseUrl_, item.code);
    }
}

void ParserDiag::setKnownSymbols(std::vector<std::string> symbols) {
    knownSymbols_ = std::move(symbols);
}

void ParserDiag::addKnownSymbol(std::string symbol) {
    if (!symbol.empty()) {
        knownSymbols_.push_back(std::move(symbol));
    }
}

void ParserDiag::setMaxErrors(std::size_t maxErrors) noexcept {
    maxErrors_ = normalizeErrorCap(maxErrors);
    if (items_.size() < maxErrors_) {
        suppressedLimitNotice_ = false;
    }
}

std::size_t ParserDiag::maxErrors() const noexcept {
    return maxErrors_;
}

void ParserDiag::clear() noexcept {
    items_.clear();
    suppressedLimitNotice_ = false;
}

void ParserDiag::rollbackTo(std::size_t savedCount) noexcept {
    if (savedCount < items_.size()) {
        items_.resize(savedCount);
        suppressedLimitNotice_ = false;
    }
}

bool ParserDiag::hasErrors() const noexcept {
    return !items_.empty();
}

const std::vector<ParserDiagnosticItem>& ParserDiag::items() const noexcept {
    return items_;
}

uint32_t ParserDiag::totalLineCount() const noexcept {
    if (source_.empty()) {
        return 1u;
    }
    uint32_t lines = 1u;
    for (char ch : source_) {
        if (ch == '\n') {
            ++lines;
        }
    }
    return lines;
}

std::string_view ParserDiag::extractLineView(uint32_t lineNumber) const noexcept {
    if (lineNumber == 0u) {
        lineNumber = 1u;
    }

    uint32_t currentLine = 1u;
    std::size_t lineStart = 0u;

    for (std::size_t i = 0u; i < source_.size(); ++i) {
        if (currentLine == lineNumber) {
            std::size_t lineEnd = i;
            while (lineEnd < source_.size() && source_[lineEnd] != '\n') {
                ++lineEnd;
            }
            if (lineEnd > lineStart && source_[lineEnd - 1u] == '\r') {
                --lineEnd;
            }
            return source_.substr(lineStart, lineEnd - lineStart);
        }
        if (source_[i] == '\n') {
            ++currentLine;
            lineStart = i + 1u;
        }
    }

    if (currentLine == lineNumber && lineStart <= source_.size()) {
        std::size_t lineEnd = source_.size();
        if (lineEnd > lineStart && source_[lineEnd - 1u] == '\r') {
            --lineEnd;
        }
        return source_.substr(lineStart, lineEnd - lineStart);
    }

    return {};
}

uint32_t ParserDiag::computeDisplayColumn(std::string_view lineView, uint32_t codepointColInLine) const noexcept {
    if (codepointColInLine <= 1u || lineView.empty()) {
        return 1u;
    }

    const std::size_t byteLimit = codepointColToByteOffset(lineView, codepointColInLine);
    uint32_t displayCol = 1u;
    std::size_t i = 0u;

    while (i < byteLimit && i < lineView.size()) {
        const unsigned char ch = static_cast<unsigned char>(lineView[i]);
        if (ch == '\t') {
            const uint32_t rem = (displayCol - 1u) % tabWidth_;
            displayCol += (tabWidth_ - rem);
            ++i;
        } else if (ch == '\r') {
            ++i;
        } else if (!isUtf8ContinuationByte(ch)) {
            ++displayCol;
            ++i;
        } else {
            ++i;
        }
    }

    return displayCol;
}

uint32_t ParserDiag::computeDisplayWidth(std::string_view slice) const noexcept {
    if (slice.empty()) {
        return 1u;
    }

    uint32_t width = 0u;
    for (unsigned char ch : slice) {
        if (ch == '\t') {
            const uint32_t rem = width % tabWidth_;
            width += (tabWidth_ - rem);
        } else if (ch == '\r') {
            continue;
        } else if (!isUtf8ContinuationByte(ch)) {
            ++width;
        }
    }

    if (width == 0u) {
        width = countUtf8Codepoints(slice);
    }
    return std::clamp<uint32_t>(width, 1u, kMaxCaretWidth);
}

std::string ParserDiag::expandTabsForDisplay(std::string_view lineView) const {
    uint32_t ignoredTotal = 0u;
    const std::vector<VisualChar> chars = expandLineToVisualChars(lineView, tabWidth_, ignoredTotal);
    std::string out;
    out.reserve(lineView.size() + 16u);
    for (const auto& vc : chars) {
        out.append(vc.text);
    }
    return out;
}

std::string ParserDiag::buildDisplayLineAndCarets(
    std::string_view lineView,
    uint32_t startCodepointCol,
    uint32_t lengthBytes,
    std::string& outCaretLine
) const {
    uint32_t totalVisualWidth = 0u;
    const std::vector<VisualChar> chars = expandLineToVisualChars(lineView, tabWidth_, totalVisualWidth);

    std::string expandedLine;
    expandedLine.reserve(lineView.size() + 16u);
    for (const auto& vc : chars) {
        expandedLine.append(vc.text);
    }

    uint32_t visualPos = 1u;
    uint32_t cpCol = 1u;
    std::size_t byteIdx = 0u;

    const uint32_t targetStartCp = startCodepointCol == 0u ? 1u : startCodepointCol;
    const std::size_t startByteOffset = codepointColToByteOffset(lineView, targetStartCp);
    const uint32_t spanCpLen = countCodepointsInByteRange(lineView, startByteOffset, lengthBytes);
    const uint32_t targetEndCp = targetStartCp + spanCpLen;

    uint32_t caretStartVisual = 0u;
    uint32_t caretEndVisual = 0u;

    while (byteIdx < lineView.size()) {
        if (caretStartVisual == 0u && cpCol >= targetStartCp) {
            caretStartVisual = visualPos;
        }

        const unsigned char ch = static_cast<unsigned char>(lineView[byteIdx]);
        if (ch == '\t') {
            const uint32_t rem = (visualPos - 1u) % tabWidth_;
            const uint32_t spaces = tabWidth_ - rem;
            if (cpCol >= targetStartCp && cpCol < targetEndCp) {
                caretEndVisual = visualPos + spaces;
            }
            visualPos += spaces;
            ++cpCol;
            ++byteIdx;
        } else if (ch == '\r') {
            ++byteIdx;
        } else {
            std::size_t charLen = 1u;
            while (byteIdx + charLen < lineView.size() &&
                   isUtf8ContinuationByte(static_cast<unsigned char>(lineView[byteIdx + charLen]))) {
                ++charLen;
            }
            if (!isUtf8ContinuationByte(ch)) {
                if (cpCol >= targetStartCp && cpCol < targetEndCp) {
                    caretEndVisual = visualPos + 1u;
                }
                visualPos += 1u;
                ++cpCol;
            }
            byteIdx += charLen;
        }
    }

    if (caretStartVisual == 0u) {
        caretStartVisual = visualPos;
    }
    if (caretEndVisual <= caretStartVisual) {
        caretEndVisual = caretStartVisual + 1u;
    }

    const uint32_t caretLen = std::clamp<uint32_t>(
        caretEndVisual - caretStartVisual,
        1u,
        kMaxCaretWidth
    );

    if (totalVisualWidth > kMaxDisplayedLineWidth) {
        return buildTruncatedWindow(
            chars,
            totalVisualWidth,
            caretStartVisual,
            caretLen,
            outCaretLine
        );
    }

    const uint32_t leadingSpaces = caretStartVisual > 0u ? (caretStartVisual - 1u) : 0u;
    outCaretLine.clear();
    outCaretLine.append(leadingSpaces, ' ');
    outCaretLine.append(caretLen, '^');

    return expandedLine;
}

std::string ParserDiag::suggestClosestIdentifier(std::string_view tokenText) const {
    const std::string trimmed = trimAsciiWhitespace(tokenText);
    if (trimmed.empty() || trimmed.size() > 32u) {
        return {};
    }

    if (trimmed == "@" || trimmed == "else" || trimmed == "fn" || trimmed == "foo") {
        return {};
    }
    if (trimmed == "==") {
        return "=";
    }
    if (trimmed == "->") {
        return "=>";
    }
    if (trimmed == "=>") {
        return "->";
    }
    if (trimmed == "&&") {
        return "and";
    }
    if (trimmed == "||") {
        return "or";
    }

    const std::string lowerInput = toLowerAscii(trimmed);

    for (const auto& entry : kCommonTypos) {
        if (lowerInput == entry.typo) {
            return std::string(entry.replacement);
        }
    }

    if (trimmed.size() < 2u) {
        return {};
    }

    for (unsigned char ch : trimmed) {
        if (!(std::isalnum(ch) || ch == '_')) {
            return {};
        }
    }

    std::string bestCandidate;
    std::size_t bestDist = static_cast<std::size_t>(-1);

    auto evaluateCandidate = [&](std::string_view candidate) {
        if (candidate.empty() || candidate == trimmed) {
            return;
        }
        const std::string lowerCand = toLowerAscii(candidate);
        if (lowerCand == lowerInput) {
            bestCandidate = std::string(candidate);
            bestDist = 0u;
            return;
        }
        const std::size_t maxLen = std::max(trimmed.size(), candidate.size());
        const std::size_t threshold = maxLen <= 4u ? 1u : (maxLen <= 7u ? 2u : 3u);
        const std::size_t dist = editDistanceAscii(trimmed, candidate);
        if (dist <= threshold && dist < bestDist) {
            bestDist = dist;
            bestCandidate = std::string(candidate);
        }
    };

    for (std::string_view kw : kKnownKeywordsAndBuiltins) {
        evaluateCandidate(kw);
    }
    for (const std::string& sym : knownSymbols_) {
        evaluateCandidate(sym);
    }

    return bestCandidate;
}

bool ParserDiag::isCascadingOrDuplicate(const ParserDiagnosticItem& candidate) const noexcept {
    return isCascadingOrDuplicate(candidate, extractLineView(candidate.line));
}

bool ParserDiag::isCascadingOrDuplicate(
    const ParserDiagnosticItem& candidate,
    std::string_view lineView
) const noexcept {
    if (items_.empty()) {
        return false;
    }

    const std::string trimmedLine = trimAsciiWhitespace(lineView);

    for (const auto& prev : items_) {
        if (prev.line == candidate.line) {
            if (prev.code == candidate.code && prev.message == candidate.message) {
                return true;
            }
            const uint32_t colDiff = prev.column > candidate.column
                ? (prev.column - candidate.column)
                : (candidate.column - prev.column);
            if (prev.code == candidate.code && colDiff <= 4u) {
                return true;
            }
            if (trimmedLine == ";" || trimmedLine == ";;" || trimmedLine == ";;;") {
                return true;
            }
        }
    }

    return false;
}

void ParserDiag::populateSuggestionAndPreview(
    ParserDiagnosticItem& item,
    std::string_view lineView
) const {
    item.suggestion.clear();
    item.didYouMean.clear();
    item.fixIt.clear();
    item.hasPreview = false;
    item.beforePreview.clear();
    item.afterPreview.clear();
    item.previewBefore.clear();
    item.previewAfter.clear();

    const std::string rawLine(lineView);
    const std::string trimmedLine = trimAsciiWhitespace(lineView);
    if (item.why.empty()) {
        item.why = inferWhy(item, lineView);
    }
    if (trimmedLine.empty()) {
        return;
    }

    std::string commentPart;
    const std::string cleanCode = trimAsciiWhitespace(stripTrailingCommentView(lineView, commentPart));

    std::string cleanNote = item.note.empty()
        ? std::string("the parser encountered an unexpected syntax token while building the AST")
        : item.note;

    const std::size_t existingConfPos = cleanNote.find(" (repair confidence:");
    if (existingConfPos != std::string::npos) {
        cleanNote.erase(existingConfPos);
    }

    auto setConfidenceNote = [&](std::string_view hint) {
        if (hint.empty()) {
            item.note = cleanNote;
            return;
        }
        item.note = cleanNote + " (" + std::string(hint) + ")";
    };

    auto setPreviewIfValid = [&](
        std::string_view suggestText,
        std::string beforeText,
        std::string afterText,
        std::string fixItSpec = {},
        std::string_view extraHelp = {},
        std::string_view noteHint = "repair confidence: high (direct syntax fix)"
    ) -> bool {
        if (afterText.empty() || afterText == beforeText) {
            return false;
        }
        if (afterText.find(";;") != std::string::npos) {
            return false;
        }
        item.suggestion = std::string(suggestText);
        item.didYouMean = item.suggestion;
        item.beforePreview = std::move(beforeText);
        item.afterPreview = std::move(afterText);
        item.previewBefore = item.beforePreview;
        item.previewAfter = item.afterPreview;
        item.hasPreview = true;
        if (!fixItSpec.empty()) {
            item.fixIt = std::move(fixItSpec);
        } else {
            const uint32_t fullLineCpLen = std::max<uint32_t>(1u, countUtf8Codepoints(rawLine));
item.fixIt = formatFixItSpec(item.line, 1u, fullLineCpLen, item.afterPreview);


        }
        if (!extraHelp.empty()) {
            item.help = std::string(extraHelp);
        }
        setConfidenceNote(noteHint);
        return true;
    };

    auto replaceSubstrOnce = [&](
        std::string_view needle,
        std::string_view replacement,
        std::string_view reason,
        std::string_view extraHelp = {},
        std::string_view noteHint = "repair confidence: high (redundant token removed)"
    ) -> bool {
        const std::size_t pos = rawLine.find(needle);
        if (pos == std::string::npos) {
            return false;
        }
        std::string fixed = rawLine.substr(0u, pos) +
                            std::string(replacement) +
                            rawLine.substr(pos + needle.size());
        return setPreviewIfValid(reason, rawLine, std::move(fixed), {}, extraHelp, noteHint);
    };

    const std::size_t semiBeforeBrace = rawLine.find("); {");
    if (semiBeforeBrace != std::string::npos) {
        std::string fixed = rawLine.substr(0u, semiBeforeBrace + 1u) + rawLine.substr(semiBeforeBrace + 2u);
        if (setPreviewIfValid(
            "remove ';' before '{'",
            rawLine,
            std::move(fixed),
            {},
            "remove ';' between header and block '{', then check the block body"
        )) {
            return;
        }
    }

    if ((trimmedLine.find("if") == 0u || trimmedLine.find("while") == 0u) &&
        rawLine.find('=') != std::string::npos && rawLine.find("==") == std::string::npos &&
        rawLine.find("!=") == std::string::npos && rawLine.find("<=") == std::string::npos &&
        rawLine.find(">=") == std::string::npos) {
        const std::size_t eqPos = rawLine.find('=');
        if (eqPos != std::string::npos) {
            std::string fixed = rawLine.substr(0u, eqPos + 1u) + "=" + rawLine.substr(eqPos + 1u);
            if (setPreviewIfValid(
                "did you mean '==' in condition?",
                rawLine,
                std::move(fixed),
                {},
                "use '==' for equality comparison, then verify the condition expression",
                "repair confidence: medium (assignment vs equality check)"
            )) {
                return;
            }
        }
    }

    if (rawLine.find("==") != std::string::npos &&
        trimmedLine.find("if") != 0u && trimmedLine.find("while") != 0u &&
        endsWithSemicolonBeforeComment(lineView)) {
        const std::size_t eqeqPos = rawLine.find("==");
        if (eqeqPos != std::string::npos) {
            const std::string lhsBeforeEqEq = trimAsciiWhitespace(rawLine.substr(0u, eqeqPos));
            bool hasValidLhsIdent = !lhsBeforeEqEq.empty();
            for (unsigned char ch : lhsBeforeEqEq) {
                if (!isIdentifierChar(ch)) {
                    hasValidLhsIdent = false;
                    break;
                }
            }
            if (hasValidLhsIdent) {
                std::string fixed = rawLine.substr(0u, eqeqPos + 1u) + rawLine.substr(eqeqPos + 2u);
                if (setPreviewIfValid(
                    "did you mean '=' for assignment?",
                    rawLine,
                    std::move(fixed),
                    {},
                    "use '=' to assign a value, then check the right-hand expression",
                    "repair confidence: medium (equality vs assignment)"
                )) {
                    return;
                }
            }
        }
    }

    if (rawLine.find(";;") != std::string::npos) {
        std::string fixed = rawLine;
        std::size_t p = 0u;
        while ((p = fixed.find(";;", p)) != std::string::npos) {
            fixed.erase(p + 1u, 1u);
        }
        if (setPreviewIfValid(
            "remove extra ';'",
            rawLine,
            std::move(fixed),
            {},
            "keep a single ';' at the end of the statement, then re-run"
        )) {
            return;
        }
    }

    const int parenDelta = countDelimiterDeltaOutsideQuotes(cleanCode, '(', ')');
    const int bracketDelta = countDelimiterDeltaOutsideQuotes(cleanCode, '[', ']');
    const int braceDelta = countDelimiterDeltaOutsideQuotes(cleanCode, '{', '}');

    if (parenDelta < 0) {
        const std::size_t closePairSemi = rawLine.find("));");
        if (closePairSemi != std::string::npos) {
            std::string fixed = rawLine.substr(0u, closePairSemi + 1u) + rawLine.substr(closePairSemi + 2u);
            if (setPreviewIfValid(
                "remove extra ')' before ';'",
                rawLine,
                std::move(fixed),
                {},
                "remove the unmatched closing ')', then check parenthesis pairing"
            )) {
                return;
            }
        }
        if (replaceSubstrOnce(
            ")",
            "",
            "remove extra ')'",
            "remove the extra closing ')', then verify expression grouping"
        )) {
            return;
        }
    }

    if (bracketDelta < 0 && replaceSubstrOnce(
        "]",
        "",
        "remove extra ']'",
        "remove the extra closing ']', then check index brackets"
    )) {
        return;
    }

    if (braceDelta < 0 && replaceSubstrOnce(
        "}};",
        "};",
        "remove extra '}' before ';'",
        "remove the unmatched closing '}', then check block braces"
    )) {
        return;
    }

    if (item.code == "P001") {
        if (!endsWithSemicolonBeforeComment(lineView) && canAppendSemicolonSafely(lineView)) {
            setPreviewIfValid(
                "did you mean ';'?",
                rawLine,
                appendBeforeTrailingComment(rawLine, ";"),
                {},
                "add ';' at the end of the statement, then verify expression syntax"
            );
            return;
        }
        setConfidenceNote("repair confidence: manual check recommended");
        return;
    }

    if (item.code == "P002") {
        const std::size_t bracePos = rawLine.find('{');
        if (bracePos != std::string::npos) {
            std::string beforeBrace = rawLine.substr(0u, bracePos);
            const std::string afterBrace = rawLine.substr(bracePos);
            std::size_t trimEnd = beforeBrace.size();
            while (trimEnd > 0u && std::isspace(static_cast<unsigned char>(beforeBrace[trimEnd - 1u]))) {
                --trimEnd;
            }
            beforeBrace.resize(trimEnd);

            const int beforeBraceParenDelta = countDelimiterDeltaOutsideQuotes(beforeBrace, '(', ')');
            if (beforeBraceParenDelta > 0) {
                const std::string closingNeeded(static_cast<std::size_t>(beforeBraceParenDelta), ')');
                if (setPreviewIfValid(
                    "did you mean '" + closingNeeded + "' before '{'?",
                    rawLine,
                    beforeBrace + closingNeeded + " " + afterBrace,
                    {},
                    "close ')' before '{', then check the condition or parameter list"
                )) {
                    return;
                }
            }
        }

        if (replaceSubstrOnce(
            ",)",
            ")",
            "remove trailing ',' before ')'",
            "remove the trailing comma inside parentheses, then re-check arguments"
        )) {
            return;
        }
        if (replaceSubstrOnce(
            ", )",
            ")",
            "remove trailing ',' before ')'",
            "remove the trailing comma inside parentheses, then re-check arguments"
        )) {
            return;
        }
        if (replaceSubstrOnce(
            ", ,",
            ",",
            "remove redundant ','",
            "remove extra commas, then provide each argument cleanly"
        )) {
            return;
        }
        if (replaceSubstrOnce(
            ",,",
            ",",
            "remove redundant ','",
            "remove extra commas, then provide each argument cleanly"
        )) {
            return;
        }

        if (parenDelta > 0) {
            std::string missingParens(static_cast<std::size_t>(parenDelta), ')');
            if (setPreviewIfValid(
                "did you mean '" + missingParens + "'?",
                rawLine,
                insertDelimiterBeforeSemicolonOrComment(rawLine, missingParens),
                {},
                "close the opened '(' parenthesis/parentheses, then check the outer expression"
            )) {
                return;
            }
        }

        if (bracketDelta > 0) {
            std::string missingBrackets(static_cast<std::size_t>(bracketDelta), ']');
            if (setPreviewIfValid(
                "did you mean '" + missingBrackets + "'?",
                rawLine,
                insertDelimiterBeforeSemicolonOrComment(rawLine, missingBrackets),
                {},
                "close the opened '[' bracket/brackets, then check the index expression"
            )) {
                return;
            }
        }

        setConfidenceNote("repair confidence: manual check recommended");
        return;
    }

    if (item.code == "P003") {
        if (trimmedLine.find("if") == 0u || trimmedLine.find("else") == 0u ||
            trimmedLine.find("while") == 0u || trimmedLine.find("for") == 0u) {
            if (rawLine.find('{') == std::string::npos && !endsWithSemicolonBeforeComment(lineView)) {
                if (setPreviewIfValid(
                    "did you mean '{ ... }'?",
                    rawLine,
                    appendBeforeTrailingComment(rawLine, " { }"),
                    {},
                    "add '{ ... }' to open and close the block, then place statements inside",
                    "repair confidence: medium (block structure inferred)"
                )) {
                    return;
                }
            }
        }
        if (braceDelta > 0) {
            std::string missingBraces(static_cast<std::size_t>(braceDelta), '}');
            if (setPreviewIfValid(
                "did you mean '" + missingBraces + "'?",
                rawLine,
                insertDelimiterBeforeSemicolonOrComment(rawLine, missingBraces),
                {},
                "close the opened '{' brace/braces, then check block nesting"
            )) {
                return;
            }
        }
        setConfidenceNote("repair confidence: manual check recommended");
        return;
    }

    if (item.code == "P004" && !item.highlightedToken.empty()) {
        if (item.highlightedToken == "==" &&
            (trimmedLine.find("if") == 0u || trimmedLine.find("while") == 0u)) {
            setConfidenceNote("repair confidence: manual check recommended");
            return;
        }

        const std::string suggested = suggestClosestIdentifier(item.highlightedToken);
        if (!suggested.empty() && suggested != item.highlightedToken) {
            const std::size_t foundPos = findTokenInLineNearCol(
                rawLine,
                item.highlightedToken,
                item.column
            );
            if (foundPos != std::string::npos) {
                std::string after = rawLine;
                after.replace(foundPos, item.highlightedToken.size(), suggested);
                const uint32_t matchedCpCol =
                    countUtf8Codepoints(std::string_view(rawLine).substr(0u, foundPos)) + 1u;
                const uint32_t matchedLen =
                    static_cast<uint32_t>(item.highlightedToken.size());
                if (setPreviewIfValid(
                    "did you mean '" + suggested + "'?",
                    rawLine,
                    std::move(after),
                    formatFixItSpec(item.line, matchedCpCol, matchedLen, suggested),
                    "replace '" + item.highlightedToken + "' with '" + suggested + "', then re-check usage"
                )) {
                    return;
                }
            }
        }
    }

    if (trimmedLine.find("pri ") == 0u && trimmedLine.find('(') == std::string::npos &&
        endsWithSemicolonBeforeComment(lineView)) {
        if (cleanCode.size() > 5u && cleanCode.back() == ';') {
            const std::string argPart = trimAsciiWhitespace(cleanCode.substr(4u, cleanCode.size() - 5u));
            if (!argPart.empty()) {
                std::string fixed = "pri (" + argPart + ");";
                if (!commentPart.empty()) {
                    fixed += " " + commentPart;
                }
                if (setPreviewIfValid(
                    "did you mean 'pri (...);'?",
                    rawLine,
                    std::move(fixed),
                    {},
                    "wrap print arguments in '(', then verify argument types"
                )) {
                    return;
                }
            }
        }
    }

    if (endsWithSemicolonBeforeComment(lineView) && cleanCode.size() >= 2u) {
        const std::string beforeSemi = trimAsciiWhitespace(cleanCode.substr(0u, cleanCode.size() - 1u));
        static constexpr std::array<std::string_view, 9> kTrailingOps = {
            "+", "-", "*", "/", "%", "&&", "||", "==", "!="
        };
        for (std::string_view op : kTrailingOps) {
            if (beforeSemi.size() >= op.size() &&
                beforeSemi.substr(beforeSemi.size() - op.size()) == op) {
                const std::string withoutOp = trimAsciiWhitespace(
                    beforeSemi.substr(0u, beforeSemi.size() - op.size())
                );
                if (!withoutOp.empty() && withoutOp.back() != '=' && withoutOp.back() != '(') {
                    std::string fixed = withoutOp + ";";
                    if (!commentPart.empty()) {
                        fixed += " " + commentPart;
                    }
                    if (setPreviewIfValid(
                        "remove trailing operator '" + std::string(op) + "'",
                        rawLine,
                        std::move(fixed),
                        {},
                        "remove the dangling operator or add a right-hand operand",
                        "repair confidence: medium (dangling operator)"
                    )) {
                        return;
                    }
                }
                std::string completed = beforeSemi + " 0;";
                if (!commentPart.empty()) {
                    completed += " " + commentPart;
                }
                if (setPreviewIfValid(
                    "complete expression after '" + std::string(op) + "'",
                    rawLine,
                    std::move(completed),
                    {},
                    "provide a valid operand after '" + std::string(op) + "'",
                    "repair confidence: low (placeholder operand '0' used)"
                )) {
                    return;
                }
            }
        }
    }

    if (endsWithSemicolonBeforeComment(lineView) && cleanCode.find('=') == std::string::npos) {
        std::size_t idx = 0u;
        while (idx < cleanCode.size() && std::isspace(static_cast<unsigned char>(cleanCode[idx]))) {
            ++idx;
        }
        std::string firstTok;
        while (idx < cleanCode.size() && isIdentifierChar(static_cast<unsigned char>(cleanCode[idx]))) {
            firstTok.push_back(cleanCode[idx]);
            ++idx;
        }
        while (idx < cleanCode.size() && std::isspace(static_cast<unsigned char>(cleanCode[idx]))) {
            ++idx;
        }

        if (!firstTok.empty() && !isKnownKeywordToken(firstTok) && idx < cleanCode.size()) {
            const std::string bodyBeforeSemi = trimAsciiWhitespace(
                cleanCode.substr(idx, cleanCode.size() - idx - (cleanCode.back() == ';' ? 1u : 0u))
            );
            if (!bodyBeforeSemi.empty()) {
                std::string fixed = firstTok + " = " + bodyBeforeSemi + ";";
                if (!commentPart.empty()) {
                    fixed += " " + commentPart;
                }
                if (setPreviewIfValid(
                    "did you mean '" + firstTok + " = ...;'?",
                    rawLine,
                    std::move(fixed),
                    {},
                    "insert '=' between '" + firstTok + "' and its value expression",
                    "repair confidence: high (missing '=' inferred)"
                )) {
                    return;
                }
            }
        }
    }

    if (trimmedLine.find("let ") == 0u && trimmedLine.find('=') == std::string::npos &&
        endsWithSemicolonBeforeComment(lineView)) {
        const std::size_t semiPos = rawLine.rfind(';');
        if (semiPos != std::string::npos && semiPos > 4u) {
            std::string beforeSemi = trimAsciiWhitespace(rawLine.substr(0u, semiPos));
            const std::size_t lastSpace = beforeSemi.rfind(' ');
            if (lastSpace != std::string::npos && lastSpace + 1u < beforeSemi.size()) {
                std::string rhs = beforeSemi.substr(lastSpace + 1u);
                std::string lhs = trimAsciiWhitespace(beforeSemi.substr(0u, lastSpace));
                if (!lhs.empty() && !rhs.empty() && lhs != "let") {
                    std::string fixed = lhs + " = " + rhs + ";";
                    if (!commentPart.empty()) {
                        fixed += " " + commentPart;
                    }
                    if (setPreviewIfValid(
                        "did you mean '='?",
                        rawLine,
                        std::move(fixed),
                        {},
                        "add '=' between the variable name and initial value, then check its type"
                    )) {
                        return;
                    }
                }
            }
        }
    }

    if (item.message.find("expected ';'") != std::string::npos &&
        !endsWithSemicolonBeforeComment(lineView) && canAppendSemicolonSafely(lineView)) {
        if (setPreviewIfValid("did you mean ';'?", rawLine, appendBeforeTrailingComment(rawLine, ";"))) {
            return;
        }
    }

    if (item.message.find("expected ')'") != std::string::npos && parenDelta > 0) {
        if (setPreviewIfValid(
            "did you mean ')'?",
            rawLine,
            insertDelimiterBeforeSemicolonOrComment(rawLine, ")")
        )) {
            return;
        }
    }

    if (item.message.find("expected '}'") != std::string::npos && braceDelta > 0) {
        if (setPreviewIfValid(
            "did you mean '}'?",
            rawLine,
            insertDelimiterBeforeSemicolonOrComment(rawLine, "}")
        )) {
            return;
        }
    }

    setConfidenceNote("repair confidence: manual check recommended");
}
void ParserDiag::report(
    std::string code,
    std::string message,
    uint32_t line,
    uint32_t column,
    uint32_t length,
    std::string highlightedToken,
    std::string note,
    std::string help,
    std::optional<SecondaryLabel> secondary
) {
    if (items_.size() >= maxErrors_) {
        if (!suppressedLimitNotice_) {
            suppressedLimitNotice_ = true;
            ParserDiagnosticItem limitItem;
            limitItem.code = "P098";
            limitItem.message = "error limit reached; remaining diagnostics suppressed";
            limitItem.filePath = filePath_;
            limitItem.line = line == 0u ? 1u : line;
            limitItem.column = column == 0u ? 1u : column;
            limitItem.length = length == 0u ? 1u : length;
            limitItem.spanLength = limitItem.length;
            limitItem.highlightedToken = std::move(highlightedToken);
            limitItem.why = inferWhy(limitItem, {});
            limitItem.note = "maximum diagnostic limit (" + std::to_string(maxErrors_) + ") has been reached";
            limitItem.help = "fix earlier syntax errors first";
            limitItem.docsUrl = joinDocsUrl(docsBaseUrl_, limitItem.code);
            items_.push_back(std::move(limitItem));
        }
        return;
    }

    ParserDiagnosticItem item;
    item.code = inferCodeFromMessage(message, code);
    item.message = message.empty() ? std::string("syntax error") : std::move(message);
    item.filePath = filePath_;
    item.line = line == 0u ? 1u : line;
    item.column = column == 0u ? 1u : column;
    item.length = length == 0u ? 1u : length;
    item.spanLength = item.length;
    item.highlightedToken = std::move(highlightedToken);
    item.note = note.empty()
        ? std::string("the parser encountered an unexpected syntax token while building the AST")
        : std::move(note);
    item.help = help.empty()
        ? std::string("check surrounding syntax and complete the expression or statement")
        : std::move(help);
    item.secondary = std::move(secondary);
    if (item.secondary.has_value()) {
        item.hasSecondary = true;
        item.secondaryLine = item.secondary->line;
        item.secondaryColumn = item.secondary->column;
        item.secondarySpanLength = item.secondary->length;
        item.secondaryMessage = item.secondary->message;
    }
    item.docsUrl = joinDocsUrl(docsBaseUrl_, item.code);

    const std::string_view lineView = extractLineView(item.line);
    if (isCascadingOrDuplicate(item, lineView)) {
        return;
    }

    item.why = inferWhy(item, lineView);
    populateSuggestionAndPreview(item, lineView);
    items_.push_back(std::move(item));
}

void ParserDiag::reportError(
    const Token& token,
    std::string_view sourceSlice,
    std::string message,
    std::string note,
    std::string help,
    std::string code
) {
    const uint32_t line = token.line == 0u ? 1u : token.line;
    uint32_t col = token.column == 0u ? 1u : token.column;

    if (token.column == 0u && !sourceSlice.empty()) {
        const std::string_view lv = extractLineView(line);
        const std::size_t rel = lv.find(sourceSlice);
        if (rel != std::string_view::npos) {
            col = countUtf8Codepoints(lv.substr(0u, rel)) + 1u;
        }
    }

    const uint32_t len = token.length > 0u
        ? std::clamp<uint32_t>(token.length, 1u, kMaxCaretWidth)
        : (sourceSlice.empty()
            ? 1u
            : std::clamp<uint32_t>(static_cast<uint32_t>(sourceSlice.size()), 1u, kMaxCaretWidth));

    report(
        code.empty() ? std::string("P004") : std::move(code),
        std::move(message),
        line,
        col,
        len,
        std::string(sourceSlice),
        std::move(note),
        std::move(help),
        std::nullopt
    );
}

void ParserDiag::reportErrorWithSecondary(
    const Token& token,
    std::string_view sourceSlice,
    std::string message,
    uint32_t secondaryLine,
    uint32_t secondaryColumn,
    std::string secondaryMessage,
    uint32_t secondarySpanLength,
    std::string note,
    std::string help,
    std::string code
) {
    const uint32_t line = token.line == 0u ? 1u : token.line;
    uint32_t col = token.column == 0u ? 1u : token.column;

    if (token.column == 0u && !sourceSlice.empty()) {
        const std::string_view lv = extractLineView(line);
        const std::size_t rel = lv.find(sourceSlice);
        if (rel != std::string_view::npos) {
            col = countUtf8Codepoints(lv.substr(0u, rel)) + 1u;
        }
    }

    const uint32_t len = token.length > 0u
        ? std::clamp<uint32_t>(token.length, 1u, kMaxCaretWidth)
        : (sourceSlice.empty()
            ? 1u
            : std::clamp<uint32_t>(static_cast<uint32_t>(sourceSlice.size()), 1u, kMaxCaretWidth));

    SecondaryLabel sec;
    sec.line = secondaryLine == 0u ? 1u : secondaryLine;
    sec.column = secondaryColumn == 0u ? 1u : secondaryColumn;
    sec.length = secondarySpanLength == 0u ? 1u : secondarySpanLength;
    sec.message = std::move(secondaryMessage);

    report(
        code.empty() ? std::string("P004") : std::move(code),
        std::move(message),
        line,
        col,
        len,
        std::string(sourceSlice),
        std::move(note),
        std::move(help),
        sec
    );
}

void ParserDiag::reportFromLegacyError(
    uint32_t line,
    const std::string& message,
    const Token* nearToken,
    std::string_view nearSlice
) {
    const uint32_t targetLine = (nearToken && nearToken->line > 0u)
        ? nearToken->line
        : (line == 0u ? 1u : line);
    uint32_t col = (nearToken && nearToken->column > 0u) ? nearToken->column : 1u;

    if ((!nearToken || nearToken->column == 0u) && !nearSlice.empty()) {
        const std::string_view lv = extractLineView(targetLine);
        const std::size_t rel = lv.find(nearSlice);
        if (rel != std::string_view::npos) {
            col = countUtf8Codepoints(lv.substr(0u, rel)) + 1u;
        }
    }

    const uint32_t len = (nearToken && nearToken->length > 0u)
        ? std::clamp<uint32_t>(nearToken->length, 1u, kMaxCaretWidth)
        : (nearSlice.empty()
            ? 1u
            : std::clamp<uint32_t>(static_cast<uint32_t>(nearSlice.size()), 1u, kMaxCaretWidth));

    report(
        "P004",
        message,
        targetLine,
        col,
        len,
        std::string(nearSlice),
        {},
        {},
        std::nullopt
    );
}

void ParserDiag::reportMissingToken(
    const Token& currentToken,
    const Token* previousToken,
    std::string_view currentSlice,
    std::string_view previousSlice,
    std::string expectedDesc,
    std::string note,
    std::string help
) {
    (void)previousToken;
    (void)previousSlice;

    const std::string trimmedExpected = trimAsciiWhitespace(expectedDesc);
    const std::string lowerExpected = toLowerAscii(trimmedExpected);
    const bool alreadyHasExpected =
        lowerExpected.rfind("expected ", 0u) == 0u ||
        lowerExpected.rfind("expected'", 0u) == 0u;

    const std::string msg = trimmedExpected.empty()
        ? std::string("syntax error")
        : (alreadyHasExpected ? trimmedExpected : ("expected " + trimmedExpected));

    std::string code = "P004";
    if (msg.find("';'") != std::string::npos || lowerExpected.find("semicolon") != std::string::npos) {
        code = "P001";
    } else if (msg.find("')'") != std::string::npos || msg.find("']'") != std::string::npos ||
               lowerExpected.find("parenthesis") != std::string::npos ||
               lowerExpected.find("bracket") != std::string::npos) {
        code = "P002";
    } else if (msg.find("'}'") != std::string::npos || msg.find("'{'") != std::string::npos ||
               lowerExpected.find("brace") != std::string::npos) {
        code = "P003";
    }

    const uint32_t line = currentToken.line == 0u ? 1u : currentToken.line;
    uint32_t col = currentToken.column == 0u ? 1u : currentToken.column;

    if (currentToken.column == 0u && !currentSlice.empty()) {
        const std::string_view lv = extractLineView(line);
        const std::size_t rel = lv.find(currentSlice);
        if (rel != std::string_view::npos) {
            col = countUtf8Codepoints(lv.substr(0u, rel)) + 1u;
        }
    }

    const uint32_t len = currentToken.length > 0u
        ? std::clamp<uint32_t>(currentToken.length, 1u, kMaxCaretWidth)
        : (currentSlice.empty()
            ? 1u
            : std::clamp<uint32_t>(static_cast<uint32_t>(currentSlice.size()), 1u, kMaxCaretWidth));

    report(
        std::move(code),
        msg,
        line,
        col,
        len,
        std::string(currentSlice),
        std::move(note),
        std::move(help),
        std::nullopt
    );
}

std::string ParserDiag::formatItem(const ParserDiagnosticItem& item, bool isFirst) const {
    const uint32_t maxLine = totalLineCount();
    const uint32_t targetLine = std::clamp<uint32_t>(item.line, 1u, std::max<uint32_t>(1u, maxLine));
    const uint32_t prevLine = targetLine > 1u ? (targetLine - 1u) : 0u;
    const uint32_t nextLine = targetLine < maxLine ? (targetLine + 1u) : 0u;

    std::size_t gutterWidth = std::to_string(targetLine).size();
    if (prevLine > 0u) {
        gutterWidth = std::max(gutterWidth, std::to_string(prevLine).size());
    }
    if (nextLine > 0u) {
        gutterWidth = std::max(gutterWidth, std::to_string(nextLine).size());
    }
    gutterWidth = std::max<std::size_t>(gutterWidth, 2u);

    auto padGutter = [&](uint32_t ln) -> std::string {
        const std::string s = std::to_string(ln);
        if (s.size() >= gutterWidth) {
            return s;
        }
        return std::string(gutterWidth - s.size(), ' ') + s;
    };

    std::ostringstream oss;

    const std::string headerPrefix = isFirst ? "Error[" : "error[";
    oss << paint(headerPrefix + item.code + "]: " + item.message, kColorRed)
        << " (" << item.docsUrl << ")\n";

    oss << "  " << paint("-->", kColorCyan) << " "
        << filePath_ << ":" << targetLine << ":" << item.column << "\n";

    oss << "   " << paint("|", kColorCyan) << "\n";

    if (prevLine > 0u) {
        const std::string prevExpanded = expandTabsForDisplay(extractLineView(prevLine));
        oss << " " << paint(padGutter(prevLine), kColorCyan) << " " << paint("|", kColorCyan)
            << " " << prevExpanded << "\n";
    }

    std::string caretLine;
    const std::string_view currentLineView = extractLineView(targetLine);
    const std::string currentExpanded = buildDisplayLineAndCarets(
        currentLineView,
        item.column,
        item.length,
        caretLine
    );

    oss << " " << paint(padGutter(targetLine), kColorCyan) << " " << paint("|", kColorCyan)
        << " " << currentExpanded << "\n";

    oss << "   " << paint("|", kColorCyan) << " " << paint(caretLine, kColorRed) << "\n";

    if (nextLine > 0u) {
        const std::string nextExpanded = expandTabsForDisplay(extractLineView(nextLine));
        oss << " " << paint(padGutter(nextLine), kColorCyan) << " " << paint("|", kColorCyan)
            << " " << nextExpanded << "\n";
    }

    if (item.secondary.has_value()) {
        const SecondaryLabel& sec = *item.secondary;
        const uint32_t secLine = std::clamp<uint32_t>(sec.line, 1u, std::max<uint32_t>(1u, maxLine));
        const uint32_t secCol = sec.column == 0u ? 1u : sec.column;
        const uint32_t secLen = sec.length == 0u ? 1u : sec.length;
        std::string secCaretLine;
        const std::string secExpanded = buildDisplayLineAndCarets(
            extractLineView(secLine),
            secCol,
            secLen,
            secCaretLine
        );
        oss << "   " << paint("|", kColorCyan) << "\n";
        oss << "   " << paint("= secondary:", kColorCyan) << " "
            << filePath_ << ":" << secLine << ":" << secCol;
        if (!sec.message.empty()) {
            oss << " (" << sec.message << ")";
        }
        oss << "\n";
        oss << " " << paint(padGutter(secLine), kColorCyan) << " " << paint("|", kColorCyan)
            << " " << secExpanded << "\n";
        oss << "   " << paint("|", kColorCyan) << " " << paint(secCaretLine, kColorCyan) << "\n";
    }

    if (!item.suggestion.empty()) {
        oss << "   " << paint("= suggestion:", kColorGreen) << " " << item.suggestion << "\n";
    }

    if (item.hasPreview) {
        oss << "   " << paint("= preview:", kColorGreen) << "\n";
        oss << "     " << paint("- before: " + item.beforePreview, kColorRed) << "\n";
        oss << "     " << paint("+ after : " + item.afterPreview, kColorGreen) << "\n";
    }

    if (!item.fixIt.empty()) {
        oss << "   " << paint("= fix-it:", kColorGreen) << " " << item.fixIt << "\n";
    }

    if (!item.why.empty()) {
        oss << "   " << paint("= why:", kColorCyan) << " " << item.why << "\n";
    }

    if (!item.note.empty()) {
        oss << "   " << paint("= note:", kColorCyan) << " " << item.note << "\n";
    }

    if (!item.help.empty()) {
        oss << "   " << paint("= help:", kColorGreen) << " " << item.help << "\n";
    }

    return oss.str();
}

std::string ParserDiag::formatAll() const {
    if (items_.empty()) {
        return {};
    }

    const bool hasLimitItem = !items_.empty() && items_.back().code == "P098";
    const std::size_t reportedCount = hasLimitItem ? (items_.size() - 1u) : items_.size();

    std::ostringstream oss;
    for (std::size_t i = 0u; i < reportedCount; ++i) {
        if (i > 0u) {
            oss << "\n";
        }
        oss << formatItem(items_[i], i == 0u);
    }

    if (hasLimitItem) {
        const ParserDiagnosticItem& limitItem = items_.back();
        if (reportedCount > 0u) {
            oss << "\n";
        }
        oss << paint("error[" + limitItem.code + "]: " + limitItem.message, kColorRed)
            << " (" << limitItem.docsUrl << ")\n";
        if (!limitItem.why.empty()) {
            oss << "   " << paint("= why:", kColorCyan) << " " << limitItem.why << "\n";
        }
        if (!limitItem.note.empty()) {
            oss << "   " << paint("= note:", kColorCyan) << " " << limitItem.note << "\n";
        }
        if (!limitItem.help.empty()) {
            oss << "   " << paint("= help:", kColorGreen) << " " << limitItem.help << "\n";
        }
    }

    oss << "\n";
    if (suppressedLimitNotice_ || reportedCount >= maxErrors_) {
        oss << paint(
            "SUMMARY: " + std::to_string(maxErrors_) + " error(s), 0 warning(s) in parserDiag: error limit reached",
            kColorRed
        ) << "\n";
    } else {
        const std::string primaryMsg = items_.empty() ? std::string("syntax error") : items_.front().message;
        oss << paint(
            "SUMMARY: " + std::to_string(reportedCount) + " error(s), 0 warning(s) in parserDiag: " + primaryMsg,
            kColorRed
        ) << "\n";
    }

    return oss.str();
}

std::string ParserDiag::formatPlain() const {
    if (items_.empty()) {
        return {};
    }

    std::ostringstream oss;
    for (std::size_t i = 0u; i < items_.size(); ++i) {
        const auto& item = items_[i];
        if (i > 0u) {
            oss << "\n";
        }
        oss << filePath_ << ":" << item.line << ":" << item.column
            << ": error[" << item.code << "]: " << item.message;
        if (!item.suggestion.empty()) {
            oss << " (" << item.suggestion << ")";
        }
    }
    oss << "\n";
    return oss.str();
}

std::string ParserDiag::formatJson() const {
    std::ostringstream oss;
    oss << "{\n  \"diagnostics\": [";
    for (std::size_t i = 0u; i < items_.size(); ++i) {
        const auto& item = items_[i];
        if (i > 0u) {
            oss << ",";
        }
        oss << "\n    {\n"
            << "      \"code\": \"" << escapeJsonString(item.code) << "\",\n"
            << "      \"docsUrl\": \"" << escapeJsonString(item.docsUrl) << "\",\n"
            << "      \"message\": \"" << escapeJsonString(item.message) << "\",\n"
            << "      \"filePath\": \"" << escapeJsonString(item.filePath) << "\",\n"
            << "      \"line\": " << item.line << ",\n"
            << "      \"column\": " << item.column << ",\n"
            << "      \"length\": " << item.length << ",\n"
            << "      \"token\": \"" << escapeJsonString(item.highlightedToken) << "\",\n"
            << "      \"why\": \"" << escapeJsonString(item.why) << "\",\n"
            << "      \"note\": \"" << escapeJsonString(item.note) << "\",\n"
            << "      \"help\": \"" << escapeJsonString(item.help) << "\",\n"
            << "      \"fixIt\": \"" << escapeJsonString(item.fixIt) << "\",\n"
            << "      \"suggestion\": \"" << escapeJsonString(item.suggestion) << "\",\n"
            << "      \"hasPreview\": " << (item.hasPreview ? "true" : "false") << ",\n"
            << "      \"beforePreview\": \"" << escapeJsonString(item.beforePreview) << "\",\n"
            << "      \"afterPreview\": \"" << escapeJsonString(item.afterPreview) << "\"\n"
            << "    }";
    }
    if (!items_.empty()) {
        oss << "\n";
    }
    oss << "  ]\n}\n";
    return oss.str();
}

} // namespace stobx
