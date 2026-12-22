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
    direction skip, std::size_t start, std::size_t count, bool repeat_playlist, const auto& album_at) {
    if (start >= count) return std::nullopt;
    const auto current = album_at(start);
    if (!current) return std::nullopt;

    if (skip == direction::next) {
        for (auto row = start + 1; row < count; ++row) {
            const auto candidate = album_at(row);
            if (!candidate) return std::nullopt;
            if (*candidate != *current) return row;
        }
        // The first and last groups can share an album. Only wrap if there is another group.
        if (repeat_playlist) {
            for (std::size_t row = 0; row < start; ++row) {
                const auto candidate = album_at(row);
                if (!candidate) return std::nullopt;
                if (*candidate != *current) return 0;
            }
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

    // Rows through start all belong to the first group. Search only the unread suffix.
    if (repeat_playlist && start + 1 < count) {
        const auto last = album_at(count - 1);
        if (!last) return std::nullopt;
        for (auto row = count - 1; row > start + 1; --row) {
            const auto candidate = album_at(row - 1);
            if (!candidate) return std::nullopt;
            if (*candidate != *last) return row;
        }
        if (*last != *current) return start + 1;
    }
    return std::nullopt;
}

struct position {
    std::size_t playlist = no_index;
    std::size_t row = no_index;
};

inline void skip_album(direction skip, auto& playlists, auto& playback,
                       std::optional<position> last_played, bool repeat_playlist, const auto& album_at) {
    position start;
    if (!playlists.get_playing_item_location(&start.playlist, &start.row)) {
        if (playback.is_playing()) return;
        // Only use focus before the first track. A removed row must not redirect a skip.
        if (last_played) {
            start = *last_played;
        } else {
            start.playlist = playlists.get_active_playlist();
            if (start.playlist == no_index) return;
            start.row = playlists.playlist_get_focus_item(start.playlist);
        }
    }
    if (start.playlist == no_index || start.row == no_index) return;

    const auto count = playlists.playlist_get_item_count(start.playlist);
    const auto destination = find_destination(skip, start.row, count, repeat_playlist,
        [&](std::size_t row) { return album_at(start.playlist, row); });
    if (!destination) return;

    playlists.playlist_set_focus_item(start.playlist, *destination);
    playlists.playlist_execute_default_action(start.playlist, *destination);
}

} // namespace album_skipper
