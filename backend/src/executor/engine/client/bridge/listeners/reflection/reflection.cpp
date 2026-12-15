#include "reflection.h"

#include "services/logger.h"

#include "client/bridge/bridge.h"
#include "client/process.h"

#include "getthreadidentity.h"
#include "setthreadidentity.h"
#include "isscriptable.h"
#include "setscriptable.h"
#include "getfflag.h"
#include "setfflag.h"

namespace Executor::Listeners::Reflection {
    void Register(Bridge& bridge, const Process& process, const Logger& logger) {
        bridge.RegisterListener<GetThreadIdentity>(bridge, process);
        bridge.RegisterListener<SetThreadIdentity>(bridge, process);
        bridge.RegisterListener<IsScriptable>(bridge, process, logger);
        bridge.RegisterListener<SetScriptable>(bridge, process, logger);
        bridge.RegisterListener<GetFFlag>(bridge, process);
        bridge.RegisterListener<SetFFlag>(bridge, process);

    }
}