#include "closure.h"
#include "services/logger.h"

#include <bytecoder/bytecoder.h>

#include "client/bridge/bridge.h"
#include "client/process.h"
#include "client/container.h"

#include "checkcaller.h"
#include "hookfunction.h"
#include "clonefunction.h"
#include "restorefunction.h"
#include "getfunctionhash.h"
#include "iscclosure.h"
#include "loadstring.h"

namespace Executor::Listeners::Closure {
    void Register(Bridge& bridge, const Process& process, const Container& container, Bytecoder& bytecoder, HookRegistry& hook_registry, const Logger& logger) {
        bridge.RegisterListener<CheckCaller>(bridge, process, container);
        bridge.RegisterListener<HookFunction>(bridge, process, hook_registry, logger);
        bridge.RegisterListener<RestoreFunction>(bridge, process, hook_registry);
        bridge.RegisterListener<RestoreFunction>(bridge, process, hook_registry);
        bridge.RegisterListener<GetFunctionHash>(bridge, process);
        bridge.RegisterListener<CloneFunction>(bridge, process);
        bridge.RegisterListener<IsCClosure>(bridge, process);
        bridge.RegisterListener<Loadstring>(bridge, process, bytecoder, logger);
    }
}