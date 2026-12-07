#include "Build.h"
#include "generated/Generated.h"
#include "Extract.h"
#include "Manifest.h"

const juce::String& getBuildOption()
{
    static const juce::String buildOption { juce::String (Chars::doubleDash) + Id::build.toString().toJuceString() };
    return buildOption;
}

static jam::String getSheetText (const juce::File& manifestFile, const juce::ValueTree& weight)
{
    const auto sheetFile { getWeightSheetFile (manifestFile, weight) };

    if (not sheetFile.existsAsFile())
        juce::ConsoleApplication::fail ((text::Diagnostics::failSheetNotFound + Id::diagnosticSeparator + jam::String { sheetFile.getFullPathName() }).toJuceString());

    return jam::String { sheetFile.loadFileAsString() };
}

static void validateGlyphAdvance (FT_Face face, const jam::Document::Element& glyph, int glyphIndex)
{
    const auto actualAdvance { static_cast<int> (face->glyph->metrics.horiAdvance) };
    const auto expectedAdvance { *glyph.get<int> (Id::advance) };

    if (actualAdvance != expectedAdvance)
        juce::ConsoleApplication::fail ((text::Diagnostics::failRoundTrip + Id::diagnosticSeparator + text::Diagnostics::failGlyphAdvance
            + Id::diagnosticSeparator + jam::String { glyphIndex } + Id::diagnosticSeparator + jam::String { actualAdvance }
            + Id::diagnosticSeparator + jam::String { expectedAdvance }).toJuceString());
}

static void validateGlyphCodepoint (FT_Face face, const jam::Document::Element& glyph, int glyphIndex)
{
    const auto* codepoints { glyph.get<jam::Document::Numbers> (Id::codepoints) };

    if (codepoints->size() == 1)
    {
        const auto codepoint { static_cast<FT_ULong> (codepoints->at (0)) };
        const auto actualGlyphIndex { static_cast<int> (FT_Get_Char_Index (face, codepoint)) };

        if (actualGlyphIndex != glyphIndex)
            juce::ConsoleApplication::fail ((text::Diagnostics::failRoundTrip + Id::diagnosticSeparator + text::Diagnostics::failCharIndex
                + Id::diagnosticSeparator + jam::String { static_cast<juce::int64> (codepoint) } + Id::diagnosticSeparator + jam::String { actualGlyphIndex }
                + Id::diagnosticSeparator + jam::String { glyphIndex }).toJuceString());
    }
}

static void validateGlyphOutline (FT_Face face, const jam::Document::Element& glyph, int glyphIndex)
{
    if (not glyph.get<jam::Document::Numbers> (Id::contourEnds)->isEmpty())
    {
        if (face->glyph->outline.n_contours <= 0)
            juce::ConsoleApplication::fail ((text::Diagnostics::failRoundTrip + Id::diagnosticSeparator + text::Diagnostics::failGlyphOutline
                + Id::diagnosticSeparator + jam::String { glyphIndex }).toJuceString());
    }
}

static void validateGlyph (FT_Face face, const jam::Document::Element& glyph, int glyphIndex)
{
    if (FT_Load_Glyph (face, static_cast<FT_UInt> (glyphIndex), FT_LOAD_NO_SCALE) != 0)
        juce::ConsoleApplication::fail ((text::Diagnostics::failRoundTrip + Id::diagnosticSeparator + text::Diagnostics::failLoadGlyph
            + Id::diagnosticSeparator + jam::String { glyphIndex }).toJuceString());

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
        juce::ConsoleApplication::fail ((text::Diagnostics::failRoundTrip + Id::diagnosticSeparator + text::Diagnostics::failGlyphCount
            + Id::diagnosticSeparator + jam::String { modelGlyphCount } + Id::diagnosticSeparator + jam::String { actualGlyphCount }).toJuceString());
}

void runBuildCommand (const juce::ArgumentList& args)
{
    static const juce::String outOption { juce::String (Chars::doubleDash) + Id::out.toString().toJuceString() };
    juce::ScopedJuceInitialiser_GUI juceInitialiser;

    const auto manifestFile { args.getExistingFileForOption (getBuildOption()) };

    args.failIfOptionIsMissing (outOption);

    const auto manifest { getValidatedManifest (manifestFile) };
    const auto values { manifest.getValueTree (Id::font) };
    const auto weightId { getValidatedWeight (args, values, manifestFile) };
    const auto outputFile { juce::File::getCurrentWorkingDirectory().getChildFile (args.getValueForOption (outOption)) };
    const auto sheetText { getSheetText (manifestFile, values.getChildWithName (jam::Identifier::toType (weightId).toJuceIdentifier())) };

    const jam::OpenTypeDocument document { manifest, weightId, sheetText };
    const jam::OpenTypeWriter writer;
    const auto fontBytes { writer.getBytes (document) };

    if (not outputFile.replaceWithData (fontBytes.getData(), fontBytes.getSize()))
        juce::ConsoleApplication::fail ((text::Diagnostics::failFontWrite + Id::diagnosticSeparator + jam::String { outputFile.getFullPathName() }).toJuceString());

    jam::Typeface typeface;
    validateFont (document, typeface.get (getFontEntry (typeface, fontBytes, outputFile)));

    std::cout << text::Commands::wroteFile << outputFile.getFullPathName() << " ("
              << document.getNumGlyphs() << " glyphs)" << std::endl;
}
