#include "makefolder.h"

#include "services/paths.h"

#include "client/bridge/bridge.h"
#include "client/common/file.h"


#include <filesystem>
#include <string>

namespace Executor::Listeners {
    MakeFolder::MakeFolder(Bridge& bridge, const Paths& paths)
        : bridge(bridge), paths(paths) {}

    std::string MakeFolder::GetAction() const {
        return "makefolder";
    }

    void MakeFolder::Callback(const Message& data) {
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


        auto result = File::ResolvePath(paths.workspace, data.Get<std::string>("path"));

        if (!result) {
            response.Set("message", result.error());
            response.Set("success", false);
            bridge.Send(response);
            return;
        }

        const std::filesystem::path& path = *result;

        std::error_code ec;
        std::filesystem::create_directories(path, ec);

        if (ec) {
            response.Set("message", ec.message());
            response.Set("success", false);
            bridge.Send(response);
            return;
        }

        if (!data.Has("id"))
            return;

        response.Set("success", true);
        bridge.Send(response);
    }
}
