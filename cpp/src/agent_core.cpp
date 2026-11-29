#include "nova/agent_core.hpp"
#include "nova/json.hpp"

#include <chrono>
#include <ctime>
#include <iomanip>
#include <sstream>
#include <stdexcept>
#include <utility>

namespace nova {

ChatReply DisabledLlmProvider::complete(const std::string& user_text) {
    (void)user_text;
    return {false, {}, "No local or cloud LLM provider is configured."};
}

AgentCore::AgentCore(std::set<std::string> allowed_tools)
    : allowed_tools_(std::move(allowed_tools)) {
    tools_.add("system.time", false, [](const std::string&) {
        const auto now = std::chrono::system_clock::to_time_t(std::chrono::system_clock::now());
        std::tm local{};
#ifdef _WIN32
        localtime_s(&local, &now);
#else
        localtime_r(&now, &local);
#endif
        std::ostringstream out;
        out << std::put_time(&local, "%Y-%m-%d %H:%M:%S");
        return out.str();
    });
}

std::string AgentCore::handle_line(const std::string& json_line) {
    try {
        const auto request = parse_json_object(json_line);
        const auto type = request.find("type");
        const auto id = request.find("request_id");
        const std::string request_id = id == request.end() ? "" : id->second;
        if (type == request.end()) throw std::runtime_error("missing type");

        if (type->second == "health.check") {
            return "{\"type\":\"health.ready\",\"request_id\":" + json_quote(request_id) +
                   ",\"status\":\"ok\",\"bind\":\"127.0.0.1\"}";
        }
        if (type->second == "voice.transcript") {
            const auto text = request.find("text");
            if (text == request.end() || text->second.size() > 4096)
                return "{\"type\":\"assistant.reply\",\"request_id\":" + json_quote(request_id) +
                       ",\"status\":\"invalid_request\",\"text\":\"Transcript is missing or too long.\"}";
            const auto reply = llm_.complete(text->second);
            (void)reply;
            memory_.put("last_transcript", "[redacted]");
            return "{\"type\":\"assistant.reply\",\"request_id\":" + json_quote(request_id) +
                   ",\"status\":\"provider_disabled\",\"text\":\"Voice text received. Configure an LLM provider to get a response.\"}";
        }
        if (type->second == "tools.invoke") {
            const auto name = request.find("name");
            const auto args = request.find("arguments");
            if (name == request.end()) throw std::runtime_error("missing tool name");
            // The voice process cannot claim that the user confirmed an action.
            const auto result = tools_.invoke(name->second,
                args == request.end() ? "" : args->second, allowed_tools_, false);
            return "{\"type\":\"tools.result\",\"request_id\":" + json_quote(request_id) +
                   ",\"status\":" + json_quote(result.status) +
                   ",\"message\":" + json_quote(result.message) + "}";
        }
        return "{\"type\":\"error\",\"request_id\":" + json_quote(request_id) +
               ",\"status\":\"unknown_message_type\"}";
    } catch (const std::exception&) {
        return "{\"type\":\"error\",\"status\":\"invalid_json\"}";
    }
}

}  // namespace nova

