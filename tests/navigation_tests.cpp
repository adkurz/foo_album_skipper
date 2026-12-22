#include "../src/navigation.h"
#include "../src/playback_order.h"

#include <array>
#include <initializer_list>
#include <iostream>
#include <string_view>

namespace {

using namespace album_skipper;
using std::size_t;

// Keep missing fields (nullptr) distinct from fields containing an empty value.
struct track {
    const char* title;
    const char* album_artist = nullptr;
    const char* artist = nullptr;
    const char* disc = nullptr;

    size_t meta_find(std::string_view name) const {
        if (name == "ALBUM" && title) return 0;
        if (name == "ALBUM ARTIST" && album_artist) return 1;
        if (name == "ARTIST" && artist) return 2;
        if (name == "DISCNUMBER" && disc) return 3;
        return no_index;
    }

    size_t meta_enum_value_count(size_t) const { return 1; }
    const char* meta_enum_value(size_t field, size_t) const {
        return std::array{title, album_artist, artist, disc}.at(field);
    }
};

using playlist = std::vector<const track*>;

// Use README row numbers throughout the fixtures. Zero means no row.
struct state {
    size_t focus = 0;
    size_t playing = 0;
    bool paused = false;
    bool background = false;
    size_t background_focus = 0;
    size_t last_played = 0;
    bool removed = false;
    GUID order{};
};

struct action {
    std::string_view name;
    size_t list;
    size_t row;
    bool operator==(const action&) const = default;
};

struct player {
    const playlist& rows;
    state initial;
    std::vector<action> actions;

    bool is_playing() const { return initial.playing != 0; }
    bool is_paused() const { return initial.paused; }
    size_t get_active_playlist() const { return 0; }
    size_t get_playing_playlist() const { return initial.background ? 1 : 0; }
    bool get_playing_item_location(size_t* list, size_t* row) const {
        if (!initial.playing || initial.removed) return false;
        *list = get_playing_playlist();
        *row = initial.playing - 1;
        return true;
    }
    size_t playlist_get_focus_item(size_t list) const {
        const auto row = list == 0 ? initial.focus : initial.background_focus;
        return row ? row - 1 : no_index;
    }
    size_t playlist_get_item_count(size_t) const { return rows.size(); }
    void playlist_set_focus_item(size_t list, size_t row) {
        actions.push_back({"focus", list, row + 1});
    }
    void playlist_execute_default_action(size_t list, size_t row) {
        actions.push_back({"play", list, row + 1});
    }
};

int checks = 0;
int failures = 0;

void describe(const std::vector<action>& actions) {
    if (actions.empty()) std::cerr << " no actions";
    for (const auto& a : actions) {
        std::cerr << " " << a.name << " playlist " << a.list << " row " << a.row;
    }
}

void check(std::string_view name, const playlist& rows, state initial,
           direction skip, size_t destination, target unit = target::album) {
    player host{rows, initial, {}};
    const size_t expected_list = initial.background ? 1 : 0;
    bool wrong_playlist = false;
    std::optional<position> last_played;
    if (initial.last_played) {
        last_played = position{expected_list, initial.removed ? no_index : initial.last_played - 1};
    }
    const auto group_at = [&](size_t list, size_t row) -> std::optional<group> {
        if (list != expected_list) wrong_playlist = true;
        const auto item = rows.at(row);
        if (!item) return std::nullopt;
        return read_group(*item, unit);
    };
    navigate(skip, unit, host, host, last_played, allows_wrap(initial.order), group_at);

    std::vector<action> expected;
    if (destination) {
        expected.push_back({"focus", expected_list, destination});
        expected.push_back({"play", expected_list, destination});
    }
    ++checks;
    if (wrong_playlist || host.actions != expected) {
        ++failures;
        std::cerr << name << (skip == direction::previous ? " previous" : " next")
                  << " (focus " << initial.focus << ", playing " << initial.playing
                  << ", paused " << initial.paused << ", last played " << initial.last_played
                  << ", order " << (initial.order == repeat_track_id ? "repeat track" :
                                    initial.order == repeat_playlist_id ? "repeat playlist" : "other")
                  << ") expected";
        describe(expected);
        std::cerr << ", got";
        describe(host.actions);
        if (wrong_playlist) std::cerr << " (read from the wrong playlist)";
        std::cerr << '\n';
    }
}

void both(std::string_view name, const playlist& rows, state initial, size_t previous, size_t next,
          target unit = target::album) {
    check(name, rows, initial, direction::previous, previous, unit);
    check(name, rows, initial, direction::next, next, unit);
}

struct example {
    const track* item;
    size_t previous;
    size_t next;
};

void every_row(std::string_view name, std::initializer_list<example> examples, GUID order = {},
               target unit = target::album) {
    playlist rows;
    for (const auto& e : examples) rows.push_back(e.item);
    size_t row = 0;
    for (const auto& e : examples) {
        ++row;
        both(name, rows, {.focus = row, .order = order}, e.previous, e.next, unit);
        both(name, rows, {.playing = row, .order = order}, e.previous, e.next, unit);
        both(name, rows, {.last_played = row, .order = order}, e.previous, e.next, unit);
    }
}

constexpr track a1{"Album 1"}, a2{"Album 1"}, b1{"Album 2"}, b2{"Album 2"};
constexpr track c1{"Album 3"}, c2{"Album 3"};

void album_examples() {
    both("empty", {}, {}, 0, 0);
    both("empty with stale focus", {}, {.focus = 1}, 0, 0);
    every_row("README", {
        {&a1, 0, 3}, {&a2, 0, 3}, {&b1, 1, 5}, {&b2, 1, 5}, {&c1, 3, 0}, {&c2, 3, 0}
    });
    every_row("single album", {{&a1, 0, 0}, {&a2, 0, 0}});
    const track a3{"Album 1"}, a4{"Album 1"};
    every_row("repeated album", {
        {&a1, 0, 3}, {&a2, 0, 3}, {&b1, 1, 4}, {&a3, 3, 0}, {&a4, 3, 0}
    });
    every_row("repeated entries", {
        {&a1, 0, 3}, {&a2, 0, 3}, {&b1, 1, 4}, {&a1, 3, 0}, {&a2, 3, 0}
    });

    const track x{nullptr, "X", "One"}, y{"", "Y", "Two"}, z{nullptr, nullptr, "Three"};
    every_row("untitled group", {
        {&a1, 0, 3}, {&a2, 0, 3}, {&x, 1, 6}, {&y, 1, 6}, {&z, 1, 6}, {&b1, 3, 0}, {&b2, 3, 0}
    });
    every_row("all untitled", {{&x, 0, 0}, {&y, 0, 0}, {&z, 0, 0}});

    const track one{"Greatest Hits", "A", "X"}, two{"Greatest Hits", "A", "Y"};
    const track three{"Greatest Hits", "B", "Y"}, four{"Greatest Hits", nullptr, "B"};
    const track five{"Greatest Hits", "", "C"}, six{"Greatest Hits", nullptr, "C"};
    every_row("compilation, equal titles and artist fallback", {
        {&one, 0, 3}, {&two, 0, 3}, {&three, 1, 5}, {&four, 1, 5}, {&five, 3, 0}, {&six, 3, 0}
    });
    const track other{"Live", "A", "X"};
    every_row("different titles by one artist", {{&one, 0, 2}, {&other, 1, 0}});
}

void repeat_examples(GUID order) {
    both("repeat empty", {}, {.focus = 1, .order = order}, 0, 0);
    every_row("repeat README", {
        {&a1, 5, 3}, {&a2, 5, 3}, {&b1, 1, 5}, {&b2, 1, 5}, {&c1, 3, 1}, {&c2, 3, 1}
    }, order);
    every_row("repeat matching ends", {
        {&a1, 4, 3}, {&a2, 4, 3}, {&b1, 1, 4}, {&a1, 3, 1}, {&a2, 3, 1}
    }, order);
    every_row("repeat two tracks", {{&a1, 2, 2}, {&b1, 1, 1}}, order);
    every_row("repeat single track", {{&a1, 0, 0}}, order);
    every_row("repeat single album", {{&a1, 0, 0}, {&a2, 0, 0}}, order);
    const track x{nullptr, "X"}, y{"", "Y"}, z{nullptr, "Z"};
    every_row("repeat all untitled", {{&x, 0, 0}, {&y, 0, 0}, {&z, 0, 0}}, order);
    every_row("repeat untitled last group", {
        {&a1, 2, 2}, {&x, 1, 1}, {&y, 1, 1}, {&z, 1, 1}
    }, order);
    const playlist rows{&a1, &a2, &b1, &b2, &c1, &c2};
    for (size_t focus : {0, 2}) {
        both("repeat paused in background", rows, {
            .focus = focus, .playing = 1, .paused = true, .background = true,
            .background_focus = 4, .order = order
        }, 5, 3);
        both("repeat stopped in background", rows, {
            .focus = focus, .background = true, .background_focus = 4, .last_played = 6,
            .order = order
        }, 3, 1);
    }
    check("unreadable first row", {nullptr, &b1, &c1}, {.playing = 3, .order = order},
          direction::next, 0);
    check("unreadable last group", {&a1, nullptr, &c1}, {.playing = 1, .order = order},
          direction::previous, 0);
    check("failed forward search before wrapping", {&a1, &b1, nullptr}, {.playing = 2, .order = order},
          direction::next, 0);
    check("failed backward search before wrapping", {nullptr, &b1, &c1}, {.playing = 2, .order = order},
          direction::previous, 0);
}

void disc_examples() {
    constexpr auto local = target::disc_in_album;
    constexpr auto across = target::disc_across_albums;
    const track a{"Album 1", "Various", "X", "1"}, ax{"Album 1", "Various", "Y", "1"};
    const track aa{"Album 1", "Various", "Z", "2"};
    const track b{"Album 2", nullptr, "B", "1"}, bb{"Album 2", "", "B", "2"};
    const track bbb{"Album 2", "B", "Y", "3"}, other{"Album 2", "Other", "Y", "3"};
    const track d{"Album 4", nullptr, nullptr, "1"};
    every_row("disc within each album", {
        {&a, 0, 3}, {&ax, 0, 3}, {&aa, 1, 0}, {&aa, 1, 0},
        {&b, 0, 6}, {&bb, 5, 7}, {&bbb, 6, 0}, {&bbb, 6, 0},
        {&c1, 0, 0}, {&c2, 0, 0}, {&d, 0, 0}
    }, {}, local);
    every_row("disc across albums", {
        {&a, 0, 3}, {&ax, 0, 3}, {&aa, 1, 5}, {&aa, 1, 5},
        {&b, 3, 6}, {&bb, 5, 7}, {&bbb, 6, 9}, {&bbb, 6, 9},
        {&c1, 7, 11}, {&c2, 7, 11}, {&d, 9, 0}
    }, {}, across);
    every_row("album skips ignore disc numbers", {
        {&a, 0, 3}, {&aa, 0, 3}, {&b, 1, 6}, {&bb, 1, 6}, {&bbb, 1, 6}, {&c1, 3, 0}
    });
    every_row("same disc number, different album artist", {
        {&bbb, 0, 2}, {&other, 1, 0}
    }, {}, across);
    every_row("album artist boundary", {{&bb, 0, 0}, {&other, 0, 0}}, {}, local);
    every_row("playlist order and repeated discs", {
        {&bbb, 0, 2}, {&b, 1, 3}, {&bbb, 2, 0}
    }, {}, local);

    const track missing{"Album 2", "B"}, empty{"Album 2", "B", nullptr, ""};
    every_row("stop at unnumbered rows", {
        {&missing, 0, 0}, {&b, 0, 0}, {&empty, 0, 0}, {&b, 0, 5}, {&bb, 4, 0},
        {&missing, 0, 0}, {&bbb, 0, 0}
    }, {}, local);
    every_row("unnumbered rows count as disc one", {
        {&missing, 0, 5}, {&b, 0, 5}, {&empty, 0, 5}, {&b, 0, 5}, {&bb, 1, 0}
    }, {}, across);
    for (auto order : {repeat_playlist_id, repeat_track_id}) {
        every_row("repeat still stops at album and missing disc boundaries", {
            {&aa, 0, 0}, {&missing, 0, 0}, {&b, 0, 0}, {&empty, 0, 0},
            {&bb, 0, 6}, {&bbb, 5, 0}, {&bbb, 5, 0}, {&aa, 0, 0}
        }, order, local);
        every_row("repeat across matching ends", {
            {&a, 4, 2}, {&aa, 1, 3}, {&c1, 2, 4}, {&a, 3, 1}, {&ax, 3, 1}
        }, order, across);
        for (auto unit : {local, across}) {
            every_row("repeat single disc", {{&a, 0, 0}, {&ax, 0, 0}}, order, unit);
            every_row("repeat without numbers", {{&empty, 0, 0}, {&missing, 0, 0}}, order, unit);
            check("unreadable wrap", {&b, nullptr, &bb}, {.playing = 1, .order = order},
                  direction::previous, 0, unit);
        }
    }

    const playlist rows{&b, &b, &bb, &bb, &bbb};
    for (auto unit : {local, across}) {
        both("empty disc playlist", {}, {.focus = 1}, 0, 0, unit);
        both("no disc focus", rows, {}, 0, 0, unit);
        both("removed disc row", rows, {.focus = 3, .last_played = 4, .removed = true}, 0, 0, unit);
        both("unreadable disc", {nullptr, &bb, nullptr}, {.playing = 2, .paused = true}, 0, 0, unit);
        for (bool background : {false, true}) {
            for (size_t focus : {0, 5}) {
                for (bool paused : {false, true}) {
                    both("disc playback", rows, {
                        .focus = focus, .playing = 4, .paused = paused,
                        .background = background, .background_focus = 1
                    }, 1, 5, unit);
                }
                both("disc after stop", rows, {
                    .focus = focus, .background = background, .background_focus = 1, .last_played = 4
                }, 1, 5, unit);
            }
        }
    }
}

void playback_examples() {
    const playlist rows{&a1, &a2, &b1, &b2, &c1, &c2};
    both("stopped without focus", rows, {}, 0, 0);
    both("stopped with conflicting focus", rows, {.focus = 1, .last_played = 4}, 1, 5);
    both("stopped at first album", rows, {.focus = 4, .last_played = 1}, 0, 3);
    both("stopped at last album", rows, {.focus = 4, .last_played = 6}, 3, 0);
    for (size_t focus : {0, 2}) {
        both("stopped in background", rows, {
            .focus = focus, .background = true, .background_focus = 6, .last_played = 4
        }, 1, 5);
    }
    for (bool background : {false, true}) {
        both("removed playing row", rows, {
            .focus = 4, .playing = 1, .background = background, .last_played = 6, .removed = true
        }, 0, 0);
        both("removed last played row", rows, {
            .focus = 4, .background = background, .last_played = 1, .removed = true
        }, 0, 0);
    }
    for (bool paused : {false, true}) {
        both("playing row takes priority", rows, {
            .focus = 4, .playing = 1, .paused = paused, .last_played = 6
        }, 0, 3);
        both("focus in last album", rows, {.focus = 6, .playing = 4, .paused = paused}, 1, 5);
        both("playing without focus", rows, {.playing = 4, .paused = paused}, 1, 5);
        for (size_t focus : {0, 2}) {
            both("background playback", rows, {
                .focus = focus, .playing = 4, .paused = paused, .background = true, .background_focus = 6
            }, 1, 5);
        }
    }
}

void lookup_failures() {
    both("stale focus", {&a1, &b1}, {.focus = 3}, 0, 0);
    both("stale history", {&a1, &b1}, {.focus = 1, .last_played = 3}, 0, 0);
    for (size_t bad = 0; bad < 4; ++bad) {
        playlist rows{&a1, &a2, &a1, &b1};
        rows[bad] = nullptr;
        check("failed lookup", rows, {.playing = 1}, direction::next, 0);
        check("failed lookup", rows, {.playing = 4}, direction::previous, 0);
    }
}

} // namespace

int main() {
    album_examples();
    repeat_examples(repeat_playlist_id);
    repeat_examples(repeat_track_id);
    disc_examples();
    playback_examples();
    lookup_failures();
    std::cout << checks << " navigation checks, " << failures << " failures\n";
    return failures ? 1 : 0;
}
