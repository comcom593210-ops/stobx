#pragma once

#include "OwnershipDiagnostics.h"
#include "OwnershipTypes.h"

#include <cstdint>
#include <string>
#include <unordered_map>
#include <algorithm>
#include <vector>

namespace stobx::ownership {

enum class BorrowKind : uint8_t {
    Shared,   // &x
    Mutable   // &mut x
};

struct Loan {
    uint64_t id = 0;
    Place place;
    BorrowKind kind = BorrowKind::Shared;
    int scopeDepth = 0;
    int ownerScopeDepth = 0;
    std::string holderVar;
    uint32_t line = 0;
    uint32_t column = 0;
    uint32_t length = 1;
};

struct BorrowSnapshot {
    std::vector<Loan> activeLoans;
    std::unordered_map<std::string, uint64_t> holderToLoan;
    uint64_t nextId = 1;
};

class BorrowChecker {
public:
    void clear();

    void pushScope();
    void popScope();
 void promoteLoansForHolder(const std::string& holder, size_t targetDepth) {
        for (auto& l : activeLoans_) {
            if (l.holderVar == holder && l.scopeDepth > targetDepth) {
                l.scopeDepth = targetDepth;
            }
        }
    }
 void inheritLoansFromHolder(const std::string& fromHolder, const std::string& toHolder, uint32_t overrideLine = 0) {
        size_t n = activeLoans_.size();
        for (size_t i = 0; i < n; ++i) {
            if (activeLoans_[i].holderVar == fromHolder) {
                Loan copy = activeLoans_[i];
                copy.id = nextLoanId_++;
                copy.holderVar = toHolder;
 if (overrideLine > 0) copy.line = overrideLine;
                activeLoans_.push_back(copy);
            }
        }
    }
    void bindTemporaryLoansTo(const std::string& holder) {
        for (auto& l : activeLoans_) {
            if (l.holderVar.empty()) { l.holderVar = holder; holderToLoan_[holder] = l.id; }
        }
    }
 void expireTemporaryLoans() {
        activeLoans_.erase(
            std::remove_if(activeLoans_.begin(), activeLoans_.end(),
                           [](const Loan& l) { return l.holderVar.empty(); }),
            activeLoans_.end());
    }

    int scopeDepth() const { return scopeDepth_; }

    // Create a borrow of 'place' (returns loan id). Checks O101 conflicts.
    uint64_t createBorrow(const Place& place,
                          BorrowKind kind,
                          int ownerScopeDepth,
                          const std::string& holderVar,
                          uint32_t line, uint32_t col, uint32_t len,
                          OwnershipDiagnostics& diag);

    // Check if 'place' can be moved while borrowed (O102).
    bool checkMove(const Place& place,
                   uint32_t line, uint32_t col, uint32_t len,
                   OwnershipDiagnostics& diag) const;

    // Check if 'varName' can be freed while borrowed (O103).
    bool checkFree(const Place& place,
                   uint32_t line, uint32_t col, uint32_t len,
                   OwnershipDiagnostics& diag) const;

    // Check if 'place' can be mutated/reassigned while borrowed (O104).
    bool checkMutate(const Place& place,
                     uint32_t line, uint32_t col, uint32_t len,
                     OwnershipDiagnostics& diag) const;

    // Check if returning a variable that holds a local borrow escapes (O105).
    bool checkReturnHolder(const std::string& holderVar,
                           uint32_t line, uint32_t col, uint32_t len,
                           OwnershipDiagnostics& diag) const;

    // Associate an existing anonymous loan with a variable binding (e.g. let p = &x;)
    void bindHolder(const std::string& holderVar, uint64_t loanId);

    // Release a holder's loan if reassigned (e.g. p = &y;)
    void releaseHolder(const std::string& holderVar);

    // NLL: expire loans whose holder variable has no future uses at or after currentLine.
    void expireBeforeLine(uint32_t currentLine, const std::unordered_map<std::string, uint32_t>& lastUseLine);

    const std::vector<Loan>& activeLoans() const { return activeLoans_; }

    BorrowSnapshot snapshot() const;
    void restore(const BorrowSnapshot& snap);
    // Polonius-style flow-sensitive merge of active loans from sibling branches.
    void mergeBranches(const std::vector<BorrowSnapshot>& branchSnaps);

private:
    static bool placesOverlap(const Place& a, const Place& b);
    const Loan* findConflictingLoan(const Place& place, bool forWrite) const;

    int scopeDepth_ = 0;
    uint64_t nextLoanId_ = 1;
    std::vector<Loan> activeLoans_;
    std::unordered_map<std::string, uint64_t> holderToLoan_;
};

} // namespace stobx::ownership
