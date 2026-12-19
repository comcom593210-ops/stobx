#pragma once

#include "CodeGenDiag.h"
#include "OwnershipTypes.h"

#include <cstdint>
#include <string>
#include <vector>

namespace stobx::ownership {

class OwnershipDiagnostics {
public:
    void reset(const std::string& filePath, const std::string& sourceText);

    // Phase 1: Move diagnostics (O001 - O006)
    void emitUseAfterMove(const Place& place,
                          const std::string& typeName,
                          uint32_t line, uint32_t col, uint32_t len,
                          const MoveOrigin& origin);

    void emitUseAfterPartialMove(const Place& place,
                                 const std::string& movedField,
                                 uint32_t line, uint32_t col, uint32_t len,
                                 const MoveOrigin& origin);

    void emitUseAfterConditionalMove(const Place& place,
                                     const std::string& typeName,
                                     uint32_t line, uint32_t col, uint32_t len,
                                     const MoveOrigin& origin);

    void emitUseOfUninitialized(const std::string& varName,
                                  uint32_t line, uint32_t col, uint32_t len);

    void emitMoveInLoop(const Place& place,
                        const std::string& typeName,
                        uint32_t line, uint32_t col, uint32_t len);

    void emitDoubleFree(const std::string& varName,
                        uint32_t line, uint32_t col, uint32_t len,
                        const MoveOrigin& origin);

    // Phase 2: Borrow diagnostics (O101 - O106)
    void emitBorrowConflict(const Place& place,
                            const std::string& newKind,
                            const std::string& existingKind,
                            uint32_t existingLine,
                            uint32_t line, uint32_t col, uint32_t len);

    void emitMoveWhileBorrowed(const Place& place,
                               uint32_t borrowLine,
                               const std::string& holderVar,
                               uint32_t line, uint32_t col, uint32_t len);

    void emitFreeWhileBorrowed(const Place& place,
                               uint32_t borrowLine,
                               const std::string& holderVar,
                               uint32_t line, uint32_t col, uint32_t len);

    void emitMutateWhileBorrowed(const Place& place,
                                 const std::string& borrowKind,
                                 uint32_t borrowLine,
                                 const std::string& holderVar,
                                 uint32_t line, uint32_t col, uint32_t len);

    void emitDanglingReturn(const Place& place,
                            uint32_t borrowLine,
                            uint32_t line, uint32_t col, uint32_t len);

    void emitStaticMutBorrow(const Place& place,
                             uint32_t line, uint32_t col, uint32_t len);

    void emitCallBorrowConflict(const Place& place,
                                const std::string& kindA,
                                const std::string& kindB,
                                const std::string& fnName,
                                uint32_t line, uint32_t col, uint32_t len);

    void emitMissingLifetime(const std::string& fnName, uint32_t line, uint32_t col, uint32_t len);
    void emitLifetimeTooShort(const std::string& argName, const std::string& holderName, const std::string& fnName, uint32_t declLine, uint32_t useLine, uint32_t col, uint32_t len);
    void emitLifetimeReturnMismatch(const std::string& varName, const std::string& actualLt, const std::string& expectedLt, uint32_t line, uint32_t col, uint32_t len);

    void emitMissingTraitMethod(const std::string& traitName, const std::string& typeName,
                                const std::string& methodName, uint32_t line, uint32_t col, uint32_t len);
    void emitTraitBoundNotSatisfied(const std::string& fnName, const std::string& typeName,
                                    const std::string& traitName, uint32_t line, uint32_t col, uint32_t len);
    void emitUnknownTrait(const std::string& traitName, uint32_t line, uint32_t col, uint32_t len);

    void emitAwaitOutsideAsync(uint32_t line, uint32_t col, uint32_t len);
    void emitNonSendAcrossAwait(const std::string& holderVar, const std::string& targetVar,
                                uint32_t borrowLine, uint32_t awaitLine, uint32_t col, uint32_t len);

    void emitNotSend(const std::string& exprName, const std::string& typeName,
                     const std::string& reason, uint32_t line, uint32_t col, uint32_t len);
    void emitNotSync(const std::string& exprName, const std::string& typeName,
                     const std::string& reason, uint32_t line, uint32_t col, uint32_t len);

    void emitUnsafeExternCall(const std::string& fnName, uint32_t line, uint32_t col, uint32_t len);

 void emitBorrowOfMoved(const Place& place,
                           const MoveOrigin& origin,
                           uint32_t line, uint32_t col, uint32_t len);

    bool hasErrors() const { return errorCount_ > 0; }
    bool hasWarnings() const { return warningCount_ > 0; }
    size_t errorCount() const { return errorCount_; }

    const std::vector<CodeGenDiagnostic>& diagnostics() const { return diags_; }
    std::vector<std::string> formatAll() const;

private:
    void pushDiag(const std::string& code,
                  const std::string& message,
                  uint32_t line, uint32_t col, uint32_t len,
                  CodeGenSeverity severity,
                  const std::string& help,
                  const std::string& note);

    std::string filePath_;
    std::string sourceText_;
    std::vector<CodeGenDiagnostic> diags_;
    size_t errorCount_ = 0;
    size_t warningCount_ = 0;
};

} // namespace stobx::ownership
