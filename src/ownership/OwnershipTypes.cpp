#include "OwnershipTypes.h"

namespace stobx::ownership {

std::string Place::toString() const {
    std::string out = root;
    for (const auto& f : fields) {
        out += ".";
        out += f;
    }
    if (hasIndex) {
        out += "[...]";
    }
    return out;
}

bool Place::isPrefixOf(const Place& other) const {
    if (root != other.root) return false;
    if (fields.size() > other.fields.size()) return false;
    for (size_t i = 0; i < fields.size(); ++i) {
        if (fields[i] != other.fields[i]) return false;
    }
    if (hasIndex && !other.hasIndex) return false;
    return true;
}

bool Place::operator==(const Place& other) const {
    return root == other.root &&
           fields == other.fields &&
           hasIndex == other.hasIndex;
}

void TypeOwnershipRegistry::clear() {
    aliases_.clear();
    enums_.clear();
    composites_.clear();
}

void TypeOwnershipRegistry::registerAlias(const TypeAliasRecord& alias) {
    aliases_[alias.name] = alias;
}

void TypeOwnershipRegistry::registerEnum(const std::string& name) {
    enums_.insert(name);
}

void TypeOwnershipRegistry::registerComposite(const CompositeRecord& composite) {
    composites_[composite.name] = composite;
}

bool TypeOwnershipRegistry::isKnownEnum(const std::string& name) const {
    return enums_.count(name) != 0;
}

bool TypeOwnershipRegistry::isKnownComposite(const std::string& name) const {
    return composites_.count(name) != 0;
}

const CompositeRecord* TypeOwnershipRegistry::findComposite(const std::string& name) const {
    auto it = composites_.find(name);
    if (it != composites_.end()) return &it->second;
    return nullptr;
}

std::string TypeOwnershipRegistry::resolveAlias(const std::string& typeName) const {
    std::string current = typeName;
    std::unordered_set<std::string> seen;
    while (!current.empty() && seen.count(current) == 0) {
        seen.insert(current);
        auto it = aliases_.find(current);
        if (it == aliases_.end()) break;
        current = it->second.targetTypeName;
    }
    return current;
}

bool TypeOwnershipRegistry::isBuiltinCopyName(const std::string& name) {
    return name == "i8" || name == "i16" || name == "i32" || name == "i64" || name == "isize" ||
           name == "u8" || name == "u16" || name == "u32" || name == "u64" || name == "usize" ||
           name == "f32" || name == "f64" ||
           name == "bool" || name == "char" || name == "void" ||
           name == "string" || name == "str";
}

bool TypeOwnershipRegistry::isListTypeName(const std::string& name) {
    return name == "List" || name.rfind("List<", 0) == 0;
}

OwnershipTrait TypeOwnershipRegistry::classifyType(const std::string& typeName,
                                                   int pointerDepth,
                                                   bool isArray,
                                                   bool isList,
                                                   const std::string& elementTypeName) const {
    std::unordered_set<std::string> visiting;
    return classifyImpl(typeName, pointerDepth, isArray, isList, elementTypeName, visiting);
}

OwnershipTrait TypeOwnershipRegistry::classifyImpl(const std::string& typeName,
                                                   int pointerDepth,
                                                   bool isArray,
                                                   bool isList,
                                                   const std::string& elementTypeName,
                                                   std::unordered_set<std::string>& visiting) const {
    if (pointerDepth > 0) {
        return OwnershipTrait::Copy;
    }
    if (isList || isListTypeName(typeName)) {
        return OwnershipTrait::NeedsDrop;
    }
    if (isArray && !elementTypeName.empty()) {
        return classifyImpl(elementTypeName, 0, false, isListTypeName(elementTypeName), "", visiting);
    }
    const std::string resolved = resolveAlias(typeName);
    if (resolved != typeName) {
        auto it = aliases_.find(typeName);
        if (it != aliases_.end()) {
            return classifyImpl(resolved,
                                pointerDepth + it->second.pointerDepth,
                                isArray || it->second.isArray,
                                isList || it->second.isList,
                                elementTypeName,
                                visiting);
        }
    }
    if (isBuiltinCopyName(resolved) || isKnownEnum(resolved)) {
        return OwnershipTrait::Copy;
    }
    if (isListTypeName(resolved)) {
        return OwnershipTrait::NeedsDrop;
    }
    if (visiting.count(resolved) != 0) {
        return OwnershipTrait::Copy;
    }
    const CompositeRecord* comp = findComposite(resolved);
    if (!comp) {
        return OwnershipTrait::Copy;
    }
    visiting.insert(resolved);
    OwnershipTrait result = OwnershipTrait::Copy;
    for (const auto& field : comp->fields) {
 if (field.pointerDepth > 0) result = OwnershipTrait::Move;
        const OwnershipTrait ft = classifyImpl(
            field.typeName,
            field.pointerDepth,
            field.isArray,
            field.isList,
            field.elementTypeName,
            visiting
        );
        if (ft == OwnershipTrait::NeedsDrop) {
            result = OwnershipTrait::NeedsDrop;
            break;
        }
        if (ft == OwnershipTrait::Move) {
            result = OwnershipTrait::Move;
        }
    }
    visiting.erase(resolved);
    return result;
}

bool TypeOwnershipRegistry::isCopy(const std::string& typeName,
                                   int pointerDepth,
                                   bool isArray,
                                   bool isList,
                                   const std::string& elementTypeName) const {
    return classifyType(typeName, pointerDepth, isArray, isList, elementTypeName) == OwnershipTrait::Copy;
}

bool TypeOwnershipRegistry::needsDrop(const std::string& typeName,
                                      int pointerDepth,
                                      bool isArray,
                                      bool isList,
                                      const std::string& elementTypeName) const {
    return classifyType(typeName, pointerDepth, isArray, isList, elementTypeName) == OwnershipTrait::NeedsDrop;
}

bool TypeOwnershipRegistry::checkThreadTraitImpl(const std::string& typeName,
                                                 int pointerDepth,
                                                 bool isArray,
                                                 bool isList,
                                                 const std::string& elementTypeName,
                                                 bool checkSync,
                                                 std::unordered_set<std::string>& visiting,
                                                 std::string* outReason) const {
    // Raw pointers/references are neither Send nor Sync by default (prevents data races).
    if (pointerDepth > 0) {
        if (outReason) {
            *outReason = checkSync
                ? "raw pointer/reference cannot be shared safely across threads"
                : "raw pointer/reference cannot be sent safely across threads";
        }
        return false;
    }

    if (isList || isListTypeName(typeName)) {
        if (!elementTypeName.empty()) {
            return checkThreadTraitImpl(elementTypeName, 0, false, isListTypeName(elementTypeName), "", checkSync, visiting, outReason);
        }
        return true;
    }

    if (isArray && !elementTypeName.empty()) {
        return checkThreadTraitImpl(elementTypeName, 0, false, isListTypeName(elementTypeName), "", checkSync, visiting, outReason);
    }

    const std::string resolved = resolveAlias(typeName);
    if (resolved != typeName) {
        auto it = aliases_.find(typeName);
        if (it != aliases_.end()) {
            return checkThreadTraitImpl(resolved,
                                        pointerDepth + it->second.pointerDepth,
                                        isArray || it->second.isArray,
                                        isList || it->second.isList,
                                        elementTypeName,
                                        checkSync, visiting, outReason);
        }
    }

    if (isBuiltinCopyName(resolved) || isKnownEnum(resolved)) {
        return true;
    }

    if (visiting.count(resolved) != 0) {
        return true;
    }

    const CompositeRecord* comp = findComposite(resolved);
    if (!comp) {
        return true;
    }

    visiting.insert(resolved);
    for (const auto& field : comp->fields) {
        std::string fieldReason;
        if (!checkThreadTraitImpl(field.typeName, field.pointerDepth, field.isArray, field.isList,
                                  field.elementTypeName, checkSync, visiting, &fieldReason)) {
            if (outReason) {
                *outReason = "field '" + resolved + "." + field.fieldName + "' is not " +
                             std::string(checkSync ? "Sync" : "Send") + " (" + fieldReason + ")";
            }
            visiting.erase(resolved);
            return false;
        }
    }
    visiting.erase(resolved);
    return true;
}

bool TypeOwnershipRegistry::isSend(const std::string& typeName,
                                   int pointerDepth,
                                   bool isArray,
                                   bool isList,
                                   const std::string& elementTypeName,
                                   std::string* outReason) const {
    std::unordered_set<std::string> visiting;
    return checkThreadTraitImpl(typeName, pointerDepth, isArray, isList, elementTypeName, false, visiting, outReason);
}

bool TypeOwnershipRegistry::isSync(const std::string& typeName,
                                   int pointerDepth,
                                   bool isArray,
                                   bool isList,
                                   const std::string& elementTypeName,
                                   std::string* outReason) const {
    std::unordered_set<std::string> visiting;
    return checkThreadTraitImpl(typeName, pointerDepth, isArray, isList, elementTypeName, true, visiting, outReason);
}

const char* ownershipTraitName(OwnershipTrait t) {
    switch (t) {
        case OwnershipTrait::Copy: return "Copy";
        case OwnershipTrait::Move: return "Move";
        case OwnershipTrait::NeedsDrop: return "NeedsDrop";
        default: return "Unknown";
    }
}

const char* ownershipStateName(OwnershipState s) {
    switch (s) {
        case OwnershipState::Uninit: return "Uninit";
        case OwnershipState::Owned: return "Owned";
        case OwnershipState::Moved: return "Moved";
        case OwnershipState::PartiallyMoved: return "PartiallyMoved";
        case OwnershipState::ConditionallyMoved: return "ConditionallyMoved";
    }
    return "Unknown";
}

} // namespace stobx::ownership
