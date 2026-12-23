#include "Extract.h"
#include "generated/Generated.h"
#include "Artwork.h"
#include "Manifest.h"
#include "Sheet.h"

const jam::String& getExtractOption()
{
    static const jam::String extractOption { jam::String { Chars::doubleDash } + Id::extract.toString() };
    return extractOption;
}

static jam::Path getGlyphPath (const jam::Typeface::Entry& entry, FT_UInt glyphIndex, const jam::AffineTransform& unitsToSheet)
{
    if (FT_Load_Glyph (entry.face.get(), glyphIndex, FT_LOAD_NO_SCALE) != 0)
        jam::ConsoleApplication::fail (text::Diagnostics::failLoadGlyph + Id::diagnosticSeparator.toString() + jam::String { static_cast<int> (glyphIndex) });

    return entry.getOutlineForGlyph (static_cast<uint16_t> (glyphIndex), unitsToSheet);
}

static void addGlyphGroup (jam::XmlDocument& sheet, const jam::String& groupId, float cellWidth, const jam::Path& path)
{
    auto* group { sheet.addChild (*sheet.getRoot(), Id::g) };
    group->add<jam::String> (Id::id, groupId);

    auto* cell { sheet.addChild (*group, Id::rect) };
    cell->add<jam::String> (Id::x, getCoordinateText (0.0f));
    cell->add<jam::String> (Id::y, getCoordinateText (0.0f));
    cell->add<jam::String> (Id::width, getCoordinateText (cellWidth));

    sheet.addChild (*group, Id::path)->add<jam::String> (Id::d, jam::Svg::Format::pathToString (path));
}

static jam::HashMap<hb_codepoint_t, jam::String> getLigatureCodepoints (const jam::Typeface::Entry& entry,
                                                                        const jam::Array<hb_codepoint_t>& inputCodepoints)
{
    const std::unique_ptr<hb_buffer_t, decltype (&hb_buffer_destroy)> buffer { hb_buffer_create(), hb_buffer_destroy };
    jam::HashMap<hb_codepoint_t, jam::String> ligatures;

    auto addLigature = [&entry, &buffer, &ligatures] (const jam::String& codepointText)
    {
        hb_buffer_clear_contents (buffer.get());
        hb_buffer_add_utf8 (buffer.get(), codepointText.c_str(), -1, 0, -1);
        hb_buffer_guess_segment_properties (buffer.get());
        hb_shape (entry.hbFont.get(), buffer.get(), nullptr, 0);

        if (hb_buffer_get_length (buffer.get()) == 1)
            ligatures.insert ({ hb_buffer_get_glyph_infos (buffer.get(), nullptr)->codepoint, codepointText });
    };

    for (auto first : inputCodepoints)
    {
        for (auto second : inputCodepoints)
        {
            const auto pairText { jam::String::charToString (static_cast<char32_t> (first)) + jam::String::charToString (static_cast<char32_t> (second)) };
            addLigature (pairText);

            for (auto third : inputCodepoints)
                addLigature (pairText + jam::String::charToString (static_cast<char32_t> (third)));
        }
    }

    return ligatures;
}

static hb_codepoint_t getUnmappedSubstitution (std::unique_ptr<hb_set_t, decltype (&hb_set_destroy)> outputGlyphs,
                                               const jam::HashMap<hb_codepoint_t, jam::String>& ligatures)
{
    for (const auto& [ligatureGlyph, codepointText] : ligatures)
        hb_set_del (outputGlyphs.get(), ligatureGlyph);

    return hb_set_get_min (outputGlyphs.get());
}

static void addLigatureGroups (jam::XmlDocument& sheet, const jam::Typeface::Entry& entry, const jam::AffineTransform& unitsToSheet,
                               double cellWidth)
{
    auto* hbFace { hb_font_get_face (entry.hbFont.get()) };
    const std::unique_ptr<hb_set_t, decltype (&hb_set_destroy)> inputGlyphs { hb_set_create(), hb_set_destroy };
    std::unique_ptr<hb_set_t, decltype (&hb_set_destroy)> outputGlyphs { hb_set_create(), hb_set_destroy };
    const auto lookupCount { hb_ot_layout_table_get_lookup_count (hbFace, HB_OT_TAG_GSUB) };
    jam::Array<hb_codepoint_t> inputCodepoints;
    FT_UInt glyphIndex { 0 };

    for (unsigned int lookupIndex { 0 }; lookupIndex < lookupCount; ++lookupIndex)
        hb_ot_layout_lookup_collect_glyphs (hbFace, HB_OT_TAG_GSUB, lookupIndex, nullptr, inputGlyphs.get(), nullptr, outputGlyphs.get());

    for (auto codepoint { FT_Get_First_Char (entry.face.get(), &glyphIndex) }; glyphIndex != 0;
         codepoint = FT_Get_Next_Char (entry.face.get(), codepoint, &glyphIndex))
    {
        if (hb_set_has (inputGlyphs.get(), glyphIndex))
            inputCodepoints.add (static_cast<hb_codepoint_t> (codepoint));

        hb_set_del (outputGlyphs.get(), glyphIndex);
    }

    const auto ligatures (getLigatureCodepoints (entry, inputCodepoints));
    const auto unmappedGlyph { getUnmappedSubstitution (std::move (outputGlyphs), ligatures) };

    if (unmappedGlyph != HB_SET_VALUE_INVALID)
        jam::ConsoleApplication::fail (text::Diagnostics::failUnmappedSubstitution + Id::diagnosticSeparator.toString() + jam::String { static_cast<int> (unmappedGlyph) });

    for (const auto& [ligatureGlyph, codepointText] : ligatures)
        addGlyphGroup (sheet, getGroupId (codepointText),
                       static_cast<float> (getLigatureCellWidth (codepointText.length(), cellWidth)),
                       getGlyphPath (entry, ligatureGlyph, unitsToSheet));
}

static jam::AffineTransform getUnitsToSheet (double normalisation, const jam::Properties& metrics)
{
    const double baseline { jam::PropertyConvert::toDouble (metrics.getProperty (jam::Identifier::toType (Id::baseline))) };
    const auto glyphToSheet { jam::OpenTypeDocument::getGlyphTransform (jam::OpenTypeDocument::getSheetScale (metrics), baseline, 0.0, 0.0).inverted() };

    return jam::AffineTransform::scale (static_cast<float> (normalisation)).followedBy (glyphToSheet);
}

static void addCharacterGroups (jam::XmlDocument& sheet, const jam::Typeface::Entry& entry, const jam::AffineTransform& unitsToSheet,
                                double normalisation, int plainAdvance, double cellWidth)
{
    const auto face { entry.face.get() };
    FT_UInt glyphIndex { 0 };

    for (auto codepoint { FT_Get_First_Char (face, &glyphIndex) }; glyphIndex != 0; codepoint = FT_Get_Next_Char (face, codepoint, &glyphIndex))
    {
        const auto isReservedCodepoint { static_cast<int> (codepoint) <= jam::OpenTypeDocument::spaceCodepoint };

        if (not isReservedCodepoint)
        {
            const auto path { getGlyphPath (entry, glyphIndex, unitsToSheet) };
            const auto horizontalAdvance { face->glyph->metrics.horiAdvance };
            const auto isBlankGlyph { path.isEmpty() and horizontalAdvance != 0 };

            if (isBlankGlyph)
            {
                jam::String codepointHex;
                jam::Codec::Hex::appendEncoded (codepointHex, static_cast<std::uint64_t> (codepoint));
                jam::ConsoleApplication::fail (text::Diagnostics::failBlankGlyph + Id::diagnosticSeparator.toString() + codepointHex);
            }

            const auto glyphCellWidth { static_cast<float> (horizontalAdvance * normalisation / plainAdvance * cellWidth) };
            addGlyphGroup (sheet, getGroupId (jam::String::charToString (static_cast<char32_t> (codepoint))), glyphCellWidth, path);
        }
    }
}

static jam::XmlDocument getSheetDocument (const jam::Typeface::Entry& entry, const jam::Properties& metrics)
{
    const double cellWidth { jam::PropertyConvert::toDouble (metrics.getProperty (jam::Identifier::toType (Id::cellWidth))) };
    const auto plainAdvance { jam::OpenTypeDocument::getPlainAdvance (metrics) };
    const auto normalisation { jam::OpenTypeDocument::unitsPerEm / static_cast<double> (entry.upem) };
    const auto unitsToSheet { getUnitsToSheet (normalisation, metrics) };

    jam::XmlDocument sheet;
    addCharacterGroups (sheet, entry, unitsToSheet, normalisation, plainAdvance, cellWidth);
    addLigatureGroups (sheet, entry, unitsToSheet, cellWidth);

    return sheet;
}

int registerTypeface (jam::Typeface& typeface, const jam::MemoryBlock& fontBytes, const jam::File& fontFile)
{
    const auto entryIndex { typeface.registerTypeface (fontBytes.getData(), fontBytes.getSize()) };

    if (typeface.get (entryIndex).face == nullptr)
        jam::ConsoleApplication::fail (text::Diagnostics::failFontFace + Id::diagnosticSeparator.toString() + fontFile.getFullPathName());

    return entryIndex;
}

void runExtractCommand (const jam::ArgumentList& args)
{
    static const jam::String manifestOption { jam::String { Chars::doubleDash } + Id::manifest.toString() };

    const auto fontFile { args.getExistingFileForOption (getExtractOption()) };
    const auto manifestFile { args.getExistingFileForOption (manifestOption) };

    const auto manifest { getValidatedManifest (manifestFile) };
    const auto values { manifest.getProperties (Id::font) };
    const auto weightId { getValidatedWeight (args, values, manifestFile) };
    const auto fontBytes { fontFile.loadFileAsData() };

    if (fontBytes.isEmpty())
        jam::ConsoleApplication::fail (text::Diagnostics::failFontFace + Id::diagnosticSeparator.toString() + fontFile.getFullPathName());

    jam::Typeface typeface;
    const auto sheet { getSheetDocument (typeface.get (registerTypeface (typeface, fontBytes, fontFile)), values.getChildWithName (jam::Identifier::toType (Id::metrics))) };
    const auto sheetFile { getWeightSheetFile (manifestFile, values.getChildWithName (jam::Identifier::toType (weightId))) };

    writeSheetFile (sheetFile, getSheetSvg (manifest, *sheet.getRoot()));
}
