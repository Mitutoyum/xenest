#include "delfolder.h"

#include "services/paths.h"

#include "client/bridge/bridge.h"
#include "client/common/file.h"

#include <filesystem>
#include <string>

namespace Executor::Listeners {
    DelFolder::DelFolder(Bridge& bridge, const Paths& paths)
        : bridge(bridge), paths(paths) {}

    std::string DelFolder::GetAction() const {
        return "delfolder";
    }

    void DelFolder::Callback(const Message& data) {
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

        std::error_code ec;

        if (!std::filesystem::is_directory(path, ec) || ec) {
            if (data.Has("id")) {
                response.Set("message", ec ? ec.message() : "invalid path");
                response.Set("success", false);
                bridge.Send(response);
            }

            return;
        }

        std::filesystem::remove_all(path, ec);

        if (ec) {
            if (data.Has("id")) {
                response.Set("message", ec.message());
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
