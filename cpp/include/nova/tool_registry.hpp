#pragma once

#include <functional>
#include <map>
#include <set>
#include <string>

namespace nova {

struct ToolResult {
    std::string status;
    std::string message;
};

class ToolRegistry {
public:
    using Handler = std::function<std::string(const std::string& arguments)>;

    void add(std::string name, bool confirmation_required, Handler handler);
    ToolResult invoke(const std::string& name,
                      const std::string& arguments,
                      const std::set<std::string>& allowlist,
                      bool explicit_user_confirmation) const;

private:
    struct Definition {
        bool confirmation_required;
        Handler handler;
    };
    std::map<std::string, Definition> tools_;
};

}  // namespace nova

