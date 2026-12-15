#include "getfflag.h"

#include "client/bridge/bridge.h"
#include "client/common/string.h"

#include "client/memory/roblox/fflagdatabank.h"
#include "client/memory/roblox/valuegetset.h"

namespace Executor::Listeners {
    GetFFlag::GetFFlag(Bridge& bridge, const Process& process) : bridge(bridge), process(process) {}

    std::string GetFFlag::GetAction() const {
        return "getfflag";
    }

    void GetFFlag::Callback(const Message& data) {
        if (!data.Has("id")) return;

        Message response;
        response.Set("type", "response");
        response.Set("id", data.Get<std::string>("id"));

        if (!data.Has("fflag")) {
            response.Set("message", "missing required fields");
            response.Set("success", false);
            bridge.Send(response);
            return;
        }

        std::string fflag_name = data.Get<std::string>("fflag");

        Roblox::FFlagDataBank fflagdatabank = Roblox::FFlagDataBank::Get(process);

        if (!fflagdatabank.IsValid()) {
            response.Set("message", "invalid FFlagDataBank");
            response.Set("success", false);
            bridge.Send(response);
            return;
        }
        
        Roblox::ValueGetSet fflag = fflagdatabank.FindFFlag(fflag_name);

        if (!fflag.IsValid()) {
            response.Set("message", "FFlag not found");
            response.Set("success", false);
            bridge.Send(response);
            return;
        }

        switch (fflag.GetValueType()) {
        case Roblox::FastVarValueType::STRING: {
            response.Set("value", fflag.Get<std::string>());
            break;
        }

        case Roblox::FastVarValueType::FLAG: {
            response.Set("value", fflag.Get<int>() != 0);
            break;
        }

        case Roblox::FastVarValueType::INT: {
            response.Set("value", fflag.Get<int>());
            break;
        }

        case Roblox::FastVarValueType::LOG: { // no idea what this is
            response.Set("value", fflag.Get<int>());
            break;
        }

        default: {
            response.Set("message", "unsupported FFlag value type");
            response.Set("success", false);
            bridge.Send(response);
            return;
        }
        }

        response.Set("success", true);
        bridge.Send(response);
    }
}