# Album Skipper for foobar2000

Album Skipper (`foo_album_skipper`) is a foobar2000 component for Windows x64. Its two Playback menu commands let you move between albums, even while you browse another playlist.

## Installation

1. Open the Windows x64 copy of foobar2000 where you want to use Album Skipper.
2. Go to **File → Preferences → Components** and choose **Install…**.
3. Select `foo_album_skipper.fb2k-component` without unpacking it. If you built it yourself, the file is in `dist`.
4. Choose **OK** and confirm the restart. Open **Playback** and check that **Skip to previous album** and **Skip to next album** are available.

## Playback menu

| Command | Destination |
| --- | --- |
| **Playback → Skip to previous album** | The first track of the preceding album in playlist order. |
| **Playback → Skip to next album** | The first track after the current position that belongs to a different album. |

If you are browsing a different playlist from the one playing, both commands start from the playing or paused track. The destination gets focus in the background playlist. The playlist you are browsing stays visible and keeps its focus and selection. If you remove the playing track from the background playlist, neither command does anything while that track continues to play.

When the playing playlist is visible, both commands start from the focused row, even if a different track is playing. If no row has focus, they start from the playing or paused track. When playback is stopped, both commands require a focused row in the visible playlist.

When a command finds a destination, it moves focus there without changing which rows are selected. What happens to playback depends on its current state.

| Playback state | Result |
| --- | --- |
| Playing | Playback switches directly to the destination. |
| Paused | Only focus moves. The original track stays paused at the same position. |
| Stopped | Only focus moves. Playback stays stopped. |

The search finishes before focus or playback changes. You never hear intermediate tracks or see focus move through them. If there is no starting position or no suitable destination, nothing changes. This includes playlists with only one album or no album information. Neither command wraps around at the ends of the playlist.

## How playlist order determines the destination

Album Skipper compares the album title (`ALBUM`) and the album artist (`ALBUM ARTIST`). If the album artist is missing or empty, it uses the track artist (`ARTIST`) instead. Two albums called *Greatest Hits* by different artists count as separate albums. Tracks on a compilation stay together when they share the same album title and album artist, even if the track artists differ.

Each uninterrupted group of tracks from the same album counts as one album for navigation. The first track means the first row in that group, regardless of the track number in its tags.

| Playlist row | Album | Track number |
| --- | --- | --- |
| 1 | Album 1 | 1 |
| 2 | Album 1 | 2 |
| 3 | Album 2 | 1 |
| 4 | Album 2 | 2 |
| 5 | Album 3 | 1 |
| 6 | Album 3 | 2 |

Starting at **row 4**, **Skip to previous album** goes to **row 1**. The search passes the rest of Album 2, finds Album 1 at row 2 and continues back to its first row. **Skip to next album** goes to **row 5**.

If row 4 has focus while row 1 is playing, **Skip to next album** focuses and plays row 5. With playback stopped, the same command only focuses row 5.

Now suppose row 4 is playing and you switch to another playlist to browse it. **Skip to next album** focuses and plays row 5 in the background. Going backward from row 4 instead focuses and plays row 1. In both cases, you can continue browsing where you left off.

An album can appear more than once. In the sequence `A1, A2, B1, A3, A4`, skipping forward from `B1` lands on `A3`. Skipping back from `A4` lands on `B1`. The two groups of A tracks remain separate.

## Tracks without an album title

Consecutive tracks with a missing or empty `ALBUM` tag count as one album, even if their artists differ. If every track lacks an album title, the playlist contains just one group and neither command does anything.

Suppose three tracks without an album title sit between Album 1 and Album 2. Skipping forward from Album 1 or backward from Album 2 lands on the first of those three tracks. From any of the three, skipping back goes to the first track of Album 1 and skipping forward goes to the first track of Album 2.

## Building from source

Use Windows PowerShell 5.1 or PowerShell 7 and Visual Studio 2026 with MSBuild, the MSVC v145 x64 C++ toolset, ATL and a Windows SDK. The project uses C++20.

Extract the [foobar2000 SDK](https://www.foobar2000.org/SDK) and WTL outside the repository. The build looks for the following directories by default. To use different locations, set the corresponding environment variables in your PowerShell session before running the script.

| Environment variable | Default directory | Expected contents |
| --- | --- | --- |
| `Foobar2000SDK` | `$HOME\Dev\fb2k\SDK` | The `foobar2000` and `pfc` directories |
| `WTLInclude` | `$HOME\Dev\fb2k\WTL\Include` | WTL headers including `atlapp.h` |

Run the following command from the repository root.

```powershell
.\build.ps1
```

The script finds MSBuild on your PATH or through Visual Studio Installer. It runs the navigation tests, builds the x64 Release component and creates `dist/foo_album_skipper.fb2k-component`. It checks that the package contains only `x64/foo_album_skipper.dll` and that the DLL matches the Release build. You can build and run these tests without installing foobar2000.

## License

Album Skipper is licensed under the [MIT License](LICENSE). Copyright © 2026 Adrian Kurz.

The foobar2000 SDK, pfc and Windows Template Library (WTL) retain their [own licenses](THIRD_PARTY_NOTICES.txt). The component DLL embeds both the MIT license and the third-party notices.
