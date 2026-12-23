/**
 * @file Init.h
 * @brief The init command: it starts a font family, and it brings the sheets of a family back in line with the manifest.
 */

#pragma once
#include <jam.h>

/** @brief Returns the option of the init command. The command table and the argument reader share it, so the text has one source. */
const jam::String& getInitOption();

/**
 * @brief Creates what a family does not have, then makes each sheet again from the manifest.
 *
 * One command does both, so the user runs the same command after each edit of
 * the manifest. The command is safe to repeat: the artwork stays, and a manifest
 * that is complete is not written.
 *
 * A manifest can have no glyphs table while its sheets already hold glyphs. Then
 * the first sheet on disk gives the table. A default table would remove the cells
 * of all other glyphs, and their artwork with them.
 *
 * The files are in the current folder. The family name gives the file name of the
 * manifest, so the option needs no path.
 *
 * @param args  The command line. It must hold the init option with the family name.
 */
void runInitCommand (const jam::ArgumentList& args);
