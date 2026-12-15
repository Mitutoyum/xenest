#include "restorefunction.h"

#include "client/hook_registry.h"
#include "client/common/string.h"
#include "services/logger.h"

#include "client/bridge/bridge.h"
#include "client/bridge/stream.h"
#include "client/common/msgpack.h"

#include "client/memory/luau/closure.h"
#include "client/memory/luau/tvalue.h"
#include "client/memory/luau/proto.h"
#include "client/memory/luau/luastate.h"
#include "client/memory/luau/luatable.h"
#include "client/memory/luau/typetag.h"
#include "client/common/math.h"

namespace Executor::Listeners {
    RestoreFunction::RestoreFunction(Bridge& bridge, const Process& process, HookRegistry& hook_registry) : bridge(bridge), process(process), hook_registry(hook_registry) {}

    std::string RestoreFunction::GetAction() const {
        return "restorefunction";
    }

    void RestoreFunction::Callback(const Message& data) {
        if (!data.Has("id")) return;

        Message response;
        response.Set("type", "response");
        response.Set("id", data.Get<std::string>("id"));

        if (!data.Has("target")) {
            response.Set("message", "missing required fields");
            response.Set("success", false);
            bridge.Send(response);
            return;
        }

        Luau::Closure target(String::StringToAddress(data.Get<std::string>("target")), &process);

        auto original_function = hook_registry.Get(target.Self());

        if (!original_function) {
            response.Set("message", "function is not hooked");
            response.Set("success", false);

            bridge.Send(response);
            return;
        }

        Luau::Closure original(original_function.value(), &process);
        uint8_t original_nupvalues = original.GetNUpvalues();

        target.SetNUpvalues(original_nupvalues);


        if (target.IsC()) {
            target.SetF(original.GetF());

            auto target_upvals = target.Upvals();
            auto original_upvals = original.Upvals();

            for (int i = 0; i < original_nupvalues; i++) {
                auto target_upval = target_upvals[i];
                auto original_upval = original_upvals[i];

                uint8_t original_tt = original_upval.GetTypeTag();

                switch (original_tt) {
                case Luau::LUA_TNIL: {
                    target_upval.SetTypeTag(original_tt);
                    break;
                }
                case Luau::LUA_TBOOLEAN: {
                    target_upval.SetTypeTag(original_tt);
                    target_upval.SetValue<int>(original_upval.GetValue<int>());
                    break;
                }
                case Luau::LUA_TNUMBER: {
                    target_upval.SetTypeTag(original_tt);
                    target_upval.SetValue<double>(original_upval.GetValue<double>());
                    break;
                }
                case Luau::LUA_TVECTOR: {
                    target_upval.SetTypeTag(original_tt);
                    target_upval.SetValue<Math::Vector3>(original_upval.GetValue<Math::Vector3>());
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
                    target_upval.SetTypeTag(original_tt);
                    target_upval.SetValue<uintptr_t>(original_upval.GetValue<uintptr_t>());
                    break;
                }
                default: {
                    break;
                }
                }
            }
        } else {
            target.SetEnv(original.GetEnv());
            target.SetP(original.GetP());

            auto target_uprefs = target.Uprefs();
            auto original_uprefs = original.Uprefs();

            for (int i = 0; i < original_nupvalues; i++) {
                auto target_upref = target_uprefs[i];
                auto original_upref = original_uprefs[i];

                uint8_t original_tt = original_upref.GetTypeTag();

                switch (original_tt) {
                case Luau::LUA_TNIL: {
                    target_upref.SetTypeTag(original_tt);
                    break;
                }
                case Luau::LUA_TBOOLEAN: {
                    target_upref.SetTypeTag(original_tt);
                    target_upref.SetValue<int>(original_upref.GetValue<int>());
                    break;
                }
                case Luau::LUA_TNUMBER: {
                    target_upref.SetTypeTag(original_tt);
                    target_upref.SetValue<double>(original_upref.GetValue<double>());
                    break;
                }
                case Luau::LUA_TVECTOR: {
                    target_upref.SetTypeTag(original_tt);
                    target_upref.SetValue<Math::Vector3>(original_upref.GetValue<Math::Vector3>());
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
                    target_upref.SetTypeTag(original_tt);
                    target_upref.SetValue<uintptr_t>(original_upref.GetValue<uintptr_t>());
                    break;
                }
                default: {
                    break;
                }
                }
            }
        }

        hook_registry.Remove(target.Self());

        response.Set("success", true);
        bridge.Send(response);
    }
}
