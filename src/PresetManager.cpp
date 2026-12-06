#include "PresetManager.h"

namespace voicerack
{
    namespace
    {
        constexpr const char* kExtension = PresetManager::extension;
    }

    juce::File PresetManager::getPresetFolder()
    {
        auto folder = juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
                          .getChildFile ("VoiceRack")
                          .getChildFile ("Presets");

        if (! folder.isDirectory())
            folder.createDirectory();

        return folder;
    }

    juce::StringArray PresetManager::listPresetNames()
    {
        juce::StringArray names;

        const auto addFrom = [&names] (const juce::String& extension)
        {
            for (const auto& entry : juce::RangedDirectoryIterator (getPresetFolder(), false,
                                                                    juce::String ("*") + extension,
                                                                    juce::File::findFiles))
            {
                names.addIfNotAlreadyThere (entry.getFile().getFileNameWithoutExtension());
            }
        };

        addFrom (kExtension);

        names.sort (true);
        return names;
    }

    juce::File PresetManager::fileForName (const juce::String& name)
    {
        return getPresetFolder().getChildFile (name + kExtension);
    }

    bool PresetManager::savePreset (juce::AudioProcessor& processor, const juce::String& name,
                                    juce::String& errorOut)
    {
        const auto trimmed = name.trim();

        if (trimmed.isEmpty())
        {
            errorOut = juce::String::fromUTF8 ("预设名不能为空");
            return false;
        }

        juce::MemoryBlock data;
        processor.getStateInformation (data);

        if (data.getSize() == 0)
        {
            errorOut = juce::String::fromUTF8 ("当前链为空，无法保存");
            return false;
        }

        const auto file = fileForName (trimmed);

        if (! file.replaceWithData (data.getData(), data.getSize()))
        {
            errorOut = juce::String::fromUTF8 ("写入预设文件失败");
            return false;
        }

        return true;
    }

    juce::ValueTree PresetManager::readPreset (const juce::String& name, juce::String& errorOut)
    {
        const auto file = fileForName (name);

        if (! file.existsAsFile())
        {
            errorOut = juce::String::fromUTF8 ("预设不存在");
            return {};
        }

        juce::MemoryBlock data;

        if (! file.loadFileAsData (data) || data.getSize() == 0)
        {
            errorOut = juce::String::fromUTF8 ("读取预设失败");
            return {};
        }

        auto tree = juce::ValueTree::readFromData (data.getData(), (size_t) data.getSize());

        if (! tree.hasType ("VoiceRack"))
        {
            errorOut = juce::String::fromUTF8 ("预设文件格式不正确");
            return {};
        }

        return tree;
    }

    bool PresetManager::deletePreset (const juce::String& name)
    {
        const auto file = getPresetFolder().getChildFile (juce::String (name) + kExtension);

        return file.existsAsFile() && file.deleteFile();
    }

    juce::String PresetManager::importPresetFromFile (const juce::File& source, juce::String& errorOut)
    {
        errorOut.clear();

        if (! source.existsAsFile())
        {
            errorOut = juce::String::fromUTF8 ("找不到该文件");
            return {};
        }

        juce::MemoryBlock data;

        if (! source.loadFileAsData (data) || data.getSize() == 0)
        {
            errorOut = juce::String::fromUTF8 ("读取文件失败");
            return {};
        }

        if (const auto tree = juce::ValueTree::readFromData (data.getData(), (size_t) data.getSize());
            ! tree.hasType ("VoiceRack"))
        {
            errorOut = juce::String::fromUTF8 ("不是 Voice Rack 预设文件");
            return {};
        }

        auto base = source.getFileNameWithoutExtension().trim();

        if (base.isEmpty())
            base = juce::String::fromUTF8 ("导入的预设");

        auto name = base;
        int suffix = 2;

        while (fileForName (name).existsAsFile())
            name = base + " (" + juce::String (suffix++) + ")";

        const auto target = getPresetFolder().getChildFile (name + kExtension);

        if (! target.replaceWithData (data.getData(), data.getSize()))
        {
            errorOut = juce::String::fromUTF8 ("写入预设文件失败");
            return {};
        }

        return name;
    }
} // namespace voicerack
