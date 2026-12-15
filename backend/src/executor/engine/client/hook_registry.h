#pragma once

#include <cstdint>
#include <optional>
#include <unordered_map>

namespace Executor {
    class HookRegistry {
        private:
            std::unordered_map<uintptr_t, uintptr_t> hooks;
        public:
            void Set(uintptr_t target, uintptr_t original);
            std::optional<uintptr_t> Get(uintptr_t target) const;
        
            bool Remove(uintptr_t target);
            bool Contains(uintptr_t target) const;
    };
}