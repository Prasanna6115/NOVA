#include "nova/agent_core.hpp"
#include "nova/ipc_server.hpp"

#include <cstdlib>
#include <iostream>
#include <set>
#include <string>

namespace {

std::set<std::string> read_allowlist() {
    std::set<std::string> names;
    const char* raw = std::getenv("NOVA_ALLOWED_TOOLS");
    if (!raw) return names;
    std::string value(raw);
    std::size_t start = 0;
    while (start < value.size()) {
        const auto comma = value.find(',', start);
        const auto end = comma == std::string::npos ? value.size() : comma;
        if (end > start) names.insert(value.substr(start, end - start));
        if (comma == std::string::npos) break;
        start = comma + 1;
    }
    return names;
}

}  // namespace

int main(int argc, char** argv) {
    unsigned long port = 8765;
    bool once = false;
    for (int i = 1; i < argc; ++i) {
        const std::string arg(argv[i]);
        if (arg == "--once") {
            once = true;
        } else if (arg == "--port" && i + 1 < argc) {
            try {
                port = std::stoul(argv[++i]);
            } catch (...) {
                std::cerr << "Invalid port.\n";
                return 2;
            }
            if (port < 1024 || port > 65535) {
                std::cerr << "Port must be between 1024 and 65535.\n";
                return 2;
            }
        } else {
            std::cerr << "Usage: nova-core [--port 8765] [--once]\n";
            return 2;
        }
    }
    nova::AgentCore core(read_allowlist());
    std::cout << "NOVA core listening on 127.0.0.1:" << port << "\n";
    return nova::run_ipc_server(static_cast<std::uint16_t>(port), core, once);
}

