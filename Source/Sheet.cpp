#include "Sheet.h"
#include "generated/Generated.h"
#include "Manifest.h"
#include "Artwork.h"
#include "Guides.h"

using Element = jam::Document::Element;

static constexpr int sheetColumns { 10 };
static constexpr int sheetMarginTop { 70 };
static constexpr int sheetMarginLeft { 40 };
static constexpr int sheetMarginRight { 40 };
static constexpr int sheetCellHeight { 243 };
static constexpr int sheetGutter { 10 };
static constexpr int rowStep { sheetCellHeight + sheetGutter };
static constexpr int singleGlyphSlot { 0 };
static constexpr int doubleGlyphSlot { 1 };
static constexpr int tripleGlyphSlot { 2 };

const jam::String svgNamespace { "http://www.w3.org/2000/svg" };

static const jam::String groupIndent { jam::Xml::getIndent (1) };
const jam::String childIndent { jam::Xml::getIndent (2) };

static jam::String getGroupId (const jam::String& text)
{
    jam::Document::Numbers codepoints;

    for (juce::CharPointer_UTF8 pointer { text.c_str() }; not pointer.isEmpty();)
        codepoints.add (static_cast<double> (pointer.getAndAdvance()));

    return jam::OpenTypeDocument::getGlyphId (codepoints);
}

static int getRowCount (int itemCount, int columnsPerRow)
{
    return (itemCount + columnsPerRow - 1) / columnsPerRow;
}

static int getLigatureColumns (int codepointCount)
{
    return sheetColumns / codepointCount;
}

double getLigatureCellWidth (int codepointCount, double cellWidth)
{
    return cellWidth * codepointCount + sheetGutter * (codepointCount - 1);
}

void writeSheetFile (const juce::File& sheetFile, std::string_view sheetText)
{
    if (not sheetFile.getParentDirectory().createDirectory().wasOk())
        juce::ConsoleApplication::fail ((text::Diagnostics::failSheetsDirectory + Id::diagnosticSeparator
                                         + jam::String { sheetFile.getParentDirectory().getFullPathName() }).toJuceString());

    if (not sheetFile.replaceWithText (jam::String { sheetText }.toJuceString()))
        juce::ConsoleApplication::fail ((text::Diagnostics::failSheetWrite + Id::diagnosticSeparator + jam::String { sheetFile.getFullPathName() }).toJuceString());
}

static int getCanvasHeight (int totalRows)
{
    static constexpr int sheetMarginBottom { 20 };

    return sheetMarginTop + totalRows * rowStep - sheetGutter + sheetMarginBottom;
}

static const Element* getCellGroup (const Element& root, std::string_view groupId)
{
    const auto targetCodepoints { jam::OpenTypeDocument::getCodepoints (groupId) };

    for (auto* child : root)
        if (child->contains (Id::id))
        {
            const auto childCodepoints { jam::OpenTypeDocument::getCodepoints (*child->get<jam::String> (Id::id)) };

            if (std::equal (childCodepoints.begin(), childCodepoints.end(),
                            targetCodepoints.begin(), targetCodepoints.end()))
                return child;
        }

    return nullptr;
}

static std::array<int, tripleCodepointCount> getGlyphRowCounts (const jam::ConfigDocument& manifest)
{
    std::array<int, tripleCodepointCount> rowsByFamily {};

    for (auto* row : manifest.getTableRows (Id::glyphs))
    {
        const auto text { getGlyphText (manifest, *row) };
        const auto codepointCount { text.length() };
        const auto isSupportedCodepointCount { codepointCount >= singleCodepointCount and codepointCount <= tripleCodepointCount };

        if (isSupportedCodepointCount)
        {
            const auto singleCodepoint { juce::CharPointer_UTF8 { text.c_str() }.getAndAdvance() };
            const auto isReservedCodepoint { codepointCount == singleCodepointCount
                                             and (static_cast<int> (singleCodepoint) == jam::OpenTypeDocument::notdefCodepoint
                                                  or static_cast<int> (singleCodepoint) == jam::OpenTypeDocument::spaceCodepoint) };

            if (isReservedCodepoint)
                juce::ConsoleApplication::fail ((text::Diagnostics::failGlyphRowReserved + Id::diagnosticSeparator + text).toJuceString());

            ++rowsByFamily.at (codepointCount - singleCodepointCount);
        }
        else
        {
            juce::ConsoleApplication::fail ((text::Diagnostics::failGlyphRowUnsupported + Id::diagnosticSeparator + text).toJuceString());
        }
    }

    return rowsByFamily;
}

static std::array<int, tripleCodepointCount> getRowOffsets (const std::array<int, tripleCodepointCount>& glyphRowCounts)
{
    const auto charRows { getRowCount (glyphRowCounts.at (singleGlyphSlot), sheetColumns) };
    const auto doubleRows { getRowCount (glyphRowCounts.at (doubleGlyphSlot), getLigatureColumns (doubleCodepointCount)) };

    return { 0, charRows, charRows + doubleRows };
}

static int getTotalRowCount (const std::array<int, tripleCodepointCount>& glyphRowCounts)
{
    return getRowOffsets (glyphRowCounts).at (tripleGlyphSlot)
         + getRowCount (glyphRowCounts.at (tripleGlyphSlot), getLigatureColumns (tripleCodepointCount));
}

static const Element& getCellRect (const Element& group)
{
    auto* cell { group.getChildByID (Id::rect) };

    if (cell == nullptr)
        juce::ConsoleApplication::fail ((text::Diagnostics::failGlyphGroupRect + Id::diagnosticSeparator
                                         + group.get<jam::String> (Id::id, {})).toJuceString());

    return *cell;
}

static float getCellWidth (const Element* oldRect, int codepointCount, double cellWidth)
{
    if (oldRect != nullptr)
        return oldRect->get<jam::String> (Id::width, {}).getFloatValue();
    return static_cast<float> (getLigatureCellWidth (codepointCount, cellWidth));
}

static juce::Rectangle<float> getCellBounds (int codepointCount, int placedCellCount, int firstRow, float previousRight, float width)
{
    const auto columns { getLigatureColumns (codepointCount) };
    const auto row { firstRow + placedCellCount / columns };
    const auto x { placedCellCount % columns == 0 ? static_cast<float> (sheetMarginLeft)
                                                  : previousRight + static_cast<float> (sheetGutter) };

    return { x, static_cast<float> (sheetMarginTop + row * rowStep), width, static_cast<float> (sheetCellHeight) };
}

static jam::String getCellSvg (const Element* oldGroup, std::string_view groupId, juce::Rectangle<float> cellBounds,
                               std::string_view cellColour, std::string_view glyphColour)
{
    juce::XmlElement cell { Id::rect.toString().toJuceString() };
    cell.setAttribute (Id::x.toJuceIdentifier(), getCoordinateText (cellBounds.getX()).toJuceString());
    cell.setAttribute (Id::y.toJuceIdentifier(), getCoordinateText (cellBounds.getY()).toJuceString());
    cell.setAttribute (Id::width.toJuceIdentifier(), getCoordinateText (cellBounds.getWidth()).toJuceString());
    cell.setAttribute (Id::height.toJuceIdentifier(), getCoordinateText (cellBounds.getHeight()).toJuceString());
    cell.setAttribute (Id::style.toJuceIdentifier(), (jam::String { "fill:none;stroke:" } + cellColour + ";stroke-width:" + getCoordinateText (hairlineStrokeWidth)).toJuceString());

    jam::String cellSvg;
    cellSvg += groupIndent;
    cellSvg += "<g id=\"";
    cellSvg += groupId;
    cellSvg += "\" fill=\"";
    cellSvg += glyphColour;
    cellSvg += "\">\n";
    cellSvg += childIndent;
    cellSvg += jam::Xml::getText (*jam::Xml::toDocument (cell).getRoot());

    if (oldGroup != nullptr)
    {
        const auto& oldRect { getCellRect (*oldGroup) };
        const auto deltaX { cellBounds.getX() - oldRect.get<jam::String> (Id::x, {}).getFloatValue() };
        const auto deltaY { cellBounds.getY() - oldRect.get<jam::String> (Id::y, {}).getFloatValue() };

        const auto oldGroupId { oldGroup->get<jam::String> (Id::id, {}) };

        for (auto* artwork : *oldGroup)
            if (artwork != &oldRect)
                cellSvg += getArtworkSvg (*artwork, deltaX, deltaY, oldGroupId);
    }

    cellSvg += groupIndent;
    cellSvg += "</g>\n";
    return cellSvg;
}

static jam::String getDocumentSvg (const Element* backgroundRect, float canvasWidth, float canvasHeight,
                                   std::string_view guidesSvg, std::string_view cellsSvg,
                                   std::string_view passthroughSvg, std::string_view backgroundColour)
{
    jam::String sheetSvg;
    sheetSvg += "<svg ";
    sheetSvg += jam::Strings::getView (Id::xmlns.toString());
    sheetSvg += "=\"";
    sheetSvg += svgNamespace;
    sheetSvg += "\" width=\"";
    sheetSvg += getCoordinateText (canvasWidth);
    sheetSvg += "\" height=\"";
    sheetSvg += getCoordinateText (canvasHeight);
    sheetSvg += "\">\n";

    if (backgroundRect != nullptr)
    {
        sheetSvg += getBackgroundRectSvg (*backgroundRect, canvasWidth, canvasHeight, backgroundColour);
    }
    else
    {
        const juce::XmlElement background { Id::rect.toString().toJuceString() };

        sheetSvg += getBackgroundRectSvg (*jam::Xml::toDocument (background).getRoot(), canvasWidth, canvasHeight, backgroundColour);
    }

    sheetSvg += groupIndent;
    sheetSvg += "<g id=\"";
    sheetSvg += jam::Strings::getView (Id::guides.toString());
    sheetSvg += "\">\n";
    sheetSvg += guidesSvg;
    sheetSvg += groupIndent;
    sheetSvg += "</g>\n";
    sheetSvg += cellsSvg;
    sheetSvg += passthroughSvg;
    sheetSvg += "</svg>\n";

    return sheetSvg;
}

static jam::String getPassthroughSvg (const Element& root, const Element* backgroundRect)
{
    const auto glyphGroups { jam::OpenTypeDocument::getGlyphGroups (root) };

    jam::String passthroughSvg;

    for (auto* child : root)
        if (child != backgroundRect)
            if (not glyphGroups.contains (child))
                if (not child->hasProperty (Id::id, Id::guides))
                    passthroughSvg += jam::Xml::getText (*child, 1);

    return passthroughSvg;
}

std::unique_ptr<jam::XmlDocument> getSheetDocument (std::string_view sheetText, std::string_view origin)
{
    if (sheetText.empty())
        return std::make_unique<jam::XmlDocument>();

    if (auto sheet { jam::Xml::parse (sheetText) }; sheet != nullptr)
        return sheet;

    juce::ConsoleApplication::fail ((text::Diagnostics::failSheetXml + Id::diagnosticSeparator + origin + Id::diagnosticSeparator + jam::String { jam::XmlDocument::isValid (sheetText).getErrorMessage() }).toJuceString());
}

static jam::Array<juce::Rectangle<float>> getCellLayout (const jam::ConfigDocument& manifest, const Element& sheetRoot, double cellWidth)
{
    const auto rowOffsets { getRowOffsets (getGlyphRowCounts (manifest)) };
    std::array<int, tripleCodepointCount> placedCellCounts {};
    std::array<float, tripleCodepointCount> previousRight {};
    jam::Array<juce::Rectangle<float>> layout;

    for (auto* row : manifest.getTableRows (Id::glyphs))
    {
        const auto glyphText { getGlyphText (manifest, *row) };
        const auto codepointCount { glyphText.length() };
        const auto slot { codepointCount - singleCodepointCount };
        const auto* oldGroup { getCellGroup (sheetRoot, getGroupId (glyphText)) };
        const auto* oldRect { oldGroup != nullptr ? &getCellRect (*oldGroup) : nullptr };
        const auto cellBounds { getCellBounds (codepointCount, placedCellCounts.at (slot), rowOffsets.at (slot),
                                               previousRight.at (slot), getCellWidth (oldRect, codepointCount, cellWidth)) };

        layout.add (cellBounds);
        previousRight.at (slot) = cellBounds.getRight();
        ++placedCellCounts.at (slot);
    }

    return layout;
}

static jam::String getCellsSvg (const jam::ConfigDocument& manifest, const Element& sheetRoot,
                                const jam::Array<juce::Rectangle<float>>& layout)
{
    const auto cellColour { getColourText (manifest, Id::cell) };
    const auto glyphColour { getColourText (manifest, Id::glyph) };
    jam::String cellsSvg;
    int index { 0 };

    for (auto* row : manifest.getTableRows (Id::glyphs))
    {
        const auto groupId { getGroupId (getGlyphText (manifest, *row)) };

        cellsSvg += getCellSvg (getCellGroup (sheetRoot, groupId), groupId, layout.at (index), cellColour, glyphColour);
        ++index;
    }

    return cellsSvg;
}

static jam::String getGuidesSvg (const jam::ConfigDocument& manifest, const juce::ValueTree& metrics,
                                 const jam::Array<juce::Rectangle<float>>& layout)
{
    const auto labelColour { getColourText (manifest, Id::label) };
    const auto advanceColour { jam::Svg::parseColour (getColourText (manifest, Id::advance)) };
    jam::String guidesSvg;
    int index { 0 };

    for (auto* row : manifest.getTableRows (Id::glyphs))
    {
        guidesSvg += getCellGuidesSvg (manifest, metrics, getGlyphText (manifest, *row), layout.at (index), labelColour, advanceColour);
        ++index;
    }

    return guidesSvg;
}

jam::String getSheetSvg (const jam::ConfigDocument& manifest, std::string_view sheetText)
{
    const auto sheet { getSheetDocument (sheetText, {}) };
    const auto metrics { manifest.getValueTree (Id::font).getChildWithName (jam::Identifier::toType (Id::metrics).toJuceIdentifier()) };
    const double cellWidth { metrics.getProperty (jam::Identifier::toType (Id::cellWidth).toJuceIdentifier()) };
    const auto layout { getCellLayout (manifest, *sheet->getRoot(), cellWidth) };
    auto canvasWidth { static_cast<float> (sheetMarginLeft) };

    for (const auto& cellBounds : layout)
        canvasWidth = jam::Math::max (canvasWidth, cellBounds.getRight());

    canvasWidth += static_cast<float> (sheetMarginRight);
    const auto canvasHeight { static_cast<float> (getCanvasHeight (getTotalRowCount (getGlyphRowCounts (manifest)))) };
    const auto* backgroundRect { getBackgroundRect (*sheet->getRoot()) };

    return getDocumentSvg (backgroundRect, canvasWidth, canvasHeight, getGuidesSvg (manifest, metrics, layout),
                           getCellsSvg (manifest, *sheet->getRoot(), layout), getPassthroughSvg (*sheet->getRoot(), backgroundRect),
                           getColourText (manifest, Id::background));
}
