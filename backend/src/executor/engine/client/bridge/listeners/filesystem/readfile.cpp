#include "readfile.h"

#include "services/paths.h"

#include "client/bridge/bridge.h"
#include "client/common/file.h"

#include <fstream>
#include <iterator>

#include <filesystem>
#include <string>

namespace Executor::Listeners {
    ReadFile::ReadFile(Bridge& bridge, const Paths& paths)
        : bridge(bridge), paths(paths) {}

    std::string ReadFile::GetAction() const {
        return "readfile";
    }

    void ReadFile::Callback(const Message& data) {
        if (!data.Has("id"))
            return;

        Message response;
        response.Set("type", "response");
        response.Set("id", data.Get<std::string>("id"));

        if (!data.Has("path")) {
            response.Set("message", "missing required fields");
            response.Set("success", false);
            bridge.Send(response);
            return;
        }

        auto result = File::ResolvePath(paths.workspace, data.Get<std::string>("path"));

        if (!result) {
            response.Set("message", result.error());
            response.Set("success", false);
            bridge.Send(response);
            return;
        }

        const std::filesystem::path& path = *result;

        std::ifstream file(path, std::ios::binary);

        if (!file.is_open()) {
            response.Set("message", "failed to open file");
            response.Set("success", false);
            bridge.Send(response);
            return;
        }

        std::string content{
            std::istreambuf_iterator<char>(file),
            std::istreambuf_iterator<char>()
        };

        if (file.bad()) {
            response.Set("message", "failed to read file");
            response.Set("success", false);
            bridge.Send(response);
            return;
        }

        response.Set("content", content);
        response.Set("success", true);
        bridge.Send(response);
    }
}
