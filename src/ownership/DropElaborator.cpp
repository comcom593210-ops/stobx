#include "DropElaborator.h"

namespace stobx::ownership {

void DropElaborator::clear() {
    scopes_.clear();
    scopeDepth_ = 0;
    pushScope();
}

void DropElaborator::pushScope() {
    scopes_.emplace_back();
    scopeDepth_ = static_cast<int>(scopes_.size()) - 1;
}

ScopeDropPlan DropElaborator::popScope() {
    ScopeDropPlan plan;
    plan.scopeDepth = scopeDepth_;
    if (scopes_.empty()) return plan;

    const auto& top = scopes_.back();
    // Emit drops in reverse declaration order (LIFO), matching Rust drop semantics.
    for (auto it = top.rbegin(); it != top.rend(); ++it) {
        if (shouldAutoDrop(*it)) {
            plan.slots.push_back(*it);
        }
    }

    scopes_.pop_back();
    scopeDepth_ = scopes_.empty() ? 0 : static_cast<int>(scopes_.size()) - 1;
    return plan;
}

void DropElaborator::registerOwned(const std::string& varName, const std::string& typeName) {
    if (scopes_.empty()) pushScope();
    DropSlot slot;
    slot.varName = varName;
    slot.typeName = typeName;
    slot.scopeDepth = scopeDepth_;
    scopes_.back().push_back(std::move(slot));
}

void DropElaborator::markMoved(const std::string& varName) {
    for (int i = static_cast<int>(scopes_.size()) - 1; i >= 0; --i) {
        for (auto& slot : scopes_[i]) {
            if (slot.varName == varName) {
                slot.movedOut = true;
                return;
            }
        }
    }
}

void DropElaborator::markManuallyFreed(const std::string& varName) {
    for (int i = static_cast<int>(scopes_.size()) - 1; i >= 0; --i) {
        for (auto& slot : scopes_[i]) {
            if (slot.varName == varName) {
                slot.manuallyFreed = true;
                return;
            }
        }
    }
}

void DropElaborator::markConditionalMove(const std::string& varName) {
    for (int i = static_cast<int>(scopes_.size()) - 1; i >= 0; --i) {
        for (auto& slot : scopes_[i]) {
            if (slot.varName == varName) {
                slot.needsDropFlag = true;
                return;
            }
        }
    }
}

void DropElaborator::markReinitialized(const std::string& varName) {
    for (int i = static_cast<int>(scopes_.size()) - 1; i >= 0; --i) {
        for (auto& slot : scopes_[i]) {
            if (slot.varName == varName) {
                slot.movedOut = false;
                slot.manuallyFreed = false;
                return;
            }
        }
    }
}

std::vector<DropSlot> DropElaborator::collectDropsForExit(int targetScopeDepth) const {
    std::vector<DropSlot> out;
    for (int i = static_cast<int>(scopes_.size()) - 1; i >= targetScopeDepth && i >= 0; --i) {
        const auto& sc = scopes_[i];
        for (auto it = sc.rbegin(); it != sc.rend(); ++it) {
            if (shouldAutoDrop(*it)) {
                out.push_back(*it);
            }
        }
    }
    return out;
}

bool DropElaborator::shouldAutoDrop(const DropSlot& slot) {
    if (slot.movedOut || slot.manuallyFreed) return false;
    return true;
}

} // namespace stobx::ownership
