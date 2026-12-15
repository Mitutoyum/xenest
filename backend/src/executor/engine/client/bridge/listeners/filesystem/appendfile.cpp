#include "appendfile.h"

#include "services/paths.h"

#include "client/bridge/bridge.h"

#include "client/common/string.h"
#include "client/common/file.h"

#include "client/memory/luau/luatable.h"
#include "client/memory/luau/tstring.h"
#include "client/memory/luau/tvalue.h"

#include <filesystem>
#include <string>
#include <fstream>
#include <unordered_set>

namespace {
    static const std::unordered_set<std::string> restricted_extensions = {
        ".exe", ".com", ".scr", ".pif", ".cpl", ".msc", ".bat", ".cmd",
        ".ps1", ".psd1", ".vbs", ".vbe", ".js", ".jse", ".wsf", ".wsh",
        ".hta", ".scf", ".lnk", ".zip", ".rar", ".7z", ".cab", ".iso",
        ".img", ".xml", ".msi", ".msp", ".reg", ".inf", ".url"
    };
}

namespace Executor::Listeners {
    AppendFile::AppendFile(Bridge& bridge, const Process& process, const Paths& paths) : bridge(bridge), process(process), paths(paths) {}

    std::string AppendFile::GetAction() const {
        return "appendfile";
    }

    void AppendFile::Callback(const Message& data) {
        Message response;
        response.Set("type", "response");

        if (data.Has("id"))
            response.Set("id", data.Get<std::string>("id"));

        if (!data.Has("path") || !data.Has("content")) {
            if (data.Has("id")) {
                response.Set("message", "missing required fields");
                response.Set("success", false);
                bridge.Send(response);
            }

            return;
        }

        auto result = File::ResolvePath(
            paths.workspace,
            data.Get<std::string>("path")
        );

        if (!result) {
            if (data.Has("id")) {
                response.Set("message", result.error());
                response.Set("success", false);
                bridge.Send(response);
            }

            return;
        }

        const std::filesystem::path& path = *result;

        std::string extension = path.extension().string();

        std::transform(extension.begin(), extension.end(), extension.begin(),
            [](unsigned char c) { return std::tolower(c); });

        if (restricted_extensions.find(extension) != restricted_extensions.end()) {
            if (data.Has("id")) {
                response.Set("message", "restricted extension");
                response.Set("success", false);
                bridge.Send(response);
            }

            return;
        }
        
        std::error_code ec;

        if (!path.parent_path().empty())
            std::filesystem::create_directories(path.parent_path(), ec);

        if (ec) {
            if (data.Has("id")) {
                response.Set("message", ec.message());
                response.Set("success", false);
                bridge.Send(response);
            }

            return;
        }

        std::ofstream file(path, std::ios::binary | std::ios::app);

        if (!file.is_open()) {
            if (data.Has("id")) {
                response.Set("message", "failed to open file");
                response.Set("success", false);
                bridge.Send(response);
            }

            return;
        }

        std::string content;

        {
            Luau::LuaTable placeholder(String::StringToAddress(data.Get<std::string>("content")), &process);
            Luau::TString tstring(placeholder.Array().GetValue<uintptr_t>(), &process);
            content = tstring.Data();
        }

        file.write(content.data(), content.size());

        if (!file) {
            if (data.Has("id")) {
                response.Set("message", "failed to append file");
                response.Set("success", false);
                bridge.Send(response);
            }

            return;
        }

        if (!data.Has("id"))
            return;

        response.Set("success", true);
        bridge.Send(response);
    }
}
