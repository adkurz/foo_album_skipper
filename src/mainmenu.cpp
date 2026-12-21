#include <helpers/foobar2000+atl.h>
#include <iterator>

DECLARE_COMPONENT_VERSION("Album Skipper", "0.1.0", "Album navigation for the active playlist.");
VALIDATE_COMPONENT_FILENAME("foo_album_skipper.dll");

namespace {

struct album_command {
    GUID id;
    const char* name;
    const char* description;
};

constexpr album_command commands[] = {
    {
        {0xfa11b3ad, 0xdc03, 0x4737, {0xae, 0xf5, 0xd2, 0x4d, 0xc0, 0x85, 0x9f, 0xf0}},
        "Skip to previous album",
        "Go to the first track of the previous album in the active playlist."
    },
    {
        {0xa2b21b3c, 0x98b6, 0x48ac, {0x8b, 0x10, 0x6f, 0xf8, 0xb8, 0x72, 0x09, 0x7b}},
        "Skip to next album",
        "Go to the first track of the next album in the active playlist."
    },
};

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

    // Keep the commands visible but disabled until album navigation is implemented.
    bool get_display(t_uint32 index, pfc::string_base& text, t_uint32& flags) override {
        get_name(index, text);
        flags = flag_disabled;
        return true;
    }

    void execute(t_uint32, ctx_t) override {}
};

mainmenu_commands_factory_t<album_menu> album_menu_factory;

} // namespace
