#include "request.h"

#include "services/logger.h"

#include "client/bridge/bridge.h"
#include "client/bridge/stream.h"

#include "client/common/string.h"

#include "client/memory/offsets.h"

#include "client/memory/luau/luaubuffer.h"

#include <httplib.h>

namespace {
    std::optional<std::pair<std::string, std::string>> ParseUrl(const std::string& url) {
        auto scheme_pos = url.find("://");
        if (scheme_pos == std::string::npos)
            return std::nullopt;

        auto path_pos = url.find('/', scheme_pos + 3);

        std::string host;
        std::string path;

        if (path_pos == std::string::npos) {
            host = url;
            path = "/";
        }
        else {
            host = url.substr(0, path_pos);
            path = url.substr(path_pos);
        }

        return std::make_pair(host, path);
    }
}

namespace Executor::Listeners {
    Request::Request(Bridge& bridge, const Process& process, const Logger& logger) : bridge(bridge), process(process), logger(logger) {}

    std::string Request::GetAction() const {
        return "request";
    }

    void Request::Callback(const Message& data) {
        if (!data.Has("id")) return;

        auto stream = bridge.CreateStream(data.Get<std::string>("id"));
        Message response;

        if (!data.Has("url") || !data.Has("method")) {
            response.Set("message", "missing required fields");
            response.Set("success", false);

            stream->Send(response);
            bridge.CloseStream(stream->Id());
            return;
        }


        std::string url = data.Get<std::string>("url");
        std::string method = data.Get<std::string>("method");
        MsgPackMap headers = data.Has("headers") ? data.Get<MsgPackMap>("headers") : MsgPackMap{};
        std::string body = data.Has("body") ? data.Get<std::string>("body") : "";

        auto parsed_url = ParseUrl(url);

        if (!parsed_url) {
            response.Set("message", "invalid url");
            response.Set("success", false);

            stream->Send(response);
            bridge.CloseStream(stream->Id());
            return;
        }

        const auto& [host, path] = parsed_url.value();

        httplib::Client http_client(host.c_str());
        http_client.set_follow_location(true);

        httplib::Headers http_headers;
        std::string content_type = "application/json";

        for (const auto& [key, value] : headers) {
            std::string header_key = key;
            std::string header_value = value.as<std::string>();

            if (header_key == "Content-Type" || header_key == "content-type")
                content_type = header_value;

            http_headers.insert({ header_key, header_value });
        }

        httplib::Result http_result;

        if (method == "GET") {
            http_result = http_client.Get(path, http_headers);
        }
        else if (method == "POST") {
            http_result = http_client.Post(path, http_headers, body, content_type);
        }
        else if (method == "PUT") {
            http_result = http_client.Put(path, http_headers, body, content_type);
        }
        else if (method == "DELETE") {
            http_result = http_client.Delete(path, http_headers, body, content_type);
        }
        else if (method == "PATCH") {
            http_result = http_client.Patch(path, http_headers, body, content_type);
        }
        else if (method == "HEAD") {
            http_result = http_client.Head(path, http_headers);
        }
        else if (method == "OPTIONS") {
            http_result = http_client.Options(path, http_headers);
        }
        else {
            response.Set("message", "unsupported http method");
            response.Set("success", false);

            stream->Send(response);
            bridge.CloseStream(stream->Id());
            return;
        }

        if (!http_result) {
            response.Set("message", httplib::to_string(http_result.error()));
            response.Set("success", false);

            stream->Send(response);
            bridge.CloseStream(stream->Id());
            return;
        }

        Message http_response;

        http_response.Set("success", http_result->status >= 200 && http_result->status <= 299);
        http_response.Set("status_code", http_result->status);
        http_response.Set("status_message", http_result->reason);

        Message response_headers;
        for (const auto& [key, value] : http_result->headers) {
            response_headers.Set(key, value);
        }

        http_response.Set("headers", response_headers.GetData());
        http_response.Set("body", http_result->body);

        std::string buffer = http_response.Serialize();

        response.Clear();
        response.Set("success", true);
        response.Set("size", buffer.size());
        
        stream->Send(response);

        auto luau_response = stream->Receive();

        if (!luau_response) {
            bridge.CloseStream(stream->Id());
            return;
        }

        process.WriteBuffer(String::StringToAddress(luau_response.value().Get<std::string>("response_buffer")) + Offsets::LuauBuffer::Data, buffer.data(), buffer.size());

        stream->Notify();

        bridge.CloseStream(stream->Id());
    }
}