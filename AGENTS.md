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
- When another playlist is playing or paused, navigate from its current track and focus the destination there without activating that playlist. Leave the visible playlist untouched. Otherwise, prefer the active playlist's focused row and fall back to its playing row. Distinguish repeated entries by row position and keep focus distinct from selection.
- Group consecutive tracks with a missing or empty `ALBUM` tag as one album regardless of artist. For tracks with an album title, compare `ALBUM` and `ALBUM ARTIST`. Fall back to `ARTIST` when `ALBUM ARTIST` is missing or empty.
- Separate destination lookup from actions in foobar2000. Resolve the final row without changing player state. For a backward skip, find the preceding album and then the beginning of that contiguous group.
- If lookup fails, leave focus and playback untouched. On success, focus the destination. Start it only if playback is running and unpaused. Never issue repeated player transport commands to search.

## Verification

- For navigation changes, test the README examples in both directions. Cover first and last groups, a single album, missing album information, repeated groups and an empty playlist.
- Test equal album titles with different album artists, compilations with a shared album artist and the fallback to track artist.
- Test both directions into and out of a group of three tracks with different artists and missing or empty album titles. Verify that neither command acts when the entire playlist lacks album titles.
- With no focused row, verify that both commands do nothing when playback is stopped and use the playing row during playback. When a different playlist is playing, test both directions with and without focus in the visible playlist and with a different row focused in the background. Check that the visible playlist stays active and retains its focus and selection.
- While paused, verify that a successful skip moves focus while preserving the paused track and playback position.
- Check focus and playback independently, including when a different row is playing. Verify that only the final destination receives actions and that a failed search produces none.
- Build the component for x64 when buildable code changes. Use an isolated portable foobar2000 installation for player checks. Leave the user's regular installation and profile untouched.
- Report which checks ran, their outcomes and any remaining gaps. Distinguish SDK sample builds, component builds and tests inside foobar2000.

## Commit messages

- For every change, including documentation-only work, provide a meaningful English commit message in the final response. Give each independent change its own proposed message.
- Use a concise imperative subject that describes what changed. Add a body when the reason or a behavior constraint would otherwise be unclear.
- Never create a commit. Leave all changes uncommitted for the user to review and commit.
