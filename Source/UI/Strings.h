#pragma once
#include <JuceHeader.h>
#include <cstring>

// EN / CZ text for the UI. tr ("key") returns the text in the current language.
namespace text
{
inline int& language() { static int lang = 0; return lang; }

struct Entry { const char* key; const char* en; const char* cz; };

inline const Entry* entries (int& count)
{
    static const Entry e[] = {
        { "original", "Original", "Původní" },
        { "processed", "Processed", "Upravená" },
        { "soon", "soon", "brzy" },
        { "input", "Input", "Vstup" },
        { "key", "Key", "Tónina" },
        { "result", "Result", "Výsledek" },
        { "globalPitch", "Global pitch", "Celková výška" },
        { "octave", "Octave transpose", "Posun o oktávy" },
        { "output", "Output", "Výstup" },
        { "ceiling", "Ceiling", "Strop" },
        { "chromatic", "Chromatic", "Chromatika" },
        { "lift", "Lift", "Zvednutí" },
        { "endings", "Endings", "Konce frází" },
        { "sigh", "Sigh", "Povzdech" },
        { "stretch", "Stretch", "Roztažení" },
        { "doubling", "Doubling", "Zdvojení" },
        { "pedal", "Pedal", "Prodleva" },
        { "pulse", "Pulse", "Pulz" },
        { "noClip", "No clip", "Bez klipu" },
        { "dropHint", "Drop a .mid file here", "Přetáhni sem .mid soubor" },
        { "notesBars", "%n notes · %b bars", "%n not · %b taktů" },
        { "detected", "Detected", "Rozpoznáno" },
        { "match", "% match", "% shoda" },
        { "from", "from", "z" },
        { "degrees", "degrees", "stupně" },
        { "semitones", "Semitones", "Půltóny" },
        { "octaves", "octaves", "oktávy" },
        { "foldAbove", "Fold above", "Sklopit nad" },
        { "snap", "Snap", "Přichycení" },
        { "amount", "Amount", "Míra" },
        { "notesChanged", "notes changed", "změněných not" },
        { "midiOutOn", "MIDI out", "MIDI výstup" },
        { "midiOutOff", "MIDI out off", "MIDI vypnuto" },
        { "resetAuto", "Reset to auto", "Obnovit výchozí" },
        { "mix", "MIX", "MIX" },
        { "targetMode", "Target mode", "Cílový mód" },
        { "scaleFamily", "Scale family", "Rodina stupnic" },
        { "syncHost", "Sync to host", "Sync s DAW" },
        { "exportBtn", "Export MIDI to DAW", "Export MIDI do DAW" },
        { "loadMidi", "Load MIDI…", "Načíst MIDI…" },
        { "track", "Track", "Stopa" },
        { "changeKey", "Change key…", "Změnit tóninu…" },
        { "previewSound", "Preview sound", "Náhledový zvuk" },
        { "midiOutLong", "Send notes to MIDI out", "Posílat noty na MIDI výstup" },
        { "degreeChanges", "Scale degree changes", "Změny stupňů" },
        { "noChange", "No change: turn the main knob or pick a target mode.", "Beze změny: otoč hlavním knobem nebo zvol cílový mód." },
        { "resultHint", "Set the amount with the main knob, or click a target mode on the right.", "Míru nastavíš hlavním knobem nebo kliknutím na cílový mód vpravo." },
        { "addedNotes", "notes added", "přidaných not" },
        // detail descriptions
        { "d.input", "The MIDI clip MELODIZER reads. Drop a .mid file anywhere on the window.", "MIDI klip, který MELODIZER čte. Přetáhni .mid soubor kamkoli do okna." },
        { "d.key", "The source key every scale degree is measured from.", "Zdrojová tónina, od které se měří všechny stupně." },
        { "d.result", "The key the melody ends up in: each scale degree mapped onto it.", "Tónina, ve které melodie skončí: každý stupeň převedený do ní." },
        { "d.pitch", "Shifts the whole melody by semitones, from −12 to +12.", "Posune celou melodii o půltóny, od −12 do +12." },
        { "d.octave", "Shifts the whole melody up or down by octaves.", "Posune celou melodii o oktávy nahoru nebo dolů." },
        { "d.ceiling", "Folds notes above the limit down by an octave.", "Noty nad limitem sklopí o oktávu dolů." },
        { "d.chromatic", "How notes outside the key are treated: follow their neighbour, or snap into the new scale.", "Co s notami mimo tóninu: buď následují sousední notu, nebo se přichytí do nové stupnice." },
        { "d.lift", "Phrases that fall at the end rise to a stable note instead: sounds optimistic.", "Fráze, které na konci klesají, místo toho stoupnou na stabilní tón: zní to optimisticky." },
        { "d.endings", "Phrases that end on the root end on the 3rd or 5th instead, so they stay unresolved.", "Fráze končící na základním tónu skončí na tercii nebo kvintě, takže zůstanou nedořešené." },
        { "d.sigh", "A step up into a phrase end becomes a step down: the classic sigh.", "Krok nahoru do konce fráze se změní na krok dolů: klasický povzdech." },
        { "d.stretch", "Widens the intervals: steps become leaps, the melody sounds bigger.", "Roztáhne intervaly: z kroků se stanou skoky, melodie zní větší." },
        { "d.doubling", "Adds an octave-below copy of every note. 0 = off.", "Přidá ke každé notě kopii o oktávu níž. 0 = vypnuto." },
        { "d.pedal", "Replaces every few notes with the root: an ostinato drone.", "Každou n-tou notu nahradí základním tónem: ostinátní prodleva." },
        { "d.pulse", "Splits long notes into repeated 8ths (or 16ths above 50 %). 0 = off.", "Rozdělí dlouhé noty na opakované osminy (nad 50 % šestnáctiny). 0 = vypnuto." },
        { "d.output", "The processed clip plays in sync with your DAW. Export it when you are happy.", "Upravený klip hraje synchronně s DAW. Až budeš spokojený, vyexportuj ho." },
        // key prompt
        { "analysisDone", "ANALYSIS DONE", "ANALÝZA HOTOVÁ" },
        { "chooseKey", "Choose the key", "Zvol tóninu" },
        { "chooseKeyBody", "%f · %n notes · %b bars. Pick the key the melody is in: every note is mapped by its scale degree from here.", "%f · %n not · %b taktů. Vyber tóninu, ve které melodie je: každá nota se převádí podle svého stupně od ní." },
        { "orManual", "Or set it manually", "Nebo ji nastav ručně" },
        { "root", "Root", "Základní tón" },
        { "scale", "Scale", "Stupnice" },
        { "cancel", "Cancel", "Zrušit" },
        { "applyKey", "Apply key", "Použít tóninu" },
        // export
        { "export", "EXPORT", "EXPORT" },
        { "dragTitle", "Drag the melody into your DAW", "Přetáhni melodii do DAW" },
        { "dragBody", "Drag the clip below onto a MIDI track. Once it lands there, MELODIZER stops playing so the notes don't sound twice. You can then remove it from the track.", "Přetáhni klip níže na MIDI stopu. Jakmile tam dopadne, MELODIZER přestane hrát, aby noty nezněly dvakrát. Pak ho můžeš ze stopy odebrat." },
        { "saveMid", "Save as .mid file…", "Uložit jako .mid…" },
        { "saved", "Saved.", "Uloženo." },
        { "doneTitle", "The melody is in your DAW", "Melodie je v DAW" },
        { "doneBody", "MELODIZER is now silent and sends no notes. You can remove it from the track.", "MELODIZER teď mlčí a neposílá žádné noty. Můžeš ho ze stopy odebrat." },
        { "keepEditing", "Keep editing", "Upravovat dál" },
        // suggestion
        { "sugLower", "This melody may sound better %s semitones lower", "Melodie může znít lépe o %s půltónů níž" },
        { "sugHigher", "This melody may sound better %s semitones higher", "Melodie může znít lépe o %s půltónů výš" },
        { "sugBodyHigh", "It sits high (%r) for %m mode. Moved there it lands in %k.", "Pro režim %m leží vysoko (%r). Po posunu skončí v %k." },
        { "sugBodyLow", "It sits low (%r) for %m mode. Moved there it lands in %k.", "Pro režim %m leží nízko (%r). Po posunu skončí v %k." },
        { "preview", "Preview", "Poslechnout" },
        { "stopPreview", "Stop preview", "Zastavit náhled" },
        { "apply", "Apply %s st", "Použít %s pt" },
        // help
        { "helpTitle", "How MELODIZER works", "Jak MELODIZER funguje" },
        { "helpBody",
          "1. Drop a .mid file on the window (or Input > Load MIDI).\n"
          "2. Confirm the key the melody is in.\n"
          "3. Pick a mood at the top, then turn the big knob on the right and choose a scale family.\n"
          "4. Press play in your DAW: with Sync to host on, the processed melody plays in time. The ▶ button plays it on its own.\n"
          "5. Original / Processed switches what you hear, so you can compare.\n"
          "6. Export MIDI to DAW, then drag the clip onto a MIDI track. MELODIZER goes silent afterwards.\n\n"
          "Tip: put an instrument after MELODIZER, or keep Preview sound on (Output card) to hear it directly.",
          "1. Přetáhni .mid soubor do okna (nebo Vstup > Načíst MIDI).\n"
          "2. Potvrď tóninu, ve které melodie je.\n"
          "3. Nahoře vyber náladu, pak otoč velkým knobem vpravo a zvol rodinu stupnic.\n"
          "4. Spusť přehrávání v DAW: se zapnutým Sync s DAW hraje upravená melodie v rytmu. Tlačítko ▶ ji přehraje samostatně.\n"
          "5. Původní / Upravená přepíná, co slyšíš, abys mohl porovnat.\n"
          "6. Export MIDI do DAW a pak přetáhni klip na MIDI stopu. MELODIZER potom zmlkne.\n\n"
          "Tip: za MELODIZER dej nástroj, nebo nech zapnutý Náhledový zvuk (karta Výstup) a slyšíš ho rovnou." },
        { "close", "Close", "Zavřít" },
        { "badFile", "Could not load the file", "Soubor nejde načíst" },
    };
    count = (int) (sizeof (e) / sizeof (e[0]));
    return e;
}

inline juce::String tr (const char* key)
{
    int n = 0;
    auto* e = entries (n);
    for (int i = 0; i < n; ++i)
        if (std::strcmp (e[i].key, key) == 0)
            return juce::String::fromUTF8 (language() == 1 ? e[i].cz : e[i].en);
    return juce::String (key);
}

inline juce::String u8 (const std::string& s) { return juce::String::fromUTF8 (s.c_str()); }
inline juce::String u8 (const char* s) { return juce::String::fromUTF8 (s); }
} // namespace text
