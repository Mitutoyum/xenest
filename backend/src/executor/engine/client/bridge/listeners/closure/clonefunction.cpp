#include "clonefunction.h"
#include "client/common/string.h"

#include "client/bridge/bridge.h"
#include "client/common/msgpack.h"

#include "client/memory/luau/closure.h"
#include "client/memory/luau/typetag.h"
#include "client/memory/luau/proto.h"
#include "client/memory/luau/luatable.h"
#include "client/memory/luau/tvalue.h"

#include "client/common/math.h"

namespace Executor::Listeners {
    CloneFunction::CloneFunction(Bridge& bridge, const Process& process) : bridge(bridge), process(process) {}

    std::string CloneFunction::GetAction() const {
        return "clonefunction";
    }

    void CloneFunction::Callback(const Message& data) {
        if (!data.Has("id")) return;

        Message response;
        response.Set("type", "response");
        response.Set("id", data.Get<std::string>("id"));

        if (!data.Has("target") && !data.Has("clone")) {
            response.Set("message", "missing required fields");
            response.Set("success", false);
            bridge.Send(response);
            return;
        }

        Luau::Closure target(String::StringToAddress(data.Get<std::string>("target")), &process);
        Luau::Closure clone(String::StringToAddress(data.Get<std::string>("clone")), &process);

        if (target.IsC()) {
            response.Set("message", "lua function only");
            response.Set("success", false);

            bridge.Send(response);
            return;
        }

        uint8_t target_nupvalues = target.GetNUpvalues();

        clone.SetNUpvalues(target_nupvalues);
        clone.SetEnv(target.GetEnv());
        clone.SetP(target.GetP());

        auto target_uprefs = target.Uprefs();
        auto clone_uprefs = clone.Uprefs();

        for (int i = 0; i < target_nupvalues; i++) {
            auto target_upref = target_uprefs[i];
            auto clone_upref = clone_uprefs[i];

            uint8_t target_tt = target_upref.GetTypeTag();

            switch (target_tt) {
            case Luau::LUA_TNIL: {
                clone_upref.SetTypeTag(target_tt);
                break;
            }
            case Luau::LUA_TBOOLEAN: {
                clone_upref.SetTypeTag(target_tt);
                clone_upref.SetValue<int>(target_upref.GetValue<int>());
                break;
            }
            case Luau::LUA_TNUMBER: {
                clone_upref.SetTypeTag(target_tt);
                clone_upref.SetValue<double>(target_upref.GetValue<double>());
                break;
            }
            case Luau::LUA_TVECTOR: {
                clone_upref.SetTypeTag(target_tt);
                clone_upref.SetValue<Math::Vector3>(target_upref.GetValue<Math::Vector3>());
                break;
            }

            case Luau::LUA_TLIGHTUSERDATA:
            case Luau::LUA_TSTRING:
            case Luau::LUA_TTABLE:
            case Luau::LUA_TFUNCTION:
            case Luau::LUA_TUSERDATA:
            case Luau::LUA_TTHREAD:
            case Luau::LUA_TBUFFER:
            case Luau::LUA_TCLASS:
            case Luau::LUA_TOBJECT: {
                clone_upref.SetTypeTag(target_tt);
                clone_upref.SetValue<uintptr_t>(target_upref.GetValue<uintptr_t>());
                break;
            }
            default: {
                break;
            }
            }
        }

        response.Set("success", true);
        bridge.Send(response);
    }
}
