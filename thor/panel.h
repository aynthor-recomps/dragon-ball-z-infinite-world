/* The bottom screen, 1240 x 1080 as on the AYN Thor. Drawn in plain memory, so macOS and Android show the same thing. */
#ifndef THOR_PANEL_INCLUDED
#define THOR_PANEL_INCLUDED
#include <stdint.h>
enum { PANEL_W = 1240, PANEL_H = 1080 };
enum { PANEL_SKILLS = 10, PANEL_COMBOS = 60 };
typedef struct {
    float health, health_max, ki, ki_max, fatigue, fatigue_max, fusion;
    int id;                    /* who it is: the order of the game's faces, 0 Goku to 41 Pikkon */
    struct { short text; uint8_t type, level; } skill[PANEL_SKILLS];   /* the capsules it brought: DATA_USA's file with its name and help */
    int skills, combos;
    uint8_t combo[PANEL_COMBOS][10];   /* the pictures of the buttons to press (the game's numbers for them, plus 1), 0 at the end */
} PanelFighter;
typedef struct {
    int running, fight, paused;   /* the game runs; a fight is on; the pause menu is up */
    PanelFighter p[2];
    float time;                /* what is left of the fight, in sixtieths of a second; below 0: no limit */
} PanelState;

void panel_set(const PanelState *s);        /* any thread */
void panel_message(const char *title, const char *text);   /* any thread: shown until the game runs */
void panel_open_disc(const char *iso);       /* UI thread, once: the game's pictures */
void panel_draw(uint32_t *px);              /* UI thread: PANEL_W x PANEL_H, bytes R G B A */
uint32_t panel_buttons(void);               /* game thread: the controller buttons the panel presses (pause) */
void panel_touch(int x, int y);             /* UI thread: a tap, in panel pixels */
void panel_step(const uint8_t *m, int fight);   /* game thread: reads the fighters from the game's memory */
void panel_settings_flush(void);            /* game thread: saves the choices a tap changed */
void panel_select_tab(int tab);             /* (tests) 0 fight, 1 skills, 2 combos, 3 to 5 extras; +10: player 2's */
int panel_dead_zone_check(void);            /* (tests) number of touch targets smaller than 110 px */
#endif
