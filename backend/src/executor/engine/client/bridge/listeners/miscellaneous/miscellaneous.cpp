#include "miscellaneous.h"

#include "client/bridge/bridge.h"
#include "client/process.h"
#include "client/teleport_queue.h"

#include "services/logger.h"

#include "queue_on_teleport.h"
#include "request.h"

namespace Executor::Listeners::Miscellaneous {
    void Register(Bridge& bridge, const Process& process, TeleportQueue& teleport_queue, const Logger& logger) {
        bridge.RegisterListener<QueueOnTeleport>(bridge, process, teleport_queue);
        bridge.RegisterListener<Request>(bridge, process, logger);
    }
}