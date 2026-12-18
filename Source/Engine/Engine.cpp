#include "Engine.h"

#include <algorithm>
#include <cmath>
#include <numeric>

namespace mel
{
namespace
{
const std::array<std::array<int, 7>, NumScales> kScales {{
    { 0, 2, 4, 5, 7, 9, 11 },   // Ionian
    { 0, 2, 3, 5, 7, 9, 10 },   // Dorian
    { 0, 1, 3, 5, 7, 8, 10 },   // Phrygian
    { 0, 2, 4, 6, 7, 9, 11 },   // Lydian
    { 0, 2, 4, 5, 7, 9, 10 },   // Mixolydian
    { 0, 2, 3, 5, 7, 8, 10 },   // Aeolian
    { 0, 1, 3, 5, 6, 8, 10 },   // Locrian
    { 0, 2, 4, 5, 7, 8, 11 },   // Harmonic major
    { 0, 2, 3, 5, 7, 8, 11 },   // Harmonic minor
    { 0, 1, 4, 5, 7, 8, 10 },   // Phrygian dominant
    { 0, 2, 3, 6, 7, 8, 11 },   // Hungarian minor
    { 0, 1, 4, 5, 7, 8, 11 },   // Double harmonic
}};

const char* kScaleNames[NumScales] = {
    "Ionian", "Dorian", "Phrygian", "Lydian", "Mixolydian", "Aeolian", "Locrian",
    "Harmonic major", "Harmonic minor", "Phrygian dominant", "Hungarian minor", "Double harmonic"
};

const char* kSharp[12] = { "C", "C\xE2\x99\xAF", "D", "D\xE2\x99\xAF", "E", "F", "F\xE2\x99\xAF", "G", "G\xE2\x99\xAF", "A", "A\xE2\x99\xAF", "B" };
const char* kFlat[12]  = { "C", "D\xE2\x99\xAD", "D", "E\xE2\x99\xAD", "E", "F", "G\xE2\x99\xAD", "G", "A\xE2\x99\xAD", "A", "B\xE2\x99\xAD", "B" };
// Root names as most people read keys: sharps for C#/F#, flats for the rest.
const char* kRoot[12]  = { "C", "C\xE2\x99\xAF", "D", "E\xE2\x99\xAD", "E", "F", "F\xE2\x99\xAF", "G", "A\xE2\x99\xAD", "A", "B\xE2\x99\xAD", "B" };

int mod12 (int v) { return ((v % 12) + 12) % 12; }
int floorDiv (int a, int b) { return (int) std::floor ((double) a / (double) b); }

const MoodInfo kMoods[kNumMoods] = {
    { "Dark", "Darkness", "Temnota",
      "How far the melody steps down the mode ladder from the source key.",
      "Jak daleko melodie sestoupí po žebříčku módů od zdrojové tóniny.",
      {{
        { "Modal",  "Church modes: the natural, cinematic path from bright to dark.",
                    "Církevní módy: přirozená, filmová cesta od světla do tmy.",
                    { Mixolydian, Dorian, Aeolian, Phrygian, Locrian }, Direction::Darker, {} },
        { "Gothic", "Harmonic scales: dark but keeps the leading tone. Dramatic, classical.",
                    "Harmonické stupnice: temné, ale s citlivým tónem. Dramatické, klasické.",
                    { HarmonicMajor, HarmonicMinor, PhrygianDominant, HungarianMinor }, Direction::Darker, {} },
        { "Exotic", "Augmented seconds: Middle-Eastern, flamenco, mysterious.",
                    "Zvětšené sekundy: Blízký východ, flamenco, tajemno.",
                    { DoubleHarmonic, PhrygianDominant, Phrygian, Locrian }, Direction::Darker, {} },
        { "Subtle", "Dorian and minor only: gentle shade, safe for pop.",
                    "Jen dórský a moll: jemné ztemnění, bezpečné pro pop.",
                    { Dorian, Aeolian }, Direction::Darker, {} },
      }}, 62 },
    { "Happy", "Brightness", "Jas",
      "How far the melody climbs up the mode ladder towards major and Lydian.",
      "Jak daleko melodie vystoupá po žebříčku módů k duru a lydickému.",
      {{
        { "Pop",    "Major and Mixolydian: clean, radio-friendly.",
                    "Dur a mixolydický: čisté, rádiové.",
                    { Mixolydian, Ionian }, Direction::Brighter, {} },
        { "Dreamy", "Ends in Lydian with its raised 4th: fairy-tale magic.",
                    "Končí v lydickém se zvýšenou 4.: pohádkové kouzlo.",
                    { Ionian, Lydian }, Direction::Brighter, {} },
        { "Sunny",  "Snaps to the major pentatonic: simple, folk-happy.",
                    "Přichytí na durovou pentatoniku: jednoduché, lidově veselé.",
                    { Mixolydian, Ionian }, Direction::Brighter, { 0, 1, 2, 4, 5 } },
        { "Funky",  "Dorian and Mixolydian: happy with a groove.",
                    "Dórský a mixolydický: veselé s groovem.",
                    { Dorian, Mixolydian }, Direction::Brighter, {} },
      }}, 70 },
    { "Melancholic", "Melancholy", "Melancholie",
      "How strongly the melody leans into a sad, unresolved colour.",
      "Jak silně melodie sklouzne do smutné, nedořešené barvy.",
      {{
        { "Nostalgic",   "Dorian: minor with a bright 6th, like a memory.",
                         "Dórský: moll se světlou 6., jako vzpomínka.",
                         { Dorian }, Direction::Any, {} },
        { "Sad",         "Natural minor: the classic sad sound.",
                         "Přirozená moll: klasický smutný zvuk.",
                         { Aeolian }, Direction::Any, {} },
        { "Bittersweet", "Major with a lowered 6th: still major, one aching note.",
                         "Dur se sníženou 6.: pořád dur, ale s jedním bolavým tónem.",
                         { HarmonicMajor }, Direction::Any, {} },
        { "Lament",      "Dorian, then minor: the deepest sadness of the four.",
                         "Dórský, pak moll: nejhlubší smutek ze všech čtyř.",
                         { Dorian, Aeolian }, Direction::Any, {} },
      }}, 64 },
    { "Epic", "Grandeur", "Velikost",
      "How big the melody gets: target mode, then lifted climax.",
      "Jak velká melodie bude: cílový mód a pak zvednutý vrchol.",
      {{
        { "Heroic",     "Dorian and minor: modern film score, minor with hope.",
                        "Dórský a moll: moderní filmová hudba, moll s nadějí.",
                        { Dorian, Aeolian }, Direction::Any, {} },
        { "Fantasy",    "Lydian: wonder and magic.",
                        "Lydický: úžas a kouzlo.",
                        { Lydian }, Direction::Any, {} },
        { "Battle",     "Harmonic minor and Phrygian dominant: tension and fight.",
                        "Harmonická moll a frygická dominanta: napětí a boj.",
                        { HarmonicMinor, PhrygianDominant }, Direction::Any, {} },
        { "Triumphant", "Mixolydian: victorious major with a rock 7th.",
                        "Mixolydický: vítězná dur s rockovou 7.",
                        { Mixolydian }, Direction::Any, {} },
      }}, 58 },
    { "Hypnotic", "Trance", "Trans",
      "Fewer pitches, narrower range: the melody turns into a loop you sink into.",
      "Méně tónů, užší rozsah: z melodie se stane smyčka, do které se propadneš.",
      {{
        { "Trance",  "Minor pentatonic in a narrow range.",
                     "Mollová pentatonika v úzkém rozsahu.",
                     { Aeolian }, Direction::Any, { 0, 2, 3, 4, 6 } },
        { "Minimal", "Only three notes: root, third and fifth.",
                     "Jen tři tóny: základ, tercie a kvinta.",
                     {}, Direction::Any, { 0, 2, 4 } },
        { "Drone",   "Phrygian over a root pedal: dark and ritual.",
                     "Frygický nad prodlevou na základním tónu: temné, rituální.",
                     { Phrygian }, Direction::Any, {} },
        { "Float",   "Lydian, five floating notes: dreamy and weightless.",
                     "Lydický, pět vznášejících se tónů: snové a beztížné.",
                     { Lydian }, Direction::Any, { 0, 1, 3, 4, 6 } },
      }}, 62 },
};

// Krumhansl–Kessler key profiles.
const double kMajorProfile[12] = { 6.35, 2.23, 3.48, 2.33, 4.38, 4.09, 2.52, 5.19, 2.39, 3.66, 2.29, 2.88 };
const double kMinorProfile[12] = { 6.33, 2.68, 3.52, 5.38, 2.60, 3.53, 2.54, 4.75, 3.98, 2.69, 3.34, 3.17 };

double pearson (const double* a, const double* b)
{
    double ma = 0, mb = 0;
    for (int i = 0; i < 12; ++i) { ma += a[i]; mb += b[i]; }
    ma /= 12; mb /= 12;
    double num = 0, da = 0, db = 0;
    for (int i = 0; i < 12; ++i)
    {
        num += (a[i] - ma) * (b[i] - mb);
        da += (a[i] - ma) * (a[i] - ma);
        db += (b[i] - mb) * (b[i] - mb);
    }
    if (da <= 0 || db <= 0) return 0;
    return num / std::sqrt (da * db);
}

// --- scale-step helpers (relative to a root and a 7-note scale)
struct Step { int step; int offset; };   // step = octave*7 + degree; offset = chromatic remainder

Step toStep (int pitch, int root, const std::array<int, 7>& sc)
{
    const int rel = mod12 (pitch - root);
    const int oct = floorDiv (pitch - root, 12);
    int d = 0;
    for (int i = 6; i >= 0; --i)
        if (sc[(size_t) i] <= rel) { d = i; break; }
    return { oct * 7 + d, rel - sc[(size_t) d] };
}

int fromStep (Step s, int root, const std::array<int, 7>& sc)
{
    const int oct = floorDiv (s.step, 7);
    const int d = s.step - oct * 7;
    return root + oct * 12 + sc[(size_t) d] + s.offset;
}

int degreeOf (int pitch, int root, const std::array<int, 7>& sc)
{
    const int rel = mod12 (pitch - root);
    for (int i = 0; i < 7; ++i)
        if (sc[(size_t) i] == rel) return i;
    return -1;
}

// Nearest pitch whose degree in sc is in the allowed set.
int snapToSet (int pitch, int root, const std::array<int, 7>& sc, const std::vector<int>& allowed, bool preferUp)
{
    auto ok = [&] (int p) {
        const int d = degreeOf (p, root, sc);
        return d >= 0 && std::find (allowed.begin(), allowed.end(), d) != allowed.end();
    };
    if (ok (pitch)) return pitch;
    for (int dist = 1; dist <= 6; ++dist)
    {
        const int a = preferUp ? pitch + dist : pitch - dist;
        const int b = preferUp ? pitch - dist : pitch + dist;
        if (ok (a)) return a;
        if (ok (b)) return b;
    }
    return pitch;
}

// Nearest scale tone of sc to pitch.
int snapToScale (int pitch, int root, const std::array<int, 7>& sc, bool preferDown)
{
    std::vector<int> all { 0, 1, 2, 3, 4, 5, 6 };
    return snapToSet (pitch, root, sc, all, ! preferDown);
}

// Nearest pitch strictly above `above` whose degree is in the set.
int nextAbove (int above, int root, const std::array<int, 7>& sc, const std::vector<int>& set)
{
    for (int p = above + 1; p <= above + 12; ++p)
    {
        const int d = degreeOf (p, root, sc);
        if (d >= 0 && std::find (set.begin(), set.end(), d) != set.end()) return p;
    }
    return above;
}

std::vector<int> phraseEnds (const std::vector<OutNote>& n)
{
    std::vector<int> ends;
    for (size_t i = 0; i < n.size(); ++i)
    {
        if (n[i].added()) continue;
        size_t j = i + 1;
        while (j < n.size() && n[j].added()) ++j;
        const double end = n[i].note.start + n[i].note.length;
        if (j >= n.size() || n[j].note.start - end >= 0.5 || n[i].note.length >= 2.0)
            ends.push_back ((int) i);
    }
    return ends;
}

int previousSourceNote (const std::vector<OutNote>& n, int i)
{
    for (int k = i - 1; k >= 0; --k)
        if (! n[(size_t) k].added()) return k;
    return -1;
}

// The last k phrase ends, k growing with `fraction`: turning the knob up always adds
// the next phrase end before it, so the result changes step by step and predictably.
std::vector<int> pickFromEnd (const std::vector<int>& items, float fraction)
{
    std::vector<int> out;
    const int n = (int) items.size();
    if (n == 0 || fraction <= 0.0f) return out;
    const int k = std::clamp ((int) std::ceil (fraction * n - 1e-4), 1, n);
    for (int i = 0; i < k; ++i)
        out.push_back (items[(size_t) (n - 1 - i)]);
    return out;
}

// Moves `p` by octaves until it is at most `maxLeap` semitones from `ref`.
int foldTowards (int p, int ref, int maxLeap)
{
    while (p - ref > maxLeap) p -= 12;
    while (ref - p > maxLeap) p += 12;
    return p;
}
} // namespace

// ---------------------------------------------------------------- tables
const std::array<int, 7>& scaleIntervals (int scale) { return kScales[(size_t) std::clamp (scale, 0, NumScales - 1)]; }
const char* scaleName (int scale) { return kScaleNames[std::clamp (scale, 0, NumScales - 1)]; }

int scaleBrightness (int scale)
{
    const auto& s = scaleIntervals (scale);
    return std::accumulate (s.begin(), s.end(), 0);
}

const char* sourceScaleLabel (int scale)
{
    if (scale == Ionian) return "major";
    if (scale == Aeolian) return "minor";
    return scaleName (scale);
}

std::string rootName (int pc) { return kRoot[mod12 (pc)]; }
std::string spelledName (int pc, bool flat) { return flat ? kFlat[mod12 (pc)] : kSharp[mod12 (pc)]; }
std::string noteName (int midi) { return rootName (midi) + std::to_string (floorDiv (midi, 12) - 1); }
std::string keyName (int root, int scale) { return rootName (root) + " " + sourceScaleLabel (scale); }

const MoodInfo& moodInfo (Mood m) { return kMoods[std::clamp ((int) m, 0, kNumMoods - 1)]; }

double clipLengthBeats (const std::vector<Note>& notes)
{
    double end = 0;
    for (auto& n : notes) end = std::max (end, n.start + n.length);
    return std::max (4.0, std::ceil (end / 4.0 - 1e-6) * 4.0);
}

// ---------------------------------------------------------------- analysis
std::vector<KeyCandidate> detectKey (const std::vector<Note>& notes, int maxCandidates)
{
    std::vector<KeyCandidate> out;
    if (notes.empty()) return out;

    double hist[12] = {};
    double firstStart = 1e9, lastStart = -1e9;
    int firstPc = 0, lastPc = 0;
    for (auto& n : notes)
    {
        hist[mod12 (n.pitch)] += std::min (n.length, 4.0);
        if (n.start < firstStart) { firstStart = n.start; firstPc = mod12 (n.pitch); }
        if (n.start >= lastStart) { lastStart = n.start; lastPc = mod12 (n.pitch); }
    }
    // First and last notes are strong tonic hints.
    double total = 0;
    for (double h : hist) total += h;
    hist[firstPc] += total * 0.08;
    hist[lastPc] += total * 0.15;

    struct Scored { double r; int root; int scale; };
    std::vector<Scored> all;
    for (int root = 0; root < 12; ++root)
    {
        double maj[12], min[12];
        for (int i = 0; i < 12; ++i)
        {
            maj[i] = kMajorProfile[mod12 (i - root)];
            min[i] = kMinorProfile[mod12 (i - root)];
        }
        all.push_back ({ pearson (hist, maj), root, Ionian });
        all.push_back ({ pearson (hist, min), root, Aeolian });
    }
    std::sort (all.begin(), all.end(), [] (auto& a, auto& b) { return a.r > b.r; });
    for (int i = 0; i < (int) all.size() && (int) out.size() < maxCandidates; ++i)
        out.push_back ({ all[(size_t) i].root, all[(size_t) i].scale,
                         std::clamp ((int) std::lround (all[(size_t) i].r * 100.0), 0, 100) });
    return out;
}

// ---------------------------------------------------------------- processing
Result process (const std::vector<Note>& input, const Settings& s)
{
    Result r;
    const auto& info = moodInfo (s.mood);
    const auto& fam = info.families[(size_t) std::clamp (s.family, 0, kNumFamilies - 1)];
    const int root = mod12 (s.root);
    const auto& src = scaleIntervals (s.sourceScale);
    const int srcBright = scaleBrightness (s.sourceScale);

    // 1) target scale from the family ladder and the main knob
    std::vector<int> avail;
    for (int sc : fam.ladder)
    {
        bool ok = sc != s.sourceScale;
        if (fam.direction == Direction::Darker) ok = ok && scaleBrightness (sc) < srcBright;
        if (fam.direction == Direction::Brighter) ok = ok && scaleBrightness (sc) > srcBright;
        r.ladderAvailable.push_back (ok ? 1 : 0);
        if (ok) avail.push_back (sc);
    }
    int target = s.sourceScale;
    if (s.mapOn && ! avail.empty())
    {
        const int step = (int) std::lround (s.amount * (float) avail.size());
        if (step > 0) target = avail[(size_t) std::min (step, (int) avail.size()) - 1];
    }
    r.targetScale = target;
    const auto& tgt = scaleIntervals (target);
    for (int d = 0; d < 7; ++d)
        if (tgt[(size_t) d] != src[(size_t) d])
            r.degreeChanges.push_back ({ d + 1, spelledName (root + src[(size_t) d], src[(size_t) d] > tgt[(size_t) d] ? false : true),
                                         spelledName (root + tgt[(size_t) d], tgt[(size_t) d] < src[(size_t) d]) });

    // Sort a working copy by start time (stable).
    std::vector<int> order (input.size());
    std::iota (order.begin(), order.end(), 0);
    std::stable_sort (order.begin(), order.end(), [&] (int a, int b) { return input[(size_t) a].start < input[(size_t) b].start; });

    std::vector<OutNote> out;
    out.reserve (input.size() * 2);
    const bool darkish = s.mood == Mood::Dark || s.mood == Mood::Melancholic;

    // 2) degree mapping
    for (int idx : order)
    {
        OutNote o;
        o.note = input[(size_t) idx];
        o.sourceIndex = idx;
        int p = o.note.pitch;
        if (s.mapOn)
        {
            const int d = degreeOf (p, root, src);
            if (d >= 0)
                p = p - src[(size_t) d] + tgt[(size_t) d];
            else if (s.chromaticOn && s.snap >= 0.5f)
                p = snapToScale (p, root, tgt, darkish);
            else
            {
                const int rel = mod12 (p - root);
                int lower = 0;
                for (int i = 6; i >= 0; --i)
                    if (src[(size_t) i] < rel) { lower = i; break; }
                p += tgt[(size_t) lower] - src[(size_t) lower];
            }
        }
        o.note.pitch = p;
        out.push_back (o);
    }

    // 3) mood-specific shaping
    auto ends = phraseEnds (out);
    const std::vector<int> stable { 0, 2, 4 };

    if (! fam.pitchSet.empty() && (s.mood != Mood::Hypnotic || s.amount >= 0.25f))
        for (auto& o : out)
            o.note.pitch = snapToSet (o.note.pitch, root, tgt, fam.pitchSet, s.mood == Mood::Happy);

    switch (s.mood)
    {
        case Mood::Dark:
            if (s.ceilingOn)
                for (auto& o : out)
                    while (o.note.pitch > s.ceiling && o.note.pitch - 12 >= 0) o.note.pitch -= 12;
            break;

        case Mood::Happy:
            for (int i : pickFromEnd (ends, s.lift))
            {
                const int prev = previousSourceNote (out, i);
                if (prev >= 0 && out[(size_t) i].note.pitch < out[(size_t) prev].note.pitch)
                    out[(size_t) i].note.pitch = nextAbove (out[(size_t) prev].note.pitch, root, tgt, stable);
            }
            break;

        case Mood::Melancholic:
        {
            // Unresolved endings: phrases that end on the root end on the 3rd above it instead.
            // The knob takes phrase ends from the last one backwards, always to the same note.
            for (int i : pickFromEnd (ends, s.endings))
            {
                auto& n = out[(size_t) i].note;
                if (degreeOf (n.pitch, root, tgt) == 0)
                    n.pitch += tgt[2];
            }
            // Sigh: a step up into a phrase end becomes a step down.
            for (int i : pickFromEnd (ends, std::min (1.0f, s.sigh + (s.family == 3 ? 0.3f : 0.0f))))
            {
                const int prev = previousSourceNote (out, i);
                if (prev < 0) continue;
                auto& n = out[(size_t) i].note;
                const int pp = out[(size_t) prev].note.pitch;
                if (n.pitch > pp)
                {
                    auto st = toStep (pp, root, tgt);
                    st.offset = 0;
                    st.step -= 1;
                    n.pitch = fromStep (st, root, tgt);
                }
            }
            break;
        }

        case Mood::Epic:
        {
            constexpr int maxLeap = 9;   // a major sixth: wider leaps stop sounding like one melody
            if (! out.empty() && s.stretch > 0.0f)
            {
                // Widen every interval around the first note by up to 50 %, in scale steps...
                const auto anchor = toStep (out.front().note.pitch, root, tgt).step;
                const double factor = 1.0 + 0.5 * s.stretch;
                for (auto& o : out)
                {
                    auto st = toStep (o.note.pitch, root, tgt);
                    st.step = anchor + (int) std::lround ((st.step - anchor) * factor);
                    o.note.pitch = fromStep (st, root, tgt);
                }
                // ...but never into a leap the ear cannot follow.
                for (size_t i = 1; i < out.size(); ++i)
                    out[i].note.pitch = foldTowards (out[i].note.pitch, out[i - 1].note.pitch, maxLeap);
            }
            if (! out.empty() && s.amount > 0.5f)
            {
                // Lift the climax by one or two scale steps where that keeps the leap in range.
                int top = 0;
                for (auto& o : out) top = std::max (top, o.note.pitch);
                const int lift = s.amount > 0.85f ? 2 : 1;
                for (size_t i = 0; i < out.size(); ++i)
                    if (out[i].note.pitch == top)
                    {
                        auto st = toStep (top, root, tgt);
                        st.step += lift;
                        const int lifted = fromStep (st, root, tgt);
                        if (i == 0 || std::abs (lifted - out[i - 1].note.pitch) <= maxLeap)
                            out[i].note.pitch = lifted;
                    }
            }
            if (s.doubling > 0.0f)
            {
                // Octave below every note; from 50 % also the fifth above that octave (a power chord).
                const size_t n = out.size();
                for (size_t i = 0; i < n; ++i)
                {
                    OutNote d = out[i];
                    d.sourceIndex = -1;
                    d.note.pitch -= 12;
                    d.note.velocity = std::max (1, (int) std::lround (d.note.velocity * (0.45f + 0.5f * s.doubling)));
                    out.push_back (d);
                    if (s.doubling >= 0.5f)
                    {
                        auto st = toStep (d.note.pitch, root, tgt);
                        st.offset = 0;
                        st.step += 4;
                        OutNote f = d;
                        f.note.pitch = fromStep (st, root, tgt);
                        f.note.velocity = std::max (1, (int) std::lround (d.note.velocity * 0.8f));
                        out.push_back (f);
                    }
                }
            }
            break;
        }

        case Mood::Hypnotic:
        {
            if (out.empty()) break;
            // 1) Narrow range around the melody's centre.
            std::vector<int> pitches;
            for (auto& o : out) pitches.push_back (o.note.pitch);
            std::nth_element (pitches.begin(), pitches.begin() + (long) pitches.size() / 2, pitches.end());
            const int centre = pitches[pitches.size() / 2];
            const int limit = std::max (6, (int) std::lround ((24.0f - 17.0f * s.amount) / 2.0f));
            for (auto& o : out)
            {
                int d = o.note.pitch - centre;
                while (d > limit) d -= 12;
                while (d < -limit) d += 12;
                o.note.pitch = centre + d;
            }
            if (s.amount < 0.25f) break;

            // 2) A steady pulse: one note per grid step, taken from whatever the melody plays there.
            const double grid = s.pulse < 0.34f ? 1.0 : (s.pulse < 0.67f ? 0.5 : 0.25);
            const double clipLen = clipLengthBeats (input);
            std::vector<OutNote> pulse;
            int last = -1;
            for (double t = 0.0; t < clipLen - 1e-6; t += grid)
            {
                int pick = -1;
                for (size_t i = 0; i < out.size(); ++i)
                    if (out[i].note.start <= t + 1e-6) pick = (int) i;   // latest note started by t
                if (pick < 0) continue;                                    // nothing played yet
                OutNote q = out[(size_t) pick];
                const bool onset = std::abs (q.note.start - t) < 1e-6;
                q.sourceIndex = onset ? out[(size_t) pick].sourceIndex : -1;
                q.note.start = t;
                q.note.length = grid * 0.95;
                const bool onBeat = std::abs (t - std::round (t)) < 1e-6;
                q.note.velocity = onBeat ? 100 : 76;
                pulse.push_back (q);
                last = pick;
            }
            (void) last;

            // 3) Repetition: from 50 % a motif of 4 beats (2 beats from 75 %) loops through the clip.
            //    Every fourth repetition keeps the melody's own notes, so the loop keeps evolving.
            if (s.amount >= 0.5f && ! pulse.empty())
            {
                const double motifLen = s.amount >= 0.75f ? 2.0 : 4.0;
                std::vector<OutNote> motif;
                for (auto& q : pulse) if (q.note.start < motifLen - 1e-6) motif.push_back (q);
                std::vector<OutNote> looped;
                const int segments = (int) std::ceil (clipLen / motifLen - 1e-6);
                for (int k = 0; k < segments; ++k)
                {
                    const double from = k * motifLen, to = from + motifLen;
                    if (k % 4 == 3)
                    {
                        for (auto& q : pulse) if (q.note.start >= from - 1e-6 && q.note.start < to - 1e-6) looped.push_back (q);
                    }
                    else
                    {
                        for (auto q : motif)
                        {
                            q.note.start += from;
                            if (q.note.start >= clipLen - 1e-6) continue;
                            q.sourceIndex = k == 0 ? q.sourceIndex : -1;
                            looped.push_back (q);
                        }
                    }
                }
                pulse.swap (looped);
            }
            out.swap (pulse);

            // 4) Pedal: a soft root drone under each bar.
            const float pedal = std::min (1.0f, s.pedal + (s.family == 2 ? 0.35f : 0.0f));
            if (pedal > 0.0f)
            {
                int lo = 127;
                for (auto& o : out) lo = std::min (lo, o.note.pitch);
                const int dronePitch = lo - 12 - mod12 (lo - root);
                for (double bar = 0.0; bar < clipLen - 1e-6; bar += 4.0)
                {
                    OutNote d;
                    d.note = { bar, 3.9, std::max (0, dronePitch), (int) std::lround (30 + 50 * pedal), out.empty() ? 1 : out.front().note.channel };
                    d.sourceIndex = -1;
                    out.push_back (d);
                }
            }
            break;
        }
    }

    // 4) register + global pitch
    const int shift = 12 * std::clamp (s.octave, -2, 2) + std::clamp (s.pitch, -12, 12);
    for (auto& o : out)
        o.note.pitch = std::clamp (o.note.pitch + shift, 0, 127);

    // 5) bookkeeping
    std::stable_sort (out.begin(), out.end(), [] (auto& a, auto& b) { return a.note.start < b.note.start; });
    for (auto& o : out)
    {
        if (o.added()) { ++r.notesAdded; continue; }
        o.changed = o.note.pitch != input[(size_t) o.sourceIndex].pitch;
        if (o.changed) ++r.notesChanged;
    }
    r.resultRoot = mod12 (root + s.pitch);
    r.notes = std::move (out);

    // 6) register suggestion (ignores added layers)
    double sum = 0, weight = 0;
    int lo = 127, hi = 0;
    for (auto& o : r.notes)
    {
        if (o.added()) continue;
        sum += o.note.pitch * o.note.length;
        weight += o.note.length;
        lo = std::min (lo, o.note.pitch);
        hi = std::max (hi, o.note.pitch);
    }
    if (weight > 0)
    {
        const double centre = sum / weight;
        const double delta = info.idealCentre - centre;
        if (std::abs (delta) >= 4.0)
        {
            const double wanted = delta - (delta > 0 ? 2.0 : -2.0);   // land within ~2 st of the ideal centre
            const int newPitch = std::clamp (s.pitch + (int) std::lround (wanted), -12, 12);
            if (newPitch != s.pitch)
            {
                r.suggestion.valid = true;
                r.suggestion.newPitch = newPitch;
                r.suggestion.shift = newPitch - s.pitch;
                r.suggestion.rangeLo = noteName (lo);
                r.suggestion.rangeHi = noteName (hi);
                r.suggestion.tooHigh = delta < 0;
            }
        }
    }
    return r;
}

} // namespace mel
