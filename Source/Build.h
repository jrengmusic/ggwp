/**
 * @file Build.h
 * @brief The build command: it makes a font from a manifest and a glyph sheet.
 */

#pragma once
#include <jam.h>

/** @brief Returns the option of the build command. The command table and the argument reader share it, so the text has one source. */
const jam::String& getBuildOption();

/**
 * @brief Writes the font of one weight, then proves that the font is correct.
 *
 * The proof loads the written bytes with FreeType, which shares no code with the
 * writer. It compares each glyph with the document that made the font. Thus a
 * defect of the writer stops the command and does not reach an application that
 * installs the font.
 *
 * The font file is already on disk when the proof runs. After a failure the file
 * stays there, so the user can examine it. The exit code tells a script not to
 * use it.
 *
 * The output path is relative to the current folder and not to the manifest,
 * because the user types it on the command line.
 *
 * @param args  The command line. It must hold the build, weight and out options.
 */
void runBuildCommand (const jam::ArgumentList& args);
