#include <helpers/foobar2000+atl.h>
#include <iterator>
#include "navigation.h"

DECLARE_COMPONENT_VERSION("Album Skipper", "0.1.0",
    "Album Skipper (foo_album_skipper) is a foobar2000 component for Windows x64. "
    "Its two Playback menu commands let you move between albums, even while you browse another playlist.");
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

void skip_album(direction skip) {
    const auto playlists = playlist_manager::get();
    const auto playback = playback_control::get();
    album_skipper::skip_album(skip, *playlists, *playback,
        [&](t_size playlist, t_size row) -> std::optional<album> {
            metadb_handle_ptr track;
            if (!playlists->playlist_get_item_handle(track, playlist, row)) return std::nullopt;
            return album_skipper::read_album(track->get_info_ref()->info());
        });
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
