/**
 * @file Guides.h
 * @brief The parts of a sheet that help the artist and never become a font: labels, guide lines and the background.
 *
 * Each run makes the labels and the lines again from the manifest. Thus a change
 * of a metric shows on the sheet at once, and an edit of a guide on the sheet has
 * no effect.
 */

#pragma once
#include <jam.h>

/** @brief The width of each line of a sheet that is not artwork, in sheet units. A thin line does not hide an edge of the glyph. */
static constexpr float hairlineStrokeWidth { 0.5f };

/**
 * @brief Returns the label and the guide lines of one cell.
 *
 * The horizontal lines show the heights that the glyphs of a family share. The
 * vertical lines show where the next glyph starts. A ligature has one line for
 * each character that it replaces, because its parts must align with the plain
 * characters of the font.
 *
 * The advance lines use the functions of the build. Thus the line on the sheet is
 * the advance that the font gets.
 *
 * @param manifest       The manifest. It holds the guides and their colours.
 * @param metrics        The metrics of the manifest.
 * @param glyphText      The characters of the cell.
 * @param cellBounds     The position of the cell on the sheet.
 * @param labelColour    The colour of the label. The caller reads it one time for all cells.
 * @param advanceColour  The colour of the vertical lines. The caller reads it one time for all cells.
 * @return The Svg text of the label and the lines.
 */
jam::String getCellGuidesSvg (const jam::ConfigDocument& manifest, const jam::Properties& metrics, const jam::String& glyphText,
                              jam::Rectangle<float> cellBounds, std::string_view labelColour, jam::Colour advanceColour);

/**
 * @brief Finds the background, so that a new layout can resize it and does not add a second one.
 *
 * The background has no id. It is the first rect at the top level with a fill,
 * because the rects of the cells are in the glyph groups.
 *
 * @param root  The root element of the sheet.
 * @return The background, or nullptr when the sheet has none.
 */
const jam::Document::Element* getBackgroundRect (const jam::Document::Element& root);

/**
 * @brief Returns the background at the size of the new layout.
 *
 * Only the size and the colour change. Each other attribute stays, because the
 * artist or the editor of the artist can own it.
 *
 * @param backgroundRect    The background of the old sheet, or an empty rect for a new sheet.
 * @param canvasWidth       The width of the sheet.
 * @param canvasHeight      The height of the sheet.
 * @param backgroundColour  The background colour of the manifest.
 * @return The Svg text of the background.
 */
jam::String getBackgroundRectSvg (const jam::Document::Element& backgroundRect, float canvasWidth, float canvasHeight,
                                  std::string_view backgroundColour);
