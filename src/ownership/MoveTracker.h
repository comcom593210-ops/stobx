#pragma once

#include "OwnershipTypes.h"

#include <cstdint>
#include <string>
#include <unordered_map>
#include <vector>

namespace stobx::ownership {

struct TrackedBinding {
    std::string name;
    std::string typeName;
    OwnershipTrait trait = OwnershipTrait::Copy;
    OwnershipState state = OwnershipState::Owned;
    int scopeDepth = 0;
    int loopDepthDeclared = 0;
    bool isConst = false;
    bool isStatic = false;
    bool isMutable = false;
    bool isFreed = false;
    MoveOrigin lastMove;
    // Partial/field moves: field path -> MoveOrigin
    std::unordered_map<std::string, MoveOrigin> movedFields;
};

using StateSnapshot = std::unordered_map<std::string, TrackedBinding>;

class MoveTracker {
public:
    void clear();

    void pushScope();
    std::vector<TrackedBinding> popScope();
    int scopeDepth() const { return scopeDepth_; }

    void enterLoop();
    void exitLoop();
    int loopDepth() const { return loopDepth_; }

    void declare(const std::string& name,
                 const std::string& typeName,
                 OwnershipTrait trait,
                 bool isInitialized,
                 bool isMutable,
                 bool isConst,
                 bool isStatic = false);

    TrackedBinding* lookup(const std::string& name);
    const TrackedBinding* lookup(const std::string& name) const;

    // Move operations
    void markWholeMoved(const std::string& name, const MoveOrigin& origin);
    void markFieldMoved(const Place& place, const MoveOrigin& origin);
    void markFreed(const std::string& name, const MoveOrigin& origin);

    // Re-initialization (clears moved/freed state!)
    void markWholeReinitialized(const std::string& name);
    void markFieldReinitialized(const Place& place);

    // Branch / CFG merging (just like rustc_borrowck dataflow join)
    StateSnapshot snapshot() const;
    void restore(const StateSnapshot& snap);
    void mergeBranches(const std::vector<StateSnapshot>& branchStates);

private:
    static std::string fieldKey(const Place& place);
    static OwnershipState joinState(OwnershipState a, OwnershipState b);

    int scopeDepth_ = 0;
    int loopDepth_ = 0;
    std::vector<std::unordered_map<std::string, TrackedBinding>> scopes_;
};

} // namespace stobx::ownership
