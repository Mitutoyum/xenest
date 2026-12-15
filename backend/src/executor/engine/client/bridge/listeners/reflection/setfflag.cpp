#include "setfflag.h"

#include "client/bridge/bridge.h"
#include "client/common/string.h"

#include "client/memory/roblox/fflagdatabank.h"
#include "client/memory/roblox/valuegetset.h"

namespace Executor::Listeners {
    SetFFlag::SetFFlag(Bridge& bridge, const Process& process) : bridge(bridge), process(process) {}

    std::string SetFFlag::GetAction() const {
        return "setfflag";
    }

    void SetFFlag::Callback(const Message& data) {
        if (!data.Has("id")) return;

        Message response;
        response.Set("type", "response");
        response.Set("id", data.Get<std::string>("id"));

        if (!data.Has("fflag") || !data.Has("value")) {
            response.Set("message", "missing required fields");
            response.Set("success", false);
            bridge.Send(response);
            return;
        }

        std::string fflag_name = data.Get<std::string>("fflag");
        std::string value = data.Get<std::string>("value");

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
            fflag.Set<std::string>(value);
            break;
        }
        
        case Roblox::FastVarValueType::FLAG: {
            std::string normalized = value;
            std::transform(normalized.begin(), normalized.end(), normalized.begin(),
                [](unsigned char c) { return static_cast<char>(std::tolower(c)); });

            if (normalized == "true" || normalized == "1") {
                fflag.Set<int>(1);
            }
            else if (normalized == "false" || normalized == "0") {
                fflag.Set<int>(0);
            }
            else {
                response.Set("message", "invalid boolean value");
                response.Set("success", false);
                bridge.Send(response);
                return;
            }
            break;
        }

        case Roblox::FastVarValueType::INT: {
            try {
                size_t pos = 0;
                int32_t parsed = std::stoi(value, &pos);

                if (pos != value.size())
                    throw std::invalid_argument("invalid integer");

                fflag.Set<int>(parsed);
            }
            catch (...) {
                response.Set("message", "invalid integer value");
                response.Set("success", false);
                bridge.Send(response);
                return;
            }
            break;
        }

        case Roblox::FastVarValueType::LOG: {
            try {
                size_t pos = 0;
                int32_t parsed = std::stoi(value, &pos);

                if (pos != value.size())
                    throw std::invalid_argument("invalid integer");

                fflag.Set<int>(parsed);
            }
            catch (...) {
                response.Set("message", "invalid log value");
                response.Set("success", false);
                bridge.Send(response);
                return;
            }
            break;
        }

        default:
            response.Set("message", "unsupported FFlag value type");
            response.Set("success", false);
            bridge.Send(response);
            return;
        }

        response.Set("success", true);
        bridge.Send(response);
    }
}