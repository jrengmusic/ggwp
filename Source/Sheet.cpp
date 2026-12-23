#include "Sheet.h"
#include "generated/Generated.h"
#include "Manifest.h"
#include "Artwork.h"
#include "Guides.h"

using Element = jam::Document::Element;

static constexpr int singleCodepointCount { 1 };
static constexpr int tripleCodepointCount { 3 };
static constexpr int sheetColumns { 10 };
static constexpr int sheetMarginTop { 70 };
static constexpr int sheetMarginLeft { 40 };
static constexpr int sheetCellHeight { 243 };
static constexpr int sheetGutter { 10 };
static constexpr int rowStep { sheetCellHeight + sheetGutter };

static const jam::String groupIndent { jam::Xml::getIndent (1) };

jam::String getGroupId (const jam::String& text)
{
    jam::Document::Numbers codepoints;
    std::string_view remaining { text };

    while (not remaining.empty())
    {
        const auto [codepoint, numBytes] { jam::Codec::Utf8::getDecoded (remaining) };
        codepoints.add (static_cast<double> (codepoint));
        remaining.remove_prefix (numBytes);
    }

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

void writeSheetFile (const jam::File& sheetFile, std::string_view sheetText)
{
    if (not sheetFile.getParentDirectory().createDirectory().wasOk())
        jam::ConsoleApplication::fail (text::Diagnostics::failSheetsDirectory + Id::diagnosticSeparator.toString()
                                       + sheetFile.getParentDirectory().getFullPathName());

    if (not sheetFile.replaceWithText (sheetText, Chars::carriageReturnNewline).wasOk())
        jam::ConsoleApplication::fail (text::Diagnostics::failSheetWrite + Id::diagnosticSeparator.toString() + sheetFile.getFullPathName());

    printf ("%s%s\n", text::Commands::wroteFile, sheetFile.getFullPathName().c_str());
}

static int getCanvasHeight (int totalRows)
{
    static constexpr int sheetMarginBottom { 20 };

    return sheetMarginTop + totalRows * rowStep - sheetGutter + sheetMarginBottom;
}

static jam::HashMap<jam::String, const Element*> getCellGroups (const Element& root)
{
    jam::HashMap<jam::String, const Element*> cellGroups;

    for (auto* child : root)
        if (child->contains (Id::id))
        {
            const auto codepoints (jam::OpenTypeDocument::getCodepoints (*child->get<jam::String> (Id::id)));

            if (not codepoints.isEmpty())
                cellGroups.try_emplace (jam::OpenTypeDocument::getGlyphId (codepoints), child);
        }

    return cellGroups;
}

static const Element* getCellGroup (const jam::HashMap<jam::String, const Element*>& cellGroups, const jam::String& groupId)
{
    if (const auto found { cellGroups.find (groupId) }; found != cellGroups.end())
    {
        const auto& [groupKey, groupElement] { *found };
        return groupElement;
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
            const auto [singleCodepoint, numBytes] { jam::Codec::Utf8::getDecoded (text) };
            const auto isReservedCodepoint { codepointCount == singleCodepointCount
                                             and (static_cast<int> (singleCodepoint) == jam::OpenTypeDocument::notdefCodepoint
                                                  or static_cast<int> (singleCodepoint) == jam::OpenTypeDocument::spaceCodepoint) };

            if (isReservedCodepoint)
                jam::ConsoleApplication::fail (text::Diagnostics::failGlyphRowReserved + Id::diagnosticSeparator.toString() + text);

            ++rowsByFamily.at (codepointCount - singleCodepointCount);
        }
        else
        {
            jam::ConsoleApplication::fail (text::Diagnostics::failGlyphRowUnsupported + Id::diagnosticSeparator.toString() + text);
        }
    }

    return rowsByFamily;
}

static std::array<int, tripleCodepointCount> getRowOffsets (const std::array<int, tripleCodepointCount>& glyphRowCounts)
{
    static constexpr int singleGlyphSlot { 0 };
    static constexpr int doubleGlyphSlot { 1 };
    static constexpr int doubleCodepointCount { 2 };

    const auto charRows { getRowCount (glyphRowCounts.at (singleGlyphSlot), sheetColumns) };
    const auto doubleRows { getRowCount (glyphRowCounts.at (doubleGlyphSlot), getLigatureColumns (doubleCodepointCount)) };

    return { 0, charRows, charRows + doubleRows };
}

static int getTotalRowCount (const std::array<int, tripleCodepointCount>& glyphRowCounts)
{
    static constexpr int tripleGlyphSlot { 2 };

    return getRowOffsets (glyphRowCounts).at (tripleGlyphSlot)
         + getRowCount (glyphRowCounts.at (tripleGlyphSlot), getLigatureColumns (tripleCodepointCount));
}

static const Element& getCellRect (const Element& group)
{
    auto* cell { group.getChildByID (Id::rect) };

    if (cell == nullptr)
        jam::ConsoleApplication::fail (text::Diagnostics::failGlyphGroupRect + Id::diagnosticSeparator.toString()
                                       + group.get<jam::String> (Id::id, {}));

    return *cell;
}

static float getCellWidth (const Element* oldRect, int codepointCount, double cellWidth)
{
    if (oldRect != nullptr)
        return oldRect->get<jam::String> (Id::width, {}).getFloatValue();
    return static_cast<float> (getLigatureCellWidth (codepointCount, cellWidth));
}

static jam::Rectangle<float> getCellBounds (int codepointCount, int placedCellCount, int firstRow, float previousRight, float width)
{
    const auto columns { getLigatureColumns (codepointCount) };
    const auto row { firstRow + placedCellCount / columns };
    const auto x { placedCellCount % columns == 0 ? static_cast<float> (sheetMarginLeft)
                                                  : previousRight + static_cast<float> (sheetGutter) };

    return { x, static_cast<float> (sheetMarginTop + row * rowStep), width, static_cast<float> (sheetCellHeight) };
}

static jam::String getCellSvg (const Element* oldGroup, std::string_view groupId, jam::Rectangle<float> cellBounds,
                               std::string_view cellColour, std::string_view glyphColour)
{
    static constexpr int cellDepth { 2 };

    jam::XmlDocument cell;
    auto* cellElement { cell.getRoot() };
    cellElement->id = Id::rect;
    cellElement->add<jam::String> (Id::x, getCoordinateText (cellBounds.getX()));
    cellElement->add<jam::String> (Id::y, getCoordinateText (cellBounds.getY()));
    cellElement->add<jam::String> (Id::width, getCoordinateText (cellBounds.getWidth()));
    cellElement->add<jam::String> (Id::height, getCoordinateText (cellBounds.getHeight()));
    cellElement->add<jam::String> (Id::style, jam::String { "fill:none;stroke:" } + cellColour + ";stroke-width:" + getCoordinateText (hairlineStrokeWidth));

    jam::String cellSvg;
    cellSvg += groupIndent;
    cellSvg += "<g";
    jam::Xml::appendAttribute (cellSvg, Id::id, groupId);
    jam::Xml::appendAttribute (cellSvg, Id::fill, glyphColour);
    cellSvg += ">\n";
    cellSvg += jam::Xml::getText (*cellElement, cellDepth);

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
    static constexpr std::string_view svgNamespace { "http://www.w3.org/2000/svg" };

    jam::String sheetSvg;
    sheetSvg += "<svg";
    jam::Xml::appendAttribute (sheetSvg, Id::xmlns, svgNamespace);
    jam::Xml::appendAttribute (sheetSvg, Id::width, getCoordinateText (canvasWidth));
    jam::Xml::appendAttribute (sheetSvg, Id::height, getCoordinateText (canvasHeight));
    sheetSvg += ">\n";

    jam::XmlDocument background;
    background.getRoot()->id = Id::rect;
    sheetSvg += getBackgroundRectSvg (backgroundRect != nullptr ? *backgroundRect : *background.getRoot(),
                                      canvasWidth, canvasHeight, backgroundColour);

    sheetSvg += groupIndent;
    sheetSvg += "<g";
    jam::Xml::appendAttribute (sheetSvg, Id::id, Id::guides);
    sheetSvg += ">\n";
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

    jam::ConsoleApplication::fail (text::Diagnostics::failSheetXml + Id::diagnosticSeparator.toString() + origin + Id::diagnosticSeparator + jam::XmlDocument::isValid (sheetText).getErrorMessage());
}

static jam::Array<jam::Rectangle<float>> getCellLayout (const jam::ConfigDocument& manifest, const std::array<int, tripleCodepointCount>& glyphRowCounts, const jam::HashMap<jam::String, const Element*>& cellGroups, double cellWidth)
{
    const auto rowOffsets { getRowOffsets (glyphRowCounts) };
    std::array<int, tripleCodepointCount> placedCellCounts {};
    std::array<float, tripleCodepointCount> previousRight {};
    jam::Array<jam::Rectangle<float>> layout;

    for (auto* row : manifest.getTableRows (Id::glyphs))
    {
        const auto glyphText { getGlyphText (manifest, *row) };
        const auto codepointCount { glyphText.length() };
        const auto slot { codepointCount - singleCodepointCount };
        const auto* oldGroup { getCellGroup (cellGroups, getGroupId (glyphText)) };
        const auto* oldRect { oldGroup != nullptr ? &getCellRect (*oldGroup) : nullptr };
        const auto cellBounds { getCellBounds (codepointCount, placedCellCounts.at (slot), rowOffsets.at (slot),
                                               previousRight.at (slot), getCellWidth (oldRect, codepointCount, cellWidth)) };

        layout.add (cellBounds);
        previousRight.at (slot) = cellBounds.getRight();
        ++placedCellCounts.at (slot);
    }

    return layout;
}

static jam::String getCellsSvg (const jam::ConfigDocument& manifest, const jam::HashMap<jam::String, const Element*>& cellGroups,
                                const jam::Array<jam::Rectangle<float>>& layout)
{
    const auto cellColour { getColourText (manifest, Id::cell) };
    const auto glyphColour { getColourText (manifest, Id::glyph) };
    jam::String cellsSvg;
    int index { 0 };

    for (auto* row : manifest.getTableRows (Id::glyphs))
    {
        const auto groupId { getGroupId (getGlyphText (manifest, *row)) };

        cellsSvg += getCellSvg (getCellGroup (cellGroups, groupId), groupId, layout.at (index), cellColour, glyphColour);
        ++index;
    }

    return cellsSvg;
}

static jam::String getGuidesSvg (const jam::ConfigDocument& manifest, const jam::Properties& metrics,
                                 const jam::Array<jam::Rectangle<float>>& layout)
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

jam::String getSheetSvg (const jam::ConfigDocument& manifest, const jam::Document::Element& sheetRoot)
{
    static constexpr int sheetMarginRight { 40 };

    const auto metrics { manifest.getProperties (Id::font).getChildWithName (jam::Identifier::toType (Id::metrics)) };
    const double cellWidth { jam::PropertyConvert::toDouble (metrics.getProperty (jam::Identifier::toType (Id::cellWidth))) };
    const auto glyphRowCounts { getGlyphRowCounts (manifest) };
    const auto cellGroups (getCellGroups (sheetRoot));
    const auto layout { getCellLayout (manifest, glyphRowCounts, cellGroups, cellWidth) };
    auto canvasWidth { static_cast<float> (sheetMarginLeft) };

    for (const auto& cellBounds : layout)
        canvasWidth = std::max (canvasWidth, cellBounds.getRight());

    canvasWidth += static_cast<float> (sheetMarginRight);
    const auto canvasHeight { static_cast<float> (getCanvasHeight (getTotalRowCount (glyphRowCounts))) };
    const auto* backgroundRect { getBackgroundRect (sheetRoot) };

    return getDocumentSvg (backgroundRect, canvasWidth, canvasHeight, getGuidesSvg (manifest, metrics, layout),
                           getCellsSvg (manifest, cellGroups, layout), getPassthroughSvg (sheetRoot, backgroundRect),
                           getColourText (manifest, Id::background));
}
