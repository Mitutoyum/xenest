#include "hook_registry.h"

namespace Executor {
    void HookRegistry::Set(uintptr_t target, uintptr_t original) {
        hooks.insert_or_assign(target, original);
    }

    std::optional<uintptr_t> HookRegistry::Get(uintptr_t target) const {
        const auto it = hooks.find(target);

        if (it == hooks.end())
            return std::nullopt;

        return it->second;
    }

    bool HookRegistry::Remove(uintptr_t target) {
        return hooks.erase(target) > 0;
    }

    bool HookRegistry::Contains(uintptr_t target) const {
        return hooks.contains(target);
    }
}