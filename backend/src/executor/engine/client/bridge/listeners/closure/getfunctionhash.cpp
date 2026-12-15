#include "getfunctionhash.h"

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
#include "client/memory/luau/luanode.h"
#include "client/memory/luau/tkey.h"
#include "client/memory/luau/tstring.h"
#include "client/memory/luau/luatable.h"
#include "client/memory/luau/typetag.h"

#include "client/common/math.h"
#include "client/common/cryptography.h"

namespace Executor::Listeners {
    namespace {
        std::size_t calculateProtoBytesSize(Luau::Proto proto, const Process& process) {
            std::size_t size = 2 * sizeof(std::byte);

            Luau::TValue k = proto.K();
            for (auto i = 0; i < proto.SizeK(); i++) {
                Luau::TValue currentConstant = k[i];

                switch (currentConstant.GetTypeTag()) {
                    case Luau::LUA_TNIL:
                        size += 1;
                        break;
                    case Luau::LUA_TSTRING: {
                        const int constantLen = Luau::TString(currentConstant.GetValue<uintptr_t>(), &process).Len();
                        size += constantLen;
                        break;
                    }
                    case Luau::LUA_TNUMBER: {
                        size += sizeof(double);
                        break;
                    }
                    case Luau::LUA_TBOOLEAN:
                        size += sizeof(int);
                        break;
                    case Luau::LUA_TVECTOR:
                        size += sizeof(float) * 3;
                        break;
                    case Luau::LUA_TTABLE: {
                        Luau::LuaTable constantTable(currentConstant.GetValue<uintptr_t>(), &process);
                        Luau::LuaNode nodes = constantTable.Node();
                        const int sizenode = 1 << constantTable.LSizeNode();

                        if (sizenode > 0) {
                            for (int i = 0; i < sizenode; i++) {
                                Luau::LuaNode node = nodes[i];
                                Luau::TKey key = node.Key();

                                if (key.GetTypeTag() != Luau::LUA_TSTRING)
                                    continue;

                                Luau::TString string(key.GetValue<uintptr_t>(), &process);
                                int len = string.Len();

                                size += len;
                            }
                        }
                        break;
                    }
                    case Luau::LUA_TFUNCTION: {
                        Luau::Closure constantFunction(currentConstant.GetValue<uintptr_t>(), &process);
                        if (constantFunction.IsC()) {
                            size += 1;
                            break;
                        }
                        size += calculateProtoBytesSize(constantFunction.GetP(), process);
                        break;
                    }
                    default:
                        break;
                }
            }

            uintptr_t p = proto.P();
            for (auto i = 0; i < proto.SizeP(); i++)
                size += calculateProtoBytesSize(Luau::Proto(process.Read<uintptr_t>(p + i * 8), &process), process);

            size += proto.SizeCode() * sizeof(uint32_t);

            return size;
        }

        std::vector<unsigned char> getProtoBytes(Luau::Proto proto, const Process& process) {
            std::vector<unsigned char> protoBytes{};
            auto protoBytesSize = calculateProtoBytesSize(proto, process); // Pre-Calculate size (optional)
            protoBytes.reserve(protoBytesSize); // Pre-Calculate size (optional)
            protoBytes.push_back(proto.IsVarArg());
            protoBytes.push_back(proto.NumParams());

            Luau::TValue k = proto.K();
            for (auto i = 0; i < proto.SizeK(); i++) {
                Luau::TValue currentConstant = k[i];

                switch (currentConstant.GetTypeTag()) {
                    case Luau::LUA_TNIL: {
                        protoBytes.push_back(0);
                        break;
                    }
                    case Luau::LUA_TSTRING: {
                        const std::string constantData = Luau::TString(
                            currentConstant.GetValue<uintptr_t>(), &process
                        ).Data();

                        protoBytes.insert(protoBytes.end(), constantData.begin(), constantData.end());
                            break;
                    }
                    case Luau::LUA_TNUMBER: {
                        const double number = currentConstant.GetValue<double>();

                        const auto* data = reinterpret_cast<const unsigned char*>(&number);
                        protoBytes.insert(protoBytes.end(), data, data + sizeof(number));
                        break;
                    }
                    case Luau::LUA_TBOOLEAN: {
                        protoBytes.push_back(currentConstant.GetValue<int>());
                        break;
                    }
                    case Luau::LUA_TVECTOR: {
                        Math::Vector3 vector = currentConstant.GetValue<Math::Vector3>();
                        Luau::Extra extra = currentConstant.GetExtra();

                        for (const float component : { vector.x, vector.y, std::bit_cast<float>(static_cast<uint32_t>(extra.z)) }) {
                            const uint32_t bits = std::bit_cast<uint32_t>(component);

                            protoBytes.push_back((bits >> 24) & 0xFF);
                            protoBytes.push_back((bits >> 16) & 0xFF);
                            protoBytes.push_back((bits >> 8) & 0xFF);
                            protoBytes.push_back(bits & 0xFF);
                        }
                        break;
                    }
                    case Luau::LUA_TTABLE: {
                        Luau::LuaTable constantTable(currentConstant.GetValue<uintptr_t>(), &process);
                        Luau::LuaNode nodes = constantTable.Node();
                        const int sizenode = 1 << constantTable.LSizeNode();

                        if (sizenode > 0) {
                            for (int i = 0; i < sizenode; i++) {
                                Luau::LuaNode node = nodes[i];
                                Luau::TKey key = node.Key();

                                if (key.GetTypeTag() != Luau::LUA_TSTRING)
                                    continue;

                                Luau::TString string(key.GetValue<uintptr_t>(), &process);
                                const std::string data = string.Data();

                                protoBytes.insert(protoBytes.end(), data.begin(), data.end());
                            }
                        }
                        break;
                    }
                    case Luau::LUA_TFUNCTION: {
                        Luau::Closure constantFunction(currentConstant.GetValue<uintptr_t>(), &process);
                        if (constantFunction.IsC()) {
                            protoBytes.push_back('C');
                            break;
                        }

                        std::vector<unsigned char> functionBytes = getProtoBytes(constantFunction.GetP(), process);
                        protoBytes.insert(protoBytes.end(), functionBytes.data(), functionBytes.data() + functionBytes.size());
                        break;
                    }
                    default:
                        break;
                }
            }


            uintptr_t p = proto.P();

            for (auto i = 0; i < proto.SizeP(); i++) {
                std::vector<unsigned char> currentProtoBytes = getProtoBytes(
                    Luau::Proto(process.Read<uintptr_t>(p + i * 8), &process),
                    process
                );

                protoBytes.insert(protoBytes.end(), currentProtoBytes.data(),
                                currentProtoBytes.data() + currentProtoBytes.size()
                );
            }

		    int size = proto.SizeCode() * sizeof(uint32_t);
            std::vector<uint8_t> code(size);

            process.ReadBuffer(proto.Code(), code.data(), size);

            protoBytes.insert(protoBytes.end(), code.begin(), code.end());
            return protoBytes;
        }
    }

    GetFunctionHash::GetFunctionHash(Bridge& bridge, const Process& process) : bridge(bridge), process(process) {}

    std::string GetFunctionHash::GetAction() const {
        return "getfunctionhash";
    }

    void GetFunctionHash::Callback(const Message& data) {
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

        if (target.IsC()) {
            response.Set("message", "lua function expected");
            response.Set("success", false);
            bridge.Send(response);
            return;
        }

        std::vector<unsigned char> proto_bytes = getProtoBytes(target.GetP(), process);

        std::string hash = Cryptography::SHA384(std::string(proto_bytes.begin(), proto_bytes.end()));

        response.Set("hash", hash);
        response.Set("success", true);
        bridge.Send(response);
    }
}
