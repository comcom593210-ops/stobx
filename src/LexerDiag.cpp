
#include "LexerDiag.h"

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <iostream>
#include <sstream>

#if defined(_WIN32)
    #include <io.h>
    #include <windows.h>
#else
    #include <unistd.h>
#endif

namespace stobx::diag {

namespace {

constexpr const char* kColorReset  = "\033[0m";
constexpr const char* kColorRed    = "\033[1;31m";
constexpr const char* kColorYellow = "\033[1;33m";
constexpr const char* kColorGreen  = "\033[1;32m";
constexpr const char* kColorCyan   = "\033[1;36m";
constexpr const char* kDocsBaseUrl = "https://stobx.dev/errors/";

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

std::string formatChar(char ch) {
    const auto uc = static_cast<unsigned char>(ch);
    if (ch >= 32 && ch <= 126) {
        return std::string("'") + ch + "'";
    }
    if (ch == '\t') {
        return "'\\t'";
    }
    if (ch == '\r') {
        return "'\\r'";
    }
    if (ch == '\n') {
        return "'\\n'";
    }
    std::ostringstream oss;
    oss << "0x" << std::hex << static_cast<unsigned int>(uc);
    return oss.str();
}

bool icontains(std::string_view haystack, std::string_view needle) {
    if (needle.empty() || haystack.size() < needle.size()) {
        return false;
    }
    auto it = std::search(
        haystack.begin(),
        haystack.end(),
        needle.begin(),
        needle.end(),
        [](char a, char b) {
            return std::tolower(static_cast<unsigned char>(a)) ==
                   std::tolower(static_cast<unsigned char>(b));
        }
    );
    return it != haystack.end();
}

bool isHexDigitChar(char c) {
    return (c >= '0' && c <= '9') ||
           (c >= 'a' && c <= 'f') ||
           (c >= 'A' && c <= 'F');
}

std::string trimCopy(std::string_view sv) {
    while (!sv.empty() && (sv.front() == ' ' || sv.front() == '\t' || sv.front() == '\r')) {
        sv.remove_prefix(1);
    }
    while (!sv.empty() && (sv.back() == ' ' || sv.back() == '\t' || sv.back() == '\r')) {
        sv.remove_suffix(1);
    }
    return std::string(sv);
}

std::size_t countCodepointsInSlice(std::string_view s,
                                   std::size_t start_byte,
                                   std::size_t byte_len) {
    const std::size_t safe_start = std::min(start_byte, s.size());
    const std::size_t end_byte = std::min(s.size(), safe_start + byte_len);
    std::size_t count = 0;
    for (std::size_t i = safe_start; i < end_byte; ++i) {
        const unsigned char b = static_cast<unsigned char>(s[i]);
        // UTF-8 continuation bytes have top two bits == 10xxxxxx (0x80..0xBF)
        if ((b & 0xC0) != 0x80) {
            ++count;
        }
    }
    return count;
}

bool isHexPrefix(std::string_view lexeme) {
    return lexeme.size() >= 2 && lexeme[0] == '0' && (lexeme[1] == 'x' || lexeme[1] == 'X');
}

bool isBinPrefix(std::string_view lexeme) {
    return lexeme.size() >= 2 && lexeme[0] == '0' && (lexeme[1] == 'b' || lexeme[1] == 'B');
}

bool isOctPrefix(std::string_view lexeme) {
    return lexeme.size() >= 2 && lexeme[0] == '0' && (lexeme[1] == 'o' || lexeme[1] == 'O');
}

std::string formatNumberNote(std::string_view lexeme, std::string_view context_msg) {
    if (icontains(context_msg, "underscore")) {
        return "'_' cannot be placed at the start, end, or adjacent to '.', prefixes, or exponent signs";
    }

    if (lexeme.size() == 2 && isHexPrefix(lexeme)) {
        return "hexadecimal literal '" + std::string(lexeme) +
               "' requires at least one hex digit (0-9, a-f, A-F)";
    }

    if (lexeme.size() == 2 && isBinPrefix(lexeme)) {
        return "binary literal '" + std::string(lexeme) +
               "' requires at least one binary digit (0 or 1)";
    }

    if (lexeme.size() == 2 && isOctPrefix(lexeme)) {
        return "octal literal '" + std::string(lexeme) +
               "' requires at least one octal digit (0-7)";
    }

    if (isOctPrefix(lexeme)) {
        return "octal literal '" + std::string(lexeme) +
               "' contains invalid digits outside 0-7";
    }

    if (!lexeme.empty()) {
        const char last = lexeme.back();
        if (last == 'e' || last == 'E' || last == '+' || last == '-') {
            return "exponent in '" + std::string(lexeme) +
                   "' is missing digits after the exponent marker";
        }
    }

    std::size_t dots = 0;
    for (char c : lexeme) {
        if (c == '.') {
            ++dots;
        }
    }
    if (dots > 1) {
        return "numeric literal '" + std::string(lexeme) +
               "' has more than one decimal point '.'";
    }

    if (!lexeme.empty()) {
        return "numeric literal '" + std::string(lexeme) +
               "' contains invalid digits or trailing characters";
    }

    return "numeric literal is not well-formed";
}

std::string formatNumberHelp(std::string_view lexeme, std::string_view context_msg) {
    if (icontains(context_msg, "underscore")) {
        return "group digits between valid digits, e.g. 1_200 or 0xFF_00";
    }
    if (isHexPrefix(lexeme)) {
        return "complete the value with hex digits (0-9, a-f, A-F), e.g. 0x10 or 0xFF";
    }
    if (isBinPrefix(lexeme)) {
        return "complete the value with binary digits (0 or 1), e.g. 0b1010";
    }
    if (isOctPrefix(lexeme)) {
        return "use valid octal digits (0-7), e.g. 0o755";
    }
    return "use valid numeric syntax such as 42, 3.14, 0o755, 0x10, 0b1010, or 1_200";
}

void attachNumberPreview(RefinedDiagnostic& diag, std::string_view lexeme) {
    if (lexeme.empty()) {
        return;
    }

    if (lexeme.size() == 2 && isHexPrefix(lexeme)) {
        diag.suggestion = "complete hexadecimal literal after '" + std::string(lexeme) + "'";
        diag.before_preview = std::string(lexeme);
        diag.after_preview = std::string(lexeme) + "0";
        diag.has_preview = true;
        return;
    }

    if (lexeme.size() == 2 && isBinPrefix(lexeme)) {
        diag.suggestion = "complete binary literal after '" + std::string(lexeme) + "'";
        diag.before_preview = std::string(lexeme);
        diag.after_preview = std::string(lexeme) + "0";
        diag.has_preview = true;
        return;
    }

    if (lexeme.size() == 2 && isOctPrefix(lexeme)) {
        diag.suggestion = "complete octal literal after '" + std::string(lexeme) + "'";
        diag.before_preview = std::string(lexeme);
        diag.after_preview = std::string(lexeme) + "0";
        diag.has_preview = true;
        return;
    }

    if (isOctPrefix(lexeme)) {
        std::string fixed;
        fixed.reserve(lexeme.size());
        fixed.push_back(lexeme[0]);
        fixed.push_back(lexeme[1]);
        for (std::size_t i = 2; i < lexeme.size(); ++i) {
            const char c = lexeme[i];
            if ((c >= '0' && c <= '7') || c == '_') {
                fixed.push_back(c);
            } else if (c == '8' || c == '9') {
                fixed.push_back('7');
            }
        }
        if (fixed.size() == 2) {
            fixed.push_back('0');
        }
        diag.suggestion = "use octal digits 0-7 in octal literal";
        diag.before_preview = std::string(lexeme);
        diag.after_preview = fixed;
        diag.has_preview = (diag.before_preview != diag.after_preview);
        return;
    }

    const char last = lexeme.back();
    if (last == 'e' || last == 'E') {
        diag.suggestion = "add exponent digits after '" + std::string(lexeme) + "'";
        diag.before_preview = std::string(lexeme);
        diag.after_preview = std::string(lexeme) + "0";
        diag.has_preview = true;
        return;
    }

    if (last == '+' || last == '-') {
        diag.suggestion = "add exponent digits after '" + std::string(lexeme) + "'";
        diag.before_preview = std::string(lexeme);
        diag.after_preview = std::string(lexeme) + "1";
        diag.has_preview = true;
        return;
    }

    if (lexeme.front() == '_' || lexeme.back() == '_') {
        std::string cleaned(lexeme);
        while (!cleaned.empty() && cleaned.front() == '_') {
            cleaned.erase(cleaned.begin());
        }
        while (!cleaned.empty() && cleaned.back() == '_') {
            cleaned.pop_back();
        }
        if (cleaned.empty()) {
            cleaned = "0";
        }
        diag.suggestion = "remove leading or trailing '_' from numeric literal";
        diag.before_preview = std::string(lexeme);
        diag.after_preview = cleaned;
        diag.has_preview = (diag.before_preview != diag.after_preview);
        return;
    }

    if (lexeme.find("__") != std::string_view::npos) {
        std::string cleaned;
        cleaned.reserve(lexeme.size());
        bool prev_us = false;
        for (char c : lexeme) {
            if (c == '_') {
                if (prev_us) {
                    continue;
                }
                prev_us = true;
            } else {
                prev_us = false;
            }
            cleaned.push_back(c);
        }
        diag.suggestion = "collapse consecutive '_' in numeric literal";
        diag.before_preview = std::string(lexeme);
        diag.after_preview = cleaned;
        diag.has_preview = (diag.before_preview != diag.after_preview);
    }
}

void attachEscapePreview(RefinedDiagnostic& diag, std::string_view sequence) {
    if (sequence.empty()) {
        return;
    }

    if (sequence.size() >= 2 && sequence[0] == '\\' &&
        (sequence[1] == 'x' || sequence[1] == 'X')) {
        std::string hexPart;
        for (std::size_t i = 2; i < sequence.size() && hexPart.size() < 2; ++i) {
            if (isHexDigitChar(sequence[i])) {
                hexPart.push_back(sequence[i]);
            } else {
                break;
            }
        }
        if (hexPart.empty()) {
            hexPart = "41";
        } else if (hexPart.size() == 1) {
            hexPart.push_back('0');
        }
        diag.suggestion = "use two hexadecimal digits after '\\x', e.g. \\x41";
        diag.before_preview = std::string(sequence);
        diag.after_preview = "\\x" + hexPart;
        diag.has_preview = true;
        return;
    }

    if (sequence.size() >= 2 && sequence[0] == '\\' && sequence[1] == 'u') {
        std::string hexPart;
        for (std::size_t i = 2; i < sequence.size() && hexPart.size() < 4; ++i) {
            if (isHexDigitChar(sequence[i])) {
                hexPart.push_back(sequence[i]);
            }
        }
        if (hexPart.empty()) {
            hexPart = "0041";
        }
        diag.suggestion = "use braced Unicode scalar syntax, e.g. \\u{0041}";
        diag.before_preview = std::string(sequence);
        diag.after_preview = "\\u{" + hexPart + "}";
        diag.has_preview = true;
        return;
    }

    if (sequence.size() >= 2 && sequence[0] == '\\') {
        const char rawCh = sequence[1];
        const char lowerCh = static_cast<char>(std::tolower(static_cast<unsigned char>(rawCh)));
        if (lowerCh == 'n' || lowerCh == 't' || lowerCh == 'r') {
            diag.suggestion = "use lowercase escape '\\" + std::string(1, lowerCh) + "'";
            diag.before_preview = std::string(sequence);
            diag.after_preview = std::string("\\") + lowerCh;
            diag.has_preview = true;
            return;
        }
        diag.suggestion = "escape backslash as '\\\\' if literal backslash was intended";
        diag.before_preview = std::string(sequence);
        diag.after_preview = std::string("\\\\") + rawCh;
        diag.has_preview = true;
    }
}

} // namespace

std::string LexerDiag::documentationUrl(std::string_view code) {
    if (code.empty()) {
        return "https://stobx.dev/errors";
    }
    std::string url(kDocsBaseUrl);
    url.append(code.data(), code.size());
    return url;
}

std::string LexerDiag::extractLine(std::string_view source, std::size_t target_line) {
    if (target_line == 0 || source.empty()) {
        return "";
    }

    std::size_t current_line = 1;
    std::size_t line_start = 0;

    for (std::size_t i = 0; i < source.size(); ++i) {
        if (current_line == target_line) {
            std::size_t line_end = source.find('\n', i);
            if (line_end == std::string_view::npos) {
                line_end = source.size();
            }
            std::string line(source.substr(i, line_end - i));
            if (!line.empty() && line.back() == '\r') {
                line.pop_back();
            }
            return line;
        }

        if (source[i] == '\n') {
            ++current_line;
            line_start = i + 1;
        }
    }

    if (current_line == target_line && line_start <= source.size()) {
        std::string line(source.substr(line_start));
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }
        return line;
    }

    return "";
}

RefinedDiagnostic LexerDiag::refine(std::string_view raw_message,
                                    DiagSeverity severity,
                                    std::string_view lexeme) {
    RefinedDiagnostic diag;
    diag.severity = severity;
    diag.message = std::string(raw_message);
    diag.code = (severity == DiagSeverity::Warning) ? "L099" : "L001";

    if (icontains(raw_message, "Unterminated string")) {
        diag.code = "L002";
        diag.message = "unterminated string literal";
        diag.note = "string literal starts with '\"' but reaches end of line or file without a closing '\"'";
        diag.help = "add a closing '\"' before the end of the string, e.g. \"hello\"";
        if (!lexeme.empty()) {
            diag.suggestion = "close string literal with '\"'";
            diag.before_preview = std::string(lexeme);
            diag.after_preview = std::string(lexeme) + "\"";
            diag.has_preview = true;
        }
        diag.docs_url = documentationUrl(diag.code);
        return diag;
    }

    if (icontains(raw_message, "Unterminated character")) {
        diag.code = "L006";
        diag.message = "unterminated character literal";
        diag.note = "character literal starts with '\'' but reaches end of line or file without a closing '\''";
        diag.help = "close the character literal with '\'', e.g. 'a'";
        if (!lexeme.empty()) {
            diag.suggestion = "close character literal with '\''";
            diag.before_preview = std::string(lexeme);
            diag.after_preview = std::string(lexeme) + "'";
            diag.has_preview = true;
        }
        diag.docs_url = documentationUrl(diag.code);
        return diag;
    }

    if (icontains(raw_message, "Empty character")) {
        diag.code = "L006";
        diag.message = "empty character literal";
        diag.note = "a character literal must contain exactly one character or one escape sequence";
        diag.help = "write a single character like 'a' or use \"\" for an empty string";
        diag.suggestion = "replace empty char literal with 'a'";
        diag.before_preview = "''";
        diag.after_preview = "'a'";
        diag.has_preview = true;
        diag.docs_url = documentationUrl(diag.code);
        return diag;
    }

    if (icontains(raw_message, "character literal")) {
        diag.code = "L006";
        diag.message = !lexeme.empty()
            ? "invalid character literal " + std::string(lexeme)
            : "invalid character literal";
        diag.note = "character literals hold one character, not multiple characters";
        diag.help = "use 'a' for a single char or \"ab\" for a string";
        if (lexeme.size() >= 2 && lexeme.front() == '\'' && lexeme.back() == '\'') {
            const std::string_view inner = lexeme.substr(1, lexeme.size() - 2);
            if (!inner.empty() && inner.find('\\') == std::string_view::npos) {
                diag.suggestion = "use double quotes \"...\" for multi-character text";
                diag.before_preview = std::string(lexeme);
                diag.after_preview = "\"" + std::string(inner) + "\"";
                diag.has_preview = true;
            }
        }
        diag.docs_url = documentationUrl(diag.code);
        return diag;
    }

    if (icontains(raw_message, "numeric") || icontains(raw_message, "underscore")) {
        diag.code = "L003";
        diag.message = !lexeme.empty()
            ? "invalid number '" + std::string(lexeme) + "'"
            : "invalid number";
        diag.note = formatNumberNote(lexeme, raw_message);
        diag.help = formatNumberHelp(lexeme, raw_message);
        attachNumberPreview(diag, lexeme);
        diag.docs_url = documentationUrl(diag.code);
        return diag;
    }

    if (icontains(raw_message, "escape")) {
        diag.code = "L004";
        diag.message = !lexeme.empty()
            ? "invalid escape sequence '" + std::string(lexeme) + "'"
            : "invalid escape sequence";
        diag.note = !lexeme.empty()
            ? "'" + std::string(lexeme) + "' is not a recognized escape sequence in stobx"
            : "escape sequence is not recognized in stobx";
        diag.help = "use valid escapes such as \\n, \\t, \\r, \\\\, \\xHH, or \\u{XXXX}";
        attachEscapePreview(diag, lexeme);
        diag.docs_url = documentationUrl(diag.code);
        return diag;
    }

    if (icontains(raw_message, "Bidirectional")) {
        diag.code = "L005";
        diag.severity = DiagSeverity::Error;
        diag.message = "bidirectional Unicode control character in source";
        diag.note = "bidirectional control characters can alter visual display order misleadingly";
        diag.help = "remove the bidirectional control character from this line";
        diag.suggestion = "remove hidden bidirectional control character";
        diag.docs_url = documentationUrl(diag.code);
        return diag;
    }

    if (icontains(raw_message, "UTF-8")) {
        diag.code = "L005";
        diag.severity = DiagSeverity::Error;
        diag.message = "invalid UTF-8 byte sequence";
        diag.note = "byte sequence is not valid UTF-8 and cannot be decoded safely";
        diag.help = "save the file as valid UTF-8 or replace the invalid bytes";
        diag.docs_url = documentationUrl(diag.code);
        return diag;
    }

    if (icontains(raw_message, "Invisible")) {
        diag.code = "L008";
        diag.message = "invisible Unicode character in source";
        diag.note = "hidden or non-printing Unicode character can cause subtle parsing or display bugs";
        diag.help = "remove the invisible Unicode character from this line";
        diag.suggestion = "remove invisible Unicode character";
        diag.docs_url = documentationUrl(diag.code);
        return diag;
    }

    if (icontains(raw_message, "comment")) {
        diag.code = "L007";
        diag.message = "unterminated block comment";
        diag.note = "block comment opened with '/*' reached end of file without '*/'";
        diag.help = "close the block comment with '*/'";
        if (!lexeme.empty()) {
            diag.suggestion = "close block comment with '*/'";
            diag.before_preview = trimCopy(lexeme);
            diag.after_preview = diag.before_preview + " */";
            diag.has_preview = !diag.before_preview.empty();
        }
        diag.docs_url = documentationUrl(diag.code);
        return diag;
    }

    if (icontains(raw_message, "!'") || icontains(raw_message, "unexpected character '!'")) {
        diag.code = "L001";
        diag.message = "unexpected character '!'";
        diag.note = "'!' is not a standalone logical negation operator in stobx";
        diag.help = "use 'not ok' for logical negation or '!=' for inequality";
        diag.suggestion = "replace '!' with 'not' or '!='";
        diag.before_preview = "!";
        diag.after_preview = "not";
        diag.has_preview = true;
        diag.docs_url = documentationUrl(diag.code);
        return diag;
    }

    if (severity == DiagSeverity::Error) {
        diag.code = "L001";
        if (!lexeme.empty()) {
            diag.message = "unexpected character '" + std::string(lexeme) + "'";
            diag.note = "'" + std::string(lexeme) + "' is not a valid token in stobx";
            diag.suggestion = "remove unexpected '" + std::string(lexeme) + "'";
            diag.before_preview = std::string(lexeme);
            diag.after_preview = "";
            diag.has_preview = true;
        } else {
            diag.note = "unexpected character encountered in source";
        }
        diag.help = "remove or replace the unexpected character with valid stobx syntax";
    }

    diag.docs_url = documentationUrl(diag.code);
    return diag;
}

void LexerDiag::emit(const SourceSpan& span, const RefinedDiagnostic& diag) {
    const bool is_warning = (diag.severity == DiagSeverity::Warning);
    const char* sev_color = is_warning ? kColorYellow : kColorRed;
    const std::string level_text = is_warning ? "warning" : "error";
    const std::string header = paint(level_text + "[" + diag.code + "]", sev_color);
    const std::string line_str = std::to_string(span.line);
    const std::string gutter_pad(line_str.size(), ' ');
    const std::string file = span.file_path.empty() ? "<source>" : span.file_path;
    const std::string docs = diag.docs_url.empty()
        ? documentationUrl(diag.code)
        : diag.docs_url;

    std::cerr << "\n" << header << ": " << diag.message;
    if (!docs.empty()) {
        std::cerr << " (" << docs << ")";
    }
    std::cerr << "\n";

    std::cerr << "  " << paint("-->", kColorCyan) << " "
              << file << ":" << span.line << ":" << span.column << "\n";

    if (!span.source_line.empty()) {
        std::cerr << "   " << gutter_pad << " " << paint("|", kColorCyan) << "\n";
        std::cerr << "   " << paint(line_str, kColorCyan) << " "
                  << paint("|", kColorCyan) << " " << span.source_line << "\n";
        std::cerr << "   " << gutter_pad << " " << paint("|", kColorCyan) << " ";

        const std::size_t col_byte_offset = (span.column > 0) ? (span.column - 1) : 0;
        const std::size_t safe_byte_offset = std::min(col_byte_offset, span.source_line.size());
        const std::size_t safe_byte_len = span.length > 0 ? span.length : 1;

        for (std::size_t i = 0; i < safe_byte_offset; ++i) {
            const char c = span.source_line[i];
            const unsigned char b = static_cast<unsigned char>(c);
            if (c == '\t') {
                std::cerr << '\t';
            } else if ((b & 0xC0) != 0x80) {
                std::cerr << ' ';
            }
        }

        const std::size_t caret_chars = std::max<std::size_t>(
            1,
            countCodepointsInSlice(span.source_line, safe_byte_offset, safe_byte_len)
        );
        std::cerr << paint(std::string(caret_chars, '^'), sev_color) << "\n";
    }

    if (!diag.suggestion.empty()) {
        std::cerr << "   " << gutter_pad << " " << paint("= suggestion:", kColorGreen)
                  << " " << diag.suggestion << "\n";
    }

    if (diag.has_preview) {
        std::cerr << "   " << gutter_pad << " " << paint("= preview:", kColorCyan) << "\n";
        std::cerr << "   " << gutter_pad << "   " << paint("- before: ", kColorRed)
                  << diag.before_preview << "\n";
        std::cerr << "   " << gutter_pad << "   " << paint("+ after : ", kColorGreen)
                  << diag.after_preview << "\n";
    }

    if (!diag.note.empty()) {
        std::cerr << "   " << gutter_pad << " " << paint("= note:", kColorCyan)
                  << " " << diag.note << "\n";
    }

    if (!diag.help.empty()) {
        std::cerr << "   " << gutter_pad << " " << paint("= help:", kColorGreen)
                  << " " << diag.help << "\n";
    }

    std::cerr << "\n";
}

void LexerDiag::emitDiagnostic(std::string_view source,
                               std::string_view file_path,
                               std::size_t line,
                               std::size_t column,
                               std::size_t length,
                               std::string_view raw_message,
                               DiagSeverity severity,
                               std::string_view lexeme) {
    SourceSpan span{
        file_path.empty() ? std::string("<source>") : std::string(file_path),
        extractLine(source, line),
        line > 0 ? line : 1,
        column > 0 ? column : 1,
        length > 0 ? length : 1
    };
    RefinedDiagnostic diag = refine(raw_message, severity, lexeme);
    emit(span, diag);
}

void LexerDiag::emitFromLexer(const SourceSpan& span,
                              const std::string& message,
                              DiagSeverity severity,
                              const std::string& code,
                              const std::string& note,
                              const std::string& help,
                              std::string_view lexeme,
                              std::string_view suggestion,
                              std::string_view before_preview,
                              std::string_view after_preview) {
    RefinedDiagnostic diag = refine(message, severity, lexeme);

    if (!code.empty() && code != "L000") {
        diag.code = code;
    }
    if (!note.empty()) {
        diag.note = note;
    }
    if (!help.empty()) {
        diag.help = help;
    }
    if (!suggestion.empty()) {
        diag.suggestion = std::string(suggestion);
    }
    if (!before_preview.empty() || !after_preview.empty()) {
        diag.before_preview = std::string(before_preview);
        diag.after_preview = std::string(after_preview);
        diag.has_preview = true;
    }
    diag.docs_url = documentationUrl(diag.code);

    emit(span, diag);
}

void LexerDiag::reportUnexpectedChar(const SourceSpan& span, char ch) {
    const std::string disp = formatChar(ch);
    RefinedDiagnostic diag;
    diag.code = "L001";
    diag.severity = DiagSeverity::Error;
    diag.message = "unexpected character " + disp;
    diag.note = disp + " is not a valid token in stobx";
    diag.help = "remove " + disp + " or wrap it in quotes if intended as literal text";
    diag.suggestion = "remove unexpected " + disp;
    diag.before_preview = std::string(1, ch);
    diag.after_preview = "";
    diag.has_preview = true;
    diag.docs_url = documentationUrl(diag.code);
    emit(span, diag);
}

void LexerDiag::reportUnterminatedString(const SourceSpan& span, bool hit_eof) {
    RefinedDiagnostic diag;
    diag.code = "L002";
    diag.severity = DiagSeverity::Error;
    diag.message = "unterminated string literal";
    diag.note = hit_eof
        ? "string literal starts with '\"' but reaches end of file without a closing '\"'"
        : "string literal starts with '\"' but reaches end of line without a closing '\"'";
    diag.help = hit_eof
        ? "add a closing '\"' before the end of the file, e.g. \"hello\""
        : "add a closing '\"' at the end of the string, e.g. \"hello\"";
    diag.suggestion = "close string literal with '\"'";
    diag.docs_url = documentationUrl(diag.code);
    emit(span, diag);
}

void LexerDiag::reportMalformedNumber(const SourceSpan& span,
                                    std::string_view lexeme,
                                    std::string_view reason) {
    RefinedDiagnostic diag;
    diag.code = "L003";
    diag.severity = DiagSeverity::Error;
    diag.message = !lexeme.empty()
        ? "invalid number '" + std::string(lexeme) + "'"
        : "invalid number";

    std::string_view context_msg = !reason.empty() ? reason : lexeme;
    if (reason.empty() && lexeme.find('_') != std::string_view::npos) {
        context_msg = "underscore";
    }

    diag.note = !reason.empty()
        ? std::string(reason)
        : formatNumberNote(lexeme, context_msg);
    diag.help = formatNumberHelp(lexeme, context_msg);
    attachNumberPreview(diag, lexeme);
    diag.docs_url = documentationUrl(diag.code);
    emit(span, diag);
}

void LexerDiag::reportInvalidEscape(const SourceSpan& span, std::string_view sequence) {
    RefinedDiagnostic diag;
    diag.code = "L004";
    diag.severity = DiagSeverity::Error;
    diag.message = !sequence.empty()
        ? "invalid escape sequence '" + std::string(sequence) + "'"
        : "invalid escape sequence";
    diag.note = !sequence.empty()
        ? "'" + std::string(sequence) + "' is not a recognized escape sequence in stobx"
        : "escape sequence is not recognized in stobx";
    diag.help = "use valid escapes such as \\n, \\t, \\r, \\\\, \\xHH, or \\u{XXXX}";
    attachEscapePreview(diag, sequence);
    diag.docs_url = documentationUrl(diag.code);
    emit(span, diag);
}

void LexerDiag::reportUnicodeIssue(const SourceSpan& span,
                                   std::string_view summary,
                                   bool is_warning) {
    RefinedDiagnostic diag;
    diag.code = is_warning ? "L008" : "L005";
    diag.severity = is_warning ? DiagSeverity::Warning : DiagSeverity::Error;
    diag.message = !summary.empty()
        ? std::string(summary)
        : (is_warning ? "invisible Unicode character in source" : "invalid UTF-8 byte sequence");
    diag.note = is_warning
        ? "hidden or non-printing Unicode character can cause subtle parsing or display bugs"
        : "byte sequence is not valid UTF-8 and cannot be decoded safely";
    diag.help = is_warning
        ? "remove the invisible Unicode character from this line"
        : "save the file as valid UTF-8 or replace the invalid bytes";
    diag.suggestion = is_warning
        ? "remove invisible Unicode character"
        : "replace invalid UTF-8 byte sequence";
    diag.docs_url = documentationUrl(diag.code);
    emit(span, diag);
}

} // namespace stobx::diag

