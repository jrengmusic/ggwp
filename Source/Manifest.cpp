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

        jam::ConsoleApplication::fail (result.getErrorMessage() + Id::diagnosticSeparator + origin);
    }
};

static bool isBacktickCell (std::string_view text)
{
    return text.compare (jam::String::charToString (Chars::backtick)) == 0;
}

jam::String getManifestFileName (std::string_view familyName)
{
    return jam::String { familyName }.toLowerCase().replace (static_cast<char> (Chars::space), static_cast<char> (Chars::dash))
         + jam::String::charToString (Chars::dot) + Extensions::md;
}

jam::String getPostScriptBase (std::string_view familyName)
{
    return jam::String { familyName }.removeCharacters (jam::String::charToString (Chars::space));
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

    auto& table { document.addTable (Id::glyphs) };

    document.addRow (table, jam::String { Id::headerRow.toString() }, getGlyphColumns(), getGlyphColumns());

    if (sheetRoot != nullptr)
    {
        for (auto* group : jam::OpenTypeDocument::getGlyphGroups (*sheetRoot))
        {
            jam::String glyphText;

            for (auto codepoint : jam::OpenTypeDocument::getCodepoints (*group->get<jam::String> (Id::id)))
                jam::Codec::Utf8::appendEncoded (glyphText, static_cast<char32_t> (codepoint));

            addGlyphRow (document, table, glyphText);
        }
    }
    else
    {
        for (int codepoint { firstGlyphCodepoint }; codepoint <= lastGlyphCodepoint; ++codepoint)
            addGlyphRow (document, table, jam::String::charToString (static_cast<char32_t> (codepoint)));
    }

    document.addTableBorder (table);
}

void addGlyphs (jam::ConfigDocument& document, const Element* sheetRoot)
{
    document.addHeading (Id::glyphs.toString(), map::HeadingLevel::level2);
    addGlyphsTable (document, sheetRoot);
}

jam::ConfigDocument getDefaultManifest (std::string_view familyName, std::string_view postScriptBase)
{
    const auto delimiter { jam::String::charToString (Chars::at) };
    const auto manifestText { jam::String::replacePlaceholder (
        jam::String::replacePlaceholder (BinaryData::getString (files::ggwpManifest), jam::Strings::getView (Id::family.toString()), familyName, delimiter),
        "postScriptBase", postScriptBase, delimiter) };

    return ManifestDocument::getValidated (manifestText, files::ggwpManifest.toString());
}

void addDefaultTable (jam::ConfigDocument& manifest, const jam::Identifier& tableId)
{
    const auto defaults { getDefaultManifest ({}, {}) };

    manifest.addHeading (tableId.toString(), map::HeadingLevel::level2);

    for (const auto* defaultTable : defaults.getTables (tableId))
    {
        auto& table { manifest.addTable (tableId) };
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

        manifest.addTableBorder (table);
    }
}

jam::String getCellText (const jam::ConfigDocument& document, const Element& row, const jam::Identifier& columnId)
{
    const auto* cell { document.getTableCell (row, columnId) };

    if (cell == nullptr)
    {
        const auto tableId { row.parent != nullptr ? row.parent->id : row.id };

        jam::ConsoleApplication::fail (text::Diagnostics::failManifestCell + Id::diagnosticSeparator.toString() + jam::Strings::getView (tableId.toString())
                                       + Id::diagnosticSeparator + jam::Strings::getView (columnId.toString()));
    }

    return jam::MarkdownDocument::getRawText (*cell, document.getSource());
}

jam::String getColourText (const jam::ConfigDocument& manifest, const jam::Identifier& key)
{
    const auto* row { manifest.getTableRow (Id::colour, key) };

    if (row != nullptr)
        return getCellText (manifest, *row, Id::colour);

    jam::ConsoleApplication::fail (text::Diagnostics::failManifestCell + Id::diagnosticSeparator.toString() + jam::Strings::getView (Id::colour.toString())
                                   + Id::diagnosticSeparator + jam::Strings::getView (key.toString()));
}

jam::ConfigDocument getValidatedManifest (const jam::File& manifestFile)
{
    return ManifestDocument::getValidated (manifestFile.loadFileAsString(), manifestFile.getFullPathName());
}

void writeManifestFile (const jam::File& manifestFile, const jam::ConfigDocument& document)
{
    const jam::MarkdownWriter writer;
    const auto manifestText { writer.getText (document) };

    if (not manifestFile.replaceWithText (manifestText, Chars::carriageReturnNewline).wasOk())
        jam::ConsoleApplication::fail (text::Diagnostics::failManifestWrite + Id::diagnosticSeparator.toString() + manifestFile.getFullPathName());

    printf ("%s%s\n", text::Commands::wroteFile, manifestFile.getFullPathName().c_str());
}

jam::Identifier getValidatedWeight (const jam::ArgumentList& args, const jam::Properties& values, const jam::File& manifestFile)
{
    static const jam::String weightOption { jam::String { Chars::doubleDash } + Id::weight.toString() };

    args.failIfOptionIsMissing (weightOption);

    const auto weightValue { args.getValueForOption (weightOption) };

    if (weightValue.isNotEmpty())
    {
        const jam::Identifier weightId { weightValue };

        if (values.getChildWithName (jam::Identifier::toType (weightId)).isValid())
            return weightId;
    }

    jam::ConsoleApplication::fail (text::Diagnostics::failWeightUnknown + Id::diagnosticSeparator.toString() + weightValue
        + Id::diagnosticSeparator.toString() + manifestFile.getFullPathName());
}

jam::File getWeightSheetFile (const jam::File& manifestFile, const jam::Properties& weight)
{
    static const auto svg { jam::Identifier::toType (jam::Identifier { Extensions::svg }) };

    return manifestFile.getParentDirectory().getChildFile (jam::PropertyConvert::toString (weight.getProperty (svg)));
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
