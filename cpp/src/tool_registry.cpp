#include "nova/tool_registry.hpp"

#include <stdexcept>
#include <utility>

namespace nova {

void ToolRegistry::add(std::string name, bool confirmation_required, Handler handler) {
    if (name.empty() || !handler) throw std::invalid_argument("tool name and handler are required");
    const auto inserted = tools_.emplace(std::move(name), Definition{confirmation_required, std::move(handler)});
    if (!inserted.second) throw std::invalid_argument("tool already registered");
}

ToolResult ToolRegistry::invoke(const std::string& name,
                                const std::string& arguments,
                                const std::set<std::string>& allowlist,
                                bool explicit_user_confirmation) const {
    const auto found = tools_.find(name);
    if (found == tools_.end()) return {"denied", "tool is not registered"};
    if (allowlist.find(name) == allowlist.end()) return {"denied", "tool is not in the exact allowlist"};
    if (found->second.confirmation_required && !explicit_user_confirmation)
        return {"confirmation_required", "a separate explicit user confirmation is required"};
    try {
        return {"ok", found->second.handler(arguments)};
    } catch (const std::exception&) {
        return {"error", "tool failed"};
    }
}

}  // namespace nova

