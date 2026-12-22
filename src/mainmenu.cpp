#include <helpers/foobar2000+atl.h>
#include <helpers/playlist_position_reference_tracker.h>
#include <iterator>
#include "navigation.h"

DECLARE_COMPONENT_VERSION("Album Skipper", "0.1.0",
    "Album Skipper (foo_album_skipper) is a foobar2000 component for Windows x64. "
    "Its two Playback menu commands let you move between albums, even while you browse another playlist.");
VALIDATE_COMPONENT_FILENAME("foo_album_skipper.dll");

namespace {

using album_skipper::album;
using album_skipper::direction;
using album_skipper::position;

// foobar2000 stops reporting the playing row after Stop. The SDK tracker follows
// that exact occurrence through playlist edits, even when a file appears twice.
class playback_history : public playlist_position_reference_tracker, public play_callback_impl_base {
public:
    playback_history() : play_callback_impl_base(0) {
        play_callback_manager::get()->register_callback(this, flag_on_playback_new_track, true);
    }

    void on_playback_new_track(metadb_handle_ptr) noexcept override {
        has_played = true;
        m_playlist = m_item = pfc_infinite;
        remember_playing_row();
    }

    // The new-track callback can run before the playlist gets its playing marker.
    // Clearing that marker on Stop must leave the last valid position intact.
    void on_items_modified_fromplayback(t_size, const bit_array&, play_control::t_display_level) noexcept override {
        remember_playing_row();
    }

    void on_items_replaced(t_size playlist, const bit_array& mask,
                           const pfc::list_base_const_t<t_on_items_replaced_entry>&) noexcept override {
        if (playlist == m_playlist && m_item != pfc_infinite && mask[m_item]) {
            m_item = pfc_infinite;
        }
    }

    std::optional<position> last_played() const {
        if (!has_played) return std::nullopt;
        return position{m_playlist, m_item};
    }

private:
    void remember_playing_row() {
        t_size playlist, row;
        if (playlist_manager::get()->get_playing_item_location(&playlist, &row)) {
            m_playlist = playlist;
            m_item = row;
        }
    }

    bool has_played = false;
};

std::optional<playback_history> history;
FB2K_RUN_ON_INIT_QUIT([] { history.emplace(); }, [] { history.reset(); });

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

// Built-in "Repeat (playlist)" playback order, independent of menu language and order.
constexpr GUID repeat_playlist_id =
    {0x681cc6ea, 0x60ae, 0x4bf9, {0x91, 0x3b, 0xbb, 0x5f, 0x4e, 0x86, 0x4f, 0x2a}};

void skip_album(direction skip) {
    const auto playlists = playlist_manager::get();
    const auto playback = playback_control::get();
    const auto order = playlists->playback_order_get_active();
    const bool repeat_playlist = order < playlists->playback_order_get_count()
        && playlists->playback_order_get_guid(order) == repeat_playlist_id;
    album_skipper::skip_album(skip, *playlists, *playback,
        history ? history->last_played() : std::nullopt, repeat_playlist,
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
