# Album Skipper for foobar2000

Album Skipper (`foo_album_skipper`) is a foobar2000 component for Windows. Its Playback menu commands let you move between albums and discs, even while you browse another playlist.

## Installation

One package supports foobar2000 for Windows on x86 (32-bit), x64 and ARM64EC. foobar2000 selects the matching DLL during installation. **The ARM64EC build has not yet been tested on an Arm device.**

1. Open the copy of foobar2000 where you want to use Album Skipper.
2. Go to **File → Preferences → Components** and choose **Install…**.
3. Select the downloaded package (for example, `foo_album_skipper-1.0.fb2k-component`) without unpacking it. If you built it yourself, the file is in `dist`.
4. Choose **OK** and confirm the restart. Open **Playback** and check that the four commands below are available.

## Playback menu

| Command | Destination |
| --- | --- |
| **Playback → Skip to previous album** | The first track of the preceding album in playlist order. |
| **Playback → Skip to next album** | The first track of the next album in playlist order. |
| **Playback → Skip to previous disc** | The first track of the preceding disc in playlist order. |
| **Playback → Skip to next disc** | The first track of the next disc in playlist order. |

All four commands start from the playing or paused track, even if you have focused a different row. After you stop playback, they start from the last track played in this foobar2000 session. Before you play anything, they use the focused row in the visible playlist.

When a command finds a destination, it focuses that row and starts playing it, even after Pause or Stop. The selection stays unchanged. If you are browsing another playlist, the jump happens in the background. The playlist you are browsing stays visible and keeps its focus and selection.

Album Skipper remembers the exact playlist entry, even if the same track appears more than once. If you reorder the playlist after stopping, the commands follow that entry to its new position. If you remove the entry or its playlist, the commands do nothing until you play another track.

The search finishes before focus or playback changes. You never hear intermediate tracks or see focus move through them. If there is no starting position or no suitable destination, nothing changes.

## Skipping between discs

By default, the disc commands stay within the current album. They use the `DISCNUMBER` tag to find the next or previous disc. If the current track has a missing or empty disc number, neither command does anything. The search stops at the first track without a disc number or at the album boundary, even in repeat mode.

To continue into other albums, go to **File → Preferences → Playback → Album Skipper**, select **Allow disc skips across albums** and choose **Apply**. Each new album starts a new group, even when its first disc has the same number as the preceding disc. Tracks without a disc number count as disc 1.

For example, suppose Album 1 has two discs, Album 2 has three, Album 3 has no disc numbers and Album 4 starts with disc 1. With the option enabled, **Skip to next disc** follows this sequence in playlist order.

Album 1 disc 1 → Album 1 disc 2 → Album 2 disc 1 → Album 2 disc 2 → Album 2 disc 3 → Album 3 → Album 4 disc 1

**Skip to previous disc** follows the same sequence in reverse. From any track on Album 3, it plays the first track of Album 2 disc 3. In **Repeat (playlist)** and **Repeat (track)**, the first and last discs in the playlist also connect when the option is enabled. A playlist with only one disc has no other disc to skip to.

## Skipping between albums

If you select **Repeat (playlist)** or **Repeat (track)** under **Playback → Order**, skipping forward from the last album takes you to the first track of the first album. Skipping backward from the first album takes you to the first track of the last album. The selected playback order stays in effect. In all other modes, the commands stop at the playlist boundaries.

The album commands ignore disc numbers and the disc preference. Playlists with only one album or no album information have no other album to skip to, even when repeat is enabled.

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

In either repeat mode, skipping forward from row 5 or 6 goes to row 1. Skipping backward from row 1 or 2 goes to row 5.

If row 4 has focus while row 1 is playing, **Skip to next album** focuses and plays row 3. The same applies if you pause or stop on row 1 before using the command.

Now suppose you stop playback on row 4 and switch to another playlist. **Skip to next album** focuses and plays row 5 in the original playlist. Going backward from row 4 instead focuses and plays row 1. In both cases, you can continue browsing where you left off.

An album can appear more than once. In the sequence `A1, A2, B1, A3, A4`, skipping forward from `B1` lands on `A3`. Skipping back from `A4` lands on `B1`. The two groups of A tracks remain separate.

## Tracks without an album title

Consecutive tracks with a missing or empty `ALBUM` tag count as one album, even if their artists differ. If every track lacks an album title, the playlist contains just one album group and neither album command does anything.

Suppose three tracks without an album title sit between Album 1 and Album 2. Skipping forward from Album 1 or backward from Album 2 lands on the first of those three tracks. From any of the three, skipping back goes to the first track of Album 1 and skipping forward goes to the first track of Album 2.

## Building from source

Use Windows PowerShell 5.1 or PowerShell 7 and Visual Studio 2026 with MSBuild and a Windows 11 SDK. Install the MSVC v145 build tools and C++ ATL for x86/x64 and ARM64/ARM64EC. You can build all three versions on an x64 PC. The project uses C++20.

Extract the [foobar2000 SDK](https://www.foobar2000.org/SDK) and WTL outside the repository. The build looks for the following directories by default. To use different locations, set the corresponding environment variables in your PowerShell session before running the script.

| Environment variable | Default directory | Expected contents |
| --- | --- | --- |
| `Foobar2000SDK` | `$HOME\Dev\fb2k\SDK` | The `foobar2000` and `pfc` directories |
| `WTLInclude` | `$HOME\Dev\fb2k\WTL\Include` | WTL headers including `atlapp.h` |

Run the following command from the repository root.

```powershell
.\build.ps1
```

The script finds MSBuild on your PATH or through Visual Studio Installer. It runs the navigation tests on x86 and x64, builds all three Release DLLs and checks their file and product versions. You can run the script without installing foobar2000.

Before publishing `dist/foo_album_skipper-<version>.fb2k-component`, the script checks that the package contains exactly the following files and compares each file's SHA-256 hash with its corresponding build.

| MSBuild platform | Path in the package |
| --- | --- |
| Win32 (x86) | `foo_album_skipper.dll` |
| x64 | `x64/foo_album_skipper.dll` |
| ARM64EC | `arm64ec/foo_album_skipper.dll` |

### Changing the version

Edit `ALBUM_SKIPPER_VERSION` in [src/version.h](src/version.h) and run `.\build.ps1`. Use `major.minor` (for example, `1.0`) or `major.minor.patch` (for example, `1.0.1`). Each number must be between 0 and 65535 without leading zeros.

The same version appears in foobar2000, the Windows file and product version strings, and the package name. Windows also stores a four-part numeric version, so `1.0` becomes `1.0.0.0`. Rebuilding replaces only the package for that version.

## License

Album Skipper is licensed under the [MIT License](LICENSE). Copyright © 2026 Adrian Kurz.

The foobar2000 SDK, pfc and Windows Template Library (WTL) retain their [own licenses](THIRD_PARTY_NOTICES.txt). The component DLL embeds both the MIT license and the third-party notices.
