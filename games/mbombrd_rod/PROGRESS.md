# Muscle Bomber Duo x Ring of Destruction: progress

The plan, and why it is made this way: [docs/plans/DUO-RING.md](../../docs/plans/DUO-RING.md).

## Now: Duo's game, Ring of Destruction's rings, music and colours (2026-12-17)

Decided 2026-12-17: Ring of Destruction's four of its own, its player select, versus and result portraits, panel faces,
belt and ending captions and ratings icons are taken out; Duo's own screens and ten wrestlers are back as they were.
What is left of Ring of Destruction:

- **Its rings** (`src/stages.cpp`, as below: its board a guest, Duo's wrestlers drawn on its mat, the entrance skipped),
  one for each of the ladder's ten matches by Duo's match number FF9FB8 (decided 2026-12-17: Oni's, Biff's, Titan's,
  Grater's, Stingray's, Haggar's, Gunloc's, Jumbo's, Scorpion's, Ortega's; Black Widow's, Saber's, Rasta's and Wraith's
  are not used). A versus game's number is 1: Oni's. The Stage page's Ring can make it always one of them.
- **Each ring's own music** in place of Duo's match tunes 21-29 (`Host::stageTunes`, found again from a ladder run's
  sound requests: 27, 28, 29, 21, 22 ...), at half its level (`Host::guestLevel`). Checked: the sound the same as with
  Duo's rings to the match, different in it, about as loud (RMS ~1,800 against ~1,400). Not heard by a person yet.
- **Its colours** (`src/colours.cpp`), by player: players 1 and 2 Ring of Destruction's player 1's and 2's (its sets at
  17CE0A, the first two a wrestler's ten; the rest are its flashes), players 3 and 4 two of Duo's four (its banks,
  player n's at 182850 + 4 * (n + 2); a wrestler's row from 9B1A), chosen for each wrestler (`kDuoChosen`, decided
  2026-12-17 from a sheet of all of them, `work/mbombrd_rod/palettes.png`). Player n plays slot n (a record's +01).
  Tried and dropped the same day: up and down on the select stepping through six colours, the select's portrait
  recoloured to match (Duo's portraits have colours of their own, at 18AAA8 on, not the sprite's pens).
- Taken out of the toolkit with them: `Video::extraTiles` (an object list's entries from the extra set's graphics) and
  `Machine::videoWritten` / `PutVideoWord`. Kept: `Machine::ExtraSet` (Ring of Destruction's colours are read from its
  program), `Guest::Camera::Set`, `--object-log`.
- Checked (2026-12-17): Duo's own ladder and versus movies play through its select and versus screens; a four-player
  match with each player's colours; `--rollback-test` over a four-player select and match; a save state loaded on the
  select.

- The extra set is no longer seen by the 68000 (`extra_base = 1000000`): Duo's ending reads at A00000 on, and a read
  of the extra set marks the scroll tiles written just after as its own (`Machine::scrollFromExtra`).
- **The ending** (fixed 2026-12-18): its screens after "The champion team of the CWA is born" were garbage until the
  credits. Skipping the entrance had skipped what the place's name (005F28, called at the start of step 8) sets
  before it is shown: the match's place FF8FFC, the match number + 0F (10-18 hex, the tenth's 10: the champions'
  arena), and some of the match's counts cleared. FF8FFC stayed 3 all the ladder, and the ending draws its ring by
  it. The skip now does both (its hook at 001D2C). Found from random ladder runs (`--auto`, free play, infinite
  health, one hit: all ten matches in about 100,000 frames), plain Duo's ending right and this game's not, and the
  game with its rings or its entrances back, each alone. Checked: the place 10-18 hex through the ladder as plain
  Duo's, the ending's entrance, its fight in Duo's ring and the credits.
- **Outfits by duplicates** (2026-12-18): a wrestler on the screen once wears his first outfit (Ring of Destruction's
  player 1's); the second of the same wrestler among the four slots his second (its player 2's), the third and fourth
  the two of Duo's chosen for him (src/rod.cpp, src/colours.cpp). Checked: a four-player match of two Biffs and two
  Rastas.
- **Widescreen** (2026-12-18, src/widescreen.cpp; not offered until the mat is right: RegisterWide and WideFrame are
  not called from src/rod.cpp): 16:9 in matches in Ring of Destruction's rings (its board draws as
  wide as the game, guest_stages); 4:3 in Duo's own rings and on the other screens. Not right yet: the mat's bottom
  corners. Its mat is objects, a window of 25 columns of a wider mat that follows its camera (seen in its port's object
  memory at five camera places: always 100 pieces, starting 0-15 pixels left of the picture), so the wide picture shows
  the arena's floor in its corners. Found so far: its draw queue (pointers pushed at 715A/7222/7282 with a type, run
  by 6084 from the table at 6092: 30 7142, 34 7180, 38 7222, 3C 72A8); 7180 draws a descriptor of (tile, attributes)
  pairs, 64 bytes a column; window helpers 8998/89C0/89EE (columns from tables by the camera, the map pointer, the place).
  But the shown guest board, in a match, calls neither 7180 nor 7222 (hooked: only the spare does, in its menus), and
  the mat's tiles are not in its ROM in a plain layout: where its match's mat is put is still to be found.

Places found on the way (Duo's): the ladder's match number FF9FB8 (1-10, set on the select); the select's cursors
FF9FBC + player (the icon, FF: not in), his portrait in scroll screen 2's colour sets 4n + 1 to 4n + 3; on the select
left and right move, Attack picks, up and down do nothing.

## Before 2026-12-17: the first version (Ring of Destruction's fourteen wrestlers and screens)

What follows is the history of the first version, most of it since taken out (above).

## How it is made

- **Muscle Bomber Duo's program**, as `mbombrd` builds it: Slam Masters' sources (`sources = slammast`), its places in
  `family.h` (Duo's own list, copied from `games/mbombrd`), its entries files copied from `mbombrd`'s.
- **Ring of Destruction's set** (`ringdest`, Europe 940902) is the extra set (`extra_set`): read beside Duo's, from
  `--rom2` or beside `--rom`. Its program is seen by the 68000 at A00000 on, where the CPS-1 has nothing; Duo's program
  never reads there.
- **The pictures**: `Video::extraTiles` (and `PictureOptions::extraTiles`) lets a CPS-1 game's own sources draw an entry
  of the object list from the extra set's tiles, its block's tiles going on as a CPS-2's: in `video/video.cpp`
  (`DrawObjectsCps1`) and the native video (`Raster::Objects`, `Raster::LineCps1`). The GPU's picture draws the tiles
  the native video makes, and already reads the extra set's graphics.
- **The colours**: `Video::paletteTaken` (and `NativeVideo::paletteTaken`, set to the same) lets the game's sources
  change each palette upload as the board takes it; `Video::CopyPalette` now reads the upload as the native side does
  (`DecodePalette`) and applies it. `src/rod.cpp` gives Duo's wrestler n's palette n Ring of Destruction's colours for
  him (its set at 17CE0A: ten palettes a wrestler, the first colours, the second, flashes), Duo's brightness kept,
  while his record is in play (+00 bit 7). Ring of Destruction draws the ten wrestlers it shares with Duo with Duo's
  own tiles, so this is all they need (docs/plans/DUO-RING.md, "The same pictures").
- **The rings**: `src/stages.cpp` shows Ring of Destruction's rings behind Duo's matches (`fight/guest_stages.h`; its board
  as a guest, `guests = ringdest`, described in `games/ringdest/guest.h`). For Ring of Destruction's camera, a task's own
  words, the guest stages gained a camera kind (`Guest::Camera::Set`), and `Host::always` makes a guest's rounds ready
  from the start. The "Muscle Bomber Duo's rings" feature (Stage) brings Duo's back.
- **The panel**: Duo's own (bars, names, scores), each slot's face Ring of Destruction's portrait of that wrestler
  (`src/faces.cpp`): its tiles written into Duo's scroll screen 1 as the game's sources' own (`Machine::PutVideoWord`),
  put back whenever Duo's code writes them (`Machine::videoWritten`), drawn from the extra set (a CPS-1's scroll screen
  tiles of the extra set now addressed as a CPS-2's in all three pictures; the native CPS-1 line passes the marks on;
  `video/picture_shaders.inc` made again with `tools/gen_shaders.py`, only the layers shader changed), its colours in
  the slot's colour set (`PaletteTaken`). The face shown is the one Duo shows: its record's +80 (0 neutral, 4
  shouting, 2 hurt) picks Ring of Destruction's same face, and a pinned wrestler's (out of play) is its hurt one, grey.
- **On Ring of Destruction's mat**: its ring has no front (nothing below its camera's lowest), so its camera stays there
  and Duo's wrestlers are drawn on its mat by depth (`OnTheRing`, src/stages.cpp): depth 188 to 128 onto its lines 182
  to 222; its camera rises only for a wrestler thrown high, and Duo's objects with it. What is drawn only.
- **The music**: Duo's song table registered (as Cadillacs and Dinosaurs', the same QSound driver: 1F8 songs at 8006,
  34 of them music), which also gives it the custom soundtrack. In a Ring of Destruction ring its ring's own music
  (its guest board's, from its match there) plays in place of Duo's match tunes, 21-29 (`Host::stageTunes`), at half its
  own level (`Host::guestLevel`: its matches are about 2.5 times as loud as Duo's). Before the match the sound is Duo's
  alone, the same as with Duo's rings.
- `src/rod.cpp`: what this game adds (`family::RegisterOwnSources`, which Slam Masters' `RegisterGame` calls last). Its
  switches, for now: `MBOMBRD_ROD_PALETTES=0` Duo's colours (to compare); `MBOMBRD_ROD_OBJECTS=<a Ring of Destruction .objects dump>`
  draws that list over Duo's.
- **The frames**: `tools/frames.py` gathers each wrestler's frames from a run of each port (`--ram-log` and the new
  `--object-log`) into a library, a frame's pieces placed from the point under his feet, and draws a wrestler's frames
  side by side (the tiles from the new `--dump-graphics`). What each game's records and camera are is in its header.
  `guess` pairs a Duo wrestler's frames with a Ring of Destruction wrestler's by shape (for its own four, on the Duo
  wrestler whose moves each takes), into a pairs file with each frame's key (the same hash the game's sources are to
  make) and Ring of Destruction's frames in full.

## What was checked

- `--video check` and `--video gpu-check` over 3,600 frames of a two-player match (`--auto 7:600:2`) with the colours on:
  every frame and palette upload the same. Ring of Destruction's own `--video check` (6,000 frames) after the palette
  change: the same.
- With the colours on by default: `--video gpu-check` over 6,000 frames, the same; screenshots every second of 12,000
  frames against `MBOMBRD_ROD_PALETTES=0`: only the matches differ; `--rollback-test` over 4,000 frames, the same hashes.
- The rings: `--stage-check` over 6,000 frames (the camera within 8 of where wanted on every frame shown); `--video
  gpu-check`: both boards' pictures the same as their records'; `--rollback-test` over 4,000 frames, the same hashes as a
  straight run; a save state loaded into a run that had not got there, the same picture. Each of the 14 rings seen
  (`MBOMBRD_ROD_RING=N`).
- **The cost**: frames with a ring behind are drawn on the CPU, not the GPU (it lays objects alone over a guest's
  picture; Duo's panel is a scroll screen). Online play's frames run again cost more (99% under 25 ms against 8 ms with
  Duo's rings: Ring of Destruction's board runs on the interpreter).
- The faces: `--video gpu-check` over 7,000 frames (Duo's rings, so that every frame is drawn on the GPU) and
  `--rollback-test` over the same, past a wrestler pinned out: the same.
- The music: the sound dumped with Ring of Destruction's rings and with Duo's, the same to the match and different from
  it, as loud as Duo's own match then (RMS 1,850 and 1,518); `--rollback-test` the same. Not heard by ear; the tunes
  21-29 from runs up the ladder (random play loses before its end: the last teams' are inferred).
- **Not checked**: the GPU check with the test list (done before the colours); `slammast`'s build. The continue screen
  keeps Duo's colours (its wrestlers' records are not in play).

## Next

- The four only Ring of Destruction has (Saber on Biff's moves, Black Widow on Gunloc's, Wraith on Jumbo's, Ortega on
  Grater's): their first guessed pairs are in `frames/` (`frames.py guess`, from a ladder run of Ring of Destruction's
  port with each played and Duo's port's runs with all ten).
  - Chosen on Ring of Destruction's player select (`src/select.cpp`, decided 2026-12-10: its 7 x 2 grid of all fourteen,
    its art for all): each slot's cell this game's own (RAM Duo never uses, FF7F10), moved by its player's stick (the
    partner's by his team-mate's), Duo's cursor set to the wrestler there or the new one's template, and the note
    (`src/roster.cpp`, FF7F00) with it; Duo picks with its own code. Drawn: the grid on scroll screen 1 (the panel
    portraits, their colours); each slot's Ring of Destruction portrait, its top 64 lines (`src/select.inc`,
    `tools/select.py` from that port's select), and name in its font, as objects, in Duo's four corners; Duo's cursor
    boxes and labels moved to the cell; Duo's icons, names and portraits taken off (and the grid blanked as the select
    ends). Checked with one and four players: renderers, rollback, a cold save state the same.
  - A wrestler chosen more than once (Duo allows all four; `src/copies.cpp`): the second copy Ring of Destruction's
    second colours (sprite, panel face, select portrait: its player 2's, `tools/select.py --second`); the third and
    fourth Duo's own sets for him (its loader 009AD0, banks at 182850) most unlike those, his skin kept Ring of
    Destruction's, or for the new four (and when none is unlike enough) his costume turned round the colour wheel. Their
    portraits and faces take the sprite's costume colours (each pen from the sprite's nearest pen, its brightness kept).
    A copy is counted over all four slots (it no longer changes when one is pinned).
  - The versus screen (`src/versus.cpp`, 2026-12-10): Duo's layout, each of its four portraits Ring of Destruction's
    versus portrait (`src/versus.inc`, `tools/versus.py` from that port's versus screen; its autograph left out, too
    much), where Duo's was (turned on the right), in his copy's colours; a team with a new wrestler named
    Duo's way ("B.WIDOW & GUNLOC", in Duo's font). Checked with one and four players: renderers, rollback, a cold save
    state the same. Ring of Destruction's portraits are larger than Duo's: each team's two overlap more. To review (asked 2026-12-10): all
    these colours, the portraits' most of all. The portraits sit under
    the title, each name over its portrait's foot (as Ring of Destruction has them); moving up or down sounds Duo's
    cursor sound (11 hex, put in its sound queue as its routine at 0019C2 does). Has his colours and portrait, his body (width, height, weight, second size), his damage dealt and taken
    (a shared point in Slam Masters' sources' `Damage`: `family::DamageDealt`) and his walking and running speed (his
    record's block of movement a scaled copy, FF7000).
  - Drawn with his own frames (`src/swap.cpp`, from `src/frames.inc`: `frames.py export` of the pairs files): the pairs
    cover 94-100% of what the templates draw; the rest is drawn as the template.
  - Checked with Saber (2026-12-09): software, native and GPU pictures the same; rollback the same; a save state loaded
    cold the same, picture too. Plain Duo still builds (Slam Masters' set is not here to build).
  - Pairs likely wrong are listed for review in `frames/flagged/<name>.txt` (`frames.py flag`: little overlap, much
    taller or wider, lying against standing, feet far apart; the most drawn first). `guess` now takes, of its best
    candidates in shape (within 0.12), the first those checks find nothing wrong with: of what each template draws, the
    flagged pairs went from 9-15% to 1.2% (Wraith), 3.0% (Saber), 8.8% (Ortega), 10.3% (Black Widow). Eleven pairs whose Duo frame was only a fragment of the wrestler (a
    whole body was drawn over a few pixels) are dropped (`--drop-fragments`): those are drawn as Duo draws them.
  - The continue screen's beaten wrestler (main step 18, his record out of play) has Ring of Destruction's colours of
    the wrestler Duo draws there (the template, for a new one). The match's result before it (step 17: "WINNER") has
    the winners' Ring of Destruction portraits in place of Duo's, as on the versus screen (`src/versus.cpp`: the same
    colour sets; Ring of Destruction has no such screen of its own, only "WIN" in the ring and a tally).
  - Still to do: a page to look the pairs over and put them right (most stances, walks, falls and dives pair well; some
    moves do not); their own specials.
  - His name in the panel in place of his template's (`src/faces.cpp`, in Duo's own font: its tiles are ASCII codes),
    kept there as the faces are. Checked with Black Widow: renderers, rollback and a cold save state load the same.

## Fixes after the first play (2026-12-10)

- The player select: Duo's cursor boxes and labels (the partner's "COM" too) are moved from the icon Duo drew them on to
  the cell of the slot whose cursor is there (or that its player moves): no frame left beside the grid as a cursor moves.
  No stray cursor pixel outside the grid in any frame of one-player, four-player and four-of-one runs.
- A new wrestler stayed his template's after a won match: Duo passes its select step between matches (no one
  choosing), which cleared the notes. They are cleared only at the title now (the game over, or not begun).
- The continue screen and the game over are Duo's own (its locker room): Ring of Destruction's ring is shown only in
  the match's own steps (12-16), "no contest" too; the panel's faces only in those steps (Duo has no panel elsewhere).
  On the continue screen a new wrestler stands as himself (his stance, the frame paired with his template's most drawn
  one: frames.inc's kSwapStance, src/swap.cpp's ContinueFrames), in his colours.
- Duo's entrances (the place's name, the arena, the wrestlers coming in) are left out: the match starts straight after
  the versus screen, in the ring (src/stages.cpp; the feature "Muscle Bomber Duo's entrances" brings them back; a match
  feature, the host's online).
- Shadows: each is moved whole with one wrestler (the nearest across and in how low he reaches); its pieces were moved
  apart before. No shadow split in a whole match.
- Up and down on the grid sound Duo's cursor sound; the select's portraits sit under the title.
- A launch script, play-mbombrd_rod.cmd (local, like the others); the game's page (README.md) and its row in the main
  README; the generated tables carry the licence line (the audit, the new files included, passes).
- Between matches Duo passes its select step (no one choosing) and shows the players' team: their portraits there are
  the wrestlers in their records (Duo has cleared its cursors), kept through the fade (its brightness the belt's, not
  the cursors', which Duo blacks out there); Duo's object list there has no end and is full of empty entries, which
  are dropped to leave room for the portraits (in the versus screen's code too).
- "FIGHT! / BATTLE 02" at a match's start is Duo's own call (as on the board), not Ring of Destruction's.
- The release check's ladder and versus movies are Duo's port's (the same presses pick Biff on the grid). The rollback and
  online checks want `diff`, which MSYS2's UCRT64 shell here lacks (Git for Windows' was put on the PATH).
- The rollback check found a frame drawn differently when run again on the versus screen: its team names' plan, kept
  outside the game's RAM, was empty after a rollback there; it is made again from the registers then (as the select's).
- `make GAME=mbombrd_rod check-release`, `check-rollback` and `check-online` pass (2026-12-10; the last two with stand-in
  `diff` and `cmp` on the PATH, MSYS2 here having none), and the audit with the new files included.
- Still Duo's then: the losers' pictures on a match's result (since made Ring of Destruction's, below).

## The new wrestlers' pairs, by moves (2026-12-10)

- The libraries now keep which frame follows which (a wrestler's, frame to frame: `follows`), and `frames.py pair` pairs
  all of a template's frames together: likeness in shape (less what `flag`'s checks find wrong) and, for each two of
  Duo's frames that follow each other, how near their Ring of Destruction frames are in its runs (following 1, two
  steps 0.6, three 0.3, the same frame held 0.2), by passes from the best in shape (--motion 1).
- Of Duo's frame-to-frame steps, those drawn with Ring of Destruction frames that follow each other (or nearly):
  Saber 60%, Black Widow 57%, Wraith 60%, Ortega 54%, from ~14% by shape alone; a pose held over two steps 2% (5%
  before). A walk is drawn with Ring of Destruction's walk, not a pointing pose in its middle. Flagged by `flag`: Saber
  3.6%, Black Widow 12.6%, Wraith 1.6%, Ortega 10.1% of what is drawn (3.0, 10.3, 1.2, 8.8 before): Black Widow's and
  Ortega's are what Gunloc's and Grater's moves have no like of in theirs, whichever pairing; for a person to look at.
- Checked with Black Widow: renderers, rollback and a cold save state the same.

## The review page (2026-12-10)

- `tools/review.py` makes the data of a page for a person to look over the doubted pairs (`tools/review.html`): for each
  (the most drawn first, up to 97% of how often doubted frames are drawn: Saber 136, Black Widow 295, Wraith 14,
  Ortega 51), the template's frame, the frame drawn now and up to five more by shape (none two alike), each over the
  template's frame's outline, at one scale, and the frames before and after it in Duo's moves with their pairs. A click
  picks one, or "None fits"; the choices stay in the browser and are copied out as text.
- `frames.py apply CHOICES.txt --library NAME=ROD_LIBRARY.json` puts them in the pairs files, each pair marked
  "# reviewed" (right / chosen, was ... / none fits: the pair kept, its frame to be made by hand; without a pair the
  template's own frame would be drawn). `flag` leaves reviewed pairs out; `pair` keeps them (and their frames) when it
  pairs again. Then `export` and build. Tried on a copy: three choices applied, flagged then 8.6% of what Black
  Widow draws (from 12.6%), paired again with the three kept, exported.
- To make the page again (after `make`, from games/mbombrd_rod):
  `python tools/review.py ../../work/mbombrd_rod/review LIBS/duo_all.json saber:0:10:LIBS/rod_saber.json
  black_widow:1:11:LIBS/rod_widow.json wraith:8:12:LIBS/rod_wraith12.json ortega:6:13:LIBS/rod_ortega.json`
  (the libraries from `frames.py library` and `merge`, kept outside the repository: they are made from the games' runs).

## After the second play (2026-12-10)

- The match after a skipped entrance opened with the camera on the ring's left corner, panning across as the wrestlers
  came in (what looked like an entrance, then another ring): the entrance leaves Duo's camera in the ring's middle
  (across 180, down A0, in FF8D20-2E and FF8FF0-FA), which the skip now does too.
- The count of a pin ("PIN", 1, 2, 3) and Duo's other match objects were drawn black and white: Duo's entrance leaves
  object colour sets 4-10, 13, 14, 16, 19, 1C-1F as its bank at 1828A8 has them; skipped, some were the versus
  screen's (16, the count's, a grey ramp) and the rest half faded. Written from the bank at full brightness after the
  match's first frame (step 12's, where Duo sets them half bright), once, by a flag in RAM (FF7F1A); all 32 sets then
  the same as after a real entrance.
- Rasta's monkey sits on Ring of Destruction's top rope (line 110 at its camera's lowest, near enough in each ring),
  moved from Duo's (FF8FF4 - 78), not with Rasta onto the mat: his colour set's tiles 87DF, 87E8-87EF, 87F8-87FF.
- Gunloc's face on a match's result, seen once with a piece of Duo's own portrait over Ring of Destruction's: not seen
  again here (free play and coins, every frame, software and GPU), nor with the object list's empty entries kept.
- Checked: renderers, rollback and a save state loaded inside the skipped entrance the same; a Rasta match too.
- Music "like two tracks at once" on the select and in matches (reported): not found. The select's sound is the plain
  Duo port's sample for sample (so the doubling, if it is the port's, is Duo's port's too); the window's sound, before
  the device, is the headless run's (the window's path run with SDL's offscreen and dummy drivers, the sound dumped);
  in a match Duo's tune is muted and Ring of Destruction's plays alone. The sound program's Kabuki key is MAME's
  (54321076 65432107 3131 19), the translated Z80 the interpreter's to the sample, every command taken in turn (none
  lost); the chip's banks 8000-8009, echo D9 07FF / 93 27FF; the ADPCM voices only ever set silent. Duo's sound has
  never been checked by ear (games/mbombrd/PROGRESS.md): the next thing is to hear the plain port.

## Music, and the rings made ready (2026-12-10)

- The music is Duo's own throughout (decided): no tune is given to the ring (stages.cpp gives the host no stageTunes),
  so Duo's match tunes play and Ring of Destruction's are not heard; a match's sound in its rings is Duo's rings' to
  the sample.
- The first match waited about 11 s on a black screen: the guest's rounds were made on their thread only once a ring
  was first wanted, and a round was looked for as its flow word FF7308 at 0E with its clock going (FF732D 04). That
  word is 0E on one ring only (Gunloc's); on the others it is 08, 09, 0C, 0F, 10-12: their rounds were never found,
  each board run to the limit (20,000 frames, ~19 s) and that state kept, so most matches started from a wrong ring
  state. The round is now its clock going alone (games/ringdest/guest.h), found in 518 frames on every ring (about
  half a second each), and the rounds are made from the start (host.always): all 14 ready about 7 s after the thread
  reaches the character choice. The match's start now takes no time; all 14 rings shown right.
- Checked: renderers, rollback, a save state loaded before the second match the same.

## Clean-up after a review (2026-12-10)

- A match against a team led by a new wrestler was in his template's ring (Saber's team in Biff's): the ring wanted is
  now by RodWrestler (his own, Saber's ring 11). Fixed with the rest below.
- Positions across in OnTheRing (a wrestler's middle, a shadow's) and the continue screen's stance on one scale across
  the list's wrap at 200 (a piece just off the picture's left no longer counts as at its far right).
- The player select's list, full, wrote its marks one past their end (g_extraTiles[256]); its list and the versus
  screen's keep room for their end. The versus screen leaves Duo's own portrait of a slot whose wrestler it does not
  know, instead of none. The select's brightness from scroll screen 2's colours only when they are in the upload.
- Removed: the test switches MBOMBRD_ROD_OBJECTS, MBOMBRD_ROD_PALETTES and MBOMBRD_ROD_SWAP (MBOMBRD_ROD_RING stays,
  to look at a ring); TurnColours' unused `second`; copies.cpp's unused turn between sets (and its M_PI); the guards
  against our own video writes being told back (Machine::PutVideoWord never tells); rod.cpp's unused constants; the
  tools' unused names (pyflakes clean). Comments put right (rod.cpp's header, the faces' colour set and steps).
- Left as they are: the constants and tables both select.cpp and versus.cpp copy (kNames, Scroll1At, the list's end),
  and versus.inc's colours, the same as select.inc's.

## A frame with no pair (2026-12-10)

- A new wrestler's frame that no pair has (one his template's runs drew fewer than three times, or never, when the
  libraries were made: in four 8,000-frame matches, Saber 5 such frames drawn 362 times, Black Widow 6 (150), Ortega 4
  (282), Wraith none) was drawn as Duo draws it, his template's picture, in his colours: garbled. Now those pieces (and
  any the template draws away from him) are drawn in a colour set of their own for his slot (11, 14, 15, 17: none of
  Duo's matches draws with them, and below 19, the ring's) with the template's own colours, at the slot's brightness:
  for those frames he is his template, rightly coloured. More runs for the libraries would pair more of them.

## Shadows, the versus screen, pins, the ring chosen (2026-12-10)

- A shadow sometimes split: Duo draws one as five entries (two pieces, a turned double one, two more) or four (turned
  ends) on one line, and a new shadow was taken at each turned piece, so a shadow's first two pieces went with the one
  before it, to its wrestler's depth. Now a shadow is the entries one after another on one line, side by side (40 at
  most apart); each given to the wrestler whose shadow's place it is nearest, from his record (+26 across, less Duo's
  camera, 53 on; his feet's line by +2E, 20 under), not his drawn pieces.
- The versus screen: Duo's portrait of a slot is its colour sets 4n+1 to 4n+4; only the first two were taken out, and
  Scorpion's third (an arm) stayed in front of Ring of Destruction's, in its colours. All four go. Each team's lower
  portrait keeps to its half (moved out until it ends at the middle; the result's winners as they were), and the name
  panels (scroll screen 2's bottom rows) are a row taller, up to line 176, behind the lower portraits: no gap.
- A wrestler pinned, or beaten at the match's end, has his record out of play: his colours, his place on the ring and a
  new wrestler's frames were then Duo's own. WrestlerDrawn (src/roster.cpp): in play, or the match's steps 12-16.
- The Stage page's Ring: each match's own (the other team's leader's home), or one of the fourteen, always.

## The end of the game (2026-12-10)

- The ladder is ten matches; after the fifth, a belt naming the team (step 20); after the tenth, the ending (step 23:
  the team's entrances with their names, a fight between the two, the credits), then the ratings (step 19).
- The ending's poses were never in the libraries (a new wrestler drawn as his template there): ladder runs to the
  end as Biff, Grater and Jumbo (their partners Gunloc and others) made libraries of them (work/mbombrd_rod/caps,
  frames.py library from each ending's start), merged with the rest and paired again (1,528 pairs from 1,421).
- Captions (src/ending.cpp): the ending's names are scroll screen 1 lines in an ASCII font (strings at 2D4DB on);
  the belt's in a font 16 high (A-N 2F2-2FF, O-Z 692-69D, bottoms the row below), the team's line re-made with the new
  wrestler's name and centred again, once it is whole (Duo writes the bottoms after the tops), each cell with its
  attributes (letters colour set 1, spaces 0). Saber, Black Widow, The Wraith, Victor Ortega.
- The belt's art of the team is scroll screen 2's (lines 48-143, columns 64-319): taken away each frame of step 20
  (PutBelt; FF7F1B says it was there) and Ring of Destruction's versus portraits of the players' team drawn there as
  objects, the left one facing right and ending at the middle, the right one turned, their bottoms on line 144, in
  their colours at the belt's brightness (BeltObjects, VersusColours). Checked: renderers, rollback, a save state
  loaded on the belt.
- The ratings (src/ratings.cpp): Duo's two tables (FFA0CC, FFA124; eleven lines of eight bytes, the wrestler the
  last, Duo's number), so a new wrestler's score is his template's there. His own icon is shown for it. (Not saved: Duo
  puts its own tables back at every start, 020242 from the start-up, so no score outlives a restart; found 2026-12-10,
  an earlier note had them saved on the board.) Copies of the tables at FF7E00/FF7E60, a mark a line at
  FF7EC0/FF7ED0 (the new wrestler's number), FF7EE0 a marked line's icon on the screen: a line found new, one alone,
  whose wrestler is the template of a new wrestler playing, is his; lines moved keep theirs. His icon is Ring of
  Destruction's (its table at DCE60: F5A0 + n, 10-13 F5AC-F5AF), in colour sets 0A-0D with its colours (its sets 0B-0E;
  found by having Ring of Destruction draw them, --poke FF3C93=0A,... on its ranking).

## After the first match (2026-12-10)

- The match's result showed its bonus figures turned and in a wrong colour set: Duo adds 20 hex to the place's number
  FF8FFC as the entrance starts (0222E2) and takes it off as it ends (022634); the entrance skipped, it stayed on, and
  the result's colours (FFCAD6/7, from tables at 020550/70 indexed by it) were read past the tables' end. The skip's end
  (EntranceEnded, src/stages.cpp) takes it off. (Not FFC45E, which the entrance's end also sets: set there, the next
  match's screen was garbage.) The figures were blue in some places, Duo's own table for its arenas: made orange always
  (hooks after both places that set them, 0205AA and 020A32; decided 2026-12-10).
- A slot's note (FF7F00) is now his template + 1, not 1: a player who left and was replaced by a computer partner
  (another wrestler, Duo's choice) had the new wrestler of that one's template shown.
- The result's beaten (step 17): Duo's art of them (a new wrestler's his template's) is scroll screen 2's, lines
  144-223, columns 0-95 and 96-191, in the slot's colour sets; taken away each frame (PutLosers, FF7F1C/1D the boxes'
  slots + 1) and his Ring of Destruction versus portrait drawn there as objects, from his head, its pieces cut into
  16 x 16 tiles (a piece's tiles wrap across in their row of 16) and kept in the box (LoserObjects). The wrestlers' own
  colours are not put in on the result (the winners are still in play there, and slot 3's had covered colour set 3, a
  loser's portrait's). Their lines are still their templates' ("NYET! CHEAP FIGHT!" for Saber).
- The result's lines (src/ending.cpp, PutResultLines): Duo's line of a template said by a new wrestler made Ring of
  Destruction's (its winner's and beaten's texts at B5BC4 in its program's data, tile words F3xx, 84 entries of 5 x 16
  letters: per wrestler 3 versus taunts, then 14 winners', 14 beaten's, 14 draws'), in capitals, one or two lines where
  Duo's was; whose it is from the team shown beaten (ResultTeam), so a computer Biff keeps his. Ortega's beaten line
  made two lines ("HAVE I BEEN BEATEN?!") and his winner's two. The beaten computer team's portraits (columns 192-383)
  are Ring of Destruction's too, facing left.
- Duo's Gunloc's winner's line cut short in its program ("... SURVIVE BASIC", no stop): written whole, "... BASIC
  TRAINING.", a column left of Duo's 4 to fit (45 letters). The beaten's lines right of their portraits (column 24)
  moved two columns right, Duo's own and the new wrestlers' (asked 2026-12-11).
- The result after a draw (two draws, the second the tie break's: no contest): no one won, and the first team's two
  are beaten too, Duo's art of them at lines 32-111, the same columns: eight boxes now, both halves and both rows (FF7F1C-23). The result's step
  begins with the ring still shown for about 50 frames: its tiles had been taken for a beaten wrestler's (Grater's
  portrait drawn twice under the winners); the boxes are looked at only once scroll screen 2 is at the result's
  scroll (FFC0, 0300). Checked with the judges' scores made equal (--poke FFCB50-FFCB53): Saber and Ortega, Grater and
  Haggar, a continue after (free play, and a coin); the select after it clean.
- The continue screen: a new wrestler's stance kept in his box (16-160 across, or 224-368): Black Widow's stood out of
  it on the left.

## Frames paired by animation (2026-12-10)

- Asked: the new wrestlers' frames jumped about (an idle loop that made no sense, a punch with no reach); frames must
  follow on from each other. frames.py pair pairs frame by frame (likeness, with a weight on frames that follow each
  other): ~60% of a move's frames followed on at best.
- Each game's record says which animation a wrestler plays and which step of it: Duo +12 (the script's address),
  +16 (the step, 4 apart), +18 (its count), +1C (the frame); Ring of Destruction +40, +44 (8 apart), +46, +4C. No field
  says which move it is in both games' terms, so animations are matched by their steps: tools/anims.py extract (a
  capture's animations, their steps' frames, holds and movement) and align (each Duo animation of the template given
  the new wrestler's animation that fits it best in order, steps held or skipped at a cost, scored on shape, reach back,
  forward and up, and movement; each Duo frame then the Ring of Destruction frame it was put with most). Same pairs files.
- Captures (work/mbombrd_rod/caps): Duo ladder runs as Biff, Grater and Jumbo (their partners Gunloc and others);
  Ring of Destruction one endless match each for Saber, Black Widow, The Wraith and Ortega (rod_*.txt movies: neither
  takes damage, the clock stopped, random moves), traced FF7000-FF8FFF. Libraries rebuilt from them (Jumbo's frames
  212 -> 554).
- Saber's walk is now his walk in order, his punches reach, a fall stays down; The Wraith's walk is his, and an
  animation of Jumbo's that had no pair (drawn as Jumbo) has his frames.
