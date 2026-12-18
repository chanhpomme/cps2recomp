# Muscle Bomber Duo x Ring of Destruction

> Part of **[CPS-2 Recomp](../../README.md)**: one download and one launcher for every Capcom arcade game this
> project has ported. This page is about Muscle Bomber Duo x Ring of Destruction; the [main page](../../README.md) says how
> to download and play.

The project's own mix of two Capcom wrestling games: *Muscle Bomber Duo: Ultimate Team Battle* (1993, CPS-1) played as it
is, two wrestlers against two with up to four players, in the rings and colours of its sequel *Ring of Destruction:
Slammasters II* (1994, CPS-2). Not a game Capcom made: a port of Muscle Bomber Duo that borrows from Ring of
Destruction, made by static recompilation for macOS, Linux (Steam Deck included) and Windows.

> **Early.** Matches play, here and online. The rings' music has not been listened to by a person yet, and nobody has
> played it through by hand.

**No game files are included.** You need your own copies of both games: the arcade ROM sets `mbombrd` (World 931206) and
`ringdest` (Europe 940902), from boards you own, side by side. This project cannot help you get them.

This project is not affiliated with, endorsed by, or sponsored by Capcom. *Muscle Bomber*, *Ring of Destruction* and
*Saturday Night Slam Masters* are trademarks of Capcom.

![A team match](../../docs/screenshots/mbombrd_rod/play.png)

## What it is

Muscle Bomber Duo's program, translated ahead of time into C++ as in [its own port](../mbombrd/README.md), plays the game:
its ten wrestlers, its moves, its computer players, its teams, its screens, up to four players, online. Ring of
Destruction's set is loaded beside Duo's, and its board runs alongside for its rings:

- **Ring of Destruction's rings** and arenas, a ring for each of the ladder's ten matches: Oni's, Biff's, Titan's,
  Grater's, Stingray's, Haggar's, Gunloc's, Jumbo's, Scorpion's, then Ortega's for the last; or always one, chosen on
  the Stage page. Duo's wrestlers stand on its mat.
- **Each ring's own music**, Ring of Destruction's, in place of Duo's match tunes.
- **Ring of Destruction's colours**: each wrestler in its player 1 outfit. When the same wrestler is on the screen more
  than once, the second wears its player 2 outfit, and a third and fourth two of Duo's own, picked to go with those.
- **Straight into the ring**: Duo's entrances before a match are left out (an option brings them back).
- Duo's own rings and music are an option (Stage page).
- From Muscle Bomber Duo's port: free play, straight to the title, cheats, the test menu, online play.

How it was made is in [PROGRESS.md](PROGRESS.md) and the plan, [docs/plans/DUO-RING.md](../../docs/plans/DUO-RING.md).
