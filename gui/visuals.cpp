// visuals.cpp - vehicle icons, service-status bar and empty states.
// Owner: Muhammad Abdullah.

#include "visuals.h"
#include "maintenance.h"    // kmUntilDue, intervalFor, getAlertLevel

namespace {

const Color BAR_TRACK  = Color{ 226, 231, 238, 255 };
const Color OK_GREEN   = Color{ 34, 170, 110, 255 };
const Color WARN_AMBER = Color{ 245, 158, 11, 255 };
const Color BAD_RED    = Color{ 220, 38, 38, 255 };

// Mixes a colour with white (amount 0 = unchanged, 1 = white) or with black (negative amount).
Color shade(Color c, float amount)
{
    const float target = (amount >= 0.0f) ? 255.0f : 0.0f;
    const float t = (amount >= 0.0f) ? amount : -amount;
    return Color{ static_cast<unsigned char>(c.r + (target - c.r) * t),
                  static_cast<unsigned char>(c.g + (target - c.g) * t),
                  static_cast<unsigned char>(c.b + (target - c.b) * t), c.a };
}

float measure(const GuiContext& state, const char* text, float size)
{
    const Font& font = (size >= 22.0f) ? state.uiFontBold : state.uiFont;
    if (!IsFontValid(font))
    {
        return static_cast<float>(MeasureText(text, static_cast<int>(size)));
    }
    return MeasureTextEx(font, text, size, 0.0f).x;
}

// A wheel: dark tyre, lighter hub.
void drawWheel(Vector2 center, float radius, Color color)
{
    DrawCircleV(center, radius, shade(color, -0.45f));
    DrawCircleV(center, radius * 0.42f, shade(color, 0.55f));
}

void drawCar(float x, float y, float s, Color c)
{
    DrawRectangleRounded(Rectangle{ x + 0.18f * s, y + 0.17f * s, 0.62f * s, 0.36f * s }, 0.5f, 8, c);   // cabin
    DrawRectangleRounded(Rectangle{ x, y + 0.42f * s, s, 0.30f * s }, 0.45f, 8, c);                     // body
    const Color glass = shade(c, 0.65f);
    DrawRectangleRounded(Rectangle{ x + 0.26f * s, y + 0.24f * s, 0.21f * s, 0.17f * s }, 0.3f, 6, glass);
    DrawRectangleRounded(Rectangle{ x + 0.52f * s, y + 0.24f * s, 0.21f * s, 0.17f * s }, 0.3f, 6, glass);
    drawWheel(Vector2{ x + 0.26f * s, y + 0.74f * s }, 0.14f * s, c);
    drawWheel(Vector2{ x + 0.76f * s, y + 0.74f * s }, 0.14f * s, c);
}

void drawMotorcycle(float x, float y, float s, Color c)
{
    const Vector2 rear{ x + 0.20f * s, y + 0.70f * s };
    const Vector2 front{ x + 0.82f * s, y + 0.70f * s };
    const float thick = 0.07f * s;

    DrawRing(rear, 0.12f * s, 0.18f * s, 0.0f, 360.0f, 24, c);      // wheels
    DrawRing(front, 0.12f * s, 0.18f * s, 0.0f, 360.0f, 24, c);

    DrawLineEx(rear, Vector2{ x + 0.42f * s, y + 0.52f * s }, thick, c);                       // swing arm
    DrawLineEx(Vector2{ x + 0.42f * s, y + 0.52f * s }, Vector2{ x + 0.66f * s, y + 0.52f * s }, thick, c);
    DrawLineEx(front, Vector2{ x + 0.70f * s, y + 0.27f * s }, thick, c);                      // fork
    DrawLineEx(Vector2{ x + 0.60f * s, y + 0.25f * s }, Vector2{ x + 0.82f * s, y + 0.23f * s }, thick, c);   // handlebar

    DrawRectangleRounded(Rectangle{ x + 0.42f * s, y + 0.34f * s, 0.22f * s, 0.15f * s }, 0.5f, 6, c);   // tank
    DrawRectangleRounded(Rectangle{ x + 0.18f * s, y + 0.40f * s, 0.26f * s, 0.09f * s }, 0.5f, 6, c);   // seat
    DrawRectangle(static_cast<int>(x + 0.44f * s), static_cast<int>(y + 0.53f * s),
                  static_cast<int>(0.18f * s), static_cast<int>(0.14f * s), shade(c, -0.25f));            // engine
}

} // namespace

void drawVehicleIcon(VehicleType type, float x, float y, float size, Color color)
{
    if (type == VEHICLE_BIKE)
    {
        drawMotorcycle(x, y, size, color);
    }
    else
    {
        drawCar(x, y, size, color);
    }
}

float vehicleHealth(const Database& db, const Vehicle& vehicle, AlertLevel& worstLevel)
{
    float worstShare = 0.0f;
    worstLevel = ALERT_OK;

    for (int t = 0; t < SERVICE_TYPE_COUNT; t++)
    {
        const ServiceType type = static_cast<ServiceType>(t);
        const int remaining = kmUntilDue(db, vehicle, type);
        const int interval = intervalFor(vehicle, type);

        float share = 1.0f;
        if (interval > 0)
        {
            share = 1.0f - static_cast<float>(remaining) / static_cast<float>(interval);
        }
        if (share < 0.0f) share = 0.0f;
        if (share > 1.0f) share = 1.0f;
        if (share > worstShare) worstShare = share;

        const AlertLevel level = getAlertLevel(remaining);
        if (level > worstLevel) worstLevel = level;     // ALERT_OK < ALERT_DUE_SOON < ALERT_OVERDUE
    }

    return worstShare;
}

void drawHealthBar(Rectangle bar, float usedShare, AlertLevel level)
{
    Color fill = OK_GREEN;
    if (level == ALERT_OVERDUE) fill = BAD_RED;
    else if (level == ALERT_DUE_SOON) fill = WARN_AMBER;

    DrawRectangleRounded(bar, 0.5f, 6, BAR_TRACK);
    if (usedShare > 0.0f)
    {
        const float minWidth = bar.height;      // keep a tiny fill visible and round
        float width = bar.width * usedShare;
        if (width < minWidth) width = minWidth;
        DrawRectangleRounded(Rectangle{ bar.x, bar.y, width, bar.height }, 0.5f, 6, fill);
    }
}

void drawEmptyState(const GuiContext& state, Rectangle area, EmptyIcon icon,
                    const char* title, const char* hint)
{
    const float centerX = area.x + area.width / 2.0f;
    const float top = area.y + 16.0f;
    const float badgeRadius = 34.0f;
    const Vector2 badge{ centerX, top + badgeRadius };

    if (icon == EmptyIcon::AllClear)
    {
        DrawCircleV(badge, badgeRadius, Color{ 220, 252, 231, 255 });
        DrawCircleV(badge, badgeRadius * 0.62f, OK_GREEN);
        DrawLineEx(Vector2{ badge.x - 10.0f, badge.y + 1.0f }, Vector2{ badge.x - 3.0f, badge.y + 8.0f }, 4.0f, WHITE);
        DrawLineEx(Vector2{ badge.x - 3.0f, badge.y + 8.0f }, Vector2{ badge.x + 11.0f, badge.y - 7.0f }, 4.0f, WHITE);
    }
    else
    {
        DrawCircleV(badge, badgeRadius, Color{ 219, 234, 254, 255 });
        drawVehicleIcon(VEHICLE_CAR, badge.x - 22.0f, badge.y - 22.0f, 44.0f, Color{ 47, 111, 176, 255 });
    }

    const float titleY = top + 2.0f * badgeRadius + 14.0f;
    drawUiText(state, title, centerX - measure(state, title, 22.0f) / 2.0f, titleY, 22.0f, Color{ 35, 45, 60, 255 });
    drawUiText(state, hint, centerX - measure(state, hint, 16.0f) / 2.0f, titleY + 34.0f, 16.0f, GRAY);
}
