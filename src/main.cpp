
#include "CodeGen.h"
#include "CorrectionEngine.h"
#include "DiagnosticUI.h"
#include "Lexer.h"
#include "Parser.h"
#include "SP.h"
#include "SemanticAnalyzer.h"
#include "ownership/OwnershipChecker.h"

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
};

bool parseCliArgs(int argc, char* argv[], CliOptions& opts) {
    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];
        if (arg == "--no-fix") {
            opts.skipCorrectionPrompt = true;
        } else if (arg == "--run") {
            opts.runAfterBuild = true;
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
        std::cerr << "Usage: ./stobx [--no-fix] [--run] <filename.stobx>\n";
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
        std::string sourceCode = readFileContents(opts.inputPath);

        Lexer lexer(sourceCode, opts.inputPath);
        auto tokens = lexer.tokenize();
        if (lexer.hasErrors()) {
            return 1;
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
        const std::filesystem::path exePath = outputDir / stemName;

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

        const std::string compileCmd =
            "clang " + shellEscape(targetLlPath.string()) +
            " -o " + shellEscape(exePath.string());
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

        if (opts.runAfterBuild) {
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