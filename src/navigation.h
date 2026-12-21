#pragma once

#include <cstddef>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace album_skipper {

enum class direction { previous, next };

struct album {
    std::vector<std::string> title;
    std::vector<std::string> artist;

    bool operator==(const album&) const = default;
};

// An empty album represents an untitled track. A failed row lookup returns nullopt.
inline std::optional<std::size_t> find_destination(
    direction skip, std::size_t start, std::size_t count, const auto& album_at) {
    if (start >= count) return std::nullopt;
    const auto current = album_at(start);
    if (!current) return std::nullopt;

    if (skip == direction::next) {
        for (auto row = start + 1; row < count; ++row) {
            const auto candidate = album_at(row);
            if (!candidate) return std::nullopt;
            if (*candidate != *current) return row;
        }
        return std::nullopt;
    }

    // The first change identifies the previous group, the second its start.
    std::optional<album> previous;
    for (auto row = start; row > 0; --row) {
        auto candidate = album_at(row - 1);
        if (!candidate) return std::nullopt;
        if (!previous) {
            if (*candidate != *current) previous = std::move(candidate);
        } else if (*candidate != *previous) {
            return row;
        }
    }
    if (previous) return 0;
    return std::nullopt;
}

} // namespace album_skipper
