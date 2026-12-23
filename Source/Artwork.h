/**
 * @file Artwork.h
 * @brief Moves the drawings of a glyph together with its cell.
 *
 * A change of the glyphs table moves the cells of a sheet. The artist drew each
 * glyph at the old position, so the artwork must follow its cell without any
 * other change.
 */

#pragma once
#include <jam.h>

/**
 * @brief Returns the text of one artwork element at the new position of its cell.
 *
 * An element that does not move keeps its source text. Thus a second run on an
 * unchanged manifest changes no artwork.
 *
 * Each tag has its own coordinate attributes. A tag with no known rule stops the
 * command, because artwork at the old position would land in the cell of another
 * glyph.
 *
 * @param artwork  The element that the artist drew.
 * @param deltaX   The horizontal move of the cell, in sheet units.
 * @param deltaY   The vertical move of the cell, in sheet units.
 * @param groupId  The id of the glyph group. The failure text names it, so the user can find the element.
 * @return The Svg text of the element.
 */
jam::String getArtworkSvg (const jam::Document::Element& artwork, float deltaX, float deltaY, std::string_view groupId);

/**
 * @brief Returns the one text form of a sheet coordinate.
 *
 * All coordinates of a sheet use this form, so equal positions give equal text
 * and a new run gives no false difference in a version control system. Three
 * decimal places are finer than one font unit.
 *
 * @param coordinate  The coordinate, in sheet units.
 * @return The coordinate text.
 */
jam::String getCoordinateText (float coordinate);
