#include "loadfile.h"

#include "client/bridge/bridge.h"
#include "services/paths.h"
#include "filesystem_utils.h"

#include <filesystem>
#include <string>

#include <fstream>
#include <iterator>

namespace Executor::Listeners {

    LoadFile::LoadFile(Bridge& bridge, const Paths& paths)
        : bridge(bridge), paths(paths) {}

    std::string LoadFile::GetAction() const {
        return "loadfile";
    }

    void LoadFile::Callback(const Message& data) {
        Message response;
        response.Set("type", "response");

        if (data.Has("id"))
            response.Set("id", data.Get<std::string>("id"));

        if (!data.Has("path")) {
            if (data.Has("id")) {
                response.Set("message", "missing required fields");
                response.Set("success", false);
                bridge.Send(response);
            }

            return;
        }

        if (!data.Has("id"))
            return;

        const auto relative = std::filesystem::path(data.Get<std::string>("path"));
        std::filesystem::path destination;
        std::string path_error;

        if (!FileSystem::ResolveWorkspacePath(paths, relative, destination, path_error)) {
            response.Set("message", path_error);
            response.Set("success", false);
            bridge.Send(response);
            return;
        }

        std::ifstream file(destination, std::ios::binary);
        if (!file.is_open()) {
            response.Set("message", "failed to open file");
            response.Set("success", false);
            bridge.Send(response);
            return;
        }

        std::string content(
            std::istreambuf_iterator<char>(file),
            std::istreambuf_iterator<char>()
        );

        if (file.bad()) {
            response.Set("message", "failed to read file");
            response.Set("success", false);
            bridge.Send(response);
            return;
        }

        // The Luau side is responsible for compiling/executing this source.
        response.Set("content", content);
        response.Set("success", true);
        bridge.Send(response);
    }
}
