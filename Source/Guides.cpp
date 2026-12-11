#include "Guides.h"
#include "generated/Generated.h"
#include "Manifest.h"
#include "Artwork.h"
#include "Sheet.h"

using Element = jam::Document::Element;

static jam::String getLineSvg (float fromX, float fromY, float toX, float toY, const juce::Colour& colour)
{
    juce::Path line;
    line.startNewSubPath (fromX, fromY);
    line.lineTo (toX, toY);

    return jam::Svg::Format::stroke (line, colour, hairlineStrokeWidth);
}

static jam::String getLabelSvg (std::string_view labelColour, const jam::String& glyphText,
                                juce::Rectangle<float> cellBounds)
{
    static constexpr int labelXOffset { 2 };
    static constexpr int labelYOffset { 8 };
    static constexpr std::string_view labelFontSize { "7px" };

    juce::XmlElement label { Id::text.toString().toJuceString() };
    label.setAttribute (Id::x.toJuceIdentifier(), getCoordinateText (cellBounds.getX() + labelXOffset).toJuceString());
    label.setAttribute (Id::y.toJuceIdentifier(), getCoordinateText (cellBounds.getY() + labelYOffset).toJuceString());
    label.setAttribute (Id::style.toJuceIdentifier(), (jam::String { "font-size:" } + labelFontSize + ";fill:" + labelColour).toJuceString());
    label.addTextElement (glyphText.toJuceString());

    return childIndent + jam::Xml::getText (*jam::Xml::toDocument (label).getRoot());
}

static jam::String getGuideLinesSvg (const jam::ConfigDocument& manifest, juce::Rectangle<float> cellBounds)
{
    jam::String guideLinesSvg;

    for (auto* guideRow : manifest.getTableRows (Id::guides))
    {
        const auto lineY { cellBounds.getY() + getCellText (manifest, *guideRow, Id::offset).getIntValue() };
        const auto colour { jam::Svg::parseColour (getColourText (manifest, jam::Identifier { getCellText (manifest, *guideRow, Id::key) })) };

        guideLinesSvg += getLineSvg (cellBounds.getX(), lineY, cellBounds.getRight(), lineY, colour);
    }

    return guideLinesSvg;
}

static jam::String getAdvanceLinesSvg (const jam::Model& metrics, const jam::String& glyphText,
                                       juce::Rectangle<float> cellBounds, const juce::Colour& colour)
{
    const double cellWidth { jam::PropertyConvert::toDouble (metrics.getProperty (jam::Identifier::toType (Id::cellWidth))) };
    const auto plainAdvance { jam::OpenTypeDocument::getPlainAdvance (metrics) };
    const auto sheetScale { jam::OpenTypeDocument::getSheetScale (metrics) };
    const auto codepointCount { glyphText.length() };
    const auto advance { jam::OpenTypeDocument::getGlyphAdvance (codepointCount, cellBounds.getWidth(), cellWidth, plainAdvance) };

    jam::String advanceLinesSvg;

    for (int unitEdge { 1 }; unitEdge < codepointCount; ++unitEdge)
    {
        const auto edgeX { cellBounds.getX() + static_cast<float> (unitEdge * plainAdvance / sheetScale) };

        advanceLinesSvg += getLineSvg (edgeX, cellBounds.getY(), edgeX, cellBounds.getBottom(), colour);
    }

    const auto advanceX { cellBounds.getX() + static_cast<float> (advance / sheetScale) };

    advanceLinesSvg += getLineSvg (advanceX, cellBounds.getY(), advanceX, cellBounds.getBottom(), colour);

    return advanceLinesSvg;
}

jam::String getCellGuidesSvg (const jam::ConfigDocument& manifest, const jam::Model& metrics, const jam::String& glyphText,
                              juce::Rectangle<float> cellBounds, std::string_view labelColour, const juce::Colour& advanceColour)
{
    return getLabelSvg (labelColour, glyphText, cellBounds)
         + getGuideLinesSvg (manifest, cellBounds)
         + getAdvanceLinesSvg (metrics, glyphText, cellBounds, advanceColour);
}

const Element* getBackgroundRect (const Element& root)
{
    for (auto* child : root)
        if (child->isTag (Id::rect) and child->contains (Id::fill))
            return child;

    return nullptr;
}

jam::String getBackgroundRectSvg (const Element& backgroundRect, float canvasWidth, float canvasHeight,
                                  std::string_view backgroundColour)
{
    jam::HashMap<jam::Identifier, jam::String> canvasSize;
    canvasSize.insert ({ Id::width, getCoordinateText (canvasWidth) });
    canvasSize.insert ({ Id::height, getCoordinateText (canvasHeight) });
    canvasSize.insert ({ Id::fill, jam::String { backgroundColour } });

    return jam::Xml::getText (backgroundRect, canvasSize, 1);
}
