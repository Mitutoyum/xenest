#include "bridge.h"
#include "stream.h"
#include "session.h"

#include "client/client.h"
#include "client/common/identity.h"

#include "client/memory/offsets.h"
#include "client/memory/luau/luatable.h"
#include "client/memory/luau/luanode.h"
#include "client/memory/luau/typetag.h"
#include "client/memory/luau/tkey.h"
#include "client/memory/luau/tvalue.h"
#include "client/memory/luau/tstring.h"

#include "listeners/listener.h"
#include "listeners/closure/closure.h"
#include "listeners/debug/debug.h"
#include "listeners/environment/environment.h"
#include "listeners/filesystem/filesystem.h"
#include "listeners/instance/instance.h"
#include "listeners/metatable/metatable.h"
#include "listeners/miscellaneous/miscellaneous.h"
#include "listeners/reflection/reflection.h"
#include "listeners/script/script.h"

#include "listeners/get_pushtable.h"
#include "listeners/sandbox_thread.h"
#include "listeners/test.h"

#include <mutex>
#include <chrono>
#include <atomic>
#include <future>
#include <memory>
#include <string>
#include <thread>
#include <optional>

namespace Executor {
    Bridge::Bridge(
        const Process& process,
        const Paths& paths,
        Bytecoder& bytecoder,
        const Container& container,
        HookRegistry& hook_registry,
        TeleportQueue& teleport_queue,

        const Logger& logger
    ) : process(process), paths(paths), bytecoder(bytecoder), container(container), hook_registry(hook_registry), teleport_queue(teleport_queue), logger(logger) {
        // listeners.push_back(std::make_unique<Listeners::Loadstring>(*this, process));
        // listeners.push_back(std::make_unique<Listeners::GetScriptBytecode>(*this, process));
        // listeners.push_back(std::make_unique<Listeners::GetScriptHash>(*this, process));
        // listeners.push_back(std::make_unique<Listeners::GetScriptFromThread>(*this, process));
        // //_listeners.push_back(std::make_unique<Listeners::GetLoadedModules>());
        // listeners.push_back(std::make_unique<Listeners::GetSenv>(*this, process));


        // listeners.push_back(std::make_unique<Listeners::CloneRef>(*this, process));
        // listeners.push_back(std::make_unique<Listeners::CompareInstances>(*this, process));
        // listeners.push_back(std::make_unique<Listeners::GetInstances>(*this, process));

        // listeners.push_back(std::make_unique<Listeners::Request>(*this, process));
        // listeners.push_back(std::make_unique<Listeners::QueueOnTeleport>(*this, process, teleport_queue));

        // listeners.push_back(std::make_unique<Listeners::SetThreadIdentity>(*this, process));
        // listeners.push_back(std::make_unique<Listeners::GetThreadIdentity>(*this, process));
        // listeners.push_back(std::make_unique<Listeners::IsScriptable>());
        // //_listeners.push_back(std::make_unique<Listeners::SetFFlag>());
        // //_listeners.push_back(std::make_unique<Listeners::GetFFlag>());

        // listeners.push_back(std::make_unique<Listeners::SetReadOnly>(*this, process));
        // listeners.push_back(std::make_unique<Listeners::IsReadOnly>(*this, process));
        // listeners.push_back(std::make_unique<Listeners::GetRawMetatable>(*this, process));
        // listeners.push_back(std::make_unique<Listeners::SetRawMetatable>(*this, process));
        // listeners.push_back(std::make_unique<Listeners::GetNamecallMethod>(*this, process));

        // listeners.push_back(std::make_unique<Listeners::IsCClosure>(*this, process));
        // listeners.push_back(std::make_unique<Listeners::CheckCaller>(*this, process));

        // listeners.push_back(std::make_unique<Listeners::GetGC>(*this, process));
        // listeners.push_back(std::make_unique<Listeners::GetReg>(*this, process));
        // listeners.push_back(std::make_unique<Listeners::GetRenv>(*this, process));

        // listeners.push_back(std::make_unique<Listeners::GetConstants>(*this, process));
        // listeners.push_back(std::make_unique<Listeners::GetConstant>(*this, process));
        // listeners.push_back(std::make_unique<Listeners::SetConstant>(*this, process));
        // listeners.push_back(std::make_unique<Listeners::GetUpvalues>(*this, process));
        // listeners.push_back(std::make_unique<Listeners::GetUpvalue>(*this, process));
        // listeners.push_back(std::make_unique<Listeners::GetStack>(*this, process));
        // listeners.push_back(std::make_unique<Listeners::SetStack>(*this, process));
        // listeners.push_back(std::make_unique<Listeners::GetProto>(*this, process));
        // listeners.push_back(std::make_unique<Listeners::GetProtos>(*this, process));

        // listeners.push_back(std::make_unique<Listeners::AppendFile>(*this, file_manager));
        // listeners.push_back(std::make_unique<Listeners::DelFile>(*this, file_manager));
        // listeners.push_back(std::make_unique<Listeners::DelFolder>(*this, file_manager));
        // listeners.push_back(std::make_unique<Listeners::IsFile>(*this, file_manager));
        // listeners.push_back(std::make_unique<Listeners::IsFolder>(*this, file_manager));
        // listeners.push_back(std::make_unique<Listeners::ListFiles>(*this, file_manager));
        // listeners.push_back(std::make_unique<Listeners::MakeFolder>(*this, file_manager));
        // listeners.push_back(std::make_unique<Listeners::ReadFile>(*this, file_manager));
        // listeners.push_back(std::make_unique<Listeners::WriteFile>(*this, file_manager));


        Listeners::Closure::Register(*this, process, container, bytecoder, hook_registry, logger);
        Listeners::Debug::Register(*this, process, logger);
        Listeners::Environment::Register(*this, process, container, logger);
        Listeners::FileSystem::Register(*this, process, paths, logger);
        Listeners::Instance::Register(*this, process, logger);
        Listeners::Metatable::Register(*this, process, logger);
        Listeners::Miscellaneous::Register(*this, process, teleport_queue, logger);
        Listeners::Reflection::Register(*this, process, logger);
        Listeners::Script::Register(*this, process, bytecoder, logger);

        RegisterListener<Listeners::GetPushTable>(*this, process);
        RegisterListener<Listeners::SandboxThread>(*this, process, logger);
        // RegisterListener<Listeners::Test>(*this, process, logger);
    }

    Bridge::~Bridge() {
        Stop();
    }

    void Bridge::Start() {
        if (is_running.load(std::memory_order_acquire)) return;

        thread_pool.Start();
        send_thread = std::thread(&Bridge::SendThread, this);
        receive_thread = std::thread(&Bridge::ReceiveThread, this);
        dispatch_thread = std::thread(&Bridge::DispatchThread, this);

        is_running.store(true, std::memory_order_release);
    }

    void Bridge::Stop() {
        if (is_running.exchange(false, std::memory_order_acq_rel)) return;

        if (send_thread.joinable())
            send_thread.join();

        if (receive_thread.joinable())
            receive_thread.join();

        if (dispatch_thread.joinable())
            dispatch_thread.join();

        thread_pool.Stop();
    }

    std::expected<void, std::string> Bridge::AttachSession(uintptr_t session_address) {
        Luau::LuaTable session_table(session_address, &process);

        if (!session_table.IsValid() ||
            session_table.ReadFrom<Offsets::CommonHeader>(0x0).TypeTag != Luau::LUA_TTABLE)
            return std::unexpected("Invalid session");

        auto session = std::make_shared<Session>();

        auto read_buffer_table = [&](uintptr_t address, std::vector<uintptr_t>& buffers) {
            Luau::LuaTable table(address, &process);
            Luau::TValue array = table.Array();

            for (int i = 0; i < table.SizeArray(); ++i)
                buffers.push_back(array[i].GetValue<uintptr_t>());
        };

        auto read_len_table = [&](uintptr_t address, std::vector<uintptr_t>& lengths) {
            Luau::LuaTable table(address, &process);
            Luau::TValue array = table.Array();

            for (int i = 0; i < table.SizeArray(); ++i)
                lengths.push_back(array[i].Self());
        };

        int sizenode = 1 << session_table.LSizeNode();
        Luau::LuaNode nodes = session_table.Node();

        for (int i = 0; i < sizenode; ++i) {
            Luau::LuaNode node = nodes[i];
            Luau::TKey key = node.Key();

            if (key.GetTypeTag() != Luau::LUA_TSTRING)
                continue;

            std::string name = Luau::TString(key.GetValue<uintptr_t>(), &process).Data();

            Luau::TValue value = node.Val();
            uintptr_t address = value.GetValue<uintptr_t>();

            if (value.GetTypeTag() == Luau::LUA_TTABLE) {
                if (name == "incoming_buffers")
                    read_buffer_table(address, session->incoming_buffers);
                else if (name == "outgoing_buffers")
                    read_buffer_table(address, session->outgoing_buffers);
                else if (name == "incoming_len")
                    read_len_table(address, session->incoming_len);
                else if (name == "outgoing_len")
                    read_len_table(address, session->outgoing_len);
            }
            else if (value.GetTypeTag() == Luau::LUA_TNUMBER) {
                if (name == "incoming_seq")
                    session->incoming_seq = value.Self();
                else if (name == "incoming_ack")
                    session->incoming_ack = value.Self();
                else if (name == "outgoing_seq")
                    session->outgoing_seq = value.Self();
                else if (name == "outgoing_ack")
                    session->outgoing_ack = value.Self();
            }
        }

        if (session->incoming_buffers.size() != window_size ||
            session->incoming_len.size() != window_size ||
            session->outgoing_buffers.size() != window_size ||
            session->outgoing_len.size() != window_size ||
            !session->incoming_seq ||
            !session->incoming_ack ||
            !session->outgoing_seq ||
            !session->outgoing_ack)
            return std::unexpected("Stub components not found");

        this->session.store(std::move(session), std::memory_order_release);

        return {};
    }

    void Bridge::DetachSession() {
        session.store(nullptr, std::memory_order_release);
    }

    void Bridge::RegisterListener(const std::string& action, DynamicListenerCallback callback) {
        auto listener = std::make_unique<Listeners::DynamicListener>(action, std::move(callback));

        std::lock_guard lock(listener_mutex);
        listeners.push_back(std::move(listener));
    }

    void Bridge::UnregisterListener(const std::string& action) {
        std::lock_guard lock(listener_mutex);

        std::erase_if(listeners, [&](const auto& listener) {
            return listener->GetAction() == action;
        });
    }

    void Bridge::Send(std::string message) {
        std::lock_guard lock(send_mutex);
        send_queue.push(std::move(message));
    }

    void Bridge::Send(const Message& message) {
        Send(message.Serialize());
    }

    std::optional<Message> Bridge::SendAndReceive(Message& message, std::chrono::steady_clock::duration timeout) {
        std::string id = Identity::GenerateGUID();

        message.Set("id", id);
        message.Set("type", "request");
        
        auto promise = std::make_unique<std::promise<Message>>();
        auto future = promise->get_future();

        {
            std::lock_guard lock(request_mutex);
            requests.emplace(id, std::move(promise));
        }

        Send(message);

        auto status = future.wait_for(timeout);

        {
            std::lock_guard lock(request_mutex);
            requests.erase(id);
        }

        if (status == std::future_status::ready) {
            return future.get();
        }

        return std::nullopt;
    }

    std::shared_ptr<Stream> Bridge::CreateStream(std::optional<std::string> id) {
        std::string stream_id = id.value_or(Identity::GenerateGUID());

        std::lock_guard lock(stream_mutex);

        auto& stream = streams[stream_id];
        if (!stream)
            stream = std::make_shared<Stream>(stream_id, *this, logger);

        return stream;
    }
        
    void Bridge::CloseStream(const std::string& id) {
        std::shared_ptr<Stream> stream;

        {
            std::lock_guard lock(stream_mutex);

            auto it = streams.find(id);
            if (it == streams.end())
                return;

            stream = it->second;
            streams.erase(it);
        }

        stream->Close();
    }

    void Bridge::OnMessageReceived(std::string buffer) const {
        Message message;

        try {
            message = Message::Deserialize(buffer);
        }
        catch (const std::exception& e) {
            return;
        }

        if (!message.Has("type"))
            return;

        const auto type = message.Get<std::string>("type");

        if (type == "response") {
            if (!message.Has("id"))
                return;

            const auto id = message.Get<std::string>("id");

            std::lock_guard lock(request_mutex);

            auto it = requests.find(id);

            if (it != requests.end())
                it->second->set_value(std::move(message));

            return;
        }

        if (type == "stream") {
            if (!message.Has("id"))
                return;

            const auto id = message.Get<std::string>("id");

            std::shared_ptr<Stream> stream;

            {
                std::lock_guard lock(stream_mutex);

                auto it = streams.find(id);

                if (it != streams.end())
                    stream = it->second;
            }

            if (stream) {
                stream->Push(std::move(message));
                return;
            }
        }
        else if (type != "request") {
            return;
        }

        if (!message.Has("action"))
            return;

        const auto action = message.Get<std::string>("action");

        Listeners::Listener* listener = nullptr;

        {
            std::lock_guard lock(listener_mutex);

            auto it = std::find_if(
                listeners.begin(),
                listeners.end(),
                [&](const auto& listener) {
                    return listener->GetAction() == action;
                }
            );

            if (it != listeners.end())
                listener = it->get();
        }

        if (listener)
            listener->Callback(message);
    }

    void Bridge::SendThread()  {
        while (is_running.load(std::memory_order_acquire)) {
            auto current_session = session.load(std::memory_order_acquire);

            if (!current_session) {
                std::this_thread::sleep_for(std::chrono::milliseconds(500));
                continue;
            }

            while (is_running.load(std::memory_order_acquire)) {
                std::string message;
                double seq = 0.0;
                double ack = 0.0;

                {
                    std::lock_guard lock(send_mutex);
                    if (send_queue.empty())
                        break;

                    seq = process.Read<double>(current_session->incoming_seq);
                    ack = process.Read<double>(current_session->incoming_ack);

                    if ((seq - ack) >= window_size)
                        break;

                    message = std::move(send_queue.front());
                    send_queue.pop();
                }


                int buffer_index = static_cast<int64_t>(seq) % window_size;


                // logger.Info("Sending Buffer Index: " + std::to_string(buffer_index) + "\n");
                // logger.Info("Sending Message: " + message + "\n");

                process.WriteBuffer(
                    current_session->incoming_buffers[buffer_index] + Offsets::LuauBuffer::Data,
                    message.data(),
                    message.size(),
                    nullptr
                );

                process.Write<double>(current_session->incoming_len[buffer_index], static_cast<double>(message.size()));
                process.Write<double>(current_session->incoming_seq, seq + 1.0);
            }

            std::this_thread::sleep_for(std::chrono::microseconds(50));
        }
    }

    void Bridge::ReceiveThread() {
        while (is_running.load(std::memory_order_acquire)) {
            auto current_session = session.load(std::memory_order_acquire);

            if (!current_session) {
                std::this_thread::sleep_for(std::chrono::milliseconds(500));
                continue;
            }

            while (is_running.load(std::memory_order_acquire)) {
                double seq = process.Read<double>(current_session->outgoing_seq);
                double ack = process.Read<double>(current_session->outgoing_ack);

                if (seq > ack) {
                    int buffer_index = static_cast<int64_t>(ack) % window_size;
                    double len = process.Read<double>(current_session->outgoing_len[buffer_index]);

                    if (len > 0) {
                        std::string message;
                        message.resize(static_cast<int64_t>(len));

                        process.ReadBuffer(
                            current_session->outgoing_buffers[buffer_index] + Offsets::LuauBuffer::Data,
                            message.data(),
                            message.size(),
                            nullptr
                        );

                        // logger.Info("Receiving Buffer Index: " + std::to_string(buffer_index) + "\n");
                        // logger.Info("Receiving Message: " + message + "\n");

                        {
                            std::lock_guard lock(receive_mutex);
                            receive_queue.push(std::move(message));
                        }
                    }
                    process.Write<double>(current_session->outgoing_ack, ack + 1.0);
                }
                else {
                    break;
                }
            }
            std::this_thread::sleep_for(std::chrono::microseconds(50));
        }
    }

    void Bridge::DispatchThread() {
        while (is_running.load(std::memory_order_acquire)) {
            std::string message;

            {
                std::lock_guard lock(receive_mutex);
                if (!receive_queue.empty()) {
                    message = std::move(receive_queue.front());
                    receive_queue.pop();
                }
            }

            if (!message.empty()) {
                thread_pool.Enqueue([this, message = std::move(message)]() {
                    OnMessageReceived(std::move(message));
                });
            }
            else {
                std::this_thread::sleep_for(std::chrono::microseconds(50));
            }
        }
    }
}