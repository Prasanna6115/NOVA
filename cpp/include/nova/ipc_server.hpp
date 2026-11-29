#pragma once

#include "nova/agent_core.hpp"

#include <cstdint>

namespace nova {

// Serves one JSON message per line over TCP, bound only to IPv4 loopback.
int run_ipc_server(std::uint16_t port, AgentCore& core, bool once);

}  // namespace nova

