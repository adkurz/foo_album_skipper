# Album Skipper implementation plan

The goal is an installable `dist/foo_album_skipper.fb2k-component` for foobar2000 on Windows x64. The [README](README.md) defines the expected behavior and examples. Follow [AGENTS.md](AGENTS.md) for development and verification.

Work through the four steps in order. Check off each step once verified and record any outstanding issues here before handing off.

## 1. Set up the component

- [x] Create a C++20 x64 project for MSBuild with the foobar2000 SDK, ATL and an explicit WTL include path. Keep local paths, dependencies and build outputs out of version control.
- [x] Use the SDK's `foobar2000/foo_sample/mainmenu.cpp` as a reference. Register **Skip to previous album** and **Skip to next album** directly under **Playback**, each with its own stable GUID.
- [x] Build `foo_album_skipper.dll` and confirm that both commands appear in an isolated portable foobar2000 installation.

Both x64 Debug and Release builds passed. Portable foobar2000 2.26.4 x64 loaded the Release DLL. An in-player check of the standard Playback menu confirmed that each command appeared once as a direct menu item.

## 2. Implement album navigation

- [x] Navigate from the playing or paused row when its playlist is in the background. Keep that playlist in the background. Otherwise, start at the active playlist's focused row and fall back to its playing row. Use row positions so duplicate entries remain distinct.
- [x] Group consecutive tracks by `ALBUM` and `ALBUM ARTIST`, falling back to `ARTIST` when the album artist is missing or empty. Treat consecutive missing or empty album titles as one group regardless of artist.
- [x] Resolve the destination before changing player state. Move forward to the next group or backward to the first row of the preceding group. Never wrap around. Leave focus and playback untouched if the start or destination is unavailable.
- [x] Focus only the destination, keeping focus separate from selection. Start that row only when playback is running and unpaused.

Both x64 builds passed. A temporary probe in portable foobar2000 2.26.4 x64 verified both enabled commands with the Release DLL, including the README examples, focus and selection, and playing, paused and stopped states. A separate local check covered all sequences of up to nine rows drawn from two albums and untitled tracks, as well as simulated lookup failures. The repeatable test suite remains part of step 3.

## 3. Verify behavior

- [x] Automate the README examples in both directions. Cover playlist boundaries, empty and single-group playlists, repeated groups and entries, artist fallback, compilations and equal titles by different album artists. Include the three-track group without album titles and a playlist with no album titles at all.
- [x] Check focus and playback independently, including missing focus, a different playing row and playback in another playlist. Verify that only the final destination receives actions and failed searches produce none.
- [x] Exercise both commands in portable foobar2000 while playing, paused and stopped. Confirm that a paused track stays at the same playback position. Fix failures and repeat the affected checks.

Run the [navigation tests](tests/navigation_tests.cpp) from the repository root in a Visual Studio 2026 Developer PowerShell with the v145 C++ toolset. The test project uses the component's navigation code with simulated player services and requires no foobar2000 installation or SDK.

```powershell
msbuild .\tests\navigation_tests.vcxproj /t:Test /p:Configuration=Release /p:Platform=x64
```

All 182 automated checks passed. They compare the full sequence of focus and playback calls with the expected actions for each command, including cases where a row cannot be read.

Both x64 component builds passed. A separate local probe in portable foobar2000 2.26.4 x64 passed 671 checks with the Release DLL. The background tests covered both directions, conflicting focus, an empty visible playlist, repeated entries, a removed playing row and paused playback. The visible playlist kept its focus and selection without any playlist activation during a skip. Paused playback stayed on the same track at the same position.

## 4. Package and validate the release

- [x] Automate the x64 Release build and packaging in `build.ps1`. Verify that the resulting `dist/foo_album_skipper.fb2k-component` contains the intended release DLL in the layout required by foobar2000.
- [ ] Install the packaged file through **Preferences → Components → Install** in a clean portable x64 foobar2000 installation. Restart the player, verify that the component loads and run both commands against the README example. From row 4, expect row 1 going backward and row 5 going forward.
- [x] Update the README with build and installation instructions. Report the package path, automated test results, component build result, in-player checks and any remaining gaps.

The [build script](build.ps1) passed under Windows PowerShell 5.1 and PowerShell 7, including all 182 navigation checks. A clean x64 Release build also passed with a separate SDK tree and no local `Directory.Build.targets`. The only entry in `dist/foo_album_skipper.fb2k-component` is `x64/foo_album_skipper.dll`. Its SHA-256 hash matched the Release DLL.

A temporary test component used portable foobar2000 2.26.4 x64's ZIP reader to extract the package and copied the x64 DLL into the fresh portable profile. After restart, both commands were enabled directly under Playback and all 671 in-player checks passed, including row 4 to row 1 and row 4 to row 5.

The installation dialog remains unverified. Desktop automation assigned the same application identifier to the portable and regular players and could not bind to the portable window. The probe selected the x64 payload itself, so the player's choice of payload during installation still needs confirmation.

The release is ready when the packaged component installs, loads after restart and passes the navigation checks. Leave the user's regular installation and profile untouched.
