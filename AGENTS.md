# Working on foo_album_skipper

For implementation work, read the [implementation plan](IMPLEMENTATION_PLAN.md) first. Start with the first open item that applies to the requested task and can be completed in the current environment. If none applies, proceed with the requested work. Leave checks that require unavailable hardware open.

## Scope and language

- Read [README.md](README.md) before changing navigation behavior. Keep the examples and command names consistent with the implementation.
- Write documentation, code comments and proposed commit messages in English.
- Keep changes focused on the requested task. Flag unresolved behavior that affects the change before encoding a new rule in code or tests.

## Component development

- Target foobar2000 for Windows with x86 (Win32), x64 and ARM64EC builds. The local setup uses C++20, Visual Studio 2026, MSBuild, the v145 toolset, ATL and WTL. Install the C++ build tools and ATL for x86/x64 and ARM64/ARM64EC.
- The local SDK and WTL are under `$HOME\Dev\fb2k\SDK` and `$HOME\Dev\fb2k\WTL`. Keep machine-specific paths, third-party trees and build outputs out of version control. The local `Directory.Build.targets` is outside this repository's parent directories. Configure the project's WTL include path explicitly.
- Consult `foobar2000/foo_sample/mainmenu.cpp` in the SDK for command registration. Register all four commands directly under **Playback** and give each its own stable GUID. Never reuse sample GUIDs.

## Versioning and packaging

- Change the version only through `ALBUM_SKIPPER_VERSION` in [src/version.h](src/version.h). Use `major.minor` or `major.minor.patch`. Keep the version reported to foobar2000, all three DLLs' Windows file and product versions and the package name in sync.
- Publish one `dist/foo_album_skipper-<version>.fb2k-component` package containing exactly `foo_album_skipper.dll` (x86), `x64/foo_album_skipper.dll` and `arm64ec/foo_album_skipper.dll`. Preserve packages for other versions.

## Shared navigation rules

- Navigate from the playing or paused row in any playlist. After Stop, follow the exact entry last played in this session through playlist edits, even if the same track appears more than once. Use the visible playlist's focused row only before the first track plays. If the starting entry or its playlist is unavailable, do nothing.
- Keep background skips in the source playlist without activating it. Preserve the visible playlist's focus and keep selection unchanged in both playlists.
- Group consecutive tracks with a missing or empty `ALBUM` tag as one album regardless of artist. For tracks with an album title, compare `ALBUM` and `ALBUM ARTIST`. Fall back to `ARTIST` when `ALBUM ARTIST` is missing or empty.
- Follow playlist order. Resolve the first row of the next or previous contiguous group before changing player state. For a backward skip, find the preceding group and then its first row. Keep matching groups at opposite ends separate. A single group has no destination.
- Check the active playback order by GUID on each command and preserve it. Where wrapping is allowed below, wrap forward from the last group to the first and backward from the first to the last only in **Repeat (playlist)** and **Repeat (track)**.
- If lookup fails, leave focus and playback untouched. On success, focus the destination and start playing it, even after Pause or Stop. Never issue repeated player transport commands to search.

## Album navigation

- **Skip to previous album** and **Skip to next album** group tracks by album alone. Ignore `DISCNUMBER` and the disc preference. Apply the repeat rules at the playlist boundaries.

## Disc navigation

- **Skip to previous disc** and **Skip to next disc** group consecutive tracks by album and `DISCNUMBER`. Disc numbers can distinguish discs even when every track lacks an album title.
- Keep **Allow disc skips across albums** under **Preferences → Playback → Album Skipper**. Default it to off, persist the applied value and use it on each disc command.
- With the option off, do nothing if the starting track has a missing or empty disc number. Stop the search at the first missing or empty disc number or at the album boundary. Never wrap, even in repeat modes.
- With the option on, treat missing or empty disc numbers as disc 1. Start a new group at every album change, even if the disc number stays the same. Apply the repeat rules at the playlist boundaries.

## Verification

- For navigation changes, test the README examples in both directions. Cover first and last groups, a single album with multiple discs, a single disc, missing album information, repeated groups and an empty playlist.
- Test equal album titles with different album artists, compilations with a shared album artist and the fallback to track artist.
- Test album skips in both directions into and out of a group of three tracks with different artists and missing or empty album titles. When the entire playlist lacks album titles, verify that neither album command acts and that disc skips still follow disc numbers.
- Test both disc commands with the option off and on. Cover missing and empty disc numbers at the starting row and during a search, albums without disc numbers and equal disc numbers across album boundaries. When crossing albums backward, verify that playback starts at the first track of the preceding album's last disc.
- Verify the default, Apply, Reset and persistence across a player restart. Check that changing the preference leaves album skips unchanged.
- Test both playlist boundaries in **Repeat (playlist)** and **Repeat (track)**. Verify that album skips wrap and disc skips wrap only with the option on. Check that no command wraps in any other playback order. Cover matching groups at opposite ends and a single group.
- Before the first track plays, verify that all four commands use focus and do nothing without it. During playback, while paused and after Stop, test both directions with missing or conflicting focus. After Stop, verify that skips follow a reordered entry and do nothing if the entry or its playlist was removed.
- Repeat the playback checks with the source playlist in the background and a different row focused there. Verify that the visible playlist stays active and retains its focus and selection.
- Verify that a successful skip focuses and plays the destination in all three playback states. A failed skip while paused must preserve the paused track and playback position.
- Check focus and playback independently, including when a different row is playing. Verify that only the final destination receives actions and that a failed search produces none.
- Run `.\build.ps1` after changes to code, resources, versioning or the build process. It runs the navigation tests on x86 and x64, builds all three Release DLLs, checks their versions and verifies the archive paths and SHA-256 hashes.
- Use an isolated portable foobar2000 installation for player checks. Leave the user's regular installation and profile untouched. Report ARM64EC cross-compilation separately from player tests on Windows on Arm.
- Report which checks ran, their outcomes and any remaining gaps. Distinguish SDK sample builds, component builds and tests inside foobar2000.

## Commit messages

- For every change, including documentation-only work, provide a meaningful English commit message in the final response. Give each independent change its own proposed message.
- Use a concise imperative subject that describes what changed. Add a body when the reason or a behavior constraint would otherwise be unclear.
- Never create a commit. Leave all changes uncommitted for the user to review and commit.
