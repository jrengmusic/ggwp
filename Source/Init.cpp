#include "Init.h"
#include "generated/Generated.h"
#include "Manifest.h"
#include "Sheet.h"

static const auto svg { jam::Identifier::toType (jam::Identifier { Extensions::svg }) };

const juce::String& getInitOption()
{
    static const juce::String initOption { juce::String (Chars::doubleDash) + Id::init.toString().toJuceString() };
    return initOption;
}

static void addMissingGlyphsTable (jam::ConfigDocument& manifest, const juce::File& manifestFile)
{
    if (manifest.getTables (Id::glyphs).isEmpty())
    {
        const auto weightSheetFile { [&manifest, &manifestFile] () -> juce::File
        {
            for (auto weight : manifest.getValueTree (Id::font))
                if (jam::PropertyConvert::toString (weight.getProperty (svg)).isNotEmpty())
                {
                    const auto candidateSheetFile { getWeightSheetFile (manifestFile, weight) };

                    if (candidateSheetFile.existsAsFile())
                        return candidateSheetFile;
                }

            return {};
        } () };

        if (weightSheetFile.existsAsFile())
        {
            const auto sheet { getSheetDocument (jam::String { weightSheetFile.loadFileAsString() }, jam::String { weightSheetFile.getFullPathName() }) };

            addGlyphs (manifest, sheet->getRoot());
        }
        else
            addGlyphs (manifest, nullptr);
    }
}

static void addMissingTables (jam::ConfigDocument& manifest, const juce::File& manifestFile)
{
    static const std::vector<jam::Identifier> defaultTables { Id::guides, Id::colour };
    const auto tableCount { manifest.getTables().size() };

    addMissingGlyphsTable (manifest, manifestFile);

    for (const auto& tableId : defaultTables)
        if (manifest.getTables (tableId).isEmpty())
            addDefaultTable (manifest, tableId);

    if (manifest.getTables().size() != tableCount)
    {
        writeManifestFile (manifestFile, manifest);
        std::cout << text::Commands::wroteFile << manifestFile.getFullPathName() << std::endl;
    }
}

static void writeWeightSheets (const jam::ConfigDocument& manifest, const juce::File& manifestFile)
{
    for (auto weight : manifest.getValueTree (Id::font))
    {
        if (jam::PropertyConvert::toString (weight.getProperty (svg)).isNotEmpty())
        {
            const auto weightSheetFile { getWeightSheetFile (manifestFile, weight) };
            const jam::String sheetText { weightSheetFile.loadFileAsString() };

            writeSheetFile (weightSheetFile, getSheetSvg (manifest, sheetText));
            std::cout << text::Commands::wroteFile << weightSheetFile.getFullPathName() << std::endl;
        }
    }
}

void runInitCommand (const juce::ArgumentList& args)
{
    args.failIfOptionIsMissing (getInitOption());

    const auto familyName { args.getValueForOption (getInitOption()) };
    const auto manifestFile { juce::File::getCurrentWorkingDirectory().getChildFile (
        getManifestFileName (jam::Strings::getView (familyName)).toJuceString()) };

    auto manifest { manifestFile.existsAsFile() ? getValidatedManifest (manifestFile)
                                                : getDefaultManifest (jam::Strings::getView (familyName), getPostScriptBase (jam::Strings::getView (familyName))) };

    addMissingTables (manifest, manifestFile);

    writeWeightSheets (manifest, manifestFile);
}
