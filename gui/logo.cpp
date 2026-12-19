// logo.cpp - draws the Vehicle Care Manager logo and sets the window icon.
// Owner: Muhammad Abdullah.

#include <cmath>

#include "logo.h"

namespace {

const Color BRAND_BLUE  = Color{ 47, 111, 176, 255 };
const Color BRAND_GREEN = Color{ 34, 170, 110, 255 };
const Color BRAND_TRACK = Color{ 255, 255, 255, 70 };   // the unfilled part of the gauge

const float GAUGE_START_DEG = 135.0f;    // bottom left
const float GAUGE_END_DEG   = 405.0f;    // bottom right, going over the top
const float GAUGE_FILL      = 0.68f;     // how far the needle points (0 to 1)

// ----- window icon helpers: the icon is painted into an Image on the CPU -----

// Paints a thick line as a row of dots (raylib's Image functions only draw 1 px lines).
void iconDotLine(Image& image, float x1, float y1, float x2, float y2, int radius, Color color)
{
    const int steps = 24;
    for (int i = 0; i <= steps; i++)
    {
        const float t = static_cast<float>(i) / static_cast<float>(steps);
        ImageDrawCircle(&image, static_cast<int>(x1 + (x2 - x1) * t),
                        static_cast<int>(y1 + (y2 - y1) * t), radius, color);
    }
}

} // namespace

void drawLogoMark(float x, float y, float size)
{
    const float s = size;

    // Rounded blue badge.
    DrawRectangleRounded(Rectangle{ x, y, s, s }, 0.28f, 16, BRAND_BLUE);

    // Gauge: a faint full arc, a bright arc up to the needle, the needle and its hub.
    const Vector2 center{ x + 0.46f * s, y + 0.47f * s };
    const float outer = 0.31f * s;
    const float inner = 0.235f * s;
    const float needleDeg = GAUGE_START_DEG + (GAUGE_END_DEG - GAUGE_START_DEG) * GAUGE_FILL;

    DrawRing(center, inner, outer, GAUGE_START_DEG, GAUGE_END_DEG, 48, BRAND_TRACK);
    DrawRing(center, inner, outer, GAUGE_START_DEG, needleDeg, 48, WHITE);

    const float needleRad = needleDeg * DEG2RAD;
    const Vector2 tip{ center.x + std::cos(needleRad) * 0.24f * s,
                       center.y + std::sin(needleRad) * 0.24f * s };
    DrawLineEx(center, tip, 0.05f * s, WHITE);
    DrawCircleV(center, 0.065f * s, WHITE);

    // Green check badge at the bottom right: the "care" part of the name.
    const Vector2 badge{ x + 0.76f * s, y + 0.76f * s };
    DrawCircleV(badge, 0.225f * s, WHITE);
    DrawCircleV(badge, 0.19f * s, BRAND_GREEN);

    const Vector2 p1{ badge.x - 0.09f * s, badge.y + 0.00f * s };
    const Vector2 p2{ badge.x - 0.025f * s, badge.y + 0.07f * s };
    const Vector2 p3{ badge.x + 0.095f * s, badge.y - 0.07f * s };
    DrawLineEx(p1, p2, 0.05f * s, WHITE);
    DrawLineEx(p2, p3, 0.05f * s, WHITE);
    DrawCircleV(p2, 0.025f * s, WHITE);     // rounds the corner of the check
}

void drawLogoLockup(const GuiContext& state, float x, float y)
{
    drawLogoMark(x, y, 48.0f);
    drawUiText(state, "Vehicle Care", x + 58.0f, y + 2.0f, 22.0f, WHITE);
    drawUiText(state, "MANAGER", x + 59.0f, y + 29.0f, 14.0f, Color{ 143, 180, 222, 255 });
}

void setLogoWindowIcon()
{
    // A 64 x 64 round badge with the same gauge and check.
    Image icon = GenImageColor(64, 64, BLANK);

    ImageDrawCircle(&icon, 32, 32, 31, BRAND_BLUE);

    // Gauge ring: a white disc, a blue disc inside it, and a blue block that opens the bottom.
    ImageDrawCircle(&icon, 30, 30, 19, WHITE);
    ImageDrawCircle(&icon, 30, 30, 14, BRAND_BLUE);
    ImageDrawRectangle(&icon, 18, 40, 24, 14, BRAND_BLUE);

    // Needle and hub.
    iconDotLine(icon, 30.0f, 30.0f, 41.0f, 20.0f, 2, WHITE);
    ImageDrawCircle(&icon, 30, 30, 3, WHITE);

    // Green check badge.
    ImageDrawCircle(&icon, 47, 47, 12, WHITE);
    ImageDrawCircle(&icon, 47, 47, 10, BRAND_GREEN);
    iconDotLine(icon, 42.0f, 47.0f, 46.0f, 51.0f, 1, WHITE);
    iconDotLine(icon, 46.0f, 51.0f, 52.0f, 43.0f, 1, WHITE);

    SetWindowIcon(icon);
    UnloadImage(icon);
}
