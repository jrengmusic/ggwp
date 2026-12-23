/**
 * @file Sheet.h
 * @brief The glyph sheet: one Svg file that holds all drawings of a weight, one cell for each glyph.
 *
 * The manifest owns the list of glyphs and the metrics. The sheet owns only the
 * artwork and the width of each cell. Everything else on a sheet comes from the
 * manifest again in each run.
 */

#pragma once
#include <jam.h>

/**
 * @brief Returns the text of a sheet that agrees with the manifest and keeps the artwork.
 *
 * The layout is made new in each run and is not edited in place. Thus the same
 * manifest and the same artwork always give the same text.
 *
 * - The glyphs table selects the cells. A glyph that leaves the table loses its
 *   cell and its artwork.
 * - A cell keeps its width, because the width gives the advance of the glyph and
 *   the artist can change it.
 * - The rows are separate for one, two and three characters, because the cells of
 *   one row must have the same number of characters to align.
 * - An element at the top level that ggwp did not make stays on the sheet. It can
 *   be a note of the artist.
 *
 * These conditions stop the command:
 * - A row of the glyphs table holds the space or the notdef. The build makes both.
 * - A row holds more than three characters. The sheet has no row for them.
 *
 * @param manifest   The manifest of the family.
 * @param sheetRoot  The root element of the old sheet. It has no child when no sheet exists.
 * @return The complete Svg text of the sheet.
 */
jam::String getSheetSvg (const jam::ConfigDocument& manifest, const jam::Document::Element& sheetRoot);

/**
 * @brief Parses a sheet and stops the command when the text is not valid XML.
 *
 * An empty text gives an empty document and is no failure, because the first run
 * for a weight has no sheet. Any other text that does not parse must stop here. If
 * it did not, the command would replace the drawings of the artist with an empty
 * sheet.
 *
 * @param sheetText  The text of the sheet file.
 * @param origin     The name of the text in the failure message.
 * @return The parsed sheet.
 */
std::unique_ptr<jam::XmlDocument> getSheetDocument (std::string_view sheetText, std::string_view origin);

/**
 * @brief Returns the group id that joins a cell of the sheet to a row of the glyphs table.
 *
 * The id holds the codepoints as hexadecimal digits. A quotation mark or a
 * space is not valid in an XML id, and an Svg editor can change it.
 *
 * @param text  The characters of the glyph.
 * @return The id of the glyph group.
 */
jam::String getGroupId (const jam::String& text);

/**
 * @brief Returns the width of a new ligature cell.
 *
 * The cell covers the plain cells of its characters and the space between them.
 * Thus the cells of a ligature row align with the cells of the plain rows above
 * it.
 *
 * @param codepointCount  The number of characters of the ligature.
 * @param cellWidth       The width of one plain cell, from the manifest.
 * @return The width of the cell, in sheet units.
 */
double getLigatureCellWidth (int codepointCount, double cellWidth);

/**
 * @brief Replaces a sheet file and tells the user its path.
 *
 * The file is replaced in one step, so a failure never leaves half of a sheet on
 * disk. The line ending is always CRLF. Thus a sheet has the same bytes on each
 * platform.
 *
 * The command creates the folder, because the manifest can name a folder that the
 * user did not make.
 *
 * @param sheetFile  The sheet file.
 * @param sheetText  The complete Svg text.
 */
void writeSheetFile (const jam::File& sheetFile, std::string_view sheetText);
