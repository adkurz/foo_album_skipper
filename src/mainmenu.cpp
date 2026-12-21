#include <helpers/foobar2000+atl.h>
#include <iterator>
#include "navigation.h"

DECLARE_COMPONENT_VERSION("Album Skipper", "0.1.0", "Album navigation in playlist order.");
VALIDATE_COMPONENT_FILENAME("foo_album_skipper.dll");

namespace {

using album_skipper::album;
using album_skipper::direction;

struct album_command {
    GUID id;
    direction skip;
    const char* name;
    const char* description;
};

constexpr album_command commands[] = {
    {
        {0xfa11b3ad, 0xdc03, 0x4737, {0xae, 0xf5, 0xd2, 0x4d, 0xc0, 0x85, 0x9f, 0xf0}},
        direction::previous,
        "Skip to previous album",
        "Go to the first track of the previous album in playlist order."
    },
    {
        {0xa2b21b3c, 0x98b6, 0x48ac, {0x8b, 0x10, 0x6f, 0xf8, 0xb8, 0x72, 0x09, 0x7b}},
        direction::next,
        "Skip to next album",
        "Go to the first track of the next album in playlist order."
    },
};

std::vector<std::string> tag_values(const file_info& info, const char* name) {
    std::vector<std::string> values;
    const auto field = info.meta_find(name);
    if (field == pfc_infinite) return values;
    const auto count = info.meta_enum_value_count(field);
    for (t_size i = 0; i < count; ++i) {
        const auto value = info.meta_enum_value(field, i);
        if (*value) values.emplace_back(value);
    }
    return values;
}

album read_album(const file_info& info) {
    album result;
    result.title = tag_values(info, "ALBUM");
    if (result.title.empty()) return result;
    result.artist = tag_values(info, "ALBUM ARTIST");
    if (result.artist.empty()) result.artist = tag_values(info, "ARTIST");
    return result;
}

void skip_album(direction skip) {
    const auto playlists = playlist_manager::get();
    const auto playback = playback_control::get();
    const auto active = playlists->get_active_playlist();
    t_size playlist, start;
    if (!playlists->get_playing_item_location(&playlist, &start)) {
        if (active == pfc_infinite) return;
        // A removed playing row must not redirect a background skip to the visible list.
        if (playback->is_playing() && playlists->get_playing_playlist() != active) return;
        playlist = active;
        start = pfc_infinite;
    }
    if (playlist == active) {
        const auto focus = playlists->playlist_get_focus_item(active);
        if (focus != pfc_infinite) start = focus;
    }
    if (start == pfc_infinite) return;

    const auto count = playlists->playlist_get_item_count(playlist);
    const auto destination = album_skipper::find_destination(skip, start, count,
        [&](t_size row) -> std::optional<album> {
            metadb_handle_ptr track;
            if (!playlists->playlist_get_item_handle(track, playlist, row)) return std::nullopt;
            return read_album(track->get_info_ref()->info());
        });
    if (!destination) return;

    playlists->playlist_set_focus_item(playlist, *destination);
    if (playback->is_playing() && !playback->is_paused()) {
        playlists->playlist_execute_default_action(playlist, *destination);
    }
}

class album_menu : public mainmenu_commands {
public:
    t_uint32 get_command_count() override {
        return std::size(commands);
    }

    GUID get_command(t_uint32 index) override {
        return commands[index].id;
    }

    void get_name(t_uint32 index, pfc::string_base& out) override {
        out = commands[index].name;
    }

    bool get_description(t_uint32 index, pfc::string_base& out) override {
        out = commands[index].description;
        return true;
    }

    GUID get_parent() override {
        return mainmenu_groups::playback;
    }

    void execute(t_uint32 index, ctx_t) override {
        skip_album(commands[index].skip);
    }
};

mainmenu_commands_factory_t<album_menu> album_menu_factory;

} // namespace
