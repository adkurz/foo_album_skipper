# Album Skipper for foobar2000

Album Skipper (`foo_album_skipper`) is a foobar2000 component for Windows x64. Its two Playback menu commands let you move between albums, even while you browse another playlist.

The [implementation plan](IMPLEMENTATION_PLAN.md) tracks development through testing and packaging the installable Windows x64 component.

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
