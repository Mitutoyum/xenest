#include "isfolder.h"

#include "services/paths.h"

#include "client/bridge/bridge.h"
#include "client/common/file.h"

#include <filesystem>
#include <string>

namespace Executor::Listeners {
    IsFolder::IsFolder(Bridge& bridge, const Paths& paths)
        : bridge(bridge), paths(paths) {}

    std::string IsFolder::GetAction() const {
        return "isfolder";
    }

    void IsFolder::Callback(const Message& data) {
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

        std::error_code ec;
        bool exists = std::filesystem::is_directory(path, ec);

        if (ec && ec != std::errc::no_such_file_or_directory) {
            response.Set("message", ec.message());
            response.Set("success", false);
            bridge.Send(response);
            return;
        }

        response.Set("isfolder", exists);
        response.Set("success", true);
        bridge.Send(response);
    }
}
