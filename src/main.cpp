
#include "CodeGen.h"
#include "CorrectionEngine.h"
#include "DiagnosticUI.h"
#include "Lexer.h"
#include "Parser.h"
#include "SP.h"
#include "SemanticAnalyzer.h"
#include "ownership/OwnershipChecker.h"
#include "ownership/OwnershipSynthesizer.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <memory>
#include <sstream>
#include <stdexcept>
#include <string>
#include <system_error>
#include <unordered_set>
#include <utility>

using namespace stobx;

namespace {

constexpr std::uintmax_t kMaxSourceBytes = 64ULL * 1024ULL * 1024ULL;
constexpr const char* kSkipOnceMarkerFile = ".stobx_skip_once";

struct CliOptions {
    std::string inputPath;
    bool skipCorrectionPrompt = false;
    bool runAfterBuild = false;
 bool explainOwnership = false;
 bool strictIntent = false;
    bool autoFixIntent = false;
    std::string target;
    std::string outputPath;
 std::string extraLinkArgs;
};

bool parseCliArgs(int argc, char* argv[], CliOptions& opts) {
    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];
        if (arg == "--no-fix") {
            opts.skipCorrectionPrompt = true;
        } else if (arg == "--run") {
            opts.runAfterBuild = true;
        } else if (arg == "--target" && i + 1 < argc) {
            opts.target = argv[++i];
        } else if ((arg == "-o" || arg == "--output") && i + 1 < argc) {
            opts.outputPath = argv[++i];
        } else if (arg == "--link" && i + 1 < argc) {
            if (!opts.extraLinkArgs.empty()) opts.extraLinkArgs += " ";
            opts.extraLinkArgs += argv[++i];
        } else if (arg == "--explain") {
 opts.explainOwnership = true;
 } else if (arg == "--fix") {
            opts.autoFixIntent = true;
        } else if (arg == "--strict-intent") {
 opts.strictIntent = true;
 } else if (!arg.empty() && arg[0] == '-') {
            std::cerr << "Error: Unknown option: " << arg << "\n";
            return false;
        } else if (opts.inputPath.empty()) {
            opts.inputPath = arg;
        } else {
            std::cerr << "Error: Unexpected argument: " << arg << "\n";
            return false;
        }
    }

    if (opts.inputPath.empty()) {
        std::cerr << "Usage: ./stobx [--no-fix] [--run] [--target linux|windows|android|<triple>] [-o <out>] [--explain] [--strict-intent] [--fix] <filename.stobx>\n";
        return false;
    }

    return true;
}

std::string shellEscape(const std::string& raw) {
#ifdef _WIN32
    std::string escaped = "\"";
    for (char ch : raw) {
        if (ch == '"') {
            escaped += "\\\"";
        } else {
            escaped += ch;
        }
    }
    escaped += "\"";
    return escaped;
#else
    std::string escaped = "'";
    for (char ch : raw) {
        if (ch == '\'') {
            escaped += "'\\''";
        } else {
            escaped += ch;
        }
    }
    escaped += "'";
    return escaped;
#endif
}

std::string readFileContents(const std::string& path) {
    std::error_code szErr;
    const auto fileSize = std::filesystem::file_size(path, szErr);
    if (!szErr && fileSize > kMaxSourceBytes) {
        throw std::runtime_error("Source file exceeds maximum supported size: " + path);
    }

    std::ifstream file(path, std::ios::in | std::ios::binary);
    if (!file.is_open()) {
        throw std::runtime_error("Could not open file: " + path);
    }
    std::ostringstream buffer;
    buffer << file.rdbuf();
    return buffer.str();
}

void writeFileContents(const std::string& path, const std::string& content) {
    std::ofstream out(path, std::ios::out | std::ios::trunc | std::ios::binary);
    if (!out.is_open()) {
        throw std::runtime_error("Could not write file: " + path);
    }
    out << content;
}

bool consumeSkipOnceMarker(const std::filesystem::path& markerPath) {
    std::error_code ec;
    if (!std::filesystem::exists(markerPath, ec)) {
        return false;
    }
    std::filesystem::remove(markerPath, ec);
    return true;
}

void armSkipOnceMarker(const std::filesystem::path& markerPath) {
    std::error_code ec;
    std::ofstream out(markerPath, std::ios::out | std::ios::trunc | std::ios::binary);
    if (out.is_open()) {
        out << "1\n";
    }
}

std::size_t clampDiagnosticOffset(
    std::size_t baseOffset,
    std::ptrdiff_t offsetAdjustment,
    std::size_t currentSize
) noexcept {
    const std::ptrdiff_t rawOffset =
        static_cast<std::ptrdiff_t>(baseOffset) + offsetAdjustment;
    if (rawOffset <= 0) {
        return 0u;
    }
    return std::min<std::size_t>(
        static_cast<std::size_t>(rawOffset),
        currentSize
    );
}

bool hasParserErrors(const Parser& parser) noexcept {
    return parser.getParserDiag().hasErrors() || !parser.getErrors().empty();
}

void printParserErrors(const Parser& parser) {
    if (parser.getParserDiag().hasErrors()) {
        std::cerr << parser.getParserDiag().formatAll();
        return;
    }
    for (const auto& error : parser.getErrors()) {
        std::cerr << error << "\n";
    }
}

void resolveFileImports(
    ProgramASTNode* root,
    const std::filesystem::path& baseDir,
    std::unordered_set<std::string>& loadedFiles
) {
    if (!root) return;
    std::vector<std::unique_ptr<ASTNode>> prefixStmts;
    std::vector<std::unique_ptr<ASTNode>> bodyStmts;

    for (auto& stmt : root->statements) {
        if (auto* imp = dynamic_cast<ImportDeclASTNode*>(stmt.get())) {
            std::filesystem::path rel;
            for (const auto& part : imp->path) {
                rel /= part;
            }
            rel += ".stobx";
            std::filesystem::path candidate = baseDir / rel;
            std::error_code ec;
            if (std::filesystem::exists(candidate, ec) && std::filesystem::is_regular_file(candidate, ec)) {
                std::string canon = std::filesystem::weakly_canonical(candidate, ec).string();
                bool hasModuleDecl = false;
                if (loadedFiles.insert(canon).second) {
                    std::string impSrc = readFileContents(candidate.string());
                    Lexer impLexer(impSrc, candidate.string());
                    auto impTokens = impLexer.tokenize();
                    if (impLexer.hasErrors()) {
                        throw std::runtime_error("Lexer error in imported file: " + candidate.string());
                    }
                    auto impParser = std::make_unique<Parser>(impTokens, impSrc, candidate.string());
                    auto impAst = impParser->parse();
                    if (hasParserErrors(*impParser)) {
                        printParserErrors(*impParser);
                        throw std::runtime_error("Parser error in imported file: " + candidate.string());
                    }
                    resolveFileImports(impAst.get(), candidate.parent_path(), loadedFiles);
                    for (auto& s : impAst->statements) {
                        if (dynamic_cast<ModuleDeclASTNode*>(s.get())) {
                            hasModuleDecl = true;
                        }
                        prefixStmts.push_back(std::move(s));
                    }
                }
                if (!hasModuleDecl) {
                    continue;
                }
            }
        }
        bodyStmts.push_back(std::move(stmt));
    }

    for (auto& s : bodyStmts) {
        prefixStmts.push_back(std::move(s));
    }
    root->statements = std::move(prefixStmts);
}

} // namespace


#include <unordered_map>
#include <cstdint>
#include <stdexcept>
#include <string>
#include <vector>

namespace stobx_pre {
using namespace stobx;

struct MacroDef {
    std::vector<std::string> params;
    std::vector<Token> body;
};

struct ComptimeVal {
    bool isBool = false;
    int64_t i = 0;
    bool b = false;
};

static std::vector<Token> expandMacros(const std::vector<Token>& in, std::string_view src,
                                       std::unordered_map<std::string, MacroDef>& macros,
                                       int depth,
                                       std::string& err) {
    if (depth > 64) {
        err = "error[M002]: macro recursion limit exceeded";
        return in;
    }
    std::vector<Token> out;
    size_t i = 0;
    while (i < in.size()) {
        // macro name(p1, p2) { body }
        if (in[i].type == TokenType::MACRO && depth == 0) {
            if (i + 2 >= in.size() || in[i + 1].type != TokenType::IDENTIFIER ||
                in[i + 2].type != TokenType::LPAREN) {
                err = "error[M001]: expected 'macro name(params) { body }'";
                return out;
            }
            std::string mname = std::string(in[i + 1].text(src));
            size_t j = i + 3;
            MacroDef def;
            while (j < in.size() && in[j].type != TokenType::RPAREN) {
                if (in[j].type == TokenType::IDENTIFIER) {
                    def.params.push_back(std::string(in[j].text(src)));
                } else if (in[j].type != TokenType::COMMA) {
                    err = "error[M001]: invalid macro parameter '" + std::string(in[j].text(src)) + "'";
                    return out;
                }
                ++j;
            }
            if (j >= in.size() || in[j].type != TokenType::RPAREN) {
                err = "error[M001]: expected ')' in macro declaration";
                return out;
            }
            ++j;
            if (j >= in.size() || in[j].type != TokenType::LBRACE) {
                err = "error[M001]: expected '{' in macro body";
                return out;
            }
            ++j;
            int braceDepth = 1;
            while (j < in.size() && braceDepth > 0) {
                if (in[j].type == TokenType::LBRACE) ++braceDepth;
                else if (in[j].type == TokenType::RBRACE) --braceDepth;
                if (braceDepth > 0) def.body.push_back(in[j]);
                ++j;
            }
            if (braceDepth != 0) {
                err = "error[M001]: unclosed '{' in macro body";
                return out;
            }
            macros[mname] = std::move(def);
            i = j;
            continue;
        }
        // macro invocation: name!(arg1, arg2)
        if (in[i].type == TokenType::IDENTIFIER &&
            i + 2 < in.size() &&
            in[i + 1].type == TokenType::BANG &&
            in[i + 2].type == TokenType::LPAREN) {
            auto it = macros.find(std::string(in[i].text(src)));
            if (it != macros.end()) {
                const MacroDef& def = it->second;
                std::vector<std::vector<Token>> args;
                std::vector<Token> cur;
                size_t j = i + 3;
                int pDepth = 1, bDepth = 0, cDepth = 0;
                while (j < in.size() && pDepth > 0) {
                    auto t = in[j].type;
                    if (t == TokenType::LPAREN) ++pDepth;
                    else if (t == TokenType::RPAREN) --pDepth;
                    else if (t == TokenType::LBRACKET) ++bDepth;
                    else if (t == TokenType::RBRACKET) --bDepth;
                    else if (t == TokenType::LBRACE) ++cDepth;
                    else if (t == TokenType::RBRACE) --cDepth;
                    if (pDepth == 1 && bDepth == 0 && cDepth == 0 && t == TokenType::COMMA) {
                        args.push_back(std::move(cur));
                        cur.clear();
                    } else if (pDepth > 0) {
                        cur.push_back(in[j]);
                    }
                    ++j;
                }
                if (!cur.empty() || !args.empty()) args.push_back(std::move(cur));
                if (args.size() != def.params.size()) {
                    err = "error[M003]: macro '" + std::string(in[i].text(src)) + "' expected " +
                          std::to_string(def.params.size()) + " args, got " +
                          std::to_string(args.size());
                    return out;
                }
                std::unordered_map<std::string, std::vector<Token>> bind;
                for (size_t k = 0; k < def.params.size(); ++k) {
                    bind[def.params[k]] = args[k];
                }
                std::vector<Token> sub;
                for (const auto& bt : def.body) {
                    if (bt.type == TokenType::IDENTIFIER) {
                        auto bi = bind.find(std::string(bt.text(src)));
                        if (bi != bind.end()) {
                            for (const auto& at : bi->second) sub.push_back(at);
                            continue;
                        }
                    }
                    sub.push_back(bt);
                }
                auto expanded = expandMacros(sub, src, macros, depth + 1, err);
                if (!err.empty()) return out;
                for (auto& et : expanded) out.push_back(std::move(et));
                i = j;
                continue;
            }
        }
        out.push_back(in[i]);
        ++i;
    }
    return out;
}

class ComptimeEval {
public:
    ComptimeEval(const std::vector<Token>& t, std::string_view s) : toks_(t), src_(s) {}
    ComptimeVal eval() {
        ComptimeVal v = parseOr();
        if (pos_ != toks_.size()) throw std::runtime_error("unexpected token in comptime: " + std::string(toks_[pos_].text(src_)));
        return v;
    }
private:
    const std::vector<Token>& toks_; std::string_view src_;
    size_t pos_ = 0;
    bool match(TokenType t) {
        if (pos_ < toks_.size() && toks_[pos_].type == t) { ++pos_; return true; }
        return false;
    }
    TokenType peek() const { return pos_ < toks_.size() ? toks_[pos_].type : TokenType::RPAREN; }
    int64_t asInt(const ComptimeVal& v) const { return v.isBool ? (v.b ? 1 : 0) : v.i; }
    bool asBool(const ComptimeVal& v) const { return v.isBool ? v.b : (v.i != 0); }
    ComptimeVal parseOr() {
        auto v = parseAnd();
        while (match(TokenType::OR)) { auto r = parseAnd(); v = {true, 0, asBool(v) || asBool(r)}; }
        return v;
    }
    ComptimeVal parseAnd() {
        auto v = parseEq();
        while (match(TokenType::AND)) { auto r = parseEq(); v = {true, 0, asBool(v) && asBool(r)}; }
        return v;
    }
    ComptimeVal parseEq() {
        auto v = parseRel();
        while (true) {
            if (match(TokenType::EQUAL_EQUAL)) { auto r = parseRel(); v = {true, 0, asInt(v) == asInt(r)}; }
            else if (match(TokenType::NOT_EQUAL)) { auto r = parseRel(); v = {true, 0, asInt(v) != asInt(r)}; }
            else break;
        }
        return v;
    }
    ComptimeVal parseRel() {
        auto v = parseAdd();
        while (true) {
            if (match(TokenType::LESS)) { auto r = parseAdd(); v = {true, 0, asInt(v) < asInt(r)}; }
            else if (match(TokenType::LESS_EQUAL)) { auto r = parseAdd(); v = {true, 0, asInt(v) <= asInt(r)}; }
            else if (match(TokenType::GREATER)) { auto r = parseAdd(); v = {true, 0, asInt(v) > asInt(r)}; }
            else if (match(TokenType::GREATER_EQUAL)) { auto r = parseAdd(); v = {true, 0, asInt(v) >= asInt(r)}; }
            else break;
        }
        return v;
    }
    ComptimeVal parseAdd() {
        auto v = parseMul();
        while (true) {
            if (match(TokenType::PLUS)) { auto r = parseMul(); v = {false, asInt(v) + asInt(r), false}; }
            else if (match(TokenType::MINUS)) { auto r = parseMul(); v = {false, asInt(v) - asInt(r), false}; }
            else break;
        }
        return v;
    }
    ComptimeVal parseMul() {
        auto v = parseUnary();
        while (true) {
            if (match(TokenType::MULTIPLY)) { auto r = parseUnary(); v = {false, asInt(v) * asInt(r), false}; }
            else if (match(TokenType::DIVIDE)) {
                auto r = parseUnary();
                int64_t d = asInt(r);
                if (d == 0) throw std::runtime_error("division by zero in comptime");
                v = {false, asInt(v) / d, false};
            } else if (match(TokenType::MODULO)) {
                auto r = parseUnary();
                int64_t d = asInt(r);
                if (d == 0) throw std::runtime_error("modulo by zero in comptime");
                v = {false, asInt(v) % d, false};
            } else break;
        }
        return v;
    }
    ComptimeVal parseUnary() {
        if (match(TokenType::MINUS)) { auto r = parseUnary(); return {false, -asInt(r), false}; }
        if (match(TokenType::PLUS)) { auto r = parseUnary(); return {false, asInt(r), false}; }
        if (match(TokenType::BANG) || match(TokenType::NOT)) { auto r = parseUnary(); return {true, 0, !asBool(r)}; }
        return parsePrimary();
    }
    ComptimeVal parsePrimary() {
        if (pos_ >= toks_.size()) throw std::runtime_error("unexpected end of comptime expression");
        const Token& tk = toks_[pos_++];
        if (tk.type == TokenType::NUMBER) return {false, std::stoll(std::string(tk.text(src_))), false};
        if (tk.type == TokenType::HEX_LITERAL) return {false, std::stoll(std::string(tk.text(src_)), nullptr, 16), false};
        if (tk.type == TokenType::BINARY_LITERAL) {
            std::string s = std::string(tk.text(src_));
            if (s.size() > 2 && s[0] == '0' && (s[1] == 'b' || s[1] == 'B')) s = s.substr(2);
            return {false, std::stoll(s, nullptr, 2), false};
        }
        if (tk.type == TokenType::TRUE) return {true, 0, true};
        if (tk.type == TokenType::FALSE) return {true, 0, false};
        if (tk.type == TokenType::LPAREN) {
            auto v = parseOr();
            if (!match(TokenType::RPAREN)) throw std::runtime_error("expected ')' in comptime expression");
            return v;
        }
        throw std::runtime_error("non-constant token in comptime: '" + std::string(tk.text(src_)) + "'");
    }
};

static std::vector<Token> preprocessMacrosAndComptime(const std::vector<Token>& raw, std::string& source, std::string& err) {
    std::unordered_map<std::string, MacroDef> macros;
    auto expanded = expandMacros(raw, source, macros, 0, err);
    if (!err.empty()) return expanded;

    std::vector<Token> out;
    size_t i = 0;
    while (i < expanded.size()) {
        if (expanded[i].type == TokenType::COMPTIME) {
            if (i + 1 >= expanded.size() || expanded[i + 1].type != TokenType::LPAREN) {
                err = "error[C010]: expected '(' after 'comptime'";
                return out;
            }
            size_t j = i + 2;
            int depth = 1;
            std::vector<Token> exprToks;
            while (j < expanded.size() && depth > 0) {
                if (expanded[j].type == TokenType::LPAREN) ++depth;
                else if (expanded[j].type == TokenType::RPAREN) --depth;
                if (depth > 0) exprToks.push_back(expanded[j]);
                ++j;
            }
            if (depth != 0) {
                err = "error[C010]: unclosed '(' in comptime expression";
                return out;
            }
            try {
                ComptimeEval ev(exprToks, source);
                ComptimeVal val = ev.eval();
                Token res = expanded[i];
                if (val.isBool) {
                    res.type = val.b ? TokenType::TRUE : TokenType::FALSE;
                    { std::string l = val.b ? "true" : "false"; res.offset = (uint32_t)source.size(); res.length = (uint32_t)l.size(); source += l + " "; }
                } else {
                    res.type = TokenType::NUMBER;
                    { std::string l = std::to_string(val.i); res.offset = (uint32_t)source.size(); res.length = (uint32_t)l.size(); source += l + " "; }
                }
                out.push_back(res);
            } catch (const std::exception& e) {
                err = std::string("error[C011]: ") + e.what();
                return out;
            }
            i = j;
            continue;
        }
        out.push_back(expanded[i]);
        ++i;
    }
    return out;
}
} // namespace stobx_pre

int main(int argc, char* argv[]) {
    CliOptions opts;
    if (!parseCliArgs(argc, argv, opts)) {
        return 1;
    }

    const std::filesystem::path skipMarkerPath(kSkipOnceMarkerFile);
    const bool skipPromptThisRun = consumeSkipOnceMarker(skipMarkerPath);

    SP processor;
    if (!processor.process(opts.inputPath.c_str())) {
        std::cerr << "Error: Pre-processing failed for " << opts.inputPath << "\n";
        return 1;
    }

    try {
        std::string sourceCode;
        {
            std::unordered_set<std::string> _impDone, _impActive;
            std::function<bool(const std::string&, std::string&)> _expandImp =
                [&](const std::string& fp, std::string& out) -> bool {
                std::error_code _ec;
                auto _ap = std::filesystem::weakly_canonical(std::filesystem::path(fp), _ec);
                std::string _key = _ec ? fp : _ap.string();
                if (_impActive.count(_key)) {
                    throw std::runtime_error("Circular import detected: " + fp);
                }
                if (_impDone.count(_key)) return true;
                std::string _txt = readFileContents(fp);
                _impActive.insert(_key);
                std::filesystem::path _base = std::filesystem::path(fp).parent_path();
                std::istringstream _iss(_txt);
                std::string _ln;
                while (std::getline(_iss, _ln)) {
                    size_t _p = 0;
                    while (_p < _ln.size() && (_ln[_p] == ' ' || _ln[_p] == '\t')) ++_p;
                    if (_ln.compare(_p, 7, "import ") == 0) {
                        size_t _q1 = _ln.find('"', _p + 7);
                        size_t _q2 = (_q1 != std::string::npos) ? _ln.find('"', _q1 + 1) : std::string::npos;
                        if (_q1 != std::string::npos && _q2 != std::string::npos) {
                            std::string _rel = _ln.substr(_q1 + 1, _q2 - _q1 - 1);
                            std::filesystem::path _ip(_rel);
                            if (_ip.is_relative() && !_base.empty() && !std::filesystem::exists(_ip, _ec)) {
                                _ip = _base / _ip;
                            }
                            if (!_expandImp(_ip.string(), out)) return false;
                            continue;
                        }
                    }
                    out += _ln;
                    out += '\n';
                }
                _impActive.erase(_key);
                _impDone.insert(_key);
                return true;
            };
            _expandImp(opts.inputPath, sourceCode);
        }

        Lexer lexer(sourceCode, opts.inputPath);
        auto tokens = lexer.tokenize();
        if (lexer.hasErrors()) {
            return 1;
        }
        {
            std::string preErr;
            tokens = stobx_pre::preprocessMacrosAndComptime(tokens, sourceCode, preErr);
            if (!preErr.empty()) {
                std::cerr << preErr << std::endl;
                return 1;
            }
        }

        auto parser = std::make_unique<Parser>(tokens, sourceCode, opts.inputPath);
        auto ast = parser->parse();

        if (hasParserErrors(*parser)) {
            printParserErrors(*parser);
        }

        bool anyFileModified = false;

        if (!parser->getDiagnostics().empty() && !opts.skipCorrectionPrompt && !skipPromptThisRun) {
            DiagnosticUI ui;
            CorrectionEngine correctionEngine;

            std::string currentSourceCode = sourceCode;
            std::ptrdiff_t offsetAdjustment = 0;

            for (const auto& diagnostic : parser->getDiagnostics()) {
                ui.showDiagnostic(diagnostic);

                const std::string correction =
                    correctionEngine.suggestCorrection(diagnostic.id);
                ui.showCorrection(correction);

                Diagnostic adjustedDiagnostic = diagnostic;
                adjustedDiagnostic.offset = clampDiagnosticOffset(
                    diagnostic.offset,
                    offsetAdjustment,
                    currentSourceCode.size()
                );

                const std::string preview = correctionEngine.createPreview(
                    currentSourceCode,
                    adjustedDiagnostic
                );

                if (preview.empty()) {
                    std::cout << "Could not create correction preview.\n";
                    continue;
                }

                if (ui.askForCorrection()) {
                    writeFileContents(opts.inputPath, preview);
                    offsetAdjustment +=
                        static_cast<std::ptrdiff_t>(preview.size()) -
                        static_cast<std::ptrdiff_t>(currentSourceCode.size());
                    currentSourceCode = preview;
                    anyFileModified = true;
                } else {
                    armSkipOnceMarker(skipMarkerPath);
                    std::cout << "\nCorrection skipped for next run.";
                    if (anyFileModified) {
                        std::cout << " (Earlier accepted changes were already saved to file.)";
                    }
                    std::cout << "\n";
                    break;
                }
            }

            if (anyFileModified) {
                sourceCode = currentSourceCode;
                Lexer updatedLexer(sourceCode, opts.inputPath);
                tokens = updatedLexer.tokenize();
                if (updatedLexer.hasErrors()) {
                    return 1;
                }
                auto updatedParser = std::make_unique<Parser>(tokens, sourceCode, opts.inputPath);

                ast = updatedParser->parse();
                parser = std::move(updatedParser);
            }
        }

        if (hasParserErrors(*parser)) {
            if (anyFileModified) {
                printParserErrors(*parser);
            }
            return 1;
        }

        {
            std::unordered_set<std::string> loadedImports;
            std::error_code ec;
            loadedImports.insert(std::filesystem::weakly_canonical(opts.inputPath, ec).string());
            const std::filesystem::path importBase =
                std::filesystem::path(opts.inputPath).parent_path().empty()
                    ? std::filesystem::path(".")
                    : std::filesystem::path(opts.inputPath).parent_path();
            resolveFileImports(ast.get(), importBase, loadedImports);
        }

        stobx::ownership::SynthesizerOptions synthOpts;
        synthOpts.explain = opts.explainOwnership;
        synthOpts.strictIntent = opts.strictIntent;
        synthOpts.autoFix = opts.autoFixIntent;
        stobx::ownership::OwnershipSynthesizer ownershipSynth(synthOpts);
        ownershipSynth.synthesize(ast.get(), opts.inputPath, sourceCode);
        if (!ownershipSynth.hasErrors()) ownershipSynth.saveContracts(opts.inputPath + ".contracts");
        if (ownershipSynth.hasErrors()) {
            return 1;
        }
        SemanticAnalyzer semanticAnalyzer;
        semanticAnalyzer.analyze(ast.get(), opts.inputPath, sourceCode);
        if (semanticAnalyzer.hasErrors()) {
            for (const auto& err : semanticAnalyzer.getErrors()) {
                std::cerr << err << "\n";
            }
            return 1;
        }
        if (semanticAnalyzer.hasWarnings()) {
            for (const auto& err : semanticAnalyzer.getErrors()) {
                std::cerr << err << "\n";
            }
        }
stobx::ownership::OwnershipChecker ownershipChecker;
ownershipChecker.analyze(ast.get(), opts.inputPath, sourceCode);
if (ownershipChecker.hasErrors()) {
    for (const auto& err : ownershipChecker.getFormattedDiagnostics()) {
        std::cerr << err << "\n";
    }
    return 1;
}

        const std::filesystem::path inputFsPath(opts.inputPath);
        const std::filesystem::path stemName = inputFsPath.stem();
        if (stemName.empty()) {
            throw std::runtime_error("Invalid input file stem name for: " + opts.inputPath);
        }

        const std::filesystem::path outputDir =
            inputFsPath.parent_path().empty()
                ? std::filesystem::path(".")
                : inputFsPath.parent_path();
        const std::filesystem::path targetLlPath =
            outputDir / (stemName.string() + ".ll");
        std::filesystem::path exePath = outputDir / stemName;

        std::error_code fsErr;
        if (std::filesystem::exists(exePath, fsErr) &&
            std::filesystem::is_directory(exePath, fsErr)) {
            throw std::runtime_error(
                "Output executable path collides with an existing directory: " +
                exePath.string()
            );
        }

        if (std::filesystem::exists(inputFsPath, fsErr) &&
            std::filesystem::exists(exePath, fsErr) &&
            std::filesystem::equivalent(inputFsPath, exePath, fsErr)) {
            throw std::runtime_error(
                "Refusing to overwrite source file with compiled binary: " +
                exePath.string()
            );
        }

        if (std::filesystem::exists(targetLlPath, fsErr)) {
            std::filesystem::remove(targetLlPath, fsErr);
        }

        std::string resolvedTriple;
        bool isCrossWindows = false;
        bool isCrossAndroid = false;
        if (!opts.target.empty()) {
            if (opts.target == "linux") resolvedTriple = "x86_64-unknown-linux-gnu";
            else if (opts.target == "windows" || opts.target == "win") { resolvedTriple = "x86_64-pc-windows-gnu"; isCrossWindows = true; }
            else if (opts.target == "android" || opts.target == "android-arm64") { resolvedTriple = "aarch64-linux-android24"; isCrossAndroid = true; }
            else if (opts.target == "android-armv7") { resolvedTriple = "armv7a-linux-androideabi24"; isCrossAndroid = true; }
            else resolvedTriple = opts.target;
            setenv("STOBX_TARGET_TRIPLE", resolvedTriple.c_str(), 1);
            if (!opts.outputPath.empty()) exePath = opts.outputPath;
            if (isCrossWindows && exePath.extension() != ".exe") exePath += ".exe";
        } else if (!opts.outputPath.empty()) {
            exePath = opts.outputPath;
        }
        CodeGen codegen;
        try {
            codegen.generate(ast.get(), opts.inputPath, sourceCode);
            if (codegen.hasErrors()) {
                std::cerr << codegen.getFormattedDiagnostics();
                return 1;
            }
            if (!codegen.emitIRToFile(targetLlPath.string())) {
                if (!codegen.getDiagnostics().empty()) {
                    std::cerr << codegen.getFormattedDiagnostics();
                }
                return 1;
            }
            if (!codegen.getDiagnostics().empty()) {
                std::cerr << codegen.getFormattedDiagnostics();
            }
        } catch (...) {
            if (!codegen.getDiagnostics().empty()) {
                std::cerr << codegen.getFormattedDiagnostics();
            }
            throw;
        }

        if (!std::filesystem::exists(targetLlPath, fsErr)) {
            throw std::runtime_error(
                "Generated LLVM IR file not found: " + targetLlPath.string()
            );
        }

        std::string compileCmd;
        if (isCrossWindows) {
            const std::filesystem::path objPath = targetLlPath.string() + ".obj";
            compileCmd = "llc -filetype=obj -mtriple=" + resolvedTriple + " " +
                         shellEscape(targetLlPath.string()) + " -o " + shellEscape(objPath.string()) +
                         " && x86_64-w64-mingw32-gcc " + shellEscape(objPath.string()) +
                         " -o " + shellEscape(exePath.string());
        } else if (isCrossAndroid) {
            const char* ndk = std::getenv("ANDROID_NDK_HOME");
            if (ndk && *ndk) {
                const std::string ndkClang = std::string(ndk) + "/toolchains/llvm/prebuilt/linux-x86_64/bin/clang";
                compileCmd = shellEscape(ndkClang) + " --target=" + resolvedTriple + " " +
                             shellEscape(targetLlPath.string()) + " -o " + shellEscape(exePath.string());
            } else {
                const std::filesystem::path objPath = targetLlPath.string() + ".o";
                compileCmd = "llc -filetype=obj -mtriple=" + resolvedTriple + " " +
                             shellEscape(targetLlPath.string()) + " -o " + shellEscape(objPath.string());
                std::cout << "[android] ANDROID_NDK_HOME not set; built object file: " << objPath.string() << "\n";
            }
        } else {
            compileCmd = "clang " + shellEscape(targetLlPath.string()) +
                         " -o " + shellEscape(exePath.string());
 }
 if (!opts.extraLinkArgs.empty()) {
 compileCmd += " " + opts.extraLinkArgs;
        }
        const int compileResult = std::system(compileCmd.c_str());
        if (compileResult < 0) {
            throw std::runtime_error(
                "Failed to invoke shell/compiler for: " + targetLlPath.string()
            );
        }
        if (compileResult != 0) {
            throw std::runtime_error(
                "clang failed while compiling: " + targetLlPath.string()
            );
        }

        if (opts.runAfterBuild && !isCrossWindows && !isCrossAndroid) {
            const std::string runCmd = shellEscape(exePath.string());
            const int runResult = std::system(runCmd.c_str());
            if (runResult < 0) {
                throw std::runtime_error(
                    "Failed to invoke shell to run executable: " + exePath.string()
                );
            }
            if (runResult != 0) {
                throw std::runtime_error(
                    "Compiled program exited with non-zero status: " + exePath.string()
                );
            }
        }
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << "\n";
        return 1;
    }

// 2026/10/5

    return 0;
}