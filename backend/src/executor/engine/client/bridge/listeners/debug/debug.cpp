#include "debug.h"
#include "client/bridge/bridge.h"
#include "services/logger.h"

#include "getconstant.h"
#include "getconstants.h"
#include "getproto.h"
#include "getprotos.h"
#include "getstack.h"
#include "getupvalue.h"
#include "getupvalues.h"
#include "setconstant.h"
#include "setstack.h"
#include "setupvalue.h"

namespace Executor::Listeners::Debug {
    void Register(Bridge& bridge, const Process& process, const Logger& logger) {
        bridge.RegisterListener<GetConstant>(bridge, process, logger);
        bridge.RegisterListener<GetConstants>(bridge, process);
        bridge.RegisterListener<GetProto>(bridge, process);
        bridge.RegisterListener<GetProtos>(bridge, process);
        bridge.RegisterListener<GetStack>(bridge, process);
        bridge.RegisterListener<GetUpvalue>(bridge, process);
        bridge.RegisterListener<GetUpvalues>(bridge, process);
        bridge.RegisterListener<SetConstant>(bridge, process);
        bridge.RegisterListener<SetStack>(bridge, process);
        bridge.RegisterListener<SetUpvalue>(bridge, process);
    }
}