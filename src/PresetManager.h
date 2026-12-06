#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

namespace voicerack
{
    /**
        Presets are whole-chain snapshots: every zone's slots, each hosted plugin's
        own state, the on/off dots and the send amounts. Nothing is shipped with the
        plugin — the folder starts empty and every preset is saved by the user.
    */
    class PresetManager
    {
    public:
        static juce::File getPresetFolder();

        /** Names of the saved presets, alphabetical. */
        static juce::StringArray listPresetNames();

        /** File extension for a preset: .vrp ("Voice Rack preset"). */
        static constexpr const char* extension = ".vrp";

        /** The file backing a preset name. */
        static juce::File fileForName (const juce::String& name);

        /** Copies an external .vrp into the preset folder.

            Returns the name it was stored under — the file's base name, made
            unique if that name is already taken — or an empty string on failure.
        */
        static juce::String importPresetFromFile (const juce::File& source, juce::String& errorOut);

        /** Writes the processor's current state into the folder. */
        static bool savePreset (juce::AudioProcessor& processor, const juce::String& name,
                                juce::String& errorOut);

        /** Reads a preset's XML without touching the processor. */
        static juce::ValueTree readPreset (const juce::String& name, juce::String& errorOut);

        static bool deletePreset (const juce::String& name);
    };
} // namespace voicerack
