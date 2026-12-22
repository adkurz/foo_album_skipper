#include <helpers/foobar2000+atl.h>
#include <helpers/playlist_position_reference_tracker.h>
#include <iterator>
#include "navigation.h"
#include "playback_order.h"
#include "preferences.h"
#include "version.h"

DECLARE_COMPONENT_VERSION("Album Skipper", ALBUM_SKIPPER_VERSION,
    "Album Skipper (foo_album_skipper) is a foobar2000 component for Windows x64. "
    "Its Playback menu commands let you move between albums and discs, even while you browse another playlist.");
VALIDATE_COMPONENT_FILENAME("foo_album_skipper.dll");

namespace {

using album_skipper::direction;
using album_skipper::position;
using album_skipper::target;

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

struct skip_command {
    GUID id;
    direction skip;
    target unit;
    const char* name;
    const char* description;
};

constexpr skip_command commands[] = {
    {
        {0xfa11b3ad, 0xdc03, 0x4737, {0xae, 0xf5, 0xd2, 0x4d, 0xc0, 0x85, 0x9f, 0xf0}},
        direction::previous, target::album,
        "Skip to previous album",
        "Go to the first track of the previous album in playlist order."
    },
    {
        {0xa2b21b3c, 0x98b6, 0x48ac, {0x8b, 0x10, 0x6f, 0xf8, 0xb8, 0x72, 0x09, 0x7b}},
        direction::next, target::album,
        "Skip to next album",
        "Go to the first track of the next album in playlist order."
    },
    {
        {0x07954f52, 0x5bc5, 0x4738, {0x8e, 0xbe, 0x7c, 0x88, 0x71, 0x7f, 0xad, 0x08}},
        direction::previous, target::disc_in_album,
        "Skip to previous disc",
        "Go to the first track of the previous disc in playlist order."
    },
    {
        {0x96941309, 0xb3e5, 0x44ab, {0x99, 0x35, 0x27, 0x1e, 0x03, 0xd0, 0x8e, 0x66}},
        direction::next, target::disc_in_album,
        "Skip to next disc",
        "Go to the first track of the next disc in playlist order."
    },
};

void run_command(const skip_command& command) {
    auto unit = command.unit;
    if (unit == target::disc_in_album && album_skipper::skip_discs_across_albums()) {
        unit = target::disc_across_albums;
    }
    const auto playlists = playlist_manager::get();
    const auto playback = playback_control::get();
    const auto order = playlists->playback_order_get_active();
    const bool wrap = order < playlists->playback_order_get_count()
        && album_skipper::allows_wrap(playlists->playback_order_get_guid(order));
    album_skipper::navigate(command.skip, unit, *playlists, *playback,
        history ? history->last_played() : std::nullopt, wrap,
        [&](t_size playlist, t_size row) -> std::optional<album_skipper::group> {
            metadb_handle_ptr track;
            if (!playlists->playlist_get_item_handle(track, playlist, row)) return std::nullopt;
            return album_skipper::read_group(track->get_info_ref()->info(), unit);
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
        run_command(commands[index]);
    }
};

mainmenu_commands_factory_t<album_menu> album_menu_factory;

} // namespace
