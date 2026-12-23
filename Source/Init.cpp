#include "Init.h"
#include "generated/Generated.h"
#include "Manifest.h"
#include "Sheet.h"

const jam::String& getInitOption()
{
    static const jam::String initOption { jam::String { Chars::doubleDash } + Id::init.toString() };
    return initOption;
}

static void addMissingGlyphsTable (jam::ConfigDocument& manifest, const jam::File& manifestFile)
{
    if (manifest.getTables (Id::glyphs).isEmpty())
    {
        const auto weightSheetFile { [&manifest, &manifestFile] () -> jam::File
        {
            for (auto weight : manifest.getProperties (Id::font))
            {
                const auto candidateSheetFile { getWeightSheetFile (manifestFile, weight) };

                if (candidateSheetFile.existsAsFile())
                    return candidateSheetFile;
            }

            return {};
        } () };

        if (weightSheetFile.existsAsFile())
        {
            const auto sheet { getSheetDocument (weightSheetFile.loadFileAsString(), weightSheetFile.getFullPathName()) };

            addGlyphs (manifest, sheet->getRoot());
        }
        else
            addGlyphs (manifest, nullptr);
    }
}

static void addMissingTables (jam::ConfigDocument& manifest, const jam::File& manifestFile)
{
    static const std::array defaultTables { Id::guides, Id::colour };
    const auto tableCount { manifest.getTables().size() };

    addMissingGlyphsTable (manifest, manifestFile);

    for (const auto& tableId : defaultTables)
        if (manifest.getTables (tableId).isEmpty())
            addDefaultTable (manifest, tableId);

    if (manifest.getTables().size() != tableCount)
        writeManifestFile (manifestFile, manifest);
}

static void writeWeightSheets (const jam::ConfigDocument& manifest, const jam::File& manifestFile)
{
    static const auto svg { jam::Identifier::toType (jam::Identifier { Extensions::svg }) };

    for (auto weight : manifest.getProperties (Id::font))
    {
        if (jam::PropertyConvert::toString (weight.getProperty (svg)).isNotEmpty())
        {
            const auto weightSheetFile { getWeightSheetFile (manifestFile, weight) };
            const auto sheet { getSheetDocument (weightSheetFile.loadFileAsString(), {}) };

            writeSheetFile (weightSheetFile, getSheetSvg (manifest, *sheet->getRoot()));
        }
    }
}

void runInitCommand (const jam::ArgumentList& args)
{
    args.failIfOptionIsMissing (getInitOption());

    const auto familyName { args.getValueForOption (getInitOption()) };
    const auto manifestFile { jam::File::getCurrentWorkingDirectory().getChildFile (getManifestFileName (familyName)) };

    auto manifest { manifestFile.existsAsFile() ? getValidatedManifest (manifestFile)
                                                : getDefaultManifest (familyName, getPostScriptBase (familyName)) };

    addMissingTables (manifest, manifestFile);

    writeWeightSheets (manifest, manifestFile);
}
