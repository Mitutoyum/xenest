#include "script.h"
#include "client/bridge/bridge.h"
#include "client/process.h"

#include <bytecoder/bytecoder.h>

#include "getloadedmodules.h"
#include "getrunningscripts.h"
#include "getscriptbytecode.h"
#include "getscriptclosure.h"
#include "getscriptfromthread.h"
#include "getscripthash.h"
#include "getsenv.h"

namespace Executor::Listeners::Script {
    void Register(Bridge& bridge, const Process& process, Bytecoder& bytecoder, const Logger& logger) {
        bridge.RegisterListener<GetLoadedModules>(bridge, process, logger);
        // bridge.RegisterListener<GetRunningScripts>(bridge, process);
        bridge.RegisterListener<GetScriptBytecode>(bridge, process, bytecoder, logger);
        bridge.RegisterListener<GetScriptClosure>(bridge, process);
        bridge.RegisterListener<GetScriptFromThread>(bridge, process);
        bridge.RegisterListener<GetScriptHash>(bridge, process, logger);
        bridge.RegisterListener<GetSenv>(bridge, process);
    }
}