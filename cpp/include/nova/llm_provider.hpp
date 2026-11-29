#pragma once

#include <string>

namespace nova {

struct ChatReply {
    bool available = false;
    std::string text;
    std::string error;
};

// Implementations may connect to a local model server or a cloud API. Network
// transport, credentials, retries, and provider-specific parsing belong in an
// adapter; the core never receives or stores API secrets.
class ILlmProvider {
public:
    virtual ~ILlmProvider() = default;
    virtual ChatReply complete(const std::string& user_text) = 0;
};

class DisabledLlmProvider final : public ILlmProvider {
public:
    ChatReply complete(const std::string& user_text) override;
};

}  // namespace nova

