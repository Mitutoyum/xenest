#pragma once

#include "memory/roblox/datamodel.h"
#include "memory/roblox/modulescript.h"

namespace Executor {
    struct Container {
        Roblox::Instance storage{};
        Roblox::ModuleScript main_module{};
    };
}