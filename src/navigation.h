#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace album_skipper {

enum class direction { previous, next };
enum class target { album, disc_in_album, disc_across_albums };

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

struct group {
    album release;
    std::vector<std::string> disc;

    bool operator==(const group&) const = default;
};

inline group read_group(const auto& info, target unit) {
    group result{read_album(info), {}};
    if (unit != target::album) {
        result.disc = tag_values(info, "DISCNUMBER");
        if (unit == target::disc_across_albums && result.disc.empty()) {
            result.disc.emplace_back("1");
        }
    }
    return result;
}

// An empty album represents an untitled track. A failed row lookup returns nullopt.
inline std::optional<std::size_t> find_destination(
    direction skip, target unit, std::size_t start, std::size_t count, bool wrap, const auto& group_at) {
    if (start >= count) return std::nullopt;
    const auto current = group_at(start);
    if (!current) return std::nullopt;
    const bool local = unit == target::disc_in_album;
    if (local && current->disc.empty()) return std::nullopt;
    const auto outside_album = [&](const group& candidate) {
        return local && (candidate.disc.empty() || candidate.release != current->release);
    };

    if (skip == direction::next) {
        for (auto row = start + 1; row < count; ++row) {
            const auto candidate = group_at(row);
            if (!candidate || outside_album(*candidate)) return std::nullopt;
            if (*candidate != *current) return row;
        }
        if (local || !wrap) return std::nullopt;
        // Matching groups at opposite ends remain separate.
        for (std::size_t row = 0; row < start; ++row) {
            const auto candidate = group_at(row);
            if (!candidate) return std::nullopt;
            if (*candidate != *current) return 0;
        }
        return std::nullopt;
    }

    // The first change identifies the previous group, the second its start.
    std::optional<group> previous;
    for (auto row = start; row > 0; --row) {
        auto candidate = group_at(row - 1);
        if (!candidate) return std::nullopt;
        if (!previous) {
            if (outside_album(*candidate)) return std::nullopt;
            if (*candidate != *current) previous = std::move(candidate);
        } else if (*candidate != *previous) {
            return row;
        }
    }
    if (previous) return 0;
    if (local || !wrap) return std::nullopt;

    // Rows through start all belong to the first group. Search only the unread suffix.
    if (start + 1 < count) {
        const auto last = group_at(count - 1);
        if (!last) return std::nullopt;
        for (auto row = count - 1; row > start + 1; --row) {
            const auto candidate = group_at(row - 1);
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

inline void navigate(direction skip, target unit, auto& playlists, auto& playback,
                     std::optional<position> last_played, bool wrap, const auto& group_at) {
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
    const auto destination = find_destination(skip, unit, start.row, count, wrap,
        [&](std::size_t row) { return group_at(start.playlist, row); });
    if (!destination) return;

    playlists.playlist_set_focus_item(start.playlist, *destination);
    playlists.playlist_execute_default_action(start.playlist, *destination);
}

} // namespace album_skipper
