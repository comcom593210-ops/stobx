#pragma once

#include <cstdint>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace stobx::ownership {

enum class OwnershipTrait : uint8_t {
    Copy,
    Move,
    NeedsDrop,
    Unknown
};

enum class OwnershipState : uint8_t {
    Uninit,
    Owned,
    Moved,
    PartiallyMoved,
    ConditionallyMoved
};

struct MoveOrigin {
    uint32_t line = 0;
    uint32_t column = 0;
    uint32_t length = 1;
    std::string reason;
    std::string placeText;
    bool inBranch = false;
    bool inLoop = false;
};

struct Place {
    std::string root;
    std::vector<std::string> fields;
    bool hasIndex = false;

    bool isWholeVar() const { return fields.empty() && !hasIndex; }
    std::string toString() const;
    bool isPrefixOf(const Place& other) const;
    bool operator==(const Place& other) const;
};

struct FieldTypeRecord {
    std::string fieldName;
    std::string typeName;
    int pointerDepth = 0;
    bool isArray = false;
    bool isList = false;
    std::string elementTypeName;
};

struct CompositeRecord {
    std::string name;
    bool isUnion = false;
    std::vector<FieldTypeRecord> fields;
};

struct TypeAliasRecord {
    std::string name;
    std::string targetTypeName;
    int pointerDepth = 0;
    bool isArray = false;
    bool isList = false;
};

class TypeOwnershipRegistry {
public:
    void clear();
    void registerAlias(const TypeAliasRecord& alias);
    void registerEnum(const std::string& name);
    void registerComposite(const CompositeRecord& composite);

    bool isKnownEnum(const std::string& name) const;
    bool isKnownComposite(const std::string& name) const;
    const CompositeRecord* findComposite(const std::string& name) const;

    std::string resolveAlias(const std::string& typeName) const;

    OwnershipTrait classifyType(const std::string& typeName,
                                int pointerDepth = 0,
                                bool isArray = false,
                                bool isList = false,
                                const std::string& elementTypeName = "") const;

    bool isCopy(const std::string& typeName,
                int pointerDepth = 0,
                bool isArray = false,
                bool isList = false,
                const std::string& elementTypeName = "") const;

    bool needsDrop(const std::string& typeName,
                   int pointerDepth = 0,
                   bool isArray = false,
                   bool isList = false,
                   const std::string& elementTypeName = "") const;

    bool isSend(const std::string& typeName,
                int pointerDepth = 0,
                bool isArray = false,
                bool isList = false,
                const std::string& elementTypeName = "",
                std::string* outReason = nullptr) const;

    bool isSync(const std::string& typeName,
                int pointerDepth = 0,
                bool isArray = false,
                bool isList = false,
                const std::string& elementTypeName = "",
                std::string* outReason = nullptr) const;

    static bool isBuiltinCopyName(const std::string& name);
    static bool isListTypeName(const std::string& name);

private:
    OwnershipTrait classifyImpl(const std::string& typeName,
                                int pointerDepth,
                                bool isArray,
                                bool isList,
                                const std::string& elementTypeName,
                                std::unordered_set<std::string>& visiting) const;

    bool checkThreadTraitImpl(const std::string& typeName,
                              int pointerDepth,
                              bool isArray,
                              bool isList,
                              const std::string& elementTypeName,
                              bool checkSync,
                              std::unordered_set<std::string>& visiting,
                              std::string* outReason) const;

    std::unordered_map<std::string, TypeAliasRecord> aliases_;
    std::unordered_set<std::string> enums_;
    std::unordered_map<std::string, CompositeRecord> composites_;
};

const char* ownershipTraitName(OwnershipTrait t);
const char* ownershipStateName(OwnershipState s);

} // namespace stobx::ownership
