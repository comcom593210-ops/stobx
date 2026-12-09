#ifndef STOBX_PARSER_DIAG_H
#define STOBX_PARSER_DIAG_H

#include "Lexer.h"

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace stobx {

class Parser; // Forward declaration for friend access

struct SecondaryLabel {
    uint32_t line = 1u;
    uint32_t column = 1u;
    uint32_t length = 1u;
    std::string message;
};

struct ParserDiagnosticItem {
    std::string code;
    std::string docsUrl;
    std::string message;
    std::string filePath;
    uint32_t line = 1u;
    uint32_t column = 1u;
    uint32_t length = 1u;
    uint32_t spanLength = 1u;
    std::size_t byteOffset = 0u;
    std::string highlightedToken;
    std::string why;
    std::string note;
    std::string help;
    std::string fixIt;
    std::string suggestion;
    std::string didYouMean;

    // Non-intrusive preview ("before -> after") without modifying source files
    bool hasPreview = false;
    std::string beforePreview;
    std::string afterPreview;
    std::string previewBefore;
    std::string previewAfter;

    std::optional<SecondaryLabel> secondary;
    bool hasSecondary = false;
    uint32_t secondaryLine = 0u;
    uint32_t secondaryColumn = 1u;
    uint32_t secondarySpanLength = 1u;
    std::string secondaryMessage;
};

class ParserDiag {
    friend class Parser;

public:
    explicit ParserDiag(
        std::string_view source,
        std::string filePath = "<source>",
        uint32_t tabWidth = 4u,
        std::size_t maxErrors = 100u,
        std::string docsBaseUrl = "https://stobx.dev/errors/"
    );

    void setSource(std::string_view source, std::string filePath);
    void setDocsBaseUrl(std::string docsBaseUrl);
    void setKnownSymbols(std::vector<std::string> symbols);
    void addKnownSymbol(std::string symbol);
    void setMaxErrors(std::size_t maxErrors) noexcept;
    std::size_t maxErrors() const noexcept;
    void clear() noexcept;
    void rollbackTo(std::size_t savedCount) noexcept;

    void report(
        std::string code,
        std::string message,
        uint32_t line,
        uint32_t column,
        uint32_t length,
        std::string highlightedToken = {},
        std::string note = {},
        std::string help = {},
        std::optional<SecondaryLabel> secondary = std::nullopt
    );

    void reportError(
        const Token& token,
        std::string_view sourceSlice,
        std::string message,
        std::string note = {},
        std::string help = {},
        std::string code = {}
    );

    void reportErrorWithSecondary(
        const Token& token,
        std::string_view sourceSlice,
        std::string message,
        uint32_t secondaryLine,
        uint32_t secondaryColumn,
        std::string secondaryMessage,
        uint32_t secondarySpanLength = 1u,
        std::string note = {},
        std::string help = {},
        std::string code = {}
    );

    void reportFromLegacyError(
        uint32_t line,
        const std::string& message,
        const Token* nearToken = nullptr,
        std::string_view nearSlice = {}
    );

    void reportMissingToken(
        const Token& currentToken,
        const Token* previousToken,
        std::string_view currentSlice,
        std::string_view previousSlice,
        std::string expectedDesc,
        std::string note = {},
        std::string help = {}
    );

    bool hasErrors() const noexcept;
    const std::vector<ParserDiagnosticItem>& items() const noexcept;

    std::string formatItem(const ParserDiagnosticItem& item, bool isFirst = false) const;
    std::string formatAll() const;
    std::string formatPlain() const;
    std::string formatJson() const;

private:
    std::string_view source_;
    std::string filePath_;
    uint32_t tabWidth_ = 4u;
    std::size_t maxErrors_ = 100u;
    std::string docsBaseUrl_ = "https://stobx.dev/errors/";
    bool suppressedLimitNotice_ = false;
    std::vector<ParserDiagnosticItem> items_;
    std::vector<std::string> knownSymbols_;

    bool isCascadingOrDuplicate(const ParserDiagnosticItem& candidate) const noexcept;
    bool isCascadingOrDuplicate(
        const ParserDiagnosticItem& candidate,
        std::string_view lineView
    ) const noexcept;

    uint32_t totalLineCount() const noexcept;
    std::string_view extractLineView(uint32_t lineNumber) const noexcept;
    uint32_t computeDisplayColumn(std::string_view lineView, uint32_t codepointColInLine) const noexcept;
    uint32_t computeDisplayWidth(std::string_view slice) const noexcept;
    std::string expandTabsForDisplay(std::string_view lineView) const;
    std::string buildDisplayLineAndCarets(
        std::string_view lineView,
        uint32_t startCodepointCol,
        uint32_t lengthBytes,
        std::string& outCaretLine
    ) const;

    void populateSuggestionAndPreview(
        ParserDiagnosticItem& item,
        std::string_view offendingSlice
    ) const;

    std::string suggestClosestIdentifier(std::string_view tokenText) const;

    static std::string inferWhy(const ParserDiagnosticItem& item, std::string_view lineView);
    static std::string inferCodeFromMessage(std::string_view msg, std::string_view fallbackCode);
    static std::string escapeJsonString(std::string_view input);
};

} // namespace stobx

#endif // STOBX_PARSER_DIAG_H

