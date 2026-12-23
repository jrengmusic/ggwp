#include "Build.h"
#include "generated/Generated.h"
#include "Extract.h"
#include "Manifest.h"

const jam::String& getBuildOption()
{
    static const jam::String buildOption { jam::String { Chars::doubleDash } + Id::build.toString() };
    return buildOption;
}

[[noreturn]] static void failRoundTrip (const jam::String& message)
{
    jam::ConsoleApplication::fail (text::Diagnostics::failRoundTrip + Id::diagnosticSeparator.toString() + message);
}

static jam::String getSheetText (const jam::File& manifestFile, const jam::Properties& weight)
{
    const auto sheetFile { getWeightSheetFile (manifestFile, weight) };

    if (not sheetFile.existsAsFile())
        jam::ConsoleApplication::fail (text::Diagnostics::failSheetNotFound + Id::diagnosticSeparator.toString() + sheetFile.getFullPathName());

    return sheetFile.loadFileAsString();
}

static void validateGlyphAdvance (FT_Face face, const jam::Document::Element& glyph, int glyphIndex)
{
    const auto actualAdvance { static_cast<int> (face->glyph->metrics.horiAdvance) };
    const auto expectedAdvance { *glyph.get<int> (Id::advance) };

    if (actualAdvance != expectedAdvance)
        failRoundTrip (text::Diagnostics::failGlyphAdvance + Id::diagnosticSeparator.toString()
            + jam::String { glyphIndex } + Id::diagnosticSeparator + jam::String { actualAdvance }
            + Id::diagnosticSeparator + jam::String { expectedAdvance });
}

static void validateGlyphCodepoint (FT_Face face, const jam::Document::Element& glyph, int glyphIndex)
{
    const auto* codepoints { glyph.get<jam::Document::Numbers> (Id::codepoints) };

    if (codepoints->size() == 1)
    {
        const auto codepoint { static_cast<FT_ULong> (codepoints->at (0)) };
        const auto actualGlyphIndex { static_cast<int> (FT_Get_Char_Index (face, codepoint)) };

        if (actualGlyphIndex != glyphIndex)
            failRoundTrip (text::Diagnostics::failCharIndex + Id::diagnosticSeparator.toString()
                + jam::String { static_cast<int64_t> (codepoint) } + Id::diagnosticSeparator + jam::String { actualGlyphIndex }
                + Id::diagnosticSeparator + jam::String { glyphIndex });
    }
}

static void validateGlyphOutline (FT_Face face, const jam::Document::Element& glyph, int glyphIndex)
{
    if (not glyph.get<jam::Document::Numbers> (Id::contourEnds)->isEmpty())
    {
        if (face->glyph->outline.n_contours <= 0)
            failRoundTrip (text::Diagnostics::failGlyphOutline + Id::diagnosticSeparator.toString()
                + jam::String { glyphIndex });
    }
}

static void validateGlyph (FT_Face face, const jam::Document::Element& glyph, int glyphIndex)
{
    if (FT_Load_Glyph (face, static_cast<FT_UInt> (glyphIndex), FT_LOAD_NO_SCALE) != 0)
        failRoundTrip (text::Diagnostics::failLoadGlyph + Id::diagnosticSeparator.toString()
            + jam::String { glyphIndex });

    validateGlyphAdvance (face, glyph, glyphIndex);
    validateGlyphCodepoint (face, glyph, glyphIndex);
    validateGlyphOutline (face, glyph, glyphIndex);
}

static void validateFont (const jam::OpenTypeDocument& document, const jam::Typeface::Entry& entry)
{
    for (auto* glyph : *document.getTable (Id::glyf))
        validateGlyph (entry.face.get(), *glyph, *glyph->get<int> (Id::index));

    const auto actualGlyphCount { static_cast<int> (entry.face->num_glyphs) };
    const auto modelGlyphCount { document.getNumGlyphs() };

    if (modelGlyphCount != actualGlyphCount)
        failRoundTrip (text::Diagnostics::failGlyphCount + Id::diagnosticSeparator.toString()
            + jam::String { modelGlyphCount } + Id::diagnosticSeparator + jam::String { actualGlyphCount });
}

void runBuildCommand (const jam::ArgumentList& args)
{
    static const jam::String outOption { jam::String { Chars::doubleDash } + Id::out.toString() };

    const auto manifestFile { args.getExistingFileForOption (getBuildOption()) };

    args.failIfOptionIsMissing (outOption);

    const auto manifest { getValidatedManifest (manifestFile) };
    const auto values { manifest.getProperties (Id::font) };
    const auto weightId { getValidatedWeight (args, values, manifestFile) };
    const auto outputFile { jam::File::getCurrentWorkingDirectory().getChildFile (args.getValueForOption (outOption)) };
    const auto sheetText { getSheetText (manifestFile, values.getChildWithName (jam::Identifier::toType (weightId))) };

    const jam::OpenTypeDocument document { manifest, weightId, sheetText };
    const jam::OpenTypeWriter writer;
    const auto fontBytes { writer.getBytes (document) };

    if (not outputFile.replaceWithData (fontBytes).wasOk())
        jam::ConsoleApplication::fail (text::Diagnostics::failFontWrite + Id::diagnosticSeparator.toString() + outputFile.getFullPathName());

    jam::Typeface typeface;
    validateFont (document, typeface.get (registerTypeface (typeface, fontBytes, outputFile)));

    printf ("%s%s (%d glyphs)\n", text::Commands::wroteFile, outputFile.getFullPathName().c_str(), document.getNumGlyphs());
}
