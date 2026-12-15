#include "environment.h"

#include "services/logger.h"

#include "client/container.h"
#include "client/bridge/bridge.h"
#include "client/process.h"

#include "filtergc.h"
#include "getgc.h"
#include "getgenv.h"
#include "getreg.h"
#include "getrenv.h"

namespace Executor::Listeners::Environment {
    void Register(Bridge& bridge, const Process& process, const Container& container, const Logger& logger) {
        bridge.RegisterListener<FilterGC>(bridge, process, container, logger);
        bridge.RegisterListener<GetGC>(bridge, process, logger);
        bridge.RegisterListener<GetGenv>(bridge, process);
        bridge.RegisterListener<GetReg>(bridge, process);
        bridge.RegisterListener<GetRenv>(bridge, process);
    }
}