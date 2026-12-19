#include "gui.h"

// Arham owns this file. Display weekly/monthly cost analytics using
// include/analytics.h. Charts are presentation only; use existing analytics
// results rather than reimplementing totals or percentage calculations.

void drawAnalyticsScreen(GuiContext& state)
{
    (void)state;
    DrawText("Analytics", 260, 100, 28, DARKGRAY);
    DrawText("TODO: weekly/monthly expense summaries and charts",
             260, 150, 18, GRAY);
}
