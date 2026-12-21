#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace album_skipper {

enum class direction { previous, next };

inline constexpr std::size_t no_index = SIZE_MAX;

struct album {
    std::vector<std::string> title;
    std::vector<std::string> artist;

    bool operator==(const album&) const = default;
};

inline std::vector<std::string> tag_values(const auto& info, const char* name) {
    std::vector<std::string> values;
    const auto field = info.meta_find(name);
    if (field == no_index) return values;
    const auto count = info.meta_enum_value_count(field);
    for (std::size_t i = 0; i < count; ++i) {
        const auto value = info.meta_enum_value(field, i);
        if (*value) values.emplace_back(value);
    }
    return values;
}

inline album read_album(const auto& info) {
    album result;
    result.title = tag_values(info, "ALBUM");
    if (result.title.empty()) return result;
    result.artist = tag_values(info, "ALBUM ARTIST");
    if (result.artist.empty()) result.artist = tag_values(info, "ARTIST");
    return result;
}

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

inline void skip_album(direction skip, auto& playlists, auto& playback, const auto& album_at) {
    const auto active = playlists.get_active_playlist();
    std::size_t playlist, start;
    if (!playlists.get_playing_item_location(&playlist, &start)) {
        if (active == no_index) return;
        // A removed playing row must not redirect a background skip to the visible list.
        if (playback.is_playing() && playlists.get_playing_playlist() != active) return;
        playlist = active;
        start = no_index;
    }
    if (playlist == active) {
        const auto focus = playlists.playlist_get_focus_item(active);
        if (focus != no_index) start = focus;
    }
    if (start == no_index) return;

    const auto count = playlists.playlist_get_item_count(playlist);
    const auto destination = find_destination(skip, start, count,
        [&](std::size_t row) { return album_at(playlist, row); });
    if (!destination) return;

    playlists.playlist_set_focus_item(playlist, *destination);
    if (playback.is_playing() && !playback.is_paused()) {
        playlists.playlist_execute_default_action(playlist, *destination);
    }
}

} // namespace album_skipper
