// logo.h - the Vehicle Care Manager logo, drawn with raylib shapes (no image file needed,
// so it looks the same from any working folder and at any size).
//
// The mark is a speedometer (the vehicle and its mileage) with a green check badge
// (the care: everything is on schedule).

#pragma once

#include "gui.h"

// Draws the square logo mark with its top-left corner at (x, y).
void drawLogoMark(float x, float y, float size);

// Draws the mark and the two-line name next to it, for the dark sidebar.
void drawLogoLockup(const GuiContext& state, float x, float y);

// Sets the window and taskbar icon to the same mark. Call after InitWindow().
void setLogoWindowIcon();
