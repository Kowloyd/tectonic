#pragma once
#include <juce_core/juce_core.h>
#include "Presets/Preset.h"

/** Factory bank (read-only, compiled in) and user bank (text files). Message thread only. */
class PresetManager
{
public:
    struct Entry { juce::String name, category; bool factory; int factoryIndex; juce::File file; };
    explicit PresetManager (juce::File userFolder = defaultFolder());
    static juce::File defaultFolder();

    void rescan();
    const std::vector<Entry>& entries() const noexcept { return list; }
    juce::StringArray categories() const;
    std::vector<int> filtered (const juce::String& category, const juce::String& search) const;
    int find (const juce::String& name, bool factory) const;

    bool load (int index, tecton::Preset&) const;
    /** Fails for factory names, so that the factory bank can never be shadowed or overwritten. */
    juce::Result saveUser (tecton::Preset, bool overwrite);
    juce::Result rename (int index, const juce::String& newName);
    juce::Result remove (int index);
private:
    juce::File fileFor (const juce::String& name) const;
    juce::File folder; std::vector<Entry> list;
};
