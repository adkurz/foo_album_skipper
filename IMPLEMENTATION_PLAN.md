# Album Skipper implementation plan

The [README](README.md) describes the four current Playback commands, navigation rules and build process. The build produces one package for x86, x64 and ARM64EC at `dist/foo_album_skipper-<version>.fb2k-component`. The version comes from [src/version.h](src/version.h).

## Open checks

- [ ] On Windows on Arm, install the package in portable foobar2000 for Arm, confirm that it selects the ARM64EC DLL and test the four commands and the disc preference after restart.

## Implementation history

Each step records the behavior and test results at that stage. Steps 5 and 6 changed playback and repeat behavior. Step 7 added disc navigation. Steps 8 through 10 added ARM64EC and x86 to the original x64 package and included the version in its filename.

### 1. Set up the component

- [x] Create a C++20 x64 project for MSBuild with the foobar2000 SDK, ATL and an explicit WTL include path. Keep local paths, dependencies and build outputs out of version control.
- [x] Use the SDK's `foobar2000/foo_sample/mainmenu.cpp` as a reference. Register **Skip to previous album** and **Skip to next album** directly under **Playback**, each with its own stable GUID.
- [x] Build `foo_album_skipper.dll` and confirm that both commands appear in an isolated portable foobar2000 installation.

Both x64 Debug and Release builds passed. Portable foobar2000 2.26.4 x64 loaded the Release DLL. An in-player check of the standard Playback menu confirmed that each command appeared once as a direct menu item.

### 2. Implement album navigation

- [x] Navigate from the playing or paused row when its playlist is in the background. Keep that playlist in the background. Otherwise, start at the active playlist's focused row and fall back to its playing row. Use row positions so duplicate entries remain distinct.
- [x] Group consecutive tracks by `ALBUM` and `ALBUM ARTIST`, falling back to `ARTIST` when the album artist is missing or empty. Treat consecutive missing or empty album titles as one group regardless of artist.
- [x] Resolve the destination before changing player state. Move forward to the next group or backward to the first row of the preceding group. Never wrap around. Leave focus and playback untouched if the start or destination is unavailable.
- [x] Focus only the destination, keeping focus separate from selection. Start that row only when playback is running and unpaused.

Both x64 builds passed. A temporary probe in portable foobar2000 2.26.4 x64 verified both enabled commands with the Release DLL, including the README examples, focus and selection, and playing, paused and stopped states. A separate local check covered all sequences of up to nine rows drawn from two albums and untitled tracks, as well as simulated lookup failures. The repeatable test suite remains part of step 3.

### 3. Verify behavior

- [x] Automate the README examples in both directions. Cover playlist boundaries, empty and single-group playlists, repeated groups and entries, artist fallback, compilations and equal titles by different album artists. Include the three-track group without album titles and a playlist with no album titles at all.
- [x] Check focus and playback independently, including missing focus, a different playing row and playback in another playlist. Verify that only the final destination receives actions and failed searches produce none.
- [x] Exercise both commands in portable foobar2000 while playing, paused and stopped. Confirm that a paused track stays at the same playback position. Fix failures and repeat the affected checks.

Run the [navigation tests](tests/navigation_tests.cpp) from the repository root in a Visual Studio 2026 Developer PowerShell with the v145 C++ toolset. The test project uses the component's navigation code with simulated player services and requires no foobar2000 installation or SDK.

```powershell
msbuild .\tests\navigation_tests.vcxproj /t:Test /p:Configuration=Release /p:Platform=x64
```

All 182 automated checks passed. They compare the full sequence of focus and playback calls with the expected actions for each command, including cases where a row cannot be read.

Both x64 component builds passed. A separate local probe in portable foobar2000 2.26.4 x64 passed 671 checks with the Release DLL. The background tests covered both directions, conflicting focus, an empty visible playlist, repeated entries, a removed playing row and paused playback. The visible playlist kept its focus and selection without any playlist activation during a skip. Paused playback stayed on the same track at the same position.

### 4. Package and validate the release

- [x] Automate the x64 Release build and packaging in `build.ps1`. Verify that the resulting `dist/foo_album_skipper.fb2k-component` contains the intended release DLL in the layout required by foobar2000.
- [x] Confirm that the package installs through **File → Preferences → Components → Install…**.
- [x] Verify in a clean portable x64 foobar2000 installation that the component loads after restart and both commands work as shown in the README. From row 4, expect row 1 going backward and row 5 going forward.
- [x] Update the README with build and installation instructions. Report the package path, automated test results, component build result, in-player checks and any remaining gaps.

The [build script](build.ps1) passed under Windows PowerShell 5.1 and PowerShell 7, including all 182 navigation checks. A clean x64 Release build also passed with a separate SDK tree and no local `Directory.Build.targets`. The only entry in `dist/foo_album_skipper.fb2k-component` is `x64/foo_album_skipper.dll`. Its SHA-256 hash matched the Release DLL.

A temporary test component used portable foobar2000 2.26.4 x64's ZIP reader to extract the package and copied the x64 DLL into the fresh portable profile. After restart, both commands were enabled directly under Playback and all 671 in-player checks passed, including row 4 to row 1 and row 4 to row 5.

The user separately confirmed that foobar2000 installed the package successfully through the **Components** page's **Install…** dialog.

### 5. Navigate from playback and start the destination

- [x] Use the playing or paused row in any playlist. After Stop, follow the last played entry in the current session through playlist edits. Use focus only before the first track plays.
- [x] Focus and play the destination in all three playback states. Leave the visible playlist alone during background skips and take no action if the starting entry or destination is unavailable.
- [x] Check both directions with conflicting or missing focus, including after stopping and switching playlists. Verify that a failed skip preserves paused playback.

All 272 navigation checks, both x64 component builds and the Release package check passed. A temporary probe in portable foobar2000 2.26.4 x64 passed 683 checks with the Release DLL. The player can report a new track before its playlist location becomes available. The component also records the location when the playlist updates its playing marker.

### 6. Wrap album skips in both repeat modes

- [x] Check the active playback order by GUID on each command. Wrap in both directions only for **Repeat (playlist)** and **Repeat (track)**. Keep the selected playback order unchanged.
- [x] Keep matching groups at opposite ends separate. Leave focus and playback unchanged for a single group or a failed lookup.
- [x] Verify both directions in the active and background playlists while playing, paused and stopped.

All 576 navigation checks, both x64 component builds and the Release package check passed. A temporary probe in portable foobar2000 2.26.4 x64 passed 1,870 checks with the Release DLL, including boundary checks in all seven built-in playback orders. Both repeat modes stayed active after skips. A separate local comparison covered navigation with and without wrapping for every sequence of up to nine rows drawn from two albums and untitled tracks.

### 7. Navigate between discs

- [x] Add a persistent option under **Preferences → Playback → Album Skipper** to allow disc skips across albums. Leave it off by default.
- [x] Register **Skip to previous disc** and **Skip to next disc** under **Playback**. Use `DISCNUMBER` in playlist order and preserve album navigation.
- [x] Stop at album boundaries and missing disc numbers by default, even in repeat modes. When skipping across albums, treat missing numbers as disc 1 and wrap only in the two repeat modes.
- [x] Test both settings, update the README, build the package and verify the commands and preference in portable foobar2000.

All 1,178 navigation checks, both x64 component builds and the Release package check passed. A temporary probe in portable foobar2000 2.26.4 x64 passed 973 checks with the option off and 1,645 with it on after restart. A further 1,881 checks verified album navigation with the option enabled and different disc numbers within each album. A separate local comparison covered every sequence of up to six tracks drawn from two albums with disc 1, disc 2 or no disc number.

### 8. Package x64 and ARM64EC together

- [x] Add ARM64EC Debug and Release configurations and cross-compile both on x64.
- [x] Run the navigation tests on x64, build both Release DLLs and verify both archive paths and hashes before publishing the package.
- [x] Document the build requirements and mark ARM64EC as untested on Windows on Arm.

The package build passed under Windows PowerShell 5.1 and PowerShell 7, including all 1,178 x64 navigation checks. DUMPBIN confirmed the x64 and ARM64EC headers and the `foobar2000_get_interface` export in both DLLs. Both contained the license and third-party notices.

The x64 DLL extracted from the package passed 973 checks in portable foobar2000 2.26.4 and 1,645 after restart on a full rerun. In the first run after restart, the probe observed neither the playing row nor the new track event at one 155 ms check. The cause remains unknown. The portable tests used a manual copy of the DLL and did not exercise the installer's architecture selection.

### 9. Version the component and package

- [x] Use `src/version.h` for the version reported to foobar2000 and the Windows file and product versions of both DLLs.
- [x] Validate both DLLs and publish `dist/foo_album_skipper-<version>.fb2k-component` without changing the archive layout.

Windows PowerShell 5.1 and PowerShell 7 both built and verified the 1.0 package, including all 1,178 navigation checks. Portable foobar2000 2.26.4 x64 reported the expected versions for the DLLs extracted from the 1.0 and 1.0.1 packages. In an isolated build, changing only the header from 1.0.1 to 2.12 updated both DLLs and left the earlier package byte-for-byte unchanged.

### 10. Include 32-bit foobar2000

- [x] Add Win32 Debug and Release builds and run the navigation tests on x86 and x64.
- [x] Place the x86 DLL at the archive root and keep the x64 and ARM64EC DLLs in their existing subdirectories.

The Win32 Debug build passed. Windows PowerShell 5.1 and PowerShell 7 each passed all 1,178 navigation checks on both x86 and x64 and verified the versions, archive paths and hashes of all three Release DLLs. Portable foobar2000 2.26.5 x86 loaded the manually extracted x86 DLL and showed all four commands enabled directly under Playback. This check did not exercise the installer's architecture selection.
