// MELODIZER — melody engine (no JUCE dependency, unit-testable)
#pragma once
#include <array>
#include <string>
#include <vector>

namespace mel
{
// ---------------------------------------------------------------- notes
struct Note
{
    double start = 0.0;   // beats (quarter notes)
    double length = 1.0;  // beats
    int pitch = 60;       // MIDI note number
    int velocity = 100;   // 1..127
    int channel = 1;      // 1..16
};

struct OutNote
{
    Note note;
    int sourceIndex = -1;   // index into the input, -1 = added by the engine
    bool changed = false;   // pitch differs from the source note
    bool added() const { return sourceIndex < 0; }
};

// ---------------------------------------------------------------- scales
enum Scale
{
    Ionian, Dorian, Phrygian, Lydian, Mixolydian, Aeolian, Locrian,
    HarmonicMajor, HarmonicMinor, PhrygianDominant, HungarianMinor, DoubleHarmonic,
    NumScales
};

const std::array<int, 7>& scaleIntervals (int scale);
const char* scaleName (int scale);          // "Phrygian", "Harmonic minor", ...
int scaleBrightness (int scale);            // sum of intervals; higher = brighter

// Source scales offered in the key prompt, in display order.
constexpr std::array<int, 7> kSourceScales { Ionian, Aeolian, Dorian, Phrygian, Lydian, Mixolydian, Locrian };
const char* sourceScaleLabel (int scale);   // "major", "minor", "Dorian", ...

std::string rootName (int pitchClass);              // C, C♯, D, E♭ ...
std::string noteName (int midiNote);                // C4 (middle C = C4)
std::string keyName (int root, int scale);          // "C major", "A Phrygian"
std::string spelledName (int pitchClass, bool flat); // D♭ vs C♯

// ---------------------------------------------------------------- moods
enum class Mood { Dark, Happy, Melancholic, Epic, Hypnotic };
constexpr int kNumMoods = 5;
constexpr int kNumFamilies = 4;

enum class Direction { Darker, Brighter, Any };

struct Family
{
    const char* name;
    const char* descEN;
    const char* descCZ;
    std::vector<int> ladder;        // target scales, in order of increasing effect
    Direction direction;
    std::vector<int> pitchSet;      // allowed degree indices (0..6); empty = all
};

struct MoodInfo
{
    const char* name;               // "Dark"
    const char* knobEN;             // "Darkness"
    const char* knobCZ;
    const char* knobDescEN;
    const char* knobDescCZ;
    std::array<Family, kNumFamilies> families;
    int idealCentre;                // MIDI note the melody's centre should sit near
};

const MoodInfo& moodInfo (Mood m);

// ---------------------------------------------------------------- settings
struct Settings
{
    Mood mood = Mood::Dark;
    int family = 0;          // 0..3
    float amount = 0.75f;    // main knob 0..1
    int root = 0;            // source key root 0..11
    int sourceScale = Ionian;
    bool mapOn = true;       // Result card toggle
    int octave = 0;          // -2..2
    int pitch = 0;           // -12..12 semitones

    // Dark
    bool ceilingOn = true;
    int ceiling = 84;
    // Dark + Happy
    bool chromaticOn = true;
    float snap = 0.5f;
    // Happy
    float lift = 0.4f;
    // Melancholic
    float endings = 0.6f;
    float sigh = 0.4f;
    // Epic
    float stretch = 0.4f;
    float doubling = 0.5f;   // > 0 adds an octave below; from 0.5 also a fifth (power chord)
    // Hypnotic
    float pedal = 0.3f;
    float pulse = 0.5f;      // grid: < 0.34 quarters, < 0.67 eighths, else sixteenths
};

// ---------------------------------------------------------------- analysis
struct KeyCandidate
{
    int root = 0;
    int scale = Ionian;
    int confidence = 0;      // 0..100
};

std::vector<KeyCandidate> detectKey (const std::vector<Note>& notes, int maxCandidates = 4);

struct DegreeChange
{
    int degree;              // 1..7
    std::string from, to;
};

struct Suggestion
{
    bool valid = false;
    int newPitch = 0;        // value to set the Global pitch to
    int shift = 0;           // newPitch - current pitch
    std::string rangeLo, rangeHi;   // current range of the processed melody
    bool tooHigh = false;
};

struct Result
{
    std::vector<OutNote> notes;
    int targetScale = Ionian;
    int resultRoot = 0;              // root after global pitch
    std::vector<DegreeChange> degreeChanges;
    std::vector<int> ladderAvailable;    // per family-ladder entry: 1 = reachable from the source
    int notesChanged = 0;
    int notesAdded = 0;
    Suggestion suggestion;

    std::string resultName() const { return keyName (resultRoot, targetScale); }
};

Result process (const std::vector<Note>& input, const Settings& s);

// Length of the clip rounded up to whole bars of 4/4.
double clipLengthBeats (const std::vector<Note>& notes);

} // namespace mel
