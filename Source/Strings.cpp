// Wörterbuch von FH Walnut. Der englische Text ist zugleich der Schlüssel (wn::T). Namen der Presets und die gewohnten
// Fachbegriffe bleiben in beiden Sprachen gleich.

#include "PbI18n.h"

const pb::i18n::Table& pb::i18n::pluginStrings()
{
    static const Table table {
        { "On", "On", "An" }, { "Off", "Off", "Aus" }, { "Save", "Save", "Sichern" }, { "Presets", "Presets", "Presets" }, { "User", "User", "Eigene" },
        { "Saved", "Saved", "Gespeichert" }, { "Could not save", "Could not save", "Speichern ging nicht" }, { "Move to recycle bin", "Move to recycle bin", "In den Papierkorb" },
        { "Factory", "Factory", "Werk" }, { "Add pack", "Add pack", "Pack laden" }, { "Folder", "Folder", "Ordner" }, { "Added", "Added", "Hinzugefügt" }, { "Removed", "Removed", "Entfernt" },
        { "Add preset pack", "Add preset pack", "Preset-Pack hinzufügen" }, { "Not a preset pack", "Not a preset pack", "Kein Preset-Pack" }, { "Needs a newer FH Walnut", "Needs a newer FH Walnut", "Braucht ein neueres FH Walnut" },
        { "Drop a .fhpack file onto the window, or choose one here", "Drop a .fhpack file onto the window, or choose one here", "Eine .fhpack-Datei auf das Fenster ziehen oder hier auswählen" },
        { "Opens the folder with your presets and packs", "Opens the folder with your presets and packs", "Öffnet den Ordner mit deinen Presets und Packs" },
        { "Your saved sounds appear here.", "Your saved sounds appear here.", "Hier stehen deine gespeicherten Klänge." },
        { "Analog bass synthesizer", "Analog bass synthesizer", "Analoger Bass-Synthesizer" },
        { "Controllers", "Controllers", "Steuerung" }, { "Oscillator bank", "Oscillator bank", "Oszillatoren" }, { "Mixer", "Mixer", "Mischer" }, { "Modifiers", "Modifiers", "Filter und Hüllkurven" }, { "Output", "Output", "Ausgang" },
        { "Tune", "Tune", "Stimmung" }, { "Glide", "Glide", "Glide" }, { "Modulation mix", "Modulation mix", "Mod-Mischung" }, { "LFO rate", "LFO rate", "LFO-Tempo" }, { "Source", "Source", "Quelle" },
        { "LFO shape", "LFO shape", "LFO-Form" }, { "LFO sync", "LFO sync", "LFO-Sync" }, { "Noise", "Noise", "Rauschen" }, { "Noise type", "Noise type", "Rauschart" },
        { "Oscillator 1", "Oscillator 1", "Oszillator 1" }, { "Oscillator 2", "Oscillator 2", "Oszillator 2" }, { "Oscillator 3", "Oscillator 3", "Oszillator 3" },
        { "Range", "Range", "Fußlage" }, { "Waveform", "Waveform", "Wellenform" }, { "Osc. modulation", "Osc. modulation", "Osz.-Mod." }, { "Osc. 3 on keys", "Osc. 3 on keys", "Osz. 3 Tasten" },
        { "Oscillator modulation", "Oscillator modulation", "Oszillator-Modulation" }, { "Osc 3 follows keyboard", "Osc 3 follows keyboard", "Osz. 3 folgt der Tastatur" },
        { "Osc 1", "Osc 1", "Osz. 1" }, { "Osc 2", "Osc 2", "Osz. 2" }, { "Osc 3", "Osc 3", "Osz. 3" }, { "Feedback", "Feedback", "Feedback" }, { "White", "White", "Weiß" }, { "Pink", "Pink", "Rosa" },
        { "Filter mod", "Filter mod", "Filter-Mod." }, { "Filter modulation", "Filter modulation", "Filter-Modulation" }, { "Keyboard 1", "Keyboard 1", "Tasten 1" }, { "Keyboard 2", "Keyboard 2", "Tasten 2" },
        { "Keyboard control 1", "Keyboard control 1", "Tastaturfolge 1" }, { "Keyboard control 2", "Keyboard control 2", "Tastaturfolge 2" },
        { "Cutoff frequency", "Cutoff frequency", "Cutoff" }, { "Emphasis", "Emphasis", "Emphasis" }, { "Amount of contour", "Amount of contour", "Hüllk.-Menge" }, { "Velocity", "Velocity", "Velocity" },
        { "Filter contour", "Filter contour", "Filter-Hüllkurve" }, { "Loudness contour", "Loudness contour", "Lautstärke-Hüllkurve" }, { "Attack", "Attack", "Attack" }, { "Decay", "Decay", "Decay" }, { "Sustain", "Sustain", "Sustain" },
        { "Volume", "Volume", "Lautstärke" }, { "Drive", "Drive", "Drive" }, { "Width", "Width", "Breite" }, { "Bass", "Bass", "Bass" }, { "Drift", "Drift", "Drift" },
        { "Pitch", "Pitch", "Pitch" }, { "Mod", "Mod", "Mod" }, { "Modulation", "Modulation", "Modulation" }, { "Trigger", "Trigger", "Auslösen" }, { "Note priority", "Note priority", "Vorrang" }, { "Phase", "Phase", "Phase" }, { "Bend range", "Bend range", "Bend-Umfang" },
        { "Every note", "Every note", "Jede Note" }, { "Legato", "Legato", "Legato" }, { "Last", "Last", "Letzte" }, { "Low", "Low", "Tiefste" }, { "High", "High", "Höchste" }, { "Free", "Free", "Frei" }, { "Reset", "Reset", "Neustart" },
        { "LFO", "LFO", "LFO" }, { "Triangle", "Triangle", "Dreieck" }, { "Sine", "Sine", "Sinus" }, { "Saw", "Saw", "Säge" }, { "Square", "Square", "Rechteck" }, { "Random", "Random", "Zufall" },
        { "2 bars", "2 bars", "2 Takte" }, { "1 bar", "1 bar", "1 Takt" }, { "1/4 dotted", "1/4 dotted", "1/4 punktiert" }, { "1/4 triplet", "1/4 triplet", "1/4 Triole" }, { "1/8 dotted", "1/8 dotted", "1/8 punktiert" }, { "1/8 triplet", "1/8 triplet", "1/8 Triole" }, { "1/16 triplet", "1/16 triplet", "1/16 Triole" },
        { "Classic", "Classic", "Klassisch" }, { "Sub", "Sub", "Sub" }, { "Funk", "Funk", "Funk" }, { "Acid", "Acid", "Acid" }, { "Reese", "Reese", "Reese" }, { "Retro 80s", "Retro 80s", "80er" }, { "Pluck", "Pluck", "Pluck" }, { "Growl", "Growl", "Growl" }, { "Wobble", "Wobble", "Wobble" }, { "Soft", "Soft", "Sanft" },
    };
    return table;
}
