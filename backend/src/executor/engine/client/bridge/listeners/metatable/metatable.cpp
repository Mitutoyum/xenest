#include "metatable.h"
#include "client/bridge/bridge.h"
#include "client/process.h"

#include "getnamecallmethod.h"
#include "getrawmetatable.h"
#include "isreadonly.h"
#include "setrawmetatable.h"
#include "setreadonly.h"

namespace Executor::Listeners::Metatable {
    void Register(Bridge& bridge, const Process& process, const Logger& logger) {
        bridge.RegisterListener<GetNamecallMethod>(bridge, process);
        bridge.RegisterListener<GetRawMetatable>(bridge, process);
        bridge.RegisterListener<IsReadOnly>(bridge, process);
        bridge.RegisterListener<SetRawMetatable>(bridge, process);
        bridge.RegisterListener<SetReadOnly>(bridge, process, logger);
    }
}