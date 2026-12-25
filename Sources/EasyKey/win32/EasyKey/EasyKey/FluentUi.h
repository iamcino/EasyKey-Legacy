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
#include "stdafx.h"

namespace Gdiplus { class Graphics; class GraphicsPath; }

/*
 * Colors and drawing helpers shared by the windows EasyKey paints itself:
 * the settings window and the windows built on FluentWindow.
 */

//ARGB colors in the macOS System Settings style: opaque grouped cards on a grey window,
//graphite in the dark theme, the user's accent for what is on or chosen
struct FluentPalette {
	DWORD bg, card, cardHover, cardPressed, stroke, divider, track;
	DWORD text, sub, disabled, accent, accentHover, onAccent;
	DWORD field, fieldHover, link, linkHover, good, warning;
	DWORD toggleOff, toggleOffStroke, knob; //a switch that is off, and the round knob of every switch
	DWORD input, inputStroke; //a text field: sunk a step below the card, with a hairline edge
	//Glass only: see-through cards over Acrylic, with the light edge of Cino-UI's Liquid Glass
	bool glass;
	DWORD rimStart, rimMid, rimEnd; //the 1px edge, bright at the top left, dim along the middle
	DWORD sheenStart, sheenMid;    //a faint shine across the top left of a card
	DWORD ring;                    //a hairline just outside the card, so it stays apart from a light wallpaper
};

//the window color behind the cards when Mica is off
COLORREF windowBackground(const bool& dark);
//colors for the light or dark theme; bg is transparent over Mica or Acrylic, solid otherwise.
//With translucent and Glass chosen (vSurfaceStyle) the cards and controls turn see-through
void fillPalette(FluentPalette& pal, const bool& dark, const bool& translucent, const COLORREF& solid);

DWORD argb(const BYTE& alpha, const COLORREF& c);
DWORD fade(const DWORD& color, const int& percent);
RECT makeRect(const int& left, const int& top, const int& width, const int& height);
int centerY(const RECT& rc);

void addRoundRect(Gdiplus::GraphicsPath& path, const RECT& rc, float radius, const bool& roundTop = true, const bool& roundBottom = true);
void fillRound(Gdiplus::Graphics& g, const RECT& rc, const float& radius, const DWORD& fill, const DWORD& stroke = 0,
			   const bool& roundTop = true, const bool& roundBottom = true);
void fillRect(Gdiplus::Graphics& g, const DWORD& color, const RECT& rc);
//a card: fill and hairline, and with Glass the shine and the light edge over it
void fillCard(Gdiplus::Graphics& g, const FluentPalette& pal, const RECT& rc, const float& radius, const DWORD& fill,
			  const bool& roundTop = true, const bool& roundBottom = true);
//Glass only: the shine, the light edge and the outer hairline of a card or raised control; nothing otherwise
void drawGlassEdge(Gdiplus::Graphics& g, const FluentPalette& pal, const RECT& rc, const float& radius,
				   const bool& roundTop = true, const bool& roundBottom = true);
void drawLine(Gdiplus::Graphics& g, const DWORD& color, const int& left, const int& right, const int& y);
//the chosen segment of a segmented control: a raised pill with a soft shadow below it
//the chosen or main thing of a window in the accent color: light from above, so it reads as a solid
//piece and not as a flat slab. The shade only moves away from the text color, never toward it
void fillAccent(Gdiplus::Graphics& g, const FluentPalette& pal, const RECT& rc, const float& radius, const DWORD& accent);
void fillRaised(Gdiplus::Graphics& g, const FluentPalette& pal, const RECT& rc, const float& radius);
//an on/off switch like the one on a Mac: a filled track and a white knob with a soft shadow
void paintToggle(Gdiplus::Graphics& g, const FluentPalette& pal, const RECT& rc, const bool& on, const bool& hot, const bool& enabled);
//a text field like the ones on a Mac: a rounded field with a hairline edge, and an accent halo around it while it has the keyboard
void paintTextField(Gdiplus::Graphics& g, const FluentPalette& pal, const RECT& rc, const float& radius, const bool& focused, const bool& hot);
void drawChevron(Gdiplus::Graphics& g, const DWORD& color, const float& cx, const float& cy, const float& size, const bool& up);

//small site logos for links
enum { MARK_NONE = 0, MARK_GITHUB, MARK_GITLAB };
void fillMark(Gdiplus::Graphics& g, const int& mark, const RECT& rc, const DWORD& color);

//hotkeys in the vSwitchKeyStatus format: 0x100 Ctrl, 0x200 Alt, 0x400 Win, 0x800 Shift
int modifierMask(const WPARAM& vk);
int pressedModifiers();
int countModifiers(const int& mods);
//"Ctrl + Shift + Z" as { "Ctrl", "Shift", "Z" }, one keycap each
vector<wstring> splitHotKey(const wstring& text);
