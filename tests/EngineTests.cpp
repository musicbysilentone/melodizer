// Unit tests for the MELODIZER engine. Build: see CMakeLists (target MelodizerTests).
#include "../Source/Engine/Engine.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <set>

using namespace mel;

static int failures = 0;
#define CHECK(cond) do { if (!(cond)) { std::printf ("FAIL %s:%d  %s\n", __FILE__, __LINE__, #cond); ++failures; } } while (0)

static std::vector<Note> demoMelody()
{
    const double m[][3] = { {0,1,64},{1,.5,67},{1.5,.5,69},{2,1,71},{3,1,72},{4,1.5,74},{5.5,.5,72},{6,1,71},{7,1,67},
                            {8,1,69},{9,.5,71},{9.5,.5,72},{10,1,76},{11,1,74},{12,1,72},{13,1,71},{14,2,72} };
    std::vector<Note> v;
    for (auto& r : m) v.push_back ({ r[0], r[1], (int) r[2], 100, 1 });
    return v;
}

int main()
{
    auto mel = demoMelody();

    // Key detection
    auto keys = detectKey (mel);
    CHECK (! keys.empty());
    CHECK (keys[0].root == 0 && keys[0].scale == Ionian);
    std::printf ("key: %s (%d%%), 2nd %s\n", keyName (keys[0].root, keys[0].scale).c_str(), keys[0].confidence,
                 keyName (keys[1].root, keys[1].scale).c_str());

    // Dark / Modal / 75 % from C major -> C Phrygian
    Settings s;
    auto r = process (mel, s);
    CHECK (r.targetScale == Phrygian);
    CHECK (r.degreeChanges.size() == 4);
    CHECK (r.degreeChanges[0].degree == 2 && r.degreeChanges[0].to == "D\xE2\x99\xAD");
    CHECK (r.notesChanged == 10);
    CHECK (r.notes.size() == mel.size());
    CHECK (r.resultName() == "C Phrygian");
    std::printf ("dark: %s, changed %d, suggestion valid %d newPitch %d (%s-%s)\n", r.resultName().c_str(), r.notesChanged,
                 r.suggestion.valid, r.suggestion.newPitch, r.suggestion.rangeLo.c_str(), r.suggestion.rangeHi.c_str());
    CHECK (r.suggestion.valid && r.suggestion.tooHigh && r.suggestion.newPitch < 0);

    // Amount 0 = untouched
    s.amount = 0; r = process (mel, s);
    CHECK (r.notesChanged == 0 && r.targetScale == Ionian);

    // Locrian at 100 %
    s.amount = 1; r = process (mel, s);
    CHECK (r.targetScale == Locrian);

    // Global pitch moves the result key
    s.amount = 0.75f; s.pitch = -3; r = process (mel, s);
    CHECK (r.resultName() == "A Phrygian");
    CHECK (r.notes[0].note.pitch == 63 - 3);   // E -> Eb -> C

    // Octave
    s.pitch = 0; s.octave = -1; r = process (mel, s);
    CHECK (r.notes[0].note.pitch == 63 - 12);
    s.octave = 0;

    // Dark from a minor source can only go darker
    s.sourceScale = Aeolian; s.root = 9; s.amount = 1; r = process (mel, s);
    CHECK (r.targetScale == Locrian);
    CHECK (r.ladderAvailable[0] == 0);   // Mixolydian not reachable from minor

    // Happy from A minor -> brighter
    s.mood = Mood::Happy; s.family = 0; s.amount = 1; r = process (mel, s);
    CHECK (r.targetScale == Ionian);
    CHECK (scaleBrightness (r.targetScale) > scaleBrightness (Aeolian));

    // Happy Sunny: only pentatonic degrees remain
    s.root = 0; s.sourceScale = Ionian; s.family = 2; r = process (mel, s);
    for (auto& o : r.notes)
    {
        const int pc = ((o.note.pitch % 12) + 12) % 12;
        CHECK (pc != 5 && pc != 11);   // no F, no B
    }

    // Melancholic endings: predictable, the last phrase end first, always to the 3rd
    s.mood = Mood::Melancholic; s.family = 1; s.sigh = 0; s.amount = 1;
    s.endings = 0.1f; auto e1 = process (mel, s);
    s.endings = 0.2f; auto e2 = process (mel, s);
    CHECK (e1.notes.back().note.pitch == e2.notes.back().note.pitch);
    CHECK (((e1.notes.back().note.pitch % 12) + 12) % 12 == 3);   // C -> Eb in C minor
    // Melancholic: last note (C, root) becomes unresolved
    s.mood = Mood::Melancholic; s.family = 1; s.endings = 1; s.sigh = 0; s.amount = 1; r = process (mel, s);
    CHECK (r.targetScale == Aeolian);
    CHECK (((r.notes.back().note.pitch % 12) + 12) % 12 != 0);

    // Epic doubling: octave below, plus the fifth from 50 %
    s.mood = Mood::Epic; s.family = 0; s.doubling = 0.3f; s.stretch = 0.5f; r = process (mel, s);
    CHECK (r.notesAdded == (int) mel.size());
    s.doubling = 1; r = process (mel, s);
    CHECK (r.notesAdded == 2 * (int) mel.size());

    // Epic stretch never makes leaps wider than a major sixth
    s.doubling = 0; s.stretch = 1; s.amount = 1; r = process (mel, s);
    {
        int prev = -1, worst = 0;
        for (auto& o : r.notes) { if (prev >= 0) worst = std::max (worst, std::abs (o.note.pitch - prev)); prev = o.note.pitch; }
        std::printf ("epic widest leap: %d st\n", worst);
        CHECK (worst <= 9);
    }

    // Epic stretch widens the range
    s.doubling = 0; s.stretch = 0; s.amount = 0.5f; auto narrow = process (mel, s);
    s.stretch = 1; auto wide = process (mel, s);
    auto range = [] (const Result& x) { int lo = 127, hi = 0; for (auto& o : x.notes) { lo = std::min (lo, o.note.pitch); hi = std::max (hi, o.note.pitch); } return hi - lo; };
    CHECK (range (wide) > range (narrow));

    // Hypnotic Minimal: only root, 3rd, 5th; narrow range
    s.mood = Mood::Hypnotic; s.family = 1; s.amount = 1; s.pedal = 0; s.pulse = 0.5f; r = process (mel, s);
    std::set<int> pcs;
    for (auto& o : r.notes) pcs.insert (((o.note.pitch % 12) + 12) % 12);
    CHECK (pcs.size() <= 3);
    CHECK (range (r) <= 12);

    // Hypnotic keeps a steady pulse: every note on the 8th-note grid, one per step, 2-beat motif repeated
    {
        bool onGrid = true;
        for (auto& o : r.notes) onGrid = onGrid && std::abs (o.note.start * 2 - std::round (o.note.start * 2)) < 1e-6;
        CHECK (onGrid);
        CHECK (r.notes.size() == 32);   // 16 beats of 8ths
        bool repeats = true;            // beats 2-4 repeat beats 0-2
        for (size_t i = 0; i < 4; ++i) repeats = repeats && r.notes[i].note.pitch == r.notes[i + 4].note.pitch;
        CHECK (repeats);
    }
    // Pedal adds one drone per bar
    s.pedal = 0.5f; r = process (mel, s);
    CHECK (r.notes.size() == 36);
    // Sixteenths
    s.pedal = 0; s.pulse = 1; r = process (mel, s);
    CHECK (r.notes.size() == 64);

    // Clip length
    CHECK (clipLengthBeats (mel) == 16.0);

    std::printf (failures ? "%d FAILURES\n" : "ALL TESTS PASSED\n", failures);
    return failures ? 1 : 0;
}
