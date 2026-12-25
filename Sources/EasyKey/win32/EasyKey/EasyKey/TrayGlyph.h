/*----------------------------------------------------------
EasyKey - Vietnamese input for Windows 11.
Copyright (C) 2026 Cino

SPDX-License-Identifier: GPL-3.0-only OR MIT

This file was written for EasyKey and holds no OpenKey code.
Inside EasyKey it is used under the GNU GPL version 3, like
the rest of the program. On its own you may also use it under
the MIT license, see LICENSES/MIT.txt.
-----------------------------------------------------------*/
#pragma once
#include <vector>
#include <cstdint>

/*
 * The tray icon, drawn for the exact pixel size the taskbar asks for instead of
 * scaled from a fixed set of sizes: the squircle tile of the app icon with V, E or, in mixed
 * mode, both on it, small.
 * The letters are strokes with round ends, of one height; the bars and stem of E cover whole
 * pixels at every size, so the letter stays sharp.
 * Plain C++ with no Windows calls, so it can be checked anywhere.
 */

#define TRAY_GLYPH_E	0 //English
#define TRAY_GLYPH_V	1 //Vietnamese
#define TRAY_GLYPH_EV	2 //English and Vietnamese mixed

//coverage of size x size pixels, row by row, 0..255: the tile, and the letters (TRAY_GLYPH_*) inside it;
//the rows the tile spans, for its gradient
void drawTrayGlyph(const int& size, const int& letters,
				   std::vector<unsigned char>& tile, std::vector<unsigned char>& letter,
				   int& tileTop, int& tileBottom);

//the colors of the tray glyph as 0xRRGGBB: the tile and its letters
struct TrayGlyphColors { uint32_t tile, letter; };

//the Glass look of the tray glyph, used while the windows are set to Glass: the same tile and letters,
//the tile frosted (partly see-through, lighter at the top), a soft shine over its upper part and a light
//edge brightest at the top left, after Cino-UI's Liquid Glass. The letters stay solid, so they keep their
//contrast on any taskbar. Fills size x size straight-alpha 0xAARRGGBB pixels, row by row
void shadeTrayGlass(const int& size, const int& letters, const TrayGlyphColors& colors, const bool& darkTaskbar,
					std::vector<uint32_t>& pixels);
