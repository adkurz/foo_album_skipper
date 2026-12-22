#include <helpers/foobar2000+atl.h>
#include <helpers/atl-misc.h>
#include <SDK/cfg_var.h>
#include <SDK/coreDarkMode.h>
#include "preferences.h"
#include "resource.h"

namespace {

constexpr GUID across_albums_id =
    {0xb1e5bfdf, 0x1d10, 0x4c0b, {0xb0, 0x84, 0xb2, 0x40, 0x70, 0x05, 0xaa, 0xcc}};
cfg_bool across_albums(across_albums_id, false);

class preferences_dialog : public CDialogImpl<preferences_dialog>, public preferences_page_instance {
public:
    enum { IDD = IDD_ALBUM_SKIPPER };

    explicit preferences_dialog(preferences_page_callback::ptr callback) : callback(callback) {}

    BEGIN_MSG_MAP_EX(preferences_dialog)
        MSG_WM_INITDIALOG(on_init)
        COMMAND_HANDLER_EX(IDC_ACROSS_ALBUMS, BN_CLICKED, on_click)
    END_MSG_MAP()

    t_uint32 get_state() override {
        t_uint32 state = preferences_state::resettable | preferences_state::dark_mode_supported;
        if (checked() != across_albums.get()) state |= preferences_state::changed;
        return state;
    }

    void apply() override {
        across_albums = checked();
        callback->on_state_changed();
    }

    void reset() override {
        CheckDlgButton(IDC_ACROSS_ALBUMS, BST_UNCHECKED);
        callback->on_state_changed();
    }

private:
    BOOL on_init(CWindow, LPARAM) {
        dark_mode.AddDialogWithControls(*this);
        CheckDlgButton(IDC_ACROSS_ALBUMS, across_albums.get() ? BST_CHECKED : BST_UNCHECKED);
        return TRUE;
    }

    void on_click(UINT, int, CWindow) { callback->on_state_changed(); }

    bool checked() const { return IsDlgButtonChecked(IDC_ACROSS_ALBUMS) == BST_CHECKED; }

    const preferences_page_callback::ptr callback;
    fb2k::CCoreDarkModeHooks dark_mode;
};

class album_preferences : public preferences_page_impl<preferences_dialog> {
public:
    const char* get_name() override { return "Album Skipper"; }
    GUID get_parent_guid() override { return guid_playback; }
    GUID get_guid() override {
        return {0xa2996881, 0x6dc2, 0x4ef2, {0xba, 0xc7, 0x83, 0x94, 0x06, 0x67, 0xae, 0x7e}};
    }
};

preferences_page_factory_t<album_preferences> preferences_factory;

} // namespace

bool album_skipper::skip_discs_across_albums() {
    return across_albums.get();
}
