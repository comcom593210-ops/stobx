#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace stobx::ownership {

struct DropSlot {
    std::string varName;
    std::string typeName;
    int scopeDepth = 0;
    bool movedOut = false;
    bool manuallyFreed = false;
    bool needsDropFlag = false;
};

struct ScopeDropPlan {
    int scopeDepth = 0;
    // Variables to drop in reverse declaration order (LIFO, matching Rust).
    std::vector<DropSlot> slots;
};

class DropElaborator {
public:
    void clear();

    void pushScope();
    ScopeDropPlan popScope();
    int scopeDepth() const { return scopeDepth_; }

    void registerOwned(const std::string& varName, const std::string& typeName);
    void markMoved(const std::string& varName);
    void markManuallyFreed(const std::string& varName);
    void markConditionalMove(const std::string& varName);
    void markReinitialized(const std::string& varName);

    // Returns live slots to drop in reverse order when exiting current function/scope.
    std::vector<DropSlot> collectDropsForExit(int targetScopeDepth = 0) const;

    static bool shouldAutoDrop(const DropSlot& slot);

private:
    int scopeDepth_ = 0;
    std::vector<std::vector<DropSlot>> scopes_;
};

} // namespace stobx::ownership
