// visuals.h - small shared drawing helpers: vehicle icons, service-status bar, empty states.
// Everything is drawn with raylib shapes, so there are no image files to load.
// Owner: Muhammad Abdullah.

#pragma once

#include "gui.h"

enum class EmptyIcon { Vehicle, AllClear };

// Flat car or motorcycle icon inside a size x size box with its top-left corner at (x, y).
void drawVehicleIcon(VehicleType type, float x, float y, float size, Color color);

// How close a vehicle is to its next service: returns 0.0 (just serviced) to 1.0 (due or
// overdue) for the service that is closest to due, and the worst alert level of the vehicle.
float vehicleHealth(const Database& db, const Vehicle& vehicle, AlertLevel& worstLevel);

// Thin progress bar: filled to 'usedShare' (0 to 1), green / orange / red by alert level.
void drawHealthBar(Rectangle bar, float usedShare, AlertLevel level);

// Centred icon, title and hint inside 'area', for lists that have nothing to show yet.
void drawEmptyState(const GuiContext& state, Rectangle area, EmptyIcon icon,
                    const char* title, const char* hint);
