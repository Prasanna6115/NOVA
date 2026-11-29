#include "nova/memory.hpp"

#include <cstddef>
#include <utility>

namespace nova {

void InMemoryStore::put(std::string key, std::string value) {
    entries_.push_back({std::move(key), std::move(value)});
}

std::vector<MemoryEntry> InMemoryStore::recent(std::size_t limit) const {
    const auto start = entries_.size() > limit ? entries_.size() - limit : 0;
    return {entries_.begin() + static_cast<std::ptrdiff_t>(start), entries_.end()};
}

}  // namespace nova

