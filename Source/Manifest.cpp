#include "Manifest.h"
#include "generated/Generated.h"

using Element = jam::Document::Element;

struct ManifestValidator : jam::ConfigValidator
{
    const Rules& getRules() const override
    {
        static const auto rules (
            []
            {
                Rules rules;
                jam::ConfigValidator::addRules (rules);
                rules.erase (jam::String { Id::metrics.toString() });
                return rules;
            }()
        );

        return rules;
    }
};

struct ManifestDocument : jam::ConfigDocument
{
    static jam::ConfigDocument getValidated (const jam::String& manifestText, const jam::String& origin)
    {
        auto document { getDocument (manifestText, origin) };
        const auto result { ManifestValidator {}.isValid (*document) };

        if (result.wasOk())
            return std::move (*document);

        juce::ConsoleApplication::fail ((jam::String { result.getErrorMessage() } + Id::diagnosticSeparator + origin).toJuceString());
    }
};

static bool isBacktickCell (std::string_view text)
{
    return text.compare (jam::String::charToString (Chars::backtick)) == 0;
}

jam::String getManifestFileName (std::string_view familyName)
{
    return jam::String { familyName }.toLowerCase().replace (' ', '-') + ".md";
}

jam::String getPostScriptBase (std::string_view familyName)
{
    return jam::String { familyName }.replace (" ", "");
}

static void addHeading (jam::ConfigDocument& document, int level, std::string_view text)
{
    auto* heading { document.addChild (*document.getRoot(), map::HeadingTag::getInstance()->get (level)) };
    heading->add<int> (Id::type, map::BlockType::heading);
    heading->add<int> (Id::level, level);
    heading->add<jam::String> (Id::id, jam::String { text });
    heading->add<jam::Document::Identifiers> (Id::classes);

    auto* headingText { document.addChild (*heading, Id::text) };
    headingText->add<jam::String> (Id::text, jam::String { text });
}

static void addTableBorder (jam::ConfigDocument& document, Element& table)
{
    auto* border { document.addChild (table, Id::border) };
    border->add<int> (Id::type, map::BlockType::tableBorder);
}

static Element& addTable (jam::ConfigDocument& document, const jam::Identifier& tableId)
{
    auto* table { document.addChild (*document.getRoot(), tableId) };
    table->add<int> (Id::type, map::BlockType::table);

    return *table;
}

static const jam::Strings& getGlyphColumns()
{
    static const jam::Strings columns { jam::Strings::getView (Id::codepoints.toString()) };
    return columns;
}

static void addGlyphRow (jam::ConfigDocument& document, Element& table, const jam::String& glyphText)
{
    const auto cellText { isBacktickCell (glyphText) ? glyphText
                                                      : jam::String::withEnclosure (glyphText, Chars::backtick) };
    const jam::Strings texts { cellText };

    document.addRow (table, cellText, getGlyphColumns(), texts);
}

static void addGlyphsTable (jam::ConfigDocument& document, const Element* sheetRoot)
{
    static constexpr int firstGlyphCodepoint { 0x21 };
    static constexpr int lastGlyphCodepoint { 0x7E };

    auto& table { addTable (document, Id::glyphs) };

    document.addRow (table, jam::String { Id::headerRow.toString() }, getGlyphColumns(), getGlyphColumns());

    if (sheetRoot != nullptr)
    {
        for (auto* group : jam::OpenTypeDocument::getGlyphGroups (*sheetRoot))
        {
            jam::String glyphText;

            for (auto codepoint : jam::OpenTypeDocument::getCodepoints (*group->get<jam::String> (Id::id)))
                jam::Codec::Utf8::appendEncoded (glyphText, static_cast<juce::juce_wchar> (codepoint));

            addGlyphRow (document, table, glyphText);
        }
    }
    else
    {
        for (int codepoint { firstGlyphCodepoint }; codepoint <= lastGlyphCodepoint; ++codepoint)
            addGlyphRow (document, table, jam::String::charToString (static_cast<juce::juce_wchar> (codepoint)));
    }

    addTableBorder (document, table);
}

void addGlyphs (jam::ConfigDocument& document, const Element* sheetRoot)
{
    addHeading (document, map::HeadingLevel::level2, jam::Strings::getView (Id::glyphs.toString()));
    addGlyphsTable (document, sheetRoot);
}

jam::ConfigDocument getDefaultManifest (std::string_view familyName, std::string_view postScriptBase)
{
    const auto manifestText { jam::String::replacePlaceholder (
        jam::String::replacePlaceholder (BinaryData::getString (files::ggwpManifest), "family", familyName, "@"),
        "postScriptBase", postScriptBase, "@") };

    return ManifestDocument::getValidated (manifestText, files::ggwpManifest.toString());
}

void addDefaultTable (jam::ConfigDocument& manifest, const jam::Identifier& tableId)
{
    const auto defaults { getDefaultManifest ({}, {}) };

    addHeading (manifest, map::HeadingLevel::level2, jam::Strings::getView (tableId.toString()));

    for (const auto* defaultTable : defaults.getTables (tableId))
    {
        auto& table { addTable (manifest, tableId) };
        const auto headers (defaults.getTableHeaders (*defaultTable));
        jam::Strings columns;

        for (const auto& header : headers)
            columns.add (jam::Strings::getView (header.toString()));

        manifest.addRow (table, jam::String { Id::headerRow.toString() }, columns, columns);

        for (const auto* defaultRow : defaults.getTableRows (*defaultTable))
        {
            jam::Strings texts;

            for (const auto& header : headers)
                texts.add (getCellText (defaults, *defaultRow, header));

            manifest.addRow (table, jam::String { defaultRow->id.toString() }, columns, texts);
        }

        addTableBorder (manifest, table);
    }
}

jam::String getCellText (const jam::ConfigDocument& document, const Element& row, const jam::Identifier& columnId)
{
    const auto* cell { document.getTableCell (row, columnId) };

    if (cell == nullptr)
    {
        const auto tableId { row.parent != nullptr ? row.parent->id : row.id };

        juce::ConsoleApplication::fail ((text::Diagnostics::failManifestCell + Id::diagnosticSeparator + jam::Strings::getView (tableId.toString())
                                         + Id::diagnosticSeparator + jam::Strings::getView (columnId.toString())).toJuceString());
    }

    return jam::MarkdownDocument::getRawText (*cell, document.getSource());
}

jam::String getColourText (const jam::ConfigDocument& manifest, const jam::Identifier& key)
{
    const auto* row { manifest.getTableRow (Id::colour, key) };

    if (row != nullptr)
        return getCellText (manifest, *row, Id::colour);

    juce::ConsoleApplication::fail ((text::Diagnostics::failManifestCell + Id::diagnosticSeparator + jam::Strings::getView (Id::colour.toString())
                                     + Id::diagnosticSeparator + jam::Strings::getView (key.toString())).toJuceString());
}

jam::ConfigDocument getValidatedManifest (const juce::File& manifestFile)
{
    return ManifestDocument::getValidated (jam::String { manifestFile.loadFileAsString() }, jam::String { manifestFile.getFullPathName() });
}

void writeManifestFile (const juce::File& manifestFile, const jam::ConfigDocument& document)
{
    const jam::MarkdownWriter writer;
    const auto manifestText { writer.getText (document) };

    if (not manifestFile.replaceWithText (manifestText.toJuceString()))
        juce::ConsoleApplication::fail ((text::Diagnostics::failManifestWrite + Id::diagnosticSeparator + jam::String { manifestFile.getFullPathName() }).toJuceString());
}

jam::Identifier getValidatedWeight (const juce::ArgumentList& args, const juce::ValueTree& values, const juce::File& manifestFile)
{
    static const juce::String weightOption { juce::String (Chars::doubleDash) + Id::weight.toString().toJuceString() };

    args.failIfOptionIsMissing (weightOption);

    const auto weightValue { args.getValueForOption (weightOption) };

    if (weightValue.isNotEmpty())
    {
        const jam::Identifier weightId { jam::String { weightValue } };

        if (values.getChildWithName (jam::Identifier::toType (weightId).toJuceIdentifier()).isValid())
            return weightId;
    }

    juce::ConsoleApplication::fail ((text::Diagnostics::failWeightUnknown + Id::diagnosticSeparator.toString() + jam::Strings::getView (weightValue)
        + Id::diagnosticSeparator.toString() + jam::String { manifestFile.getFullPathName() }).toJuceString());
}

juce::File getWeightSheetFile (const juce::File& manifestFile, const juce::ValueTree& weight)
{
    static const auto svg { jam::Identifier::toType (jam::Identifier { Extensions::svg }).toJuceIdentifier() };

    return manifestFile.getParentDirectory().getChildFile (weight.getProperty (svg).toString());
}

jam::String getGlyphText (const jam::ConfigDocument& document, const Element& row)
{
    static constexpr int minimumEnclosedLength { 2 };

    auto cellText { getCellText (document, row, Id::codepoints) };
    const auto isEnclosed { cellText.length() >= minimumEnclosedLength
                            and cellText.startsWith (Chars::backtick)
                            and cellText.endsWith (Chars::backtick) };

    if (isEnclosed)
        cellText = jam::String::withoutEnclosure (cellText, Chars::backtick);

    return cellText;
}
