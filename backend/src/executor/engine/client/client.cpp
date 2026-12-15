#include "client.h"

#include "executor/metadata.h"
#include "memory/offsets.h"
#include "initscript.hpp"

#include <shared/process.h>
#include "common/string.h"

#include "process.h"
#include "bridge/bridge.h"
#include "bridge/stream.h"

#include "memory/roblox/instance.h"
#include "memory/roblox/datamodel.h"
#include "memory/roblox/stringvalue.h"
#include "memory/roblox/modulescript.h"
#include "memory/roblox/scriptcontext.h"

#include "memory/luau/udata.h"
#include "memory/luau/tvalue.h"
#include "memory/luau/luatable.h"
#include "memory/luau/luastate.h"
#include "memory/luau/globalstate.h"

#include <string>
#include <chrono>
#include <expected>
#include <thread>
#include <Windows.h>
#include <fstream>
#include <filesystem>
#include <unordered_map>

namespace Executor {
	Client::Client(
		uint32_t PID,
		Bytecoder& bytecoder,
		const Paths& paths,
		const Settings& settings,
		const Logger& logger
	) :
		process(PID),
		bytecoder(bytecoder),
		paths(paths),
		settings(settings),
		logger(logger),

		teleport_queue(bytecoder),
        teleport_handler(process, logger),
		bridge(process, paths, bytecoder, container, hook_registry, teleport_queue, logger) {

		teleport_handler.AddEvent("attach", TeleportHandler::EventType::Join, [this]() {
			auto result = OnAttach();

			if (!result) {
				this->logger.Error(result.error() + "\n");
				is_attached.store(false, std::memory_order_release);
				return;
			}

			this->logger.Info("[Injection] Client " + std::to_string(this->process.GetProcessId()) + " injected\n");
		});

		teleport_handler.AddEvent("queue_on_teleport", TeleportHandler::EventType::Join, [this]() {
			if (!is_attached.load(std::memory_order_acquire) || !is_established.load(std::memory_order_acquire))
				return;

			auto result = OnTeleport();

			if (!result) {
				this->logger.Error(result.error() + "\n");
				return;
			}
		});

		teleport_handler.AddEvent("auto_execute", TeleportHandler::EventType::Join, [this]() {
			if (!this->settings.auto_execute) return;

			if (!is_attached.load(std::memory_order_acquire) || !is_established.load(std::memory_order_acquire))
				return;

			auto result = OnAutoExecute();

			if (!result) {
				this->logger.Error(result.error() + "\n");
				return;
			}
		});

		teleport_handler.AddEvent("bridge_detach", TeleportHandler::EventType::Leave, [this]() {
			is_established.store(false, std::memory_order_release);
			bridge.DetachSession();
		});
	}

	Client::~Client() {
		Detach();
	}

	void Client::Attach() {
		if (is_attached.load(std::memory_order_acquire))
			return;

		thread = std::jthread([this](std::stop_token st) {
			while (!st.stop_requested()) {
				if (WaitForSingleObject(process.GetHandle(), 100) == WAIT_OBJECT_0) {
					is_attached.store(false, std::memory_order_release);
					break;
				}
			}
		});

		bridge.Start();
		teleport_handler.Start();

		is_attached.store(true, std::memory_order_release);
	}

	void Client::Detach() {
		is_established.store(false, std::memory_order_release);
		is_attached.store(false, std::memory_order_release);

		teleport_handler.Stop();
		bridge.Stop();

		thread.request_stop();
		if (thread.joinable() && std::this_thread::get_id() != thread.get_id())
			thread.join();
	}


	bool Client::IsAttached() const {
		return is_attached.load(std::memory_order_acquire);
	}

	bool Client::IsEstablished() const {
		return is_established.load(std::memory_order_acquire);
	}

	uint32_t Client::GetProcessId() const {
		return process.GetProcessId();
	}

	std::expected<void, std::string> Client::OnAttach() {
		auto datamodel = Roblox::DataModel::Get(process);

		if (!datamodel.IsValid())
			return std::unexpected("DataModel not found");

		Roblox::ModuleScript playerlistmanager = datamodel
			.FindFirstChildOfClass("CoreGui")
			.FindFirstChild("RobloxGui")
			.FindFirstChild("Modules")
			.FindFirstChild("PlayerList")
			.FindFirstChild("PlayerListManager");

		/* Other usuable modules (triggered by resizing roblox's window):
			CorePackages.Packages._Index.UIBlox.UIBlox.App.Dialog.Alert.InteractiveAlert
			CorePackages.Packages._Index.UIBlox.UIBlox.App.Navigation.ShortcutBar.ShortcutBar
			CorePackages.Packages._Index.UIBlox.UIBlox.App.Dialog.Modal.EducationalModal
		*/

		if (!playerlistmanager.IsValid())
			return std::unexpected("PlayerListManager not found");

		auto robloxreplicatedstorage = datamodel.FindFirstChildOfClass("RobloxReplicatedStorage");
		if (!robloxreplicatedstorage.IsValid())
			return std::unexpected("RobloxReplicatedStorage not found");

		Roblox::StringValue flag = robloxreplicatedstorage.FindFirstChild("Injected");

		if (!flag.IsValid()) {
			Roblox::ScriptContext scriptcontext = datamodel.FindFirstChildOfClass("ScriptContext");
			if (!scriptcontext.IsValid())
				return std::unexpected("ScriptContext not found");

			Luau::LuaState luastate = scriptcontext.LuaState(Roblox::ScriptContext::Context::CoreScript);
			Luau::GlobalState globalstate = luastate.Global();
			scriptcontext.SetRequireBypass(true);
			globalstate.SetPtrEncActive(false);

			std::string initscript(reinterpret_cast<const char*>(Initscript::Data), Initscript::Size);
			playerlistmanager.SetBytecode(initscript);
			playerlistmanager.SetReloadRequested(true);

			{
				HWND window = Shared::Process::FindProcessWindow(process.GetProcessId());

				if (!window) {
					return std::unexpected("Roblox window not found");
				}

				SetForegroundWindow(window);

				INPUT inputs[2] = {};
				inputs[0].type = INPUT_KEYBOARD;
				inputs[0].ki.wVk = VK_ESCAPE;
				inputs[0].ki.wScan = MapVirtualKey(VK_ESCAPE, 0);
				inputs[1].type = INPUT_KEYBOARD;
				inputs[1].ki.wVk = VK_ESCAPE;
				inputs[1].ki.wScan = MapVirtualKey(VK_ESCAPE, 0);
				inputs[1].ki.dwFlags = KEYEVENTF_KEYUP;
				SendInput(ARRAYSIZE(inputs), inputs, sizeof(INPUT));


				// if (IsIconic(window)) {
				// 	ShowWindow(window, SW_MAXIMIZE);
				// 	ShowWindow(window, SW_MINIMIZE);
				// } else {
				// 	bool was_maximized = IsZoomed(window);

				// 	ShowWindow(window, was_maximized ? SW_RESTORE : SW_MAXIMIZE);

				// 	std::this_thread::sleep_for(std::chrono::milliseconds(100));

				// 	ShowWindow(window, was_maximized ? SW_MAXIMIZE : SW_RESTORE);
				// }
			}

			{
				auto start = std::chrono::steady_clock::now();

				while (true) {
					flag = robloxreplicatedstorage.FindFirstChild("Injected");

					if (flag.IsValid())
						break;

					if (std::chrono::steady_clock::now() - start >= std::chrono::seconds(1))
						return std::unexpected("Injection failed");

					std::this_thread::sleep_for(std::chrono::milliseconds(100));
				}
			}

			playerlistmanager.RevertBytecode();
		}

		auto result = bridge.AttachSession(String::StringToAddress(flag.Value()));
		if (!result)
			return std::unexpected(result.error());

		Message request;
		request.Set("action", "establish");
		request.Set("process_id", process.GetProcessId());
		request.Set("executor_name", EXECUTOR_NAME);
		request.Set("executor_version", EXECUTOR_VERSION);
		request.Set("user_agent", EXECUTOR_NAME "/" EXECUTOR_VERSION);

		if (!bridge.SendAndReceive(request))
			return std::unexpected("Establishment failed");

		request.Clear();
		request.Set("action", "get_storage");

		auto response = bridge.SendAndReceive(request);
		if (!response)
			return std::unexpected("Failed to get storage");
		
		Luau::LuaTable placeholder(String::StringToAddress(response.value().Get<std::string>("storage")), &process);
		Luau::Udata userdata(placeholder.Array().GetValue<uintptr_t>(), &process);
		Roblox::Instance storage(userdata.ReadData<uintptr_t>(0x0), &process);

		if (!storage.IsValid() || storage.ClassName() != "Folder")
			return std::unexpected("Invalid storage");

		container.storage = storage;
		container.main_module = playerlistmanager;

		is_established.store(true, std::memory_order_release);

		return {};
	}

	std::expected<void, std::string> Client::Execute(const std::string& source) {
		auto bytecode = bytecoder.Compile("return function(...)" + source + "\nend");
		Message request;

		if (!bytecode) {
			request.Set("type", "request");
			request.Set("action", "print");
			request.Set("level", 3);
			request.Set("content", bytecode.error());

			bridge.Send(request);
			return {};
		}

		return ExecuteBytecode(bytecode.value());
	}

	std::expected<void, std::string> Client::Execute(const std::vector<std::string>& sources) {
		std::vector<std::string> bytecodes;
		Message request;

		for (const auto& source : sources) {
			auto bytecode = bytecoder.Compile("return function(...)" + source + "\nend");

			if (!bytecode) {
				request.Clear();
				request.Set("type", "request");
				request.Set("action", "print");
				request.Set("level", 3);
				request.Set("content", bytecode.error());

				bridge.Send(request);
				continue;
			}

			bytecodes.push_back(std::move(bytecode.value()));
		}

		return ExecuteBytecode(bytecodes);
	}

	std::expected<void, std::string> Client::ExecuteBytecode(const std::string& bytecode) {
		return ExecuteBytecode(std::vector<std::string>{bytecode});
	}

	std::expected<void, std::string> Client::ExecuteBytecode(const std::vector<std::string>& bytecodes) {
		if (bytecodes.empty())
			return {};

		auto stream = bridge.CreateStream();

		Message request;
		request.Set("action", "execute");
		request.Set("amount", bytecodes.size());

		stream->Send(request);

		auto response = stream->Receive();

		if (!response) {
			bridge.CloseStream(stream->Id());
			return std::unexpected("Timed out waiting for response");
		}

		Luau::LuaTable placeholder(String::StringToAddress(response.value().Get<std::string>("modules")), &process);
		Luau::TValue array = placeholder.Array();

		std::vector<Roblox::ModuleScript> modules;

		for (int i = 0; i < bytecodes.size(); i++) {
			Luau::Udata userdata(array[i].GetValue<uintptr_t>(), &process);
			Roblox::ModuleScript module(userdata.ReadData<uintptr_t>(0x0), &process);

			if (!module.IsValid()) {
				bridge.CloseStream(stream->Id());
				return std::unexpected("Invalid module received");
			}

			modules.push_back(module);
		}

		for (int i = 0; i < bytecodes.size(); i++)
			modules[i].SetBytecode(bytecodes[i]);

		stream->Notify();

		stream->Wait();

		for (auto& module : modules)
			module.RevertBytecode();

		stream->Notify();

		bridge.CloseStream(stream->Id());
		return {};
	}

	std::expected<void, std::string> Client::OnTeleport() {
		auto queue = teleport_queue.All();

		if (queue.empty())
			return {};

		std::vector<std::string> bytecodes;
		bytecodes.reserve(queue.size());

		Message request;

		for (const auto& bytecode : queue) {
			if (!bytecode)
				continue;

			if (!bytecode->has_value()) {
				request.Clear();
				request.Set("type", "request");
				request.Set("action", "print");
				request.Set("level", 3);
				request.Set("content", bytecode->error());

				bridge.Send(request);
				continue;
			}

			bytecodes.push_back(bytecode->value());
		}

		return ExecuteBytecode(bytecodes);
	}

	std::expected<void, std::string> Client::OnAutoExecute() {
		std::vector<std::string> sources;

		for (const auto& entry : std::filesystem::directory_iterator(paths.autoexec)) {
			if (!entry.is_regular_file())
            	continue;

			std::ifstream file(entry.path());

			if (!file.is_open())
				continue;

			std::ostringstream buffer;
			buffer << file.rdbuf();

			file.close();

			sources.push_back(buffer.str());
		}

		if (sources.empty())
       		return {};

		return Execute(sources);
	}
}