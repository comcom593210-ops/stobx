#include "OwnershipDiagnostics.h"

#include <sstream>

namespace stobx::ownership {

void OwnershipDiagnostics::reset(const std::string& filePath, const std::string& sourceText) {
    filePath_ = filePath;
    sourceText_ = sourceText;
    diags_.clear();
    errorCount_ = 0;
    warningCount_ = 0;
}

void OwnershipDiagnostics::pushDiag(const std::string& code,
                                    const std::string& message,
                                    uint32_t line, uint32_t col, uint32_t len,
                                    CodeGenSeverity severity,
                                    const std::string& help,
                                    const std::string& note) {
    if (line == 0) line = 1;
    if (col == 0) col = 1;
    if (len == 0) len = 1;
    CodeGenDiagnostic d = CodeGenDiag::makeStageDiagnostic(
        code,
        "ownership",
        message,
        filePath_,
        line,
        col,
        len,
        severity,
        help,
        note,
        {},
        sourceText_
    );
    diags_.push_back(std::move(d));
    if (severity == CodeGenSeverity::Error) {
        ++errorCount_;
    } else if (severity == CodeGenSeverity::Warning) {
        ++warningCount_;
    }
}

void OwnershipDiagnostics::emitUseAfterMove(const Place& place,
                                            const std::string& typeName,
                                            uint32_t line, uint32_t col, uint32_t len,
                                            const MoveOrigin& origin) {
    std::ostringstream note;
    note << "value '" << origin.placeText << "' was previously moved at line " << origin.line;
    if (!origin.reason.empty()) note << " (" << origin.reason << ")";
    const std::string msg = "use of moved value '" + place.toString() + "'";
    const std::string help = "type '" + typeName + "' does not implement Copy; pass a pointer/reference or reassign before reusing";
    pushDiag("O001", msg, line, col, len, CodeGenSeverity::Error, help, note.str());
}

void OwnershipDiagnostics::emitUseAfterPartialMove(const Place& place,
                                                   const std::string& movedField,
                                                   uint32_t line, uint32_t col, uint32_t len,
                                                   const MoveOrigin& origin) {
    std::ostringstream note;
    note << "field '" << movedField << "' was moved at line " << origin.line;
    if (!origin.reason.empty()) note << " (" << origin.reason << ")";
    const std::string msg = "use of partially moved value '" + place.toString() + "'";
    const std::string help = "reassign '" + movedField + "' before using the whole value again";
    pushDiag("O002", msg, line, col, len, CodeGenSeverity::Error, help, note.str());
}

void OwnershipDiagnostics::emitUseAfterConditionalMove(const Place& place,
                                                       const std::string& typeName,
                                                       uint32_t line, uint32_t col, uint32_t len,
                                                       const MoveOrigin& origin) {
    std::ostringstream note;
    note << "value '" << origin.placeText << "' may have been moved in a branch at line " << origin.line;
    if (!origin.reason.empty()) note << " (" << origin.reason << ")";
    const std::string msg = "use of possibly moved value '" + place.toString() + "'";
    const std::string help = "type '" + typeName + "' is non-Copy; ensure all branches either keep it or reassign it before use";
    pushDiag("O003", msg, line, col, len, CodeGenSeverity::Error, help, note.str());
}

void OwnershipDiagnostics::emitUseOfUninitialized(const std::string& varName,
                                                  uint32_t line, uint32_t col, uint32_t len) {
    pushDiag("O005",
             "use of possibly uninitialized variable '" + varName + "'",
             line, col, len,
             CodeGenSeverity::Error,
             "initialize '" + varName + "' before reading it",
             "");
}

void OwnershipDiagnostics::emitMoveInLoop(const Place& place,
                                          const std::string& typeName,
                                          uint32_t line, uint32_t col, uint32_t len) {
    pushDiag("O006",
             "use of moved value '" + place.toString() + "' in previous iteration of loop",
             line, col, len,
             CodeGenSeverity::Error,
             "type '" + typeName + "' is moved on the first iteration; move it out of the loop or borrow it instead",
             "value is captured from an outer scope and moved inside a loop body");
}

void OwnershipDiagnostics::emitDoubleFree(const std::string& varName,
                                          uint32_t line, uint32_t col, uint32_t len,
                                          const MoveOrigin& origin) {
    std::ostringstream note;
    note << "'" << varName << "' was already moved/freed at line " << origin.line;
    if (!origin.reason.empty()) note << " (" << origin.reason << ")";
    pushDiag("O004",
             "cannot free '" + varName + "' because its value has already been moved or freed",
             line, col, len,
             CodeGenSeverity::Error,
             "remove this duplicate free() call; each owned value may only be freed once",
             note.str());
}

void OwnershipDiagnostics::emitBorrowConflict(const Place& place,
                                              const std::string& newKind,
                                              const std::string& existingKind,
                                              uint32_t existingLine,
                                              uint32_t line, uint32_t col, uint32_t len) {
    std::ostringstream note;
    note << existingKind << " borrow already active on '" << place.toString() << "' from line " << existingLine;
    pushDiag("O101",
             "cannot borrow '" + place.toString() + "' as " + newKind + " because it is already borrowed as " + existingKind,
             line, col, len,
             CodeGenSeverity::Error,
             "end the previous borrow (drop or exit its scope) before creating a conflicting borrow",
             note.str());
}

void OwnershipDiagnostics::emitMoveWhileBorrowed(const Place& place,
                                                 uint32_t borrowLine,
                                                 const std::string& holderVar,
                                                 uint32_t line, uint32_t col, uint32_t len) {
    std::ostringstream note;
    note << "borrow of '" << place.toString() << "' occurs at line " << borrowLine;
    if (!holderVar.empty()) note << " (held by '" << holderVar << "')";
    pushDiag("O102",
             "cannot move out of '" + place.toString() + "' because it is borrowed",
             line, col, len,
             CodeGenSeverity::Error,
             "finish using the borrow before moving '" + place.toString() + "'",
             note.str());
}

void OwnershipDiagnostics::emitFreeWhileBorrowed(const Place& place,
                                                 uint32_t borrowLine,
                                                 const std::string& holderVar,
                                                 uint32_t line, uint32_t col, uint32_t len) {
    std::ostringstream note;
    note << "active borrow of '" << place.toString() << "' starts at line " << borrowLine;
    if (!holderVar.empty()) note << " (held by '" << holderVar << "')";
    pushDiag("O103",
             "cannot free '" + place.toString() + "' because it is currently borrowed",
             line, col, len,
             CodeGenSeverity::Error,
             "freeing a borrowed value creates a dangling pointer; wait until the borrow ends",
             note.str());
}

void OwnershipDiagnostics::emitMutateWhileBorrowed(const Place& place,
                                                   const std::string& borrowKind,
                                                   uint32_t borrowLine,
                                                   const std::string& holderVar,
                                                   uint32_t line, uint32_t col, uint32_t len) {
    std::ostringstream note;
    note << borrowKind << " borrow of '" << place.toString() << "' starts at line " << borrowLine;
    if (!holderVar.empty()) note << " (held by '" << holderVar << "')";
    pushDiag("O104",
             "cannot assign to '" + place.toString() + "' because it is borrowed",
             line, col, len,
             CodeGenSeverity::Error,
             "do not modify a value while an active borrow references it",
             note.str());
}

void OwnershipDiagnostics::emitDanglingReturn(const Place& place,
                                              uint32_t borrowLine,
                                              uint32_t line, uint32_t col, uint32_t len) {
    std::ostringstream note;
    note << "local variable '" << place.toString() << "' is borrowed at line " << borrowLine << " and dropped when this function returns";
    pushDiag("O105",
             "cannot return reference to local variable '" + place.toString() + "'",
             line, col, len,
             CodeGenSeverity::Error,
             "return the owned value directly instead of returning its address",
             note.str());
}

void OwnershipDiagnostics::emitBorrowOfMoved(const Place& place,
                                             const MoveOrigin& origin,
                                             uint32_t line, uint32_t col, uint32_t len) {
    std::ostringstream note;
    note << "value '" << origin.placeText << "' was previously moved at line " << origin.line;
    if (!origin.reason.empty()) note << " (" << origin.reason << ")";
    pushDiag("O106",
             "cannot borrow moved value '" + place.toString() + "'",
             line, col, len,
             CodeGenSeverity::Error,
             "borrow the value before moving it, or reassign it first",
             note.str());
}

void OwnershipDiagnostics::emitStaticMutBorrow(const Place& place,
                                                 uint32_t line, uint32_t col, uint32_t len) {
    pushDiag("O107",
             "creating a reference to mutable static variable '" + place.toString() + "' is denied",
             line, col, len,
             CodeGenSeverity::Error,
             "avoid borrowing global 'static mut' directly; pass it as a local parameter instead",
             "references to mutable statics can easily cause aliasing bugs and data races");
}

void OwnershipDiagnostics::emitCallBorrowConflict(const Place& place,
                                                    const std::string& kindA,
                                                    const std::string& kindB,
                                                    const std::string& fnName,
                                                    uint32_t line, uint32_t col, uint32_t len) {
    pushDiag("O108",
             "cannot borrow '" + place.toString() + "' as " + kindA + " and " + kindB + " in the same call to '" + fnName + "'",
             line, col, len,
             CodeGenSeverity::Error,
             "bind one argument to a separate value or copy it before calling '" + fnName + "'",
             "passing overlapping mutable and shared borrows to the same call violates aliasing safety");
}

void OwnershipDiagnostics::emitMissingLifetime(const std::string& fnName, uint32_t line, uint32_t col, uint32_t len) {
    pushDiag("O110",
             "missing lifetime specifier on return type of '" + fnName + "'",
             line, col, len,
             CodeGenSeverity::Error,
             "add a lifetime parameter, e.g. do " + fnName + "<'a>(x: &'a i32, y: &'a i32) -> &'a i32",
             "function takes multiple references so the compiler cannot infer which lifetime the returned reference borrows from");
}

void OwnershipDiagnostics::emitLifetimeTooShort(const std::string& argName, const std::string& holderName,
                                                const std::string& fnName, uint32_t declLine,
                                                uint32_t useLine, uint32_t col, uint32_t len) {
    std::ostringstream note;
    note << "'" << argName << "' is borrowed in call to '" << fnName << "' and dropped before '" << holderName << "' is used here";
    if (declLine > 0) note << " (borrowed at line " << declLine << ")";
    pushDiag("O111",
             "'" + argName + "' does not live long enough for '" + holderName + "'",
             useLine, col, len,
             CodeGenSeverity::Error,
             "move '" + argName + "' to a longer-lived outer scope or return an owned value instead",
             note.str());
}

void OwnershipDiagnostics::emitLifetimeReturnMismatch(const std::string& varName, const std::string& actualLt,
                                                      const std::string& expectedLt,
                                                      uint32_t line, uint32_t col, uint32_t len) {
    pushDiag("O112",
             "lifetime mismatch: returning '" + varName + "' with lifetime '" + actualLt + "', expected '" + expectedLt + "'",
             line, col, len,
             CodeGenSeverity::Error,
             "ensure the returned reference shares lifetime '" + expectedLt + "' or unify both parameters to the same lifetime",
             "function return type promises lifetime '" + expectedLt + "'");
}

void OwnershipDiagnostics::emitMissingTraitMethod(const std::string& traitName, const std::string& typeName,
                                                    const std::string& methodName, uint32_t line, uint32_t col, uint32_t len) {
    pushDiag("T001",
             "not all trait items implemented, missing: '" + methodName + "' in impl '" + traitName + "' for '" + typeName + "'",
             line, col, len,
             CodeGenSeverity::Error,
             "add 'do " + methodName + "(...)' inside 'impl " + traitName + " for " + typeName + "'",
             "trait '" + traitName + "' requires method '" + methodName + "'");
}

void OwnershipDiagnostics::emitTraitBoundNotSatisfied(const std::string& fnName, const std::string& typeName,
                                                        const std::string& traitName, uint32_t line, uint32_t col, uint32_t len) {
    pushDiag("T002",
             "the trait bound '" + typeName + ": " + traitName + "' is not satisfied in call to '" + fnName + "'",
             line, col, len,
             CodeGenSeverity::Error,
             "add 'impl " + traitName + " for " + typeName + " { ... }' before calling '" + fnName + "'",
             "function '" + fnName + "' requires its generic argument to implement '" + traitName + "'");
}

void OwnershipDiagnostics::emitUnknownTrait(const std::string& traitName, uint32_t line, uint32_t col, uint32_t len) {
    pushDiag("T003",
             "cannot find trait '" + traitName + "' in this scope",
             line, col, len,
             CodeGenSeverity::Error,
             "declare 'trait " + traitName + " { ... }' before implementing it",
             "");
}

void OwnershipDiagnostics::emitAwaitOutsideAsync(uint32_t line, uint32_t col, uint32_t len) {
    pushDiag("A001",
             "'await' is only allowed inside 'async do' functions",
             line, col, len,
             CodeGenSeverity::Error,
             "mark the enclosing function as 'async do' or remove 'await'",
             "synchronous functions cannot suspend at an await point");
}

void OwnershipDiagnostics::emitNonSendAcrossAwait(const std::string& holderVar, const std::string& targetVar,
                                                    uint32_t borrowLine, uint32_t awaitLine, uint32_t col, uint32_t len) {
    std::ostringstream note;
    note << "borrow of '" << targetVar << "' held by '" << holderVar << "' (from line " << borrowLine << ") is live across this await";
    pushDiag("A002",
             "borrow '" + holderVar + "' cannot be held across an 'await' point",
             awaitLine, col, len,
             CodeGenSeverity::Error,
             "finish using '" + holderVar + "' before the 'await' so the async task remains Send-safe",
             note.str());
}

void OwnershipDiagnostics::emitNotSend(const std::string& exprName, const std::string& typeName,
                                         const std::string& reason, uint32_t line, uint32_t col, uint32_t len) {
    pushDiag("O120",
             "'" + exprName + "' (type '" + typeName + "') cannot be sent between threads safely",
             line, col, len,
             CodeGenSeverity::Error,
             "type '" + typeName + "' does not satisfy 'Send'; move owned data or remove raw pointers before spawning a thread",
             reason);
}

void OwnershipDiagnostics::emitNotSync(const std::string& exprName, const std::string& typeName,
                                         const std::string& reason, uint32_t line, uint32_t col, uint32_t len) {
    pushDiag("O121",
             "'" + exprName + "' (type '" + typeName + "') cannot be shared between threads safely",
             line, col, len,
             CodeGenSeverity::Error,
             "type '" + typeName + "' does not satisfy 'Sync'; clone/move an owned value instead of sharing a reference across threads",
             reason);
}

void OwnershipDiagnostics::emitUnsafeExternCall(const std::string& fnName,
                                                  uint32_t line, uint32_t col, uint32_t len) {
    pushDiag("O109",
             "call to extern function '" + fnName + "' is unsafe and requires an 'unsafe' block",
             line, col, len,
             CodeGenSeverity::Error,
             "wrap the call inside 'unsafe { ... }' or mark the enclosing function 'unsafe do'",
             "foreign C functions cannot be verified by the Stobx borrow checker");
}

std::vector<std::string> OwnershipDiagnostics::formatAll() const {
    std::vector<std::string> out;
    out.reserve(diags_.size());
    for (const auto& d : diags_) {
        out.push_back(CodeGenDiag::format(d));
    }
    return out;
}

} // namespace stobx::ownership
