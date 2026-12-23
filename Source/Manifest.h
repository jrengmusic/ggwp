/**
 * @file Manifest.h
 * @brief The manifest: one markdown file that holds all the data of a font family except the drawings.
 *
 * The commands read the manifest through these functions only. Thus each failure
 * of a manifest names the table or the file at the place where the user can
 * correct it.
 */

#pragma once
#include <jam.h>

/**
 * @brief Returns the sheet file of a weight.
 *
 * The path in the manifest is relative to the manifest and not to the current
 * folder. Thus a family can move to another folder as one unit.
 *
 * @param manifestFile  The manifest file.
 * @param weight        The table of the weight.
 * @return The sheet file. It can be absent.
 */
jam::File getWeightSheetFile (const jam::File& manifestFile, const jam::Properties& weight);

/**
 * @brief Returns the file name that the init command uses for a family.
 *
 * The name has no space and no upper-case letter, so it needs no quotes on a
 * command line and is the same on file systems that ignore case.
 *
 * @param familyName  The name of the family.
 * @return The file name of the manifest.
 */
jam::String getManifestFileName (std::string_view familyName);

/**
 * @brief Returns the first part of the PostScript name of each weight.
 *
 * A PostScript name must not contain a space, and a family name can.
 *
 * @param familyName  The name of the family.
 * @return The family name without its spaces.
 */
jam::String getPostScriptBase (std::string_view familyName);

/**
 * @brief Returns the manifest of a new family.
 *
 * The defaults are a markdown file in the binary and not values in the code. Thus
 * the first manifest of a user is also the example of a complete manifest. It
 * passes the same validation as a file of the user.
 *
 * @param familyName      The name of the family.
 * @param postScriptBase  The first part of the PostScript names.
 * @return The manifest.
 */
jam::ConfigDocument getDefaultManifest (std::string_view familyName, std::string_view postScriptBase);

/**
 * @brief Adds one table of the default manifest to a manifest that does not have it.
 *
 * An older manifest can be without a table that ggwp needs now. The user then
 * gets the default rows and can edit them. The other tables do not change.
 *
 * @param manifest  The manifest that gets the table.
 * @param tableId   The id of the table.
 */
void addDefaultTable (jam::ConfigDocument& manifest, const jam::Identifier& tableId);

/**
 * @brief Adds the glyphs table from the source that loses no artwork.
 *
 * The groups of an existing sheet become the rows, in the order of their ids. Without a
 * sheet, the table gets the printable ASCII characters, which each text font
 * needs.
 *
 * @param document   The manifest that gets the table.
 * @param sheetRoot  The root element of a sheet of the family, or nullptr when no sheet exists.
 */
void addGlyphs (jam::ConfigDocument& document, const jam::Document::Element* sheetRoot);

/**
 * @brief Returns the text of a cell and stops the command when the row has no such cell.
 *
 * It returns the source text, because the inline markup of markdown would change
 * a glyph such as `*` or `_`. A row that the user typed and a row that a command
 * added read in the same way.
 *
 * @param document  The manifest that owns the row.
 * @param row       The row.
 * @param columnId  The id of the column.
 * @return The text of the cell.
 */
jam::String getCellText (const jam::ConfigDocument& document, const jam::Document::Element& row, const jam::Identifier& columnId);

/**
 * @brief Returns the characters of a row of the glyphs table.
 *
 * The backticks of the cell protect the characters from markdown and are not a
 * part of the glyph. The backtick itself has no enclosure, because a backtick
 * cannot enclose a backtick.
 *
 * @param document  The manifest that owns the row.
 * @param row       The row of the glyphs table.
 * @return The characters of the glyph.
 */
jam::String getGlyphText (const jam::ConfigDocument& document, const jam::Document::Element& row);

/**
 * @brief Returns a colour of the sheet and stops the command when the colour table does not have it.
 *
 * A default colour in the code would be a second source, and the user would not
 * see why an edit of the table has no effect.
 *
 * @param manifest  The manifest.
 * @param key       The key of the colour.
 * @return The colour as Svg text.
 */
jam::String getColourText (const jam::ConfigDocument& manifest, const jam::Identifier& key);

/**
 * @brief Reads a manifest file and stops the command when the file is not valid.
 *
 * Each command validates the complete manifest before its first write. Thus a
 * mistake in one table cannot leave a family half updated.
 *
 * The validation leaves out the metrics rule of ConfigValidator. That rule rejects
 * an `int` metric, and the metrics of a font are whole units.
 *
 * @param manifestFile  The manifest file.
 * @return The manifest.
 */
jam::ConfigDocument getValidatedManifest (const jam::File& manifestFile);

/**
 * @brief Replaces the manifest file and tells the user its path.
 *
 * The user edits this file also. Thus the text keeps the table format of
 * markdown, and the file is replaced in one step. The line ending is always CRLF,
 * the same as in a sheet.
 *
 * @param manifestFile  The manifest file.
 * @param document      The manifest.
 */
void writeManifestFile (const jam::File& manifestFile, const jam::ConfigDocument& document);

/**
 * @brief Returns the weight that the user selects and stops the command when the manifest does not have it.
 *
 * There is no default weight. A command that selects one would write the file of
 * a weight that the user did not name.
 *
 * @param args          The command line.
 * @param values        The tables of the manifest.
 * @param manifestFile  The manifest file. Only the failure text needs it.
 * @return The id of the weight table.
 */
jam::Identifier getValidatedWeight (const jam::ArgumentList& args, const jam::Properties& values, const jam::File& manifestFile);
