# Muscle Bomber Duo × Ring of Destruction

A game of its own (`games/mbombrd_rod`) that plays exactly as Muscle Bomber Duo does (2 on 2, up to four players, CPU
teams) with Ring of Destruction's wrestlers, rings and look. Decided on 2026-12-09.

> **2026-12-17:** made smaller. Ring of Destruction's own four wrestlers and its screens are out; what is left is its
> rings, their music and its colours on Duo's ten (games/mbombrd_rod/PROGRESS.md, "Now"). The plan below is the
> first version's.

## Why Duo's program, not Ring of Destruction's

The two games are made from different programs (`tools/portmap.py` found nothing in common) on different boards: Duo
is a CPS-1 with QSound, Ring of Destruction a CPS-2. They also play differently, which a RAM trace of each game's
versus movie shows:

- Duo's wrestler record (`FF8FFE + n*0x200`) has `+26` across the ring, `+2A` height (56 on the mat) and `+2E` depth
  into the ring (128 to 188, moved a unit at a time, independently of height): wrestlers walk anywhere on the mat.
- Ring of Destruction's (`FF8000`, `FF8400`) has `+10` across and `+14` height, and nothing else that moves like a
  place: a side-on fighting game on one line.

So Duo's program runs the game, untouched where it can be, and Ring of Destruction gives the pictures.

## What it is

- **A game of its own** in the launcher, built from Slam Masters' sources as `mbombrd` is (`sources = slammast`), with
  `ringdest` as a second set it needs (`extra_set`). The `ringdest` port stays Ring of Destruction's 1v1 game.
- **Duo's rules**: its movement, ropes, pins, team moves, CPU teams, ladder and endings, as its program has them
  ("Duo's rules, measured" below).
- **Players**: what Duo allows, up to four, and the computer for the rest.
- **Controls**: Duo's three buttons, Attack | Jump | Pin. A punch and kick split may come later as a mode.
- **The roster**: all 14 of Ring of Destruction's. Duo's ten are all in it (Biff, Gunloc, King Rasta Mon, Oni, Titan,
  Stingray, Haggar, Grater, Jumbo, Scorpion); Black Widow, Saber, Ortega and Wraith are Ring of Destruction's alone.
  - A wrestler both games have keeps Duo's moves, in Ring of Destruction's colours: Ring of Destruction draws him with
    Duo's own pictures (below), so that is all he needs. Ring of Destruction's own moves for him, and the frames it
    added for them, come later.
  - One only Ring of Destruction has gets Duo's moves and computer play of the Duo wrestler nearest in style, and his
    own Ring of Destruction specials. Chosen 2026-12-09, from how alike their frames' shapes are (each one's most seen
    frames against each Duo wrestler's best match; close scores, so a guide only): Saber plays Biff's moves, Black Widow
    Gunloc's, Wraith Jumbo's, Ortega Grater's. They stay reskins of those (decided 2026-12-09), with attributes of their
    own, balanced for this game from Ring of Destruction's data (games/mbombrd_rod/src/roster.h says how each was found):

    |              | Weight | Height | Width | Damage taken | Walking speed | Power |
    |--------------|--------|--------|-------|--------------|---------------|-------|
    | Saber        | 5      | 73     | 14    | x0.97        | x0.76         | x1.05 |
    | Black Widow  | 5      | 70     | 14    | x1.06        | x1.00         | x1.05 |
    | Wraith       | 8      | 85     | 22    | x0.97        | x0.74         | x1.05 |
    | Ortega       | 7      | 82     | 26    | x0.93        | x1.23         | x0.90 |

    Duo's own per-wrestler values are its body's width, height, weight class and a second size (its table at 044A30);
    there is no power, speed or health per wrestler in Duo (health is 255 for all; damage is each move's). Damage taken,
    walking speed and power are new: scales this game's sources put on Duo's own.
  - Hit boxes stay Duo's, moved by hand only where the new picture is plainly off: the balance stays Duo's.
  - Team moves: Duo's own where both partners are Duo's; one made of each one's own frames for a team with a Ring of
    Destruction wrestler.
- **The look**: Ring of Destruction's rings, character select, endings' art; the sound Duo's (decided 2026-12-10). The panel is Duo's own (its four bars), each face Ring of Destruction's portrait of that wrestler (decided
  2026-12-09; its portraits are 32 x 32 as Duo's faces are, and have three faces each: neutral, shouting, hurt).
- **Online play, save states, replays and cheats** from the start: the game's state stays Duo's alone, and the
  pictures are worked out from it.

## How the pictures are made

- **The tiles**: both boards' graphics are 16x16 tiles of 128 bytes the same way (`machine/romset.cpp`), so Ring of
  Destruction's decoded graphics are drawn as they are. Its 18 MB (0x24000 tiles; its wrestlers use tiles up to
  0x23E66) are loaded beside Duo's 6 MB.
- **The reach**: a CPS-1 object's tile is 16 bits and goes through `gfx_map`, 8 MB at most. The CPS-2's `extra_set`
  path marks objects drawn from the extra set (`objectsFromExtra`), but only CPS-2 drawing reads it. It is to be
  carried to the CPS-1's: `Video::DrawObjectsCps1`, the native video's CPS-1 objects and the GPU picture's.
- **The same pictures**: Ring of Destruction's graphics hold Duo's at the same tile numbers (37,055 of Duo's 49,152
  tiles, nearly all of 01000-09FFF, where the wrestlers are). In a run of Duo, 4,389 of the 4,391 tiles its wrestlers
  drew are the same in Ring of Destruction; every tile of Biff's 111 frames is. Ring of Destruction drew the ten again
  only for what it added (Biff: about half the time in a run of its ladder is in frames Duo has not, its own moves).
  So the shared ten need no swap: their colours make them Ring of Destruction's (found 2026-12-09, pairing Biff).
- **The swap**, for the four only Ring of Destruction has (and later its own moves): as the object list is taken (the
  vertical blank), the objects of the Duo wrestler whose moves he plays are replaced by the Ring of Destruction frame
  paired with the Duo frame shown. The pairs are a data file per wrestler (`games/mbombrd_rod/frames/<name>.txt`), made
  by `games/mbombrd_rod/tools/frames.py guess` (by shape) and confirmed by a person.
- **Palettes**: both boards have 32 object palettes of 16 colours, the same format. Duo draws wrestler n with palette n
  (0-3); Ring of Destruction draws its two with palettes 0 and 2, from ten a wrestler in its program (17CE0A + (10 *
  wrestler + v) * 32: v 0 the first colours, 1 the second, then flashes). Both games number the shared ten alike (Biff 0,
  Gunloc 1, Oni 2, Titan 3, Stingray 4, Haggar 5, Grater 6, Rasta 7, Jumbo 8, Scorpion 9); Ring of Destruction's own are
  Saber 10, Black Widow 11, Wraith 12, Ortega 13 (its record's +31). Duo's own pictures in Ring of Destruction's colours
  already look right: the two games lay a wrestler's colours out alike.
- **The panel**: Ring of Destruction's portraits are scroll screen 1 tiles (8 x 8), 4 x 4 for a face, each wrestler's at
  its own place in its graphics (src/faces.cpp's table, found from its panel), coloured by its scroll colours' set at
  18798E (by wrestler, 09F72A's order; the second player's 20 hex on). They go into Duo's own face tiles.
- **The rings**: shown as other games' stages are (`fight/guest_stages.h`): Ring of Destruction's board run beside
  Duo's as a guest (`games/ringdest/guest.h`), held in a two-player match of its own on the ring wanted, its fighters
  and panel not drawn, its camera set where Duo's is. Over it go Duo's wrestlers, shadows and props (its objects but its
  ring's front posts) and its panel (scroll screen 1); Duo's ring and crowd (scroll screens 2 and 3) are not drawn. Its
  ring is drawn from the side, with nothing in front: its camera is kept at its lowest and Duo's
  wrestlers are drawn on its mat by depth (60 deep onto its 40; play unchanged), the camera rising only for a high
  throw. A match is in the other team's first wrestler's home ring, as Ring of Destruction's is in the second
  player's. The music is Duo's own, its match tunes too (decided 2026-12-10, after its rings' music was tried in place
  of Duo's match tunes: Ring of Destruction's music is not heard).

## First slice

One wrestler both games have, in Ring of Destruction's pictures alone, a whole 2 on 2 match on one Ring of
Destruction ring, with Duo's sound. Then the rest of the roster, the rings, the life bars and the sound.

Done (2026-12-09): the ten shared wrestlers in Ring of Destruction's colours, every match in one of its 14 rings, Duo's
sound. Next: the life bars (four, from Ring of Destruction's art), its four own wrestlers, its music.

## Duo's rules, measured

From Duo's port with free play, movies of 1 to 4 players and `--auto` runs, RAM traced every frame (2026-12-09).

- **The record** (`FF8FFE + n*0x200`): `+03` the wrestler (Biff 0, Gunloc 1, Oni 2, Titan 3, Stingray 4, Haggar 5,
  Grater 6 by inference, Rasta 7, Jumbo 8, Scorpion 9: not the select screen's order); `+7B` who plays him (1-4 a player,
  0 the computer). `FFA008`: bit 0 someone plays, bits 1-4 players 1-4.
- **Teams by slot**: players 1 and 2 are one team (records 0 and 1), 3 and 4 the other (2 and 3); the computer plays
  the empty slots. One player picks his wrestler and his computer partner. A player joining mid-match ("Here comes a new
  challenger") takes his slot's record and the match is picked again. The same wrestler may be on both teams, or twice
  on one.
- **All four in the ring at once**, from the bell; there is no tagging and no apron.
- **Winning**: a wrestler is out only when pinned (health 0 alone does not do it); he walks out to the front of the ring
  and lies there. The match goes on with the others. At time over the team with more wrestlers left wins; even, it
  looks like health decides; all even, a draw and a replay with a minute's clock. A 3:00 match is 9,001 frames. That a
  team pinned out before time ends the match at once is inferred, not seen.
- **After a match of players against players** the losers drop out and the winners go on against the computer.
- **No ring outs** were seen: wrestlers in play stay on the mat (height 56 up, depth 128 to 189); only the pinned are
  below it.

## Not known yet (the slice finds out)

- Whether ring outs or rope bounces exist at all (none in about 27,000 frames of made-up play).
- Whether Duo's flashes and effects drawn with a wrestler's palette look right in Ring of Destruction's colours.
- That Scorpion is Ring of Destruction's 9 (he is not in its attract show: the one number left).

## Done so far

- This plan.
- `games/mbombrd_rod`: Duo's program with `ringdest` as its extra set; it builds and runs Duo's movies.
- A CPS-1 game's entries can be drawn from the extra set's tiles (`Video::extraTiles`). With a Ring of Destruction
  object list drawn over Duo's versus movie, `--video check` and `--video gpu-check` find the board's picture, the native
  one and the GPU's the same on every frame (3,500 frames).
- Ring of Destruction's colours on Duo's wrestlers, only while each
  is in play (player select and the versus screen draw portraits with the same palettes): the same on all three
  pictures, and online play's rollback leaves the same states.
- Ring of Destruction's rings behind Duo's matches (`games/mbombrd_rod/src/stages.cpp`), each of the 14 seen; on by
  default, Duo's own with the "Muscle Bomber Duo's rings" feature.
- Each game's frames gathered from a run (`games/mbombrd_rod/tools/frames.py`): both games' cameras and anchors found, a
  frame's pieces placed from the point under the wrestler's feet, so a Duo frame and a Ring of Destruction one line up
  without any hand placing to start from.
