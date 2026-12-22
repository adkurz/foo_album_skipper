#pragma once

#include <guiddef.h>

namespace album_skipper {

// Built-in playback orders are identified by GUID regardless of language or menu position.
inline constexpr GUID repeat_playlist_id =
    {0x681cc6ea, 0x60ae, 0x4bf9, {0x91, 0x3b, 0xbb, 0x5f, 0x4e, 0x86, 0x4f, 0x2a}};
inline constexpr GUID repeat_track_id =
    {0x4bf4b280, 0x0bb4, 0x4dd0, {0x8e, 0x84, 0x37, 0xc3, 0x20, 0x9c, 0x3d, 0xa2}};

inline bool allows_wrap(const GUID& order) {
    return order == repeat_playlist_id || order == repeat_track_id;
}

} // namespace album_skipper
