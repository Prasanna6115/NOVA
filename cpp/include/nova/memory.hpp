#pragma once

#include <cstddef>
#include <string>
#include <vector>

namespace nova {

struct MemoryEntry {
    std::string key;
    std::string value;
};

class IMemoryStore {
public:
    virtual ~IMemoryStore() = default;
    virtual void put(std::string key, std::string value) = 0;
    virtual std::vector<MemoryEntry> recent(std::size_t limit) const = 0;
};

// In-memory only. Nothing is written to disk by the initial milestone.
class InMemoryStore final : public IMemoryStore {
public:
    void put(std::string key, std::string value) override;
    std::vector<MemoryEntry> recent(std::size_t limit) const override;

private:
    std::vector<MemoryEntry> entries_;
};

}  // namespace nova

