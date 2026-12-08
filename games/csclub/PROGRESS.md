# Capcom Sports Club: progress and map

The port of `csclub` (Capcom Sports Club, Europe 971017, CPS-2). This page is the map of the game: what is where in
its memory, its code and its ROM, and how each thing was found, so that it is not looked for again. The same addresses
are named in [src/csclub.h](src/csclub.h), which the sources use.

## Where it stands

- Builds and runs: 73,766 68000 instructions translated (5,400 entries from `make explore` and play), the sound
  program's 4,568, nothing left to the interpreter in a 4,000-frame run.
- **Soccer only** (`soccer_only`, Game, on in the Enhanced preset; [src/game.cpp](src/game.cpp)): Kick Stars as a game
  of its own. The title shows Kick Stars' logo in place of Capcom Sports Club's, on soccer's green background (pattern
  and map), without the three characters, the pieces that build the old logo or the "STARRING" line; it fades in from
  white in Kick Stars' colours, with no voice in the attract mode (neither EB at the flash nor the 40/60 voice). The menu
  (a coin in), silent on the board, says "Kick Stars!" (E7) in place of the 40/60 voice, then plays the attract mode's
  music (1) 75 frames later (both written into the sound queue: `QueueSound`; the wait is in the state). Start goes
  straight to the mode select: the game select chooses soccer by itself, and it and Kick Stars' logo screen are run
  unseen (`SetFastForward`, kept in the state). The mode select shows only Kick Stars' little logo (Capcom Sports Club's,
  bottom left, is passed over).
- Not done: buttons are named `A | B | C` (not yet checked against the game); no cheats, board options, modes,
  README, movies; `check-rollback` and `check-online` not run.
- Not verified: what the select does once soccer is cleared (the cursor is kept on soccer: the board would move it
  to a sport left); the unseen run in the window (headless shots show every frame); `check-rollback` passes but its 3,000
  frames do not reach Start.

## The ROM set

| Part | Files | Notes |
| --- | --- | --- |
| Program | `csce.03a`-`csce.07a` | 5 × 512 KB, 000000-27FFFF; `code_end = 280000` |
| Graphics | `csc.73`-`76`, `63`-`66`, `83`-`86`, `93`-`96` | 16 × 512 KB in four groups of four, starting at **800000** (`@800000`) |
| Sound program | `csc.01` | 128 KB |
| Samples | `csc.51`-`csc.58` | 8 × 512 KB, one after another |
| Key | `csclub.key` | |

The clone `csclub1`'s 2 MB `csc.14m`, `.16m`, `.18m`, `.20m` are `csc.73-76`, `.63-66`, `.83-86`, `.93-96` joined, and
its `csc.11m` + `csc.12m` are `csc.51-58` joined. The graphics fill the board's second bank of sockets (14m-20m), so
the game's tile numbers count from 800000: without `@800000` every tile reads blank and the picture is black (the
palette and the layers were all right; it was the first thing that went wrong).

## Work RAM (A5 = FF8000)

| Address | Size | What |
| --- | --- | --- |
| `FF00B8` | word | Game select cursor: 0 tennis (left), 1 soccer (middle, the start), 2 basketball (right). `-0x7F48(a5)` |
| `FF8BA0` | byte | Sports cleared this credit: bit 0 soccer, bit 1 tennis, bit 2 basketball; 7 all. `0xBA0(a5)` |
| `FF8AE9` | byte | Credits (`FF8C21` counts coins) |
| `FF9152` | 0x400 | The sound queue: 16-byte entries (+0 code, +2, +4 words, +6 place: 0x10 the middle, +7, +8 long), write index `FF8AFA`, read index `FF8AFC` (`005F8C`) |
| `FF8BE5`, `FF8BE2`, `FF8BDE` | bytes | Sounds taken if any is set (`005F78`; `006020` looks at the last two: the demonstrations' sound, a game played) |
| `FF8C18` | byte | Music not taken (`005E90`) |
| `FF8BF2` | byte | The sport chosen: 0 soccer, 1 tennis, 2 basketball (also set by the attract mode). `0xBF2(a5)` |
| `FF8BDB` | byte | The map is the sport's (else Capcom Sports Club's blue, 3). `0xBDB(a5)` |
| `FF8B4E` | byte | Set (`st`) when the palette in video memory changed |
| `FFD03E` + n × 0x80 | 0x80 | Object slots (A6 in their code), below |
| `914000` | | Palette: page 0 objects, 1, 2 scroll 2, 3 scroll 3 (0x400 each; a palette is 16 words of brightness+RGB) |

### An object slot (A6)

| Offset | Size | What |
| --- | --- | --- |
| `+00` | byte | In use |
| `+01` | byte | Shown (the draw lists take it only with `+00` and `+01`: 011CA0-011D26) |
| `+03` | byte | Which of its kind (the select's panels: their place, as the cursor) |
| `+12` | long | Frame record being drawn (ROM) |
| `+16` | long | Animation script's next step (6-byte steps: frame long, time word) |
| `+20`, `+24` | word | x, y (objects: screen x + 0x40) |
| `+2E` | byte | Palette override (negative: low 3 bits, 03C584) |
| `+2F` | byte | Added to every piece's palette (03C726; Kick Stars' logo sets 0x16) |
| `+30` | long | Its routine |

## Code

| Address | What |
| --- | --- |
| `011BBC` | Animation stepper: the next script step's frame into `+12`, the script on into `+16` |
| `011CA0`-`011D26` | Put A6 on one of the draw lists if in use and shown |
| `011D28` | Take a free object slot (A0; Z set when none) |
| `03C552` | **Draw one object** from its frame record: count from the frame's object budget (`0xC70(a5)`), then the writer chosen by the record's second word (jump at `03C5A4`: 0 → `03C612`, 4 → `03C6DE`, 8 → `03C67A`), which writes the pieces to the object list (A4). Its `rts` at `03C5A2` is how an object is skipped. Hooked: `DrawObject` |
| `03C6DE` | Frame writer type 4: block objects, positions from the long after the count |
| `0029A2` | Game select, each frame: input (`002E68`), then left/right by the jump table at `0029BE` (indexed by `FF8BA0`: one sport left → no movement) |
| `0029DE` | Game select left/right: right `002A3A`, left `002A64`, both past cleared sports. Hooked: `SelectMove` |
| `002782`-`0027A4` | Game select start: cursor 1 (soccer), else the first sport not cleared |
| `002EB4` | Cursor place → sport's bit in `FF8BA0` |
| `001E12`, `001F18` | Clear `FF8BA0` (a game begins) |
| `0026E4` | The select task's step (`+0x10`): 0 `002700` game select set up (hooked: `SelectSetUp`, the unseen run begins), 4 `00295A` game select, 8 `002B12` a sport chosen, 0xC `002B96` mode select set up, 0x10 `002C60` mode select, 0x14 `002D22` |
| `0029A6` | Game select: the controls just read into D7 (buttons bits 4-6 choose at `0029F0`). Hooked: `SelectButtons` (a button) |
| `002C7C` | Mode select: its controls read, each frame it is up. Hooked: `ModeSelect` (the unseen run ends) |
| `002B96` | Mode select's objects: routines `36C2` (Kick Stars' logo screen), `30C8`, `33DC`, `354E` |
| `0036C2` | Kick Stars' logo object: palettes from the table at `003782` (by sport) into `0x16`-`0x19`, `+2F` = 0x16. With `+2` = 1 (made at `002BA2`) the mode select's little corner logos: index 1 Capcom Sports Club's (x 128, frame `00399C`, hidden), index 0 the sport's (x 384) |
| `006020` | **Ask for a sound** (D0), if the demonstrations' sound is on or a game is played (`FF8BE2`, `FF8BDE`); `00602C` queues it (`005F8C`). `0060AE` the same with place/volume in D1-D4; `005E90`, `006040` others. One small routine a sound at `0061DE`-`006450` |
| `0062D8` | The title's sound as its logo is made (EB, by `0060AE` with D1 0x10, D2 7, D3 0x10, D4 0x40), called from `01D410` |
| `0060AE` | A sound with its queue fields: entry +0 code, +4 D2, +6 D1, +7 D3, +8 D4 (`006020` puts 0 at +4, 0x10 at +6 and leaves +7/+8 as the last entry had them). Hooked: `TitleLogoSound` (EB not asked for) |
| `006302` | The title's voice: 40 then 60 (by `006020`), when a title object's countdown (`+2C`, `01D37C`) ends: as the attract title is done (~2760) and ~60 frames after a coin brings the title back. Hooked: `TitleVoice` (not said; with a credit in, E7 and, 75 frames later, music 1, both into the queue) |
| `005E90` | **Ask for music** (D0), unless `FF8C18`; `005F78` then the queue |
| `0063FC` | A sport's name said (table `006418`: E7 "Kick Stars!", E8 tennis, E9 basketball), when one is chosen (`002A24`) |
| `005A24` | Start a task (D0: type in the high word, a value in the low); `0011BE` waits D0 frames (`trap #3`) |
| `012190` | The title's (and game select's) background: map palette by `0123BA`, pattern by `01243C` with 3 |
| `01243C` | Scroll 3's pattern and palette for the background in D0 (0 soccer ... 3 Capcom Sports Club's; tilemaps `010C38`, palettes `007B54`, table `0124B8`). Hooked: `Scroll3Background` (3 → 0) |
| `0123C8` | Scroll 2's map palette for D1 (table `01240E`: 0 `007394` green, 3 `007354` blue; `0123BA` picks 3 unless `FF8BDB`). Hooked: `Scroll2MapPalette` |
| `02639E` | Palettes from ROM into page 0 (A0 colours, D0 first, D1 count; brightness kept); `0263A8`, `0263B2`, `0263BC` pages 1-3. Hooked: `LoadObjectPalettes` (the title logo's 8 → Kick Stars' 4 + the rest) |
| `025D9E` | The title's fade from white (table `0260EA`, as data), a step `025DDA` (A2 colours, A1 dest, D5 palettes, D7 white added per channel). Hooked: `FadeFromWhite` |
| `025E36` | Fade to black (brightness down by the table at `025EA8`); `005B..`-`005D..` a brightness fade task |
| `0265DA` | Every colour of a page to full brightness |

## ROM assets (frame records)

A frame record: word piece count, word writer type, word, then (type 4) word count, long positions table, and the pieces
(tile word, attributes word: bits 8-11 width-1 and 12-15 height-1 in 16-pixel blocks, 0-4 palette).

| Address | What |
| --- | --- |
| `1FB4EE` | Title: "STARRING" (tile `638B`, 5×1) and "BASKETBALL TENNIS & SOCCER" (`63B0`, 16×1), palette 3. Script step at `01D5F4` (title scripts from `01D53A`, word offsets at `01D540`) |
| `1FBCE6` | Title: Capcom Sports Club's logo (46 pieces, palettes 0-6), the end of the logo's script (`01D552`); built by pieces with indices 1-10 (`1FB776`, `1FB7AE`, `1FB572`...) |
| `1F8954`, `1F8974`, `1F8920` | Title: the basketball, tennis and soccer characters (indices 11, 12, 13) |
| `1FBF6A` | Kick Stars' logo, "KICK STARS / CAP'S MINISOCCER" (87 pieces, palettes 0-3 + `+2F`), at x 256, y 144 |
| `009994` | Kick Stars' logo palettes for soccer (4); `009A14` tennis's, `009914` basketball's logos |
| `009814` | Title logo's palettes (8) |
| `007354`, `007394` | Map palettes: Capcom Sports Club's blue, soccer's green |
| `007BF4`, `007C34` | Pattern palettes: Capcom Sports Club's, soccer's (`007B54` + the table's offset) |
| `010C38` | Pattern tilemaps (by `0124B8`): soccer's tiles `056D`-`0584`, the club's `0569`-`0574` |
| `1F7DC0` | Game select: tennis panel, border + picture + logo, 88 pieces (object `2F24`, index 0) |
| `1F7D00` | Game select: soccer panel, 100 pieces (index 1) |
| `1F7C30` | Game select: basketball panel, 92 pieces (index 2) |
| `1F6E0C` | Game select heading "GAME SELECT" (object `354E`) |
| `003692` | "INSERT COIN" / "JOIN IN!" (object `354E`) |
| `0034CC`, `003520` | Game select countdown digits (object `33DC`) |
| `02F800`-`030100` | Debug menu text (OBJECT/SCROLL/BLOCK TEST, HIT MAKER, per sport); not the operator's test menu |

Graphics tiles seen: game select panels `5524`-`55E0` (borders `55A5`-`55A8`), "CLEAR!" letters `2950`-`295A` (palette
`1A`), title logo `62BB`-`6420`, title characters `57D3`-`582A`.

## Sounds seen

Music (by `005E90`, logged before its check):

| Code | What | When |
| --- | --- | --- |
| `26` | Opening, 7.5 s | Start of the attract mode (frame 472) |
| `1` | The attract mode's music, plays on | From the sport previews (1752) through the title, which fades it out (~3600) |
| `2` | Plays on | After the demonstration (4330): the winnings and rankings |
| `3`, `4`, `7`, `8`, `9`, `A` | Play on | Not yet placed (the games') |
| `5`, `6` | Short | |

The attract mode's demonstrations (soccer, then tennis...) have no music, only the games' sounds. The menu (the title
with a credit in) has none either: a coin stops the attract mode's (FFFF and 1 by `005F78`).

Sounds:

| Code | When | Through |
| --- | --- | --- |
| `E0` | A coin | `006246` |
| `E1`-`E4` | Game select cursor moves and choice | `006202`, `00621A` |
| `E7`, `E8`, `E9` | "Kick Stars!" (E7 confirmed by ear, alone), tennis's and basketball's names, when a sport is chosen | `0063FC` |
| `EA`, `EC` | Title: the old logo's pieces flying in (frames ~2421, ~2437 of a cold start) | `0062B8`, `0062C8` |
| `EB` | Title: as the logo is made, with the white flash (~2554); loud | `0062D8` |
| `40`, `60` | Title: its voice, ~1.7 s each, at its end (~2760) and after a coin | `006302` |
| `46`/`49`, `67`/`6A`, `48`/`4B` | The attract mode's previews of soccer, tennis, basketball, ~1 s each (tables `006408`, `006410`) | `0063CC`, `0063E0` |
| `42` | Mode select | `006358` |
| `0x1xx`, `0x2xx` | The games' sounds (player 1, 2), with a place | `006040` |

## How things were found (for the next ones)

- **Screens at a frame**: `--headless --frames N --shot-every N:prefix` (PNG), with `--movie FILE` for input (lines
  `frame p1 p2`, hex bits: right 1, left 2, down 4, up 8, buttons 10/20/40, Start 400, Coin 800). Coin at 900 and
  Start at 1000 reach the game select by 1190. A contact sheet: `ffmpeg -pattern_type glob -i 'f_*.png' -vf tile=6x5`.
- **Memory at a frame**: `--dump-ram N:file` writes work RAM, `.video`, `.objects` (both banks of the object list:
  x, y, tile, attributes words) and `.regs` (CPS-A, CPS-B, object registers, little-endian words).
- **A variable**: dumps at frames that differ only by one input, then the bytes that follow it (the cursor).
- **Who writes something**: `--cpu interp --watch-writes LOW-HIGH` with `CPS2RECOMP_WATCH_REPORTS=100000000` (the
  default 2,000 reports are used up by the start's memory test). Object RAM is `700000`-`70FFFF`: watching it for a
  tile number found the frame writer.
- **What draws an object**: from its tile in `.objects`, the frame record in `work/csclub/program.bin.data` (the
  program as data reads see it), the RAM long that points at the record (the slot's `+12`), the routine that loads it.
  A hook on `03C552` printing A6's slot (`+30`, `+03`, `+12`) lists every object drawn in a frame.
- The translator's listing is `work/csclub/program.lst` (`>` marks a block start: a hook must be at one).
- **Data read PC-relative** (`lea x(pc)`, `move x(pc,dn)`) is in `work/csclub/program.bin` (the deciphered program);
  other data reads are in `program.bin.data`. A table read the wrong way looks like noise. (`0260EA` is read as data,
  `003782` PC-relative.)
- **Which sound is which**: a temporary hook on `00602C` and `0060AE` printing D0 and the frame; then a hook that
  returns at once for chosen codes (muting them) and `--audio-dump`, its level in 10-frame bins against the run with
  nothing muted (Python's `wave`): a code's bins drop where it plays. EA and EC are 30-40 frames each, EB the loud
  burst at 2550-2590. **What a code is alone**: write it into the sound queue (`FF9152` + the write index `FF8AFA`, which
  moves on by 0x10, masked 0x3F0, unless it would meet the read index `FF8AFC`) from the frame hook at a silent moment
  (the menu after a coin is silent), then the dump's level: music plays on, a voice ~1.7 s, a jingle ~1 s. A track that
  replaces another cannot be found by muting it (the one before plays on). Clips to listen to: `ffmpeg -ss SECONDS -t 2.6 -i dump.wav clip.wav` (frame / 59.637 s).
- **The title's objects at a frame**: a temporary print in the `DrawObject` hook (handler, index, frame, script).
- Strings are not ASCII in the game's screens (they are graphics); ASCII is only in the debug menus.
