#include "instance.h"

#include "services/logger.h"

#include "client/bridge/bridge.h"
#include "client/process.h"

#include "compareinstances.h"

namespace Executor::Listeners::Instance {
    void Register(Bridge& bridge, const Process& process, const Logger& logger) {
        bridge.RegisterListener<CompareInstances>(bridge, process);
    }
}