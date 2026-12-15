#include "getcustomasset.h"

#include "client/bridge/bridge.h"
#include "services/paths.h"
#include "filesystem_utils.h"

#include <filesystem>
#include <string>

namespace Executor::Listeners {
    GetCustomAsset::GetCustomAsset(Bridge& bridge, const Paths& paths)
        : bridge(bridge), paths(paths) {}

    std::string GetCustomAsset::GetAction() const {
        return "getcustomasset";
    }

    void GetCustomAsset::Callback(const Message& data) {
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

        std::error_code ec;
        if (!std::filesystem::is_regular_file(destination, ec) || ec) {
            response.Set("message", ec ? ec.message() : "invalid asset path");
            response.Set("success", false);
            bridge.Send(response);
            return;
        }

        // This returns the resolved local file path. Converting it into a
        // Roblox asset URI requires the application's asset-registration mechanism.
        const auto asset_path = std::filesystem::absolute(destination, ec);
        if (ec) {
            response.Set("message", ec.message());
            response.Set("success", false);
            bridge.Send(response);
            return;
        }

        response.Set("path", asset_path.string());
        response.Set("success", true);
        bridge.Send(response);
    }
}
