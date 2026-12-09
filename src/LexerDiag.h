
#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>

namespace stobx::diag {

enum class DiagSeverity : uint8_t {
    Error,
    Warning
};

struct SourceSpan {
    std::string file_path = "<source>";
    std::string source_line;
    std::size_t line = 1;
    std::size_t column = 1;
    std::size_t length = 1;
};

struct RefinedDiagnostic {
    std::string code = "L000";
    std::string message;
    std::string suggestion;
    std::string before_preview;
    std::string after_preview;
    std::string note;
    std::string help;
    std::string docs_url;
    DiagSeverity severity = DiagSeverity::Error;
    bool has_preview = false;
};

class LexerDiag {
public:
    static std::string documentationUrl(std::string_view code);

    static std::string extractLine(std::string_view source, std::size_t target_line);

    static RefinedDiagnostic refine(std::string_view raw_message,
                                    DiagSeverity severity,
                                    std::string_view lexeme = {});

    static void emit(const SourceSpan& span, const RefinedDiagnostic& diag);

    static void emitDiagnostic(std::string_view source,
                               std::string_view file_path,
                               std::size_t line,
                               std::size_t column,
                               std::size_t length,
                               std::string_view raw_message,
                               DiagSeverity severity = DiagSeverity::Error,
                               std::string_view lexeme = {});

    static void emitFromLexer(const SourceSpan& span,
                               const std::string& message,
                               DiagSeverity severity = DiagSeverity::Error,
                               const std::string& code = "L000",
                               const std::string& note = "",
                               const std::string& help = "",
                               std::string_view lexeme = {},
                               std::string_view suggestion = {},
                               std::string_view before_preview = {},
                               std::string_view after_preview = {});

    static void reportUnexpectedChar(const SourceSpan& span, char ch);
    static void reportUnterminatedString(const SourceSpan& span, bool hit_eof = false);
    static void reportMalformedNumber(const SourceSpan& span,
                                    std::string_view lexeme,
                                    std::string_view reason = {});
    static void reportInvalidEscape(const SourceSpan& span, std::string_view sequence = {});
    static void reportUnicodeIssue(const SourceSpan& span,
                                   std::string_view summary,
                                   bool is_warning = false);
};

} // namespace stobx::diag
