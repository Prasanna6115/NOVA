#include "nova/agent_core.hpp"
#include "nova/json.hpp"
#include "nova/memory.hpp"
#include "nova/tool_registry.hpp"

#include <cassert>
#include <iostream>
#include <set>

int main() {
    const auto parsed = nova::parse_json_object(
        "{\"type\":\"voice.transcript\",\"text\":\"\\u0bb5\\u0ba3\\u0b95\\u0bcd\\u0b95\\u0bae\\nNOVA\"}");
    assert(parsed.at("text").find("\nNOVA") != std::string::npos);
    assert(parsed.at("text").size() > 10);
    assert(nova::parse_json_object("{\"n\":2,\"ok\":true}").at("n") == "2");

    nova::InMemoryStore memory;
    memory.put("a", "one");
    memory.put("b", "two");
    assert(memory.recent(1).size() == 1);
    assert(memory.recent(1).front().key == "b");

    nova::ToolRegistry tools;
    tools.add("safe.read", false, [](const std::string&) { return "ok"; });
    tools.add("sensitive.write", true, [](const std::string&) { return "written"; });
    assert(tools.invoke("safe.read", "", {}, false).status == "denied");
    assert(tools.invoke("safe.read", "", {"safe.read"}, false).status == "ok");
    assert(tools.invoke("sensitive.write", "", {"sensitive.write"}, false).status == "confirmation_required");
    assert(tools.invoke("sensitive.write", "", {"sensitive.write"}, true).status == "ok");

    nova::AgentCore core;
    const auto health = core.handle_line("{\"type\":\"health.check\",\"request_id\":\"t1\"}");
    assert(health.find("health.ready") != std::string::npos);
    const auto transcript = core.handle_line("{\"type\":\"voice.transcript\",\"text\":\"test\"}");
    assert(transcript.find("provider_disabled") != std::string::npos);
    assert(core.handle_line("{}" ).find("invalid_json") != std::string::npos);

    std::cout << "NOVA core unit checks passed.\n";
    return 0;
}

