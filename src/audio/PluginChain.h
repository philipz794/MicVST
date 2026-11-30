#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "audio/GraphConnections.h"
#include "state/Hotkey.h"
#include <vector>

// Verwaltet die geordnete VST3-Kette innerhalb eines AudioProcessorGraph.
// Hält pro Plugin einen Node + Bypass-Flag. Baut bei jeder Änderung die
// Verbindungen input->...->output neu auf (via computeChainConnections).
class PluginChain
{
public:
    // Marker im fileOrId-Feld für die internen Glieder (kein VST).
    static constexpr const char* monoToStereoId = "builtin:mono2stereo";
    static constexpr const char* stereoToMonoId = "builtin:stereo2mono";

    // uniqueId: unterscheidet Plugins, die sich eine Datei teilen (Shell-Plugins wie
    // WaveShell bringen hunderte Typen hinter EINEM Pfad mit). 0 = internes Glied bzw.
    // aus einer Config vor Einführung des Feldes geladen.
    // name: Anzeigename aus der PluginDescription, siehe displayName(). Wird nicht
    // persistiert -- der Restore geht über dieselbe Description und füllt ihn neu.
    // hotkey: liegt am Eintrag (wie bypassed), damit er beim Umsortieren mitwandert.
    struct Entry { NodeID node; juce::String fileOrId; bool bypassed = false; int uniqueId = 0;
                   juce::String name;
                   Hotkey hotkey;
                   bool isBuiltIn() const { return fileOrId.startsWith ("builtin:"); }

                   // Name für die UI. NICHT der Dateiname: bei Shell-Dateien hießen damit
                   // alle Plugins gleich ("WaveShell1-VST3 14.0"). Der Name aus der
                   // PluginDescription ist bei Shells der Klassenname ("Renaissance Vox")
                   // und bei allen anderen derselbe, den auch der Picker zeigt.
                   // Fallback Dateiname nur, falls die Description keinen Namen hatte.
                   juce::String displayName() const
                   {
                       if (fileOrId == monoToStereoId) return "Mono -> Stereo";
                       if (fileOrId == stereoToMonoId) return "Stereo -> Mono";
                       return name.isNotEmpty() ? name
                                                : juce::File (fileOrId).getFileNameWithoutExtension();
                   } };

    PluginChain (juce::AudioProcessorGraph& graph,
                 NodeID inputNode, NodeID outputNode);

    // Lädt ein VST3 (synchron) und hängt es ans Ende der Kette. Gibt false bei Fehler.
    bool addPlugin (juce::AudioPluginFormatManager& fm,
                    const juce::PluginDescription& desc,
                    double sampleRate, int blockSize,
                    juce::String& errorOut);

    // Hängt ein internes Glied ans Ende der Kette: Mono->Stereo (1 in -> 2 out, dupliziert)
    // bzw. Stereo->Mono (2 in -> 1 out, gemittelt).
    void addMonoToStereo();
    void addStereoToMono();

    void removePlugin (int index);
    void movePlugin (int from, int to);
    void setBypass (int index, bool shouldBypass);
    void setHotkey (int index, const Hotkey&);

    const std::vector<Entry>& entries() const { return chain; }

    // Baut alle Graph-Verbindungen neu auf. Pro Übergang werden min(quelle.outs, ziel.ins)
    // Kanäle verbunden -> wechselnde Kanalbreite (z. B. ein Mono->Stereo-Glied) wird
    // automatisch korrekt verdrahtet.
    void rebuildConnections();

private:
    juce::AudioProcessorGraph& graph;
    NodeID inputNode, outputNode;
    std::vector<Entry> chain;
};
