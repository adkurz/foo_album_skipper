# Working on foo_album_skipper

For implementation work, start with the [implementation plan](IMPLEMENTATION_PLAN.md) and resume at the first unchecked item.

## Scope and language

- Read [README.md](README.md) before changing navigation behavior. Keep the examples and command names consistent with the implementation.
- Write documentation, code comments and proposed commit messages in English.
- Keep changes focused on the requested task. Flag unresolved behavior that affects the change before encoding a new rule in code or tests.

## Component development

- Target foobar2000 for Windows x64. The local setup uses C++20, Visual Studio 2026, MSBuild, the v145 toolset, ATL and WTL.
- The local SDK and WTL are under `$HOME\Dev\fb2k\SDK` and `$HOME\Dev\fb2k\WTL`. Keep machine-specific paths, third-party trees and build outputs out of version control. The local `Directory.Build.targets` is outside this repository's parent directories. Configure the project's WTL include path explicitly.
- Consult `foobar2000/foo_sample/mainmenu.cpp` in the SDK for command registration. Register both commands directly under Playback and give each its own stable GUID. Never reuse sample GUIDs.
- Navigate from the playing or paused row in any playlist. After Stop, follow the exact entry last played in this session through playlist edits, even if the same track appears more than once. Use the visible playlist's focused row only before the first track plays. If the starting entry or its playlist is unavailable, do nothing.
- Keep background skips in the source playlist without activating it. Preserve the visible playlist's focus and keep selection unchanged in both playlists.
- Group consecutive tracks with a missing or empty `ALBUM` tag as one album regardless of artist. For tracks with an album title, compare `ALBUM` and `ALBUM ARTIST`. Fall back to `ARTIST` when `ALBUM ARTIST` is missing or empty.
- Separate destination lookup from actions in foobar2000. Resolve the final row without changing player state. For a backward skip, find the preceding album and then the beginning of that contiguous group.
- Check the active playback order by GUID on each command. Wrap forward from the last album to the first and backward from the first to the last only in **Repeat (playlist)** and **Repeat (track)**. Preserve the active playback order. Keep matching groups at opposite ends separate. A single group has no destination.
- If lookup fails, leave focus and playback untouched. On success, focus the destination and start playing it, even after Pause or Stop. Never issue repeated player transport commands to search.

## Verification

- For navigation changes, test the README examples in both directions. Cover first and last groups, a single album, missing album information, repeated groups and an empty playlist.
- Test equal album titles with different album artists, compilations with a shared album artist and the fallback to track artist.
- Test both directions into and out of a group of three tracks with different artists and missing or empty album titles. Verify that neither command acts when the entire playlist lacks album titles.
- Test both boundaries in **Repeat (playlist)** and **Repeat (track)**. Verify that neither command wraps in any other playback order. Cover matching groups at opposite ends and a single group.
- Before the first track plays, verify that both commands use focus and do nothing without it. During playback, while paused and after Stop, test both directions with missing or conflicting focus. After Stop, verify that skips follow a reordered entry and do nothing if the entry or its playlist was removed.
- Repeat the playback checks with the source playlist in the background and a different row focused there. Verify that the visible playlist stays active and retains its focus and selection.
- Verify that a successful skip focuses and plays the destination in all three playback states. A failed skip while paused must preserve the paused track and playback position.
- Check focus and playback independently, including when a different row is playing. Verify that only the final destination receives actions and that a failed search produces none.
- Build the component for x64 when buildable code changes. Use an isolated portable foobar2000 installation for player checks. Leave the user's regular installation and profile untouched.
- Report which checks ran, their outcomes and any remaining gaps. Distinguish SDK sample builds, component builds and tests inside foobar2000.

## Commit messages

- For every change, including documentation-only work, provide a meaningful English commit message in the final response. Give each independent change its own proposed message.
- Use a concise imperative subject that describes what changed. Add a body when the reason or a behavior constraint would otherwise be unclear.
- Never create a commit. Leave all changes uncommitted for the user to review and commit.
