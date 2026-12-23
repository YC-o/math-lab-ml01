#include "Board.h"
#include "Config.h"
#include "App.h"
#include "OLED.h"

static Screen frame;
static App app;

int main(void)
{
    int stage = ML_STAGE, ready = 0, dirty = 1, phase = -1;
    uint32_t now, last;
    Diagnostics prev = {0,0,0};
    Board_Init();
    App_Init(&app);
    /* A key held at reset selects diagnostics without changing the step. */
    while (Board_Millis() < 100) {
        int event = Board_Pop();
        if (event == KEY_DOWN && stage == 4) stage = 2;
    }
    last = Board_Millis() - 500u;
    for (;;) {
        int event;
        Diagnostics d;
        int nextPhase;
        while ((event = Board_Pop()) != NONE) {
            if (event == KEY_DOWN) continue;
            if (stage == 2 && event != LEFT && event != RIGHT) continue;
            App_Input(&app, event);
            dirty = 1;
        }
        now = Board_Millis();
        if (stage == 1 || (stage != 4 && phase != 2 && now < 1300u)) nextPhase = (int)((now / 500u) % 2u);
        else nextPhase = 2;
        if (nextPhase != phase) {
            phase = nextPhase;
            dirty = 1;
        }
        if (!ready) {
            if (now - last < 500u) continue;
            last = now;
            ready = OLED_Init();
            if (!ready) continue;
            dirty = 1;
        } else if (now - last < 33u) continue;
        if (stage != 2 && !dirty) continue;
        d = Board_Read();
        if (stage == 2 && (d.edges != prev.edges || d.invalid != prev.invalid ||
                           d.dropped != prev.dropped)) dirty = 1;
        last = now;
        if (!dirty) continue;
        prev = d;
        if (phase != 2) Screen_Check(&frame, phase);
        else App_Draw(&app, &frame, stage, d.edges, d.invalid, d.dropped);
        ready = OLED_Show(&frame);
        dirty = 0;
    }
}
