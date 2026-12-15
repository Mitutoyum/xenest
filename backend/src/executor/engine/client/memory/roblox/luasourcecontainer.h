#pragma once

#include "instance.h"

namespace Executor::Roblox {

    class LuaSourceContainer : public Instance {
    public:
        using Instance::Instance;
        LuaSourceContainer(const Instance& instance);
	};
}