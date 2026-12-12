# Crossviet 2048 (X3)

This downstream feature is an explicitly approved exception to the upstream
game exclusion in `SCOPE.md`. It is available on both X3 panel variants through
Settings > System > 2048. Other device profiles do not show the action.

Use logical front Left/Right to slide horizontally and side Up/Down to slide
vertically. These follow the existing button remapping; directions are the
logical button names, even when the display is rotated. Each release makes one
move, with no hold repeat. Back returns to Settings. Equal tiles merge once per
move, and a changed board receives a random 2 (90%) or 4 (10%). Reach 2048 to win;
a full board without adjacent equal tiles loses. Select starts a new game after
either result. Select does nothing during play.

The activity owns the board and score. Leaving the game, sleeping, or restarting
discards the session. There are no game files, background tasks, network requests,
or extra framebuffers. The game uses the shared render task and sleep policy.
Game state changes hold `RenderLock` so rendering cannot read a partial move.
The activity is allocated once with the existing checked activity allocator;
the Settings parent stays on the activity stack until Back returns to it.
The board occupies 32 bytes and its score 4 bytes, within the activity object.
The C3 `gh_release` object layout reports 1,148 bytes for the complete activity,
including a 996-byte UI host and the 36-byte game model. Allocator overhead,
the retained Settings parent, and font caches are additional; device heap/stack
measurements remain required. The largest new activity allocation requests
1,148 contiguous bytes and is released by `ActivityManager` on exit.
The shared EN/VI translation blobs and offset tables gain approximately 487
bytes even in builds without X3; this estimate excludes alignment and character
set metadata. The existing translation generator has no per-device string gate.
Move scratch arrays occupy 16 bytes. Rendering uses bounded
text buffers. The first repaint and every tenth subsequent repaint use a half
refresh to clear accumulated ghosting; other repaints use fast refresh.

## Device verification

- Open Settings > System > 2048 on X3, including the UC8279 panel variant:
  two tiles and zero score appear. X4 must not show the entry.
- Check pairs, triples and four identical tiles in a row: merges happen once,
  score increases by merged values, and only changed moves add a tile.
- Check all four directions, remapped front buttons, and all four orientations.
  Labels and board must fit within the viewable area and button hints.
- Hold and release each movement button: exactly one move. Enter/exit repeatedly:
  the originating Select/Back release must not restart or leave another screen.
- Reach 2048 and exhaust possible moves: the matching result appears; Select
  creates a fresh board. Back and global Home remain usable.
- Let normal sleep occur, then wake: the game is not restored. Confirm normal
  reading resumes and book progress is preserved.
- Inspect ghosting after at least 30 moves. Measure internal free heap, largest
  block and task stack headroom before entry, during play and after repeated
  entry/exit; the C3 target remains above 50 KB free, without a downward trend.

Host regression coverage is in `test/game_2048`. Hardware verification and
acceptance of the downstream feature's maintenance remain the human owner's
responsibility.
