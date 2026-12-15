#include "hookfunction.h"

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
    HookFunction::HookFunction(Bridge& bridge, const Process& process, HookRegistry& hook_registry, const Logger& logger) : bridge(bridge), process(process), hook_registry(hook_registry), logger(logger) {}

    std::string HookFunction::GetAction() const {
        return "hookfunction";
    }

    void HookFunction::Callback(const Message& data) {
        if (!data.Has("id")) return;

        auto stream = bridge.CreateStream(data.Get<std::string>("id"));
        Message response;

        if (!data.Has("target") || !data.Has("hook")) {
            response.Set("message", "missing required fields");
            response.Set("success", false);

            stream->Send(response);
            bridge.CloseStream(stream->Id());
            return;
        }

        Luau::Closure target(String::StringToAddress(data.Get<std::string>("target")), &process);
        Luau::Closure hook(String::StringToAddress(data.Get<std::string>("hook")), &process);

        if (!target.IsC() && !hook.IsC()) {
            uint8_t target_nupvalues = target.GetNUpvalues();
            uint8_t hook_nupvalues = hook.GetNUpvalues();

            if (target_nupvalues < hook_nupvalues) {
                response.Set("message", "target function has less upvalues than hook function");
                response.Set("success", false);

                stream->Send(response);
                bridge.CloseStream(stream->Id());
                return;
            }

            response.Set("success", true);
            response.Set("pair", "L->L");

            stream->Send(response);

            auto luau_response = stream->Receive();

            if (!luau_response) {
                bridge.CloseStream(stream->Id());
                return;
            }

            Luau::Closure clone(String::StringToAddress(luau_response.value().Get<std::string>("clone")), &process);

            clone.SetNUpvalues(target_nupvalues);
            clone.SetEnv(target.GetEnv());
            clone.SetP(target.GetP());

            auto target_uprefs = target.Uprefs();
            auto hook_uprefs = hook.Uprefs();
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

            target.SetP(hook.GetP());
            target.SetEnv(hook.GetEnv());
            target.SetStackSize(hook.GetStackSize());

            for (int i = 0; i < target_nupvalues; i++) {
                auto target_upref = target_uprefs[i];

                target_upref.SetTypeTag(Luau::LUA_TNIL);
                target_upref.SetValue<uintptr_t>(0);
            }

            for (int i = 0; i < hook_nupvalues; i++) {
                auto target_upref = target_uprefs[i];
                auto hook_upref = hook_uprefs[i];

                uint8_t hook_tt = hook_upref.GetTypeTag();

                switch (hook_tt) {
                case Luau::LUA_TNIL: {
                    target_upref.SetTypeTag(hook_tt);
                    break;
                }
                case Luau::LUA_TBOOLEAN: {
                    target_upref.SetTypeTag(hook_tt);
                    target_upref.SetValue<int>(hook_upref.GetValue<int>());
                    break;
                }
                case Luau::LUA_TNUMBER: {
                    target_upref.SetTypeTag(hook_tt);
                    target_upref.SetValue<double>(hook_upref.GetValue<double>());
                    break;
                }
                case Luau::LUA_TVECTOR: {
                    target_upref.SetTypeTag(hook_tt);
                    target_upref.SetValue<Math::Vector3>(hook_upref.GetValue<Math::Vector3>());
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
                case Luau::LUA_TOBJECT:
                case Luau::LUA_TUPVAL: {
                    target_upref.SetTypeTag(hook_tt);
                    target_upref.SetValue<uintptr_t>(hook_upref.GetValue<uintptr_t>());
                    break;
                }
                default: {
                    break;
                }
                }
            }

            if (!hook_registry.Contains(target.Self()))
                hook_registry.Set(target.Self(), clone.Self());

            stream->Notify();
        } else if (!target.IsC() && hook.IsC()) {
            response.Set("success", true);
            response.Set("pair", "L->C");

            stream->Send(response);

            auto luau_response = stream->Receive();

            if (!luau_response) {
                bridge.CloseStream(stream->Id());
                return;
            }

            Luau::LuaState thread(String::StringToAddress(luau_response.value().Get<std::string>("thread")), &process);
            Luau::LuaTable placeholder(String::StringToAddress(luau_response.value().Get<std::string>("placeholder")), &process);
            Luau::TValue array = placeholder.Array();
            array.SetTypeTag(Luau::LUA_TTABLE);
            array.SetValue<uintptr_t>(thread.GetGT().Self());

            stream->Notify();

            luau_response = stream->Receive();

            if (!luau_response) {
                bridge.CloseStream(stream->Id());
                return;
            }

            Luau::Closure clone(String::StringToAddress(luau_response.value().Get<std::string>("clone")), &process);
            Luau::Closure wrapper(String::StringToAddress(luau_response.value().Get<std::string>("wrapper")), &process);
            uint8_t target_nupvalues = target.GetNUpvalues();

            clone.SetP(target.GetP());
            clone.SetEnv(target.GetEnv());
            clone.SetNUpvalues(target_nupvalues);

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

            target.SetP(wrapper.GetP());
            target.SetEnv(wrapper.GetEnv());
            target.SetStackSize(wrapper.GetStackSize());

            for (int i = 0; i < target_nupvalues; i++) {
                auto target_upref = target_uprefs[i];

                target_upref.SetTypeTag(Luau::LUA_TNIL);
                target_upref.SetValue<uintptr_t>(0);
            }

            if (!hook_registry.Contains(target.Self()))
                hook_registry.Set(target.Self(), clone.Self());

            stream->Notify();
        } else {
            response.Set("message", "unsupported hooking pair");
            response.Set("success", false);

            stream->Send(response);
        }

        bridge.CloseStream(stream->Id());
    }
}
