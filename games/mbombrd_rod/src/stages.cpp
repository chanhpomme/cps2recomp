// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy
//
// Muscle Bomber Duo x Ring of Destruction's rings: a Ring of Destruction ring, with its music, behind Duo's match
// (fight/guest_stages.h, docs/plans/DUO-RING.md), Ring of Destruction's board run beside Duo's as a guest (game.cfg's
// guests; games/ringdest/guest.h). Here is what is Duo's: its camera, which ring each match has and when it is shown,
// what of its picture is laid over the other ring, and its entrances before a match, left out.
//
// Duo's camera: FF8D22 across (about 0EC-1EC in its matches), FF8FF4 down (decimal 150-194: the larger, the lower its
// ring is drawn; Ring of Destruction's is kept at its lowest, OnTheRing). Its layers: objects (its wrestlers, colour sets
// 00-03; their shadows, 07; what they pick up, 13), scroll screen 1 (its panel: the faces, bars, clock), 2 (its ring) and
// 3 (its crowd). Colour sets 19, 1E and 1F are its ring's front posts and ropes, objects of its stage.
#include "family.h"
#include "game.h"
#include "lift.h"
#include "guest_stages.h"
#include "machine.h"
#include "duo.h"

#include "../../ringdest/guest.h"

#include <algorithm>
#include <cstdlib>
#include <iterator>
#include <vector>

namespace cps2recomp::slammast::family {

namespace {
    constexpr uint32_t kCameraX = 0xFF8D22, kCameraDown = 0xFF8FF4;
    constexpr int kCameraLeft = 0x0EC, kCameraRight = 0x1EC;
    // Ring of Destruction draws its ring from the side: at its camera's lowest its mat is seen from line 180 (under its
    // bottom rope) to the picture's bottom, and there is nothing of its ring below that (no apron, no front ropes). Its
    // camera is kept there, and Duo's wrestlers are drawn on that mat instead of on Duo's: Duo's mat is 60 deep (depth
    // 128 its front to 188 its back), where a wrestler's feet are on line FF8FF4 + 184 - depth; each wrestler's objects
    // (and his shadow's) are moved so that his feet are on Ring of Destruction's, depth 188 on line kMatBack and 128 on
    // kMatFront, his height above the mat as it was. What is drawn only: Duo's play is as it was.
    constexpr int kMatBack = 182, kMatFront = 222, kDuoBack = 188, kDuoFront = 128, kDuoFeet = 184;
    constexpr uint32_t kDepth = 0x2E, kHeight = 0x2A, kAcross = 0x26;
    // (where Duo draws a wrestler's shadow, from his record: its middle across his place less its camera's, on by
    // this; its bottom this far under his feet's line on its mat; found from its object lists, 2026-12-10)
    constexpr int kShadowAcross = 53, kShadowBelow = 20;
    constexpr int kShadows = 0x07;
    // Its camera stays at its lowest but when a wrestler is thrown high: then it rises (as its own does for its own high
    // moves, up to 80), so that his head (about kTall above his feet) stays kTop lines below the picture's top, and
    // Duo's objects are moved down as far as it has risen (its place up, FF742E of its board)
    constexpr int kTall = 112, kTop = 24, kMostUp = 0x50, kOnTheMat = 56;
    constexpr uint32_t kRodCameraUp = 0xFF742E;
    // Rasta's monkey, on the top rope (drawn in his colour set, its own tiles): Duo's top rope is on line FF8FF4 - 78,
    // Ring of Destruction's on line 110 at its camera's lowest (in each of its rings, near enough); it is moved from the
    // one to the other, not with Rasta onto the mat
    constexpr int kDuoRope = -78, kRodRope = 110;
    bool Monkey(uint16_t tile) {
        return tile == 0x87DF || (tile >= 0x87E8 && tile <= 0x87EF) || (tile >= 0x87F8 && tile <= 0x87FF);
    }

    // A difference of two places in the list's 9 bits, the nearer way round
    int Wrapped9(int v) {
        v &= 0x1FF;
        return v >= 0x100 ? v - 0x200 : v;
    }
    // An object's place across, on one scale for the whole picture: the list's are 9 bits, wrapping at 200, and one
    // just off the picture's left (1C0-1FF, the picture being 40-17F) is taken as left of 0, not at the far right
    int Across(uint16_t x) {
        const int at = x & 0x1FF;
        return at >= 0x1C0 ? at - 0x200 : at;
    }

    // Where a wrestler's feet are drawn on Ring of Destruction's mat, at its camera's lowest
    int MatLine(uint32_t record) {
        const int depth = std::clamp<int>(static_cast<int16_t>(Ram16(record + kDepth)), kDuoFront, kDuoBack);
        return kMatBack + (kDuoBack - depth) * (kMatFront - kMatBack) / (kDuoBack - kDuoFront);
    }
    // How far up its camera is wanted: enough for the highest wrestler
    int Rise() {
        int rise = 0;
        for (int n = 0; n < kSlots; n++) {
            const uint32_t record = Record(n);
            if (WrestlerDrawn(n)) {
                const int top = MatLine(record) - (static_cast<int16_t>(Ram16(record + kHeight)) - kOnTheMat) - kTall;
                rise = std::max(rise, kTop - top);
            }
        }
        return std::clamp(rise, 0, kMostUp);
    }

} // namespace

bool InMatch() {
    // (the match's own steps: its round called (12), the wrestling (13), its end in the ring (14-16). Not the
    // select, the continue or the game over, where Duo's records can still be in play and its own screens show)
    const uint16_t step = Ram16(kStepAt);
    if (step < 12 || step > 16) {
        return false;
    }
    if (step >= 14) {
        return true; // (the match's end: its result called in the ring, whoever is still in play, "no contest" too)
    }
    for (int n = 0; n < kSlots; n++) {
        if (Ram8(Record(n)) & 0x80) {
            return true;
        }
    }
    return false;
}

namespace {
    // The ladder's rings, one for each of its ten matches (decided 2026-12-17), by Ring of Destruction's numbers
    // (ringdest_guest::kStageNames): Oni's, Biff's, Titan's, Grater's, Stingray's, Haggar's, Gunloc's, Jumbo's,
    // Scorpion's, Ortega's. Duo's match number is FF9FB8 (1-10, set on the select; found from ladder runs, 2026-12-11);
    // a versus game's is 1.
    constexpr uint32_t kMatchAt = 0xFF9FB8;
    constexpr int kLadder[] = {0, 1, 3, 4, 5, 6, 7, 11, 12, 13};
    constexpr int kMatches = static_cast<int>(std::size(kLadder));

    // The Stage page's choice of ring: the ladder's (the first), or always one of them
    constexpr const char *kRingFeature = "rod_ring";
    const std::vector<const char *> kRingChoices = {"The ladder's: a ring for each match", "Oni's", "Biff's", "Titan's",
                                                    "Grater's", "Stingray's", "Haggar's", "Gunloc's", "Jumbo's",
                                                    "Scorpion's", "Ortega's"};
    const std::vector<const char *> kRingIds = {"own",     "oni",    "biff",  "titan",    "grater", "stingray",
                                                "haggar",  "gunloc", "jumbo", "scorpion", "ortega"};

    // The ring wanted (Host::wanted): 1 + its number, 0 Duo's own
    int Wanted() {
        if (!InMatch() || FeatureOn("duo_rings")) {
            return 0;
        }
        if (const int chosen = FeatureValue(kRingFeature); chosen > 0 && chosen <= kMatches) {
            return 1 + kLadder[chosen - 1];
        }
        const int match = std::clamp<int>(Ram8(kMatchAt), 1, kMatches);
        return 1 + kLadder[match - 1];
    }

    // The match's colours of Duo's objects (the count of a pin, "PIN", its sparks...): the entrance leaves object colour
    // sets 4-10, 13, 14, 16, 19 and 1C-1F as its bank at 1828A8 has them (32 sets, one after the other), at full
    // brightness; skipped, some are still the versus screen's and the rest half faded. Put in at its end, once (a flag
    // in RAM the game does not use, so that a frame run again or a save state is the same), to the colours in video
    // memory as Duo writes them (its palette at 914000 in its matches)
    constexpr uint32_t kColoursOwed = 0xFF7F1A, kMatchBank = 0x1828A8, kPalette = 0x914000;
    constexpr uint8_t kMatchSets[] = {4, 5, 6, 7, 8, 9, 0xA, 0xB, 0xC, 0xD, 0xE, 0xF, 0x10, 0x13, 0x14, 0x16, 0x19, 0x1C,
                                      0x1D, 0x1E, 0x1F};

    // (the result's bonus figures orange: RegisterStages)
    bool TallyOrange(M68K &) {
        if (Ram8(0xFFCAD6) == 0x0E) {
            SetRam8(0xFFCAD6, 0x0C);
        }
        if (Ram8(0xFFCAD7) == 0x05) {
            SetRam8(0xFFCAD7, 0x01);
        }
        return false;
    }

    bool EntranceSkipped() {
        return !FeatureOn("duo_entrances");
    }
} // namespace

void OnTheRing(uint16_t *list, int &last) {
    const Machine *board = guest_stages::ShownBoard();
    if (!board) {
        return;
    }
    const int risen = static_cast<int16_t>(board->ram[kRodCameraUp & 0xFFFF] << 8 | board->ram[(kRodCameraUp + 1) & 0xFFFF]);
    // Each wrestler's move down (lines), and where his shadow is drawn (from his record: his place across, less Duo's
    // camera's, kShadowAcross on; his feet's line on Duo's mat by his depth, kShadowBelow under)
    int move[kSlots] = {}, shadowX[kSlots] = {}, shadowLow[kSlots] = {};
    bool in[kSlots] = {};
    const int down = static_cast<int16_t>(Ram16(kCameraDown));
    for (int n = 0; n < kSlots; n++) {
        const uint32_t record = Record(n);
        in[n] = WrestlerDrawn(n); // (one pinned or beaten too: out of play, drawn still)
        const int depth = std::clamp<int>(static_cast<int16_t>(Ram16(record + kDepth)), kDuoFront, kDuoBack);
        move[n] = MatLine(record) + risen - (down + kDuoFeet - depth);
        shadowX[n] = static_cast<int16_t>(Ram16(record + kAcross)) - static_cast<int16_t>(Ram16(kCameraX)) + kShadowAcross;
        shadowLow[n] = down + kDuoFeet - static_cast<int16_t>(Ram16(record + kDepth)) + kShadowBelow;
    }
    // Each shadow (Duo draws one as a run of entries in its colour set, on one line) given whole to the
    // wrestler whose shadow's place it is nearest: its pieces moved apart would break it. (Not the wrestler whose
    // drawn pieces are nearest: one lunging past his partner is nearer the partner's shadow, which then went with him
    // and was drawn at his depth)
    int owner[0x100];
    for (int at = 0; at <= last && at / 4 < 0x100; at += 4) {
        owner[at / 4] = -1;
    }
    for (int at = 0; at <= last && at / 4 < 0x100;) {
        if ((list[at + 3] & 0x1F) != kShadows) {
            at += 4;
            continue;
        }
        int end = at, left = 1 << 20, right = -(1 << 20), low = 0;
        // (one shadow: the entries after one another on the same line, side by side. Duo's are five (two pieces, a turned
        // double one, two more) or four (turned end pieces either side); a new shadow is not told by a turned piece)
        do {
            left = std::min(left, Across(list[end]));
            right = std::max(right, Across(list[end]) + 16);
            low = std::max(low, (list[end + 1] & 0x1FF) + 16);
            end += 4;
        } while (end <= last && end / 4 < 0x100 && (list[end + 3] & 0x1F) == kShadows &&
                 (list[end + 1] & 0x1FF) == (list[end - 3] & 0x1FF) && std::abs(Wrapped9(list[end] - list[end - 4])) <= 40);
        const int across = (left + right) / 2;
        int best = 1 << 20, n = -1;
        for (int k = 0; k < kSlots; k++) {
            if (!in[k]) {
                continue;
            }
            const int cost = std::abs(Wrapped9(across - shadowX[k])) + std::abs(Wrapped9(low - shadowLow[k]));
            if (cost < best) {
                best = cost;
                n = k;
            }
        }
        for (int k = at; k < end; k += 4) {
            owner[k / 4] = n;
        }
        at = end;
    }
    for (int at = 0; at <= last; at += 4) {
        const int set = list[at + 3] & 0x1F;
        int n = set < kSlots ? set : -1;
        if (set == kShadows && at / 4 < 0x100) {
            n = owner[at / 4];
        }
        // (the rest of Duo's objects, what the wrestlers pick up: down as far as its camera has risen)
        int by = n >= 0 && in[n] ? move[n] : risen;
        if (set < kSlots && Monkey(list[at + 2])) {
            by = kRodRope + risen - (down + kDuoRope);
        }
        const uint16_t y = list[at + 1];
        list[at + 1] = static_cast<uint16_t>((y & ~0x1FFu) | ((y + by) & 0x1FF));
    }
}

// The entrances (decided 2026-12-10: Ring of Destruction has nothing to show them in): between the versus screen and the
// match, Duo's main task's step 8 calls up the match (040030), then shows the place's name and fades (005F28 ...); steps
// 9 and 10 bring the wrestlers into its arena and ring, until 10 sees the flag FFCAD2 set (0248A2's); 11 goes on to 12,
// the match. Here, unless the feature brings them back: step 8 ends as soon as the match is called up (as it would
// end: FFC270 1, the fade FFA004 0F, then step 9), and step 10 finds its flag set at once; the screen is black meanwhile
// (src/rod.cpp). The game's own steps, the same on every machine: a match feature (online, the host's).
void EntranceColours(Machine &m) {
    if (!Ram8(kColoursOwed) || Ram16(kStepAt) < 12) {
        return; // (after the match's first frame, step 12's: there Duo sets them half bright, as it found them)
    }
    SetRam8(kColoursOwed, 0);
    for (uint8_t set : kMatchSets) {
        for (uint32_t k = 0; k < 16; k++) {
            const uint16_t colour = m.Read16(kMatchBank + 32u * set + 2 * k);
            m.Write16(kPalette + 32u * set + 2 * k, static_cast<uint16_t>(0xF000 | (colour & 0x0FFF)));
        }
    }
}

bool InEntrance() {
    const uint16_t step = Ram16(kStepAt);
    return step >= 8 && step <= 11 && EntranceSkipped();
}

void RegisterStages() {
    TheGame().features.push_back({"duo_entrances", "Stage", "Muscle Bomber Duo's entrances",
                                  "Before each match, Muscle Bomber Duo's own scenes: the place's name, the arena and the "
                                  "wrestlers coming into its ring. Off: the match starts at once.",
                                  kFeatureOwn | kFeatureMatch});
    AddHook(0x001D2C, "EntranceSkipped", [](M68K &c) { // (step 8, the match called up)
        if (!EntranceSkipped()) {
            return false;
        }
        // What the place's name (005F28, called here) does before it is shown: its match's place, FF8FFC, the match
        // number + 0F (the tenth's 1 + 0F, the champions' arena: the ending's ring is that place's, and was garbage when
        // it was left as it was), and the match's counts cleared
        const uint8_t match = Ram8(kMatchAt);
        SetRam8(0xFF8FFC, static_cast<uint8_t>((match == 10 ? 1 : match) + 0x0F));
        for (uint32_t a : {0xFFA038u, 0xFFA034u, 0xFFC3B6u, 0xFFA032u, 0xFFA036u, 0xFFC3B4u, 0xFFA21Eu}) {
            SetRam16(a, 0);
        }
        for (uint32_t a : {0xFFA0BCu, 0xFFA0BDu, 0xFFCAE3u, 0xFFCAE2u, 0xFFC45Eu}) {
            SetRam8(a, 0);
        }
        SetRam16(0xFFC270, 1);
        SetRam8(0xFFA004, 0x0F);
        SetRam16(kStepAt, 9);
        Return(c);
        return true;
    });
    // The match's result's bonus figures: Duo colours them by its place (FF8FFC), FFCAD6 the words' colour set and
    // FFCAD7 the figures', from its tables at 020550/70, orange (0C, 01) in most of its arenas and
    // blue (0E, 05) in some. Ring of Destruction's rings are shown, not its arenas: orange always (decided 2026-12-10).
    // Set twice, as the result starts (020590) and as its figures are counted (020A18): each time after
    // (the addresses written out: the translator finds a hook's in the sources)
    AddHook(0x0205AA, "TallyColours", TallyOrange);
    AddHook(0x020A32, "TallyColoursCounted", TallyOrange);
    AddHook(0x001DC2, "EntranceEnded", [](M68K &) { // (step 10: its flag, as the entrance's end sets it)
        if (EntranceSkipped()) {
            SetRam8(0xFFCAD2, 1);
            SetRam8(kColoursOwed, 1); // (the match's colours, put in by EntranceColours)
            // (what the entrance's end does besides, 022634: the place's number FF8FFC back from the entrance's (its
            // start adds 20 hex, 0222E2), else Duo's tables indexed by it are read past their end (the match's result:
            // its bonus figures in a colour set and turned, FFCAD6/7 from 020550/70))
            const uint8_t place = Ram8(0xFF8FFC);
            if (place & 0x20) {
                SetRam8(0xFF8FFC, static_cast<uint8_t>((place - 0x20) & 0x1F));
            }
            // (and its camera where the entrance leaves it, the ring's middle: else the match starts with it on the
            // ring's left corner, and it pans across as the wrestlers come in; Duo's two copies of it, the scroll
            // screens', FF8D20-2E, and those the match reads, FF8FF0-FA)
            for (uint32_t a : {0xFF8D20u, 0xFF8D22u, 0xFF8D28u, 0xFF8D2Au, 0xFF8FF0u, 0xFF8FF8u}) {
                SetRam16(a, 0x180);
            }
            for (uint32_t a : {0xFF8D24u, 0xFF8D26u, 0xFF8D2Cu, 0xFF8D2Eu, 0xFF8FF4u, 0xFF8FFAu}) {
                SetRam16(a, 0x0A0);
            }
        }
        return false;
    });
    // (on the Stage page; they change nothing of the game's play: online, each player sees the rings of their own choice)
    TheGame().features.push_back({"duo_rings", "Stage", "Muscle Bomber Duo's rings",
                                  "Matches are fought in Muscle Bomber Duo's own rings, with its own music, not Ring of "
                                  "Destruction's."});
    TheGame().features.push_back({kRingFeature, "Stage", "Ring",
                                  "Which of Ring of Destruction's rings matches are fought in: the ladder's, a ring of its "
                                  "own for each of the ten matches, or always the one chosen.",
                                  0, kRingChoices, kRingIds});
    guest_stages::Host host;
    // (every match is in one of Ring of Destruction's rings: its rounds made ready on their thread from the start, else
    // the first match would wait for its ring, a black screen of some seconds)
    host.always = true;
    host.cameraLeft = kCameraLeft;
    host.cameraRight = kCameraRight;
    host.camera = [](int &x, int &left, int &right, int &up) {
        x = static_cast<int16_t>(Ram16(kCameraX));
        left = kCameraLeft;
        right = kCameraRight;
        up = Rise(); // (at its lowest but for a wrestler thrown high: below it there is no ring; OnTheRing)
    };
    host.shown = InMatch;
    host.notTheStage = [](uint32_t, uint16_t attributes) { return (attributes & 0x1F) < 0x19; };
    host.panelLayers = 0x2;
    host.wanted = Wanted;
    // The music: in a Ring of Destruction ring, its own (its guest board's, from its round there) in place of Duo's
    // match tunes, 21-29 (decided 2026-12-17; the match's other sounds Duo's), at half its own level: Ring of
    // Destruction's matches are about 2.5 times as loud as Duo's
    for (uint16_t tune = 0x21; tune <= 0x29; tune++) {
        host.stageTunes.push_back(tune);
    }
    host.guestLevel = 0x8000;
    guest_stages::Register(host, {ringdest_guest::Description()});
}

} // namespace cps2recomp::slammast::family
