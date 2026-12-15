#include "getrunningscripts.h"

#include "client/bridge/bridge.h"
#include "client/common/string.h"

namespace Executor::Listeners {
    GetRunningScripts::GetRunningScripts(Bridge& bridge, const Process& process) : bridge(bridge), process(process) {}

    std::string GetRunningScripts::GetAction() const {
        return "getrunningscripts";
    }

    void GetRunningScripts::Callback(const Message& data) {
        
    }
}