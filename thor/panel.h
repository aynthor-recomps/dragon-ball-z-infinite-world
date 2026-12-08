/* The bottom screen, 1240 x 1080 as on the AYN Thor. Drawn in plain memory, so macOS and Android show the same thing. */
#ifndef THOR_PANEL_INCLUDED
#define THOR_PANEL_INCLUDED
#include <stdint.h>
enum { PANEL_W = 1240, PANEL_H = 1080 };
typedef struct {
    float health, health_max, ki, ki_max, fatigue, fatigue_max, fusion;
} PanelFighter;
typedef struct {
    int running, fight;        /* the game runs; a fight is on */
    PanelFighter p[2];
} PanelState;

void panel_set(const PanelState *s);        /* any thread */
void panel_message(const char *title, const char *text);   /* any thread: shown until the game runs */
void panel_draw(uint32_t *px);              /* UI thread: PANEL_W x PANEL_H, bytes R G B A */
void panel_touch(int x, int y);             /* UI thread: a tap, in panel pixels */
void panel_step(const uint8_t *m, int fight);   /* game thread: reads the fighters from the game's memory */
void panel_settings_flush(void);            /* game thread: saves the choices a tap changed */
void panel_select_tab(int tab);             /* (tests) 0 fight, 1 extras */
int panel_dead_zone_check(void);            /* (tests) number of touch targets smaller than 110 px */
#endif
