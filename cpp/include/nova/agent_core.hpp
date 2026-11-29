#pragma once

#include "nova/llm_provider.hpp"
#include "nova/memory.hpp"
#include "nova/tool_registry.hpp"

#include <set>
#include <string>

namespace nova {

class AgentCore {
public:
    explicit AgentCore(std::set<std::string> allowed_tools = {});
    std::string handle_line(const std::string& json_line);

private:
    ToolRegistry tools_;
    InMemoryStore memory_;
    DisabledLlmProvider llm_;
    std::set<std::string> allowed_tools_;
};

}  // namespace nova

