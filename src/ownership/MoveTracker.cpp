#include "MoveTracker.h"

namespace stobx::ownership {

void MoveTracker::clear() {
    scopes_.clear();
    scopeDepth_ = 0;
    loopDepth_ = 0;
    pushScope(); // global scope
}

void MoveTracker::pushScope() {
    scopes_.emplace_back();
    scopeDepth_ = static_cast<int>(scopes_.size()) - 1;
}

std::vector<TrackedBinding> MoveTracker::popScope() {
    std::vector<TrackedBinding> exiting;
    if (scopes_.empty()) return exiting;
    for (auto& kv : scopes_.back()) {
        exiting.push_back(std::move(kv.second));
    }
    scopes_.pop_back();
    scopeDepth_ = scopes_.empty() ? 0 : static_cast<int>(scopes_.size()) - 1;
    return exiting;
}

void MoveTracker::enterLoop() {
    ++loopDepth_;
}

void MoveTracker::exitLoop() {
    if (loopDepth_ > 0) --loopDepth_;
}

void MoveTracker::declare(const std::string& name,
                          const std::string& typeName,
                          OwnershipTrait trait,
                          bool isInitialized,
                          bool isMutable,
                          bool isConst,
                          bool isStatic) {
    if (scopes_.empty()) pushScope();
    TrackedBinding b;
    b.name = name;
    b.typeName = typeName;
    b.trait = trait;
    b.state = isInitialized ? OwnershipState::Owned : OwnershipState::Uninit;
    b.scopeDepth = scopeDepth_;
    b.loopDepthDeclared = loopDepth_;
    b.isMutable = isMutable;
    b.isConst = isConst;
    b.isStatic = isStatic;
    scopes_.back()[name] = std::move(b);
}

TrackedBinding* MoveTracker::lookup(const std::string& name) {
    for (int i = static_cast<int>(scopes_.size()) - 1; i >= 0; --i) {
        auto it = scopes_[i].find(name);
        if (it != scopes_[i].end()) return &it->second;
    }
    return nullptr;
}

const TrackedBinding* MoveTracker::lookup(const std::string& name) const {
    for (int i = static_cast<int>(scopes_.size()) - 1; i >= 0; --i) {
        auto it = scopes_[i].find(name);
        if (it != scopes_[i].end()) return &it->second;
    }
    return nullptr;
}

std::string MoveTracker::fieldKey(const Place& place) {
    std::string k;
    for (size_t i = 0; i < place.fields.size(); ++i) {
        if (i > 0) k += ".";
        k += place.fields[i];
    }
    return k;
}

void MoveTracker::markWholeMoved(const std::string& name, const MoveOrigin& origin) {
    TrackedBinding* b = lookup(name);
    if (!b || b->trait == OwnershipTrait::Copy) return;
    b->state = OwnershipState::Moved;
    b->lastMove = origin;
    b->movedFields.clear();
}

void MoveTracker::markFieldMoved(const Place& place, const MoveOrigin& origin) {
    if (place.isWholeVar()) {
        markWholeMoved(place.root, origin);
        return;
    }
    TrackedBinding* b = lookup(place.root);
    if (!b) return;
    const std::string fk = fieldKey(place);
    b->movedFields[fk] = origin;
    if (b->state == OwnershipState::Owned) {
        b->state = OwnershipState::PartiallyMoved;
    }
    b->lastMove = origin;
}

void MoveTracker::markFreed(const std::string& name, const MoveOrigin& origin) {
    TrackedBinding* b = lookup(name);
    if (!b) return;
    b->isFreed = true;
    b->state = OwnershipState::Moved;
    b->lastMove = origin;
}

void MoveTracker::markWholeReinitialized(const std::string& name) {
    TrackedBinding* b = lookup(name);
    if (!b) return;
    b->state = OwnershipState::Owned;
    b->isFreed = false;
    b->movedFields.clear();
    b->lastMove = MoveOrigin{};
}

void MoveTracker::markFieldReinitialized(const Place& place) {
    if (place.isWholeVar()) {
        markWholeReinitialized(place.root);
        return;
    }
    TrackedBinding* b = lookup(place.root);
    if (!b) return;
    const std::string fk = fieldKey(place);
    b->movedFields.erase(fk);
    // Also clear any deeper child fields under this field.
    const std::string prefix = fk + ".";
    for (auto it = b->movedFields.begin(); it != b->movedFields.end(); ) {
        if (it->first.rfind(prefix, 0) == 0) {
            it = b->movedFields.erase(it);
        } else {
            ++it;
        }
    }
    if (b->movedFields.empty() && b->state == OwnershipState::PartiallyMoved) {
        b->state = OwnershipState::Owned;
    }
}

StateSnapshot MoveTracker::snapshot() const {
    StateSnapshot snap;
    for (const auto& sc : scopes_) {
        for (const auto& kv : sc) {
            snap[kv.first] = kv.second;
        }
    }
    return snap;
}

void MoveTracker::restore(const StateSnapshot& snap) {
    for (auto& sc : scopes_) {
        for (auto& kv : sc) {
            auto it = snap.find(kv.first);
            if (it != snap.end()) {
                kv.second.state = it->second.state;
                kv.second.isFreed = it->second.isFreed;
                kv.second.lastMove = it->second.lastMove;
                kv.second.movedFields = it->second.movedFields;
            }
        }
    }
}

OwnershipState MoveTracker::joinState(OwnershipState a, OwnershipState b) {
    if (a == b) return a;
    if (a == OwnershipState::Uninit || b == OwnershipState::Uninit) {
        return OwnershipState::Uninit;
    }
    if (a == OwnershipState::Moved && b == OwnershipState::Moved) {
        return OwnershipState::Moved;
    }
    if (a == OwnershipState::Moved || b == OwnershipState::Moved ||
        a == OwnershipState::ConditionallyMoved || b == OwnershipState::ConditionallyMoved) {
        return OwnershipState::ConditionallyMoved;
    }
    if (a == OwnershipState::PartiallyMoved || b == OwnershipState::PartiallyMoved) {
        return OwnershipState::PartiallyMoved;
    }
    return OwnershipState::Owned;
}

void MoveTracker::mergeBranches(const std::vector<StateSnapshot>& branchStates) {
    if (branchStates.empty()) return;
    for (auto& sc : scopes_) {
        for (auto& kv : sc) {
            const std::string& name = kv.first;
            auto firstIt = branchStates[0].find(name);
            if (firstIt == branchStates[0].end()) continue;

            TrackedBinding merged = kv.second;
            merged.state = firstIt->second.state;
            merged.isFreed = firstIt->second.isFreed;
            merged.lastMove = firstIt->second.lastMove;
            merged.movedFields = firstIt->second.movedFields;

            for (size_t i = 1; i < branchStates.size(); ++i) {
                auto it = branchStates[i].find(name);
                if (it == branchStates[i].end()) continue;
                const TrackedBinding& other = it->second;

                merged.state = joinState(merged.state, other.state);
                merged.isFreed = merged.isFreed || other.isFreed;
                if (merged.lastMove.line == 0 && other.lastMove.line != 0) {
                    merged.lastMove = other.lastMove;
                }
                for (const auto& fkv : other.movedFields) {
                    if (merged.movedFields.count(fkv.first) == 0) {
                        merged.movedFields[fkv.first] = fkv.second;
                    }
                }
            }
            kv.second = std::move(merged);
        }
    }
}

} // namespace stobx::ownership
