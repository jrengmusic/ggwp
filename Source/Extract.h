/**
 * @file Extract.h
 * @brief The extract command: it makes a glyph sheet from an existing font.
 *
 * A family that already has fonts can move to glyph sheets without a new drawing.
 */

#pragma once
#include <jam.h>

/** @brief Returns the option of the extract command. The command table and the argument reader share it, so the text has one source. */
const jam::String& getExtractOption();

/**
 * @brief Writes the glyph sheet of one weight from a font.
 *
 * The outlines go into a raw sheet first. Then the layout of the init command
 * reads the raw sheet as if an artist drew it. Thus both commands give sheets of
 * the same form, and the layout has one source.
 *
 * The font can use any number of units per em. The command scales each outline
 * and each advance to the units of the build, so a build of the new sheet gives
 * the same advances back.
 *
 * A font does not list its ligatures. The command gives HarfBuzz each pair and
 * each group of three characters that the substitution tables name, and keeps
 * the texts that become one glyph. The number of tries increases with the cube of
 * these characters, so this search is the largest cost of the command.
 *
 * The glyphs table of the manifest selects the cells of the sheet. The manifest
 * does not change.
 *
 * These conditions stop the command, because the sheet would lose a glyph with
 * no message:
 * - A character has an advance but no outline.
 * - A substitution gives a glyph that no character and no found ligature reaches.
 *
 * @param args  The command line. It must hold the extract, manifest and weight options.
 */
void runExtractCommand (const jam::ArgumentList& args);

/**
 * @brief Loads a font and stops the command when FreeType cannot open it.
 *
 * The build command uses it to load the font that it wrote. Thus the proof of a
 * build reads a font in the same way as the extract command.
 *
 * @param typeface   The owner of the loaded font.
 * @param fontBytes  The bytes of the font file.
 * @param fontFile   The font file. Only the failure text needs it.
 * @return The index of the font in @p typeface.
 */
int registerTypeface (jam::Typeface& typeface, const jam::MemoryBlock& fontBytes, const jam::File& fontFile);
