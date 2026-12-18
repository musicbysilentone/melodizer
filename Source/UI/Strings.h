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
        { "d.endings", "Phrases that end on the root end on the 3rd instead, so they stay unresolved. Turning it up adds phrase ends one by one, from the last.", "Fráze končící na základním tónu skončí na tercii, takže zůstanou nedořešené. Otáčením se přidávají konce frází postupně, od posledního." },
        { "d.sigh", "A step up into a phrase end becomes a step down: the classic sigh.", "Krok nahoru do konce fráze se změní na krok dolů: klasický povzdech." },
        { "d.stretch", "Widens the intervals by up to 50 %, never beyond a sixth, so the melody grows but stays singable.", "Roztáhne intervaly až o 50 %, nikdy víc než o sextu, takže melodie zvětší, ale dá se pořád zpívat." },
        { "d.doubling", "Adds notes: an octave below every note, from 50 % also the fifth above it (a power chord). 0 = off.", "Přidává noty: ke každé notě oktávu níž, od 50 % i kvintu nad ní (power chord). 0 = vypnuto." },
        { "d.pedal", "Adds a soft root drone under every bar. Louder as you turn it up. 0 = off.", "Přidá pod každý takt tichou prodlevu na základním tónu. S knobem sílí. 0 = vypnuto." },
        { "d.pulse", "The steady pulse of the loop: quarters, eighths (middle) or sixteenths (top third).", "Stálý puls smyčky: čtvrťové noty, osminy (uprostřed) nebo šestnáctiny (horní třetina)." },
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
          "5. Original / Processed switches what you hear, so you can compare. In the standalone app the space bar plays and stops.\n"
          "6. Export MIDI to DAW, then drag the clip onto a MIDI track. MELODIZER goes silent afterwards.\n\n"
          "Tip: put an instrument after MELODIZER, or keep Preview sound on (Output card) to hear it directly.",
          "1. Přetáhni .mid soubor do okna (nebo Vstup > Načíst MIDI).\n"
          "2. Potvrď tóninu, ve které melodie je.\n"
          "3. Nahoře vyber náladu, pak otoč velkým knobem vpravo a zvol rodinu stupnic.\n"
          "4. Spusť přehrávání v DAW: se zapnutým Sync s DAW hraje upravená melodie v rytmu. Tlačítko ▶ ji přehraje samostatně.\n"
          "5. Původní / Upravená přepíná, co slyšíš, abys mohl porovnat. V samostatné aplikaci mezerník spouští a zastavuje přehrávání.\n"
          "6. Export MIDI do DAW a pak přetáhni klip na MIDI stopu. MELODIZER potom zmlkne.\n\n"
          "Tip: za MELODIZER dej nástroj, nebo nech zapnutý Náhledový zvuk (karta Výstup) a slyšíš ho rovnou." },
        { "close", "Close", "Zavřít" },
        // tooltips
        { "t.mood", "Mood: what the melody should feel like. Each mood has its own main knob, scale families and two cards of its own.", "Nálada: jak má melodie vyznít. Každá nálada má vlastní hlavní knob, rodiny stupnic a dvě vlastní karty." },
        { "t.view", "Original / Processed: what you hear and see. Switch while playing to compare. Export always uses the processed melody.", "Původní / Upravená: co slyšíš a vidíš. Přepínej během přehrávání a porovnávej. Export vždy bere upravenou melodii." },
        { "t.keyChip", "Source key → resulting key. Click to change the source key.", "Zdrojová tónina → výsledná tónina. Kliknutím změníš zdrojovou tóninu." },
        { "t.lang", "Interface language.", "Jazyk rozhraní." },
        { "t.help", "How MELODIZER works and what every control does.", "Jak MELODIZER funguje a co dělá každý ovládací prvek." },
        { "t.power", "Turns MELODIZER on or off. When off it plays and sends nothing.", "Zapne nebo vypne MELODIZER. Vypnutý nic nehraje ani neposílá." },
        { "t.gear", "Audio settings: output device, sample rate, buffer size.", "Nastavení zvuku: výstupní zařízení, vzorkovací frekvence, buffer." },
        { "t.toggle", "Turns this card's effect on or off.", "Zapne nebo vypne účinek této karty." },
        { "t.card", "Click the card to see its settings below.", "Kliknutím na kartu uvidíš její nastavení dole." },
        { "t.knob", "Drag up or down to change. Double-click resets it.", "Táhni nahoru nebo dolů. Dvojklik vrátí výchozí hodnotu." },
        { "t.ladder", "Target mode: click to set the main knob exactly to this mode. Greyed-out modes can't be reached from the source key in this direction.", "Cílový mód: kliknutím nastavíš hlavní knob přesně na něj. Šedé módy ze zdrojové tóniny tímto směrem dosáhnout nejdou." },
        { "t.sync", "Sync to host: plays together with your DAW's transport, in the project's tempo.", "Sync s DAW: hraje spolu s přehráváním v DAW, v tempu projektu." },
        { "t.play", "Plays the processed clip in a loop on its own, even when the DAW is stopped.", "Přehraje upravený klip ve smyčce samostatně, i když DAW stojí." },
        { "t.playStandalone", "Play / stop the processed clip in a loop. Shortcut: space bar.", "Přehrát / zastavit upravený klip ve smyčce. Zkratka: mezerník." },
        { "t.export", "Export the processed melody: drag it into your DAW or save it as a .mid file.", "Export upravené melodie: přetáhni ji do DAW nebo ji ulož jako .mid soubor." },
        { "t.reset", "Puts the selected card back to its default settings.", "Vrátí vybranou kartu do výchozího nastavení." },
        { "t.load", "Open a .mid file. You can also drop it anywhere on the window.", "Otevřít .mid soubor. Můžeš ho také přetáhnout kamkoli do okna." },
        { "t.track", "Which track of the MIDI file to use.", "Kterou stopu z MIDI souboru použít." },
        { "t.changeKey", "Opens the key choice again.", "Znovu otevře volbu tóniny." },
        { "t.sound", "Built-in preview sound. Turn it off when an instrument in your DAW plays the notes.", "Vestavěný náhledový zvuk. Vypni ho, když noty hraje nástroj v DAW." },
        { "t.midiOut", "Sends the processed notes to MIDI out, for an instrument on another track.", "Posílá upravené noty na MIDI výstup, pro nástroj na jiné stopě." },
        { "t.roll", "Piano roll. Processed view: light purple = changed note, dashed = where it was, outlined = note added by MELODIZER.", "Piano roll. Upravená verze: světle fialová = změněná nota, čárkovaně = kde byla původně, obrys = nota přidaná MELODIZERem." },
        { "t.octaveSeg", "Moves the whole melody by octaves.", "Posune celou melodii o oktávy." },
        { "t.update", "A new version of MELODIZER is available.", "Je k dispozici nová verze MELODIZERu." },
        // update banner
        { "updateText", "MELODIZER %v is available (you have %c).", "Je k dispozici MELODIZER %v (máš %c)." },
        { "download", "Download", "Stáhnout" },
        // help, controls column
        { "helpControlsTitle", "Controls", "Ovládání" },
        { "helpControls",
          "Mood (top): Dark, Happy, Melancholic, Epic, Hypnotic.\n"
          "Original / Processed: compare before and after.\n"
          "Key chip: source key → resulting key; click to change.\n"
          "Input: loaded clip, track. Off = melody untouched.\n"
          "Key: detected source key and how sure the analysis is.\n"
          "Result: resulting key and which scale degrees change.\n"
          "Global pitch: whole melody −12 to +12 semitones. A yellow dot means MELODIZER suggests a shift.\n"
          "Octave transpose: whole melody −2 to +2 octaves.\n"
          "Two mood cards: change with the mood (Ceiling, Chromatic, Lift, Endings, Sigh, Stretch, Doubling, Pedal, Pulse).\n"
          "Output: preview sound and MIDI out.\n"
          "Main knob (right): how strong the change is. Target mode chips jump straight to a mode.\n"
          "Scale family: four flavours of each mood.\n"
          "Sync to host, ▶ play, Export MIDI to DAW.\n\n"
          "Hover over any control to see what it does. Double-click a knob to reset it.",
          "Nálada (nahoře): Dark, Happy, Melancholic, Epic, Hypnotic.\n"
          "Původní / Upravená: porovnání před a po.\n"
          "Tónina v liště: zdrojová → výsledná; kliknutím změníš.\n"
          "Vstup: načtený klip, stopa. Vypnuto = melodie beze změny.\n"
          "Tónina: rozpoznaná zdrojová tónina a jistota analýzy.\n"
          "Výsledek: výsledná tónina a které stupně se mění.\n"
          "Celková výška: celá melodie −12 až +12 půltónů. Žlutá tečka = MELODIZER navrhuje posun.\n"
          "Posun o oktávy: celá melodie −2 až +2 oktávy.\n"
          "Dvě karty nálady: mění se s náladou (Strop, Chromatika, Zvednutí, Konce frází, Povzdech, Roztažení, Zdvojení, Prodleva, Pulz).\n"
          "Výstup: náhledový zvuk a MIDI výstup.\n"
          "Hlavní knob (vpravo): jak silná je změna. Cílové módy na něj skočí přímo.\n"
          "Rodina stupnic: čtyři odstíny každé nálady.\n"
          "Sync s DAW, ▶ přehrát, Export MIDI do DAW.\n\n"
          "Najeď myší na jakýkoli prvek a uvidíš, co dělá. Dvojklik na knob vrátí výchozí hodnotu." },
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
