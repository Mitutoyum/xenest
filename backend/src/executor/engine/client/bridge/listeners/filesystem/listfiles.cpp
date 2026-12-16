#include "listfiles.h"

#include "services/paths.h"

#include "client/bridge/bridge.h"
#include "client/common/file.h"

#include <filesystem>
#include <string>

namespace Executor::Listeners {
    ListFiles::ListFiles(Bridge& bridge, const Paths& paths) : bridge(bridge), paths(paths) {}

    std::string ListFiles::GetAction() const {
        return "listfiles";
    }

    void ListFiles::Callback(const Message& data) {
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

        auto result = File::ResolvePath(
            paths.workspace,
            data.Get<std::string>("path")
        );

        if (!result) {
            response.Set("message", result.error());
            response.Set("success", false);
            bridge.Send(response);
            return;
        }

        const std::filesystem::path& path = *result;

        std::error_code ec;

        if (!std::filesystem::is_directory(path, ec) || ec) {
            response.Set("message", ec ? ec.message() : "invalid path");
            response.Set("success", false);
            bridge.Send(response);
            return;
        }

        std::vector<std::string> entries;
        std::filesystem::directory_iterator iterator(path, ec);
        std::filesystem::directory_iterator end;

        if (ec) {
            response.Set("message", ec.message());
            response.Set("success", false);
            bridge.Send(response);
            return;
        }

        while (iterator != end) {
            auto relative = std::filesystem::relative(iterator->path(), paths.workspace, ec);

            if (ec) {
                response.Set("message", ec.message());
                response.Set("success", false);
                bridge.Send(response);
                return;
            }

            entries.push_back(relative.generic_string());
            iterator.increment(ec);

            if (ec) {
                response.Set("message", ec.message());
                response.Set("success", false);
                bridge.Send(response);
                return;
            }
        }

        response.Set("files", entries);
        response.Set("success", true);
        bridge.Send(response);
    }
}
