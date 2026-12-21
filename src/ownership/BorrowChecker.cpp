#include "BorrowChecker.h"

#include <algorithm>

namespace stobx::ownership {

void BorrowChecker::clear() {
    scopeDepth_ = 0;
    nextLoanId_ = 1;
    activeLoans_.clear();
    holderToLoan_.clear();
}

void BorrowChecker::pushScope() {
    ++scopeDepth_;
}

void BorrowChecker::popScope() {
    // Expire all loans created inside the exiting scope.
    activeLoans_.erase(
        std::remove_if(activeLoans_.begin(), activeLoans_.end(),
                       [this](const Loan& loan) {
                           if (loan.scopeDepth >= scopeDepth_) {
                               if (!loan.holderVar.empty()) {
                                   auto it = holderToLoan_.find(loan.holderVar);
                                   if (it != holderToLoan_.end() && it->second == loan.id) {
                                       holderToLoan_.erase(it);
                                   }
                               }
                               return true;
                           }
                           return false;
                       }),
        activeLoans_.end()
    );
    if (scopeDepth_ > 0) --scopeDepth_;
}

bool BorrowChecker::placesOverlap(const Place& a, const Place& b) {
    if (a.root != b.root) return false;
    // Disjoint struct fields (e.g. s.x vs s.y) do NOT overlap!
    return a.isPrefixOf(b) || b.isPrefixOf(a);
}

const Loan* BorrowChecker::findConflictingLoan(const Place& place, bool forWrite) const {
    for (const auto& loan : activeLoans_) {
        if (!placesOverlap(loan.place, place)) continue;
        if (forWrite || loan.kind == BorrowKind::Mutable) {
            return &loan;
        }
    }
    return nullptr;
}

uint64_t BorrowChecker::createBorrow(const Place& place,
                                     BorrowKind kind,
                                     int ownerScopeDepth,
                                     const std::string& holderVar,
                                     uint32_t line, uint32_t col, uint32_t len,
                                     OwnershipDiagnostics& diag) {
    const bool wantsWrite = (kind == BorrowKind::Mutable);
    if (const Loan* conflict = findConflictingLoan(place, wantsWrite)) {
        diag.emitBorrowConflict(place,
                                wantsWrite ? "mutable" : "immutable",
                                conflict->kind == BorrowKind::Mutable ? "mutable" : "immutable",
                                conflict->line,
                                line, col, len);
        return 0;
    }

    Loan loan;
    loan.id = nextLoanId_++;
    loan.place = place;
    loan.kind = kind;
    loan.scopeDepth = scopeDepth_;
    loan.ownerScopeDepth = ownerScopeDepth;
    loan.holderVar = holderVar;
    loan.line = line;
    loan.column = col;
    loan.length = len;

    if (!holderVar.empty()) {
        holderToLoan_[holderVar] = loan.id;
    }
    activeLoans_.push_back(std::move(loan));
    return activeLoans_.back().id;
}

bool BorrowChecker::checkMove(const Place& place,
                              uint32_t line, uint32_t col, uint32_t len,
                              OwnershipDiagnostics& diag) const {
    for (const auto& loan : activeLoans_) {
        if (placesOverlap(loan.place, place)) {
            diag.emitMoveWhileBorrowed(place, loan.line, loan.holderVar, line, col, len);
            return false;
        }
    }
    return true;
}

bool BorrowChecker::checkFree(const Place& place,
                              uint32_t line, uint32_t col, uint32_t len,
                              OwnershipDiagnostics& diag) const {
    for (const auto& loan : activeLoans_) {
        if (placesOverlap(loan.place, place)) {
            diag.emitFreeWhileBorrowed(place, loan.line, loan.holderVar, line, col, len);
            return false;
        }
    }
    return true;
}

bool BorrowChecker::checkMutate(const Place& place,
                                uint32_t line, uint32_t col, uint32_t len,
                                OwnershipDiagnostics& diag) const {
    for (const auto& loan : activeLoans_) {
        if (placesOverlap(loan.place, place)) {
            diag.emitMutateWhileBorrowed(place,
                                         loan.kind == BorrowKind::Mutable ? "mutable" : "immutable",
                                         loan.line, loan.holderVar,
                                         line, col, len);
            return false;
        }
    }
    return true;
}

bool BorrowChecker::checkReturnHolder(const std::string& holderVar,
                                      uint32_t line, uint32_t col, uint32_t len,
                                      OwnershipDiagnostics& diag) const {
    auto it = holderToLoan_.find(holderVar);
    if (it == holderToLoan_.end()) return true;
    const uint64_t loanId = it->second;
    for (const auto& loan : activeLoans_) {
        if (loan.id == loanId && loan.ownerScopeDepth >= 1) {
            diag.emitDanglingReturn(loan.place, loan.line, line, col, len);
            return false;
        }
    }
    return true;
}

void BorrowChecker::bindHolder(const std::string& holderVar, uint64_t loanId) {
    if (holderVar.empty() || loanId == 0) return;
    releaseHolder(holderVar);
    for (auto& loan : activeLoans_) {
        if (loan.id == loanId) {
            loan.holderVar = holderVar;
            holderToLoan_[holderVar] = loanId;
            return;
        }
    }
}

void BorrowChecker::releaseHolder(const std::string& holderVar) {
    auto it = holderToLoan_.find(holderVar);
    if (it == holderToLoan_.end()) return;
    const uint64_t oldId = it->second;
    holderToLoan_.erase(it);
    activeLoans_.erase(
        std::remove_if(activeLoans_.begin(), activeLoans_.end(),
                       [oldId](const Loan& loan) { return loan.id == oldId; }),
        activeLoans_.end()
    );
}

void BorrowChecker::expireBeforeLine(uint32_t currentLine, const std::unordered_map<std::string, uint32_t>& lastUseLine) {
    activeLoans_.erase(
        std::remove_if(activeLoans_.begin(), activeLoans_.end(),
                       [currentLine, &lastUseLine, this](const Loan& loan) {
                           if (loan.holderVar.empty()) return false;
                           auto it = lastUseLine.find(loan.holderVar);
                           if ((it == lastUseLine.end() && loan.line < currentLine) || (it != lastUseLine.end() && it->second < currentLine)) {
                               auto hIt = holderToLoan_.find(loan.holderVar);
                               if (hIt != holderToLoan_.end() && hIt->second == loan.id) {
                                   holderToLoan_.erase(hIt);
                               }
                               return true;
                           }
                           return false;
                       }),
        activeLoans_.end()
    );
}

void BorrowChecker::mergeBranches(const std::vector<BorrowSnapshot>& branchSnaps) {
    if (branchSnaps.empty()) return;
    activeLoans_.clear();
    holderToLoan_.clear();
    uint64_t maxId = nextLoanId_;
    for (const auto& snap : branchSnaps) {
        if (snap.nextId > maxId) maxId = snap.nextId;
        for (const auto& loan : snap.activeLoans) {
            bool dup = false;
            for (const auto& existing : activeLoans_) {
                if (existing.id == loan.id) { dup = true; break; }
            }
            if (!dup) {
                activeLoans_.push_back(loan);
                if (!loan.holderVar.empty()) {
                    holderToLoan_[loan.holderVar] = loan.id;
                }
            }
        }
    }
    nextLoanId_ = maxId;
}

BorrowSnapshot BorrowChecker::snapshot() const {
    return BorrowSnapshot{activeLoans_, holderToLoan_, nextLoanId_};
}

void BorrowChecker::restore(const BorrowSnapshot& snap) {
    activeLoans_ = snap.activeLoans;
    holderToLoan_ = snap.holderToLoan;
    nextLoanId_ = snap.nextId;
}

} // namespace stobx::ownership
