/* The animators script of cui_gpu_bench_animators and cui_gpu_bench_mixed: one small change at a time. */
#include "gpu_bench.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define GA_DOTS 24
#define GA_ROWS 14
#define GA_LOG_LINES 120
#define GA_BUTTONS 12           /* 6 in the toolbar, 6 in the actions card */

enum {
    GA_IDLE, GA_CARET, GA_DOTS_BLINK, GA_SPINNER, GA_LIST_HOVER, GA_BUTTON_HOVER,
    GA_LOG_SCROLL, GA_PROGRESS, GA_COUNTER, GA_COMBO, GA_PHASES
};

static const char *const ga_phase_names[GA_PHASES] = {
    "idle", "caret", "blinking dots", "spinner", "list hover", "button hover",
    "scroll in a panel", "progress bar", "counter", "spinner, dots and caret",
};

typedef struct ga_phase_stats {
    double call_sum, call_max, build_sum;
    int frames;
} ga_phase_stats;

struct gb_anim {
    int phase, frame;            /* the phase running and its frame */
    float progress;
    int counter;
    char field[64];
    cui_rect field_rect, log_rect, rows[GA_ROWS], buttons[GA_BUTTONS];
    ga_phase_stats stats[GA_PHASES];
};

static bool ga_has(const gb_anim *a, int p) {
    return a->phase == p || (a->phase == GA_COMBO && (p == GA_CARET || p == GA_DOTS_BLINK || p == GA_SPINNER));
}

static cui_color ga_dot_color(const gb_anim *a, int i) {
    bool lit = true;
    if (ga_has(a, GA_DOTS_BLINK)) lit = !(i == (a->frame / 6) % GA_DOTS || (i == 5 && (a->frame / 30) % 2) || (i == 20 && (a->frame / 45) % 2));
    return lit ? CUI_RGB(0x22c55e) : CUI_RGB(0xef4444);
}

static void ga_chart_paint(cui_ctx *ui, cui_rect r, void *user) {
    (void)user;
    cui_vec2 p[60];
    for (int i = 0; i < 60; i++) p[i] = (cui_vec2){ r.x + i * r.w / 59, r.y + r.h * 0.5f + sinf(i * 0.35f) * r.h * 0.3f };
    cui_draw_polyline(ui, p, 60, 2, CUI_RGB(0x3b82f6), false);
}

static void ga_card_begin(cui_ctx *ui, const char *title) {
    cui_column_begin(ui, &(cui_box){ .width = CUI_FILL, .height = CUI_FILL, .pad = 14, .gap = 10, .radius = 10, .border = 1, .bg = CUI_RGB(0xffffff) });
    cui_text(ui, title, .font = CUI_FONT_MEDIUM, .size = 14);
}

static void ga_frame(gb_anim *a, cui_ctx *ui) {
    static const char *const names[6] = { "New", "Deploy", "Restart", "Logs", "Share", "Settings" };
    cui_column(ui, .width = CUI_FILL, .height = CUI_FILL, .bg = CUI_RGB(0xf5f5f0)) {
        cui_row(ui, .width = CUI_FILL, .height = CUI_PX(52), .pad_x = 16, .gap = 8, .align = CUI_ALIGN_CENTER, .bg = CUI_RGB(0xffffff)) {
            cui_text(ui, "Operations", .font = CUI_FONT_MEDIUM, .size = 16);
            cui_input(ui, "search", a->field, sizeof a->field, .placeholder = "Search services", .width = CUI_PX(260));
            a->field_rect = cui_last_rect(ui);
            cui_spacer(ui);
            for (int i = 0; i < 6; i++) { cui_button(ui, names[i]); a->buttons[i] = cui_last_rect(ui); }
        }
        cui_row(ui, .width = CUI_FILL, .height = CUI_FILL, .pad = 12, .gap = 12) {
            cui_column(ui, .width = CUI_PX(240), .height = CUI_FILL, .gap = 4) {
                cui_text(ui, "Services", .font = CUI_FONT_MEDIUM, .size = 14);
                for (int i = 0; i < GA_DOTS; i++) {
                    char name[32];
                    snprintf(name, sizeof name, "service-%02d", i + 1);
                    cui_row(ui, .width = CUI_FILL, .gap = 8, .align = CUI_ALIGN_CENTER) {
                        cui_box(ui, .width = CUI_PX(10), .height = CUI_PX(10), .radius = 5, .bg = ga_dot_color(a, i)) {}
                        cui_text(ui, name, .size = 13, .nowrap = true);
                    }
                }
            }
            cui_column(ui, .width = CUI_FILL, .height = CUI_FILL, .gap = 12) {
                cui_row(ui, .width = CUI_FILL, .height = CUI_FILL, .gap = 12) {
                    ga_card_begin(ui, "Build");
                    if (ga_has(a, GA_SPINNER)) cui_spinner(ui, 28);
                    else cui_box(ui, .width = CUI_PX(28), .height = CUI_PX(28), .radius = 14, .bg = CUI_RGB(0xdcfce7)) {}
                    cui_text(ui, "main, 4 jobs", .size = 13);
                    cui_box_end(ui);
                    ga_card_begin(ui, "Upload");
                    cui_progress(ui, ga_has(a, GA_PROGRESS) ? a->progress : 0.4f, .show_value = true, .label = "artifacts.tar");
                    cui_box_end(ui);
                    ga_card_begin(ui, "Requests");
                    char count[32];
                    snprintf(count, sizeof count, "%d", 18240 + a->counter);
                    cui_text(ui, count, .size = 28, .font = CUI_FONT_DISPLAY, .tabular = true);
                    cui_box_end(ui);
                }
                cui_row(ui, .width = CUI_FILL, .height = CUI_FILL, .gap = 12) {
                    ga_card_begin(ui, "Log");
                    cui_scroll_begin(ui, &(cui_scroll_opts){ .id = "log", .width = CUI_FILL, .height = CUI_FILL });
                    for (int i = 0; i < GA_LOG_LINES; i++) {
                        char line[64];
                        snprintf(line, sizeof line, "%04d  worker %d finished task %d", i, i % 7, i * 13 % 997);
                        cui_text(ui, line, .size = 12, .font = CUI_FONT_MONO, .nowrap = true);
                    }
                    cui_scroll_end(ui);
                    a->log_rect = cui_last_rect(ui);
                    cui_box_end(ui);
                    ga_card_begin(ui, "Latency");
                    cui_canvas(ui, "latency", CUI_FILL, CUI_FILL, ga_chart_paint, NULL, 0);
                    cui_box_end(ui);
                    ga_card_begin(ui, "Actions");
                    for (int row = 0; row < 2; row++)
                        cui_row(ui, .gap = 8) {
                            for (int i = 0; i < 3; i++) { cui_button(ui, names[row * 3 + i], .variant = CUI_BUTTON_SECONDARY); a->buttons[6 + row * 3 + i] = cui_last_rect(ui); }
                        }
                    cui_box_end(ui);
                }
            }
            cui_column(ui, .width = CUI_PX(260), .height = CUI_FILL, .gap = 2) {
                cui_text(ui, "Recent", .font = CUI_FONT_MEDIUM, .size = 14);
                for (int i = 0; i < GA_ROWS; i++) {
                    char title[32], when[16];
                    snprintf(title, sizeof title, "Deploy #%d", 4120 - i);
                    snprintf(when, sizeof when, "%dm", i * 3 + 1);
                    cui_list_item(ui, title, .trailing = when);
                    a->rows[i] = cui_last_rect(ui);
                }
            }
        }
        cui_row(ui, .width = CUI_FILL, .height = CUI_PX(26), .pad_x = 16, .align = CUI_ALIGN_CENTER, .bg = CUI_RGB(0xffffff))
            cui_text(ui, "24 services, 2 degraded", .size = 12);
    }
}

static void ga_center(cui_ctx *ui, cui_rect r) {
    cui_input_mouse_move(ui, r.x + r.w * 0.5f, r.y + r.h * 0.5f);
}

/* The input of frame f of a phase; frame 0 lets go of the last phase's pointer and focus. */
static void ga_step(gb_anim *a, cui_ctx *ui, int f) {
    if (f == 0) {
        cui_input_mouse_button(ui, CUI_MOUSE_LEFT, false);
        cui_input_key(ui, CUI_KEY_ESCAPE, true, 0);
        cui_input_key(ui, CUI_KEY_ESCAPE, false, 0);
        cui_input_mouse_move(ui, -10, -10);
    }
    if (ga_has(a, GA_CARET) && f <= 2) {
        if (f == 1) ga_center(ui, a->field_rect);
        if (f == 2) cui_input_mouse_button(ui, CUI_MOUSE_LEFT, true);
    }
    if (ga_has(a, GA_CARET) && f == 3) cui_input_mouse_button(ui, CUI_MOUSE_LEFT, false);
    if (a->phase == GA_LIST_HOVER && f % 8 == 1) ga_center(ui, a->rows[(f / 8) % GA_ROWS]);
    if (a->phase == GA_BUTTON_HOVER && f % 10 == 1) ga_center(ui, a->buttons[(f / 10) % GA_BUTTONS]);
    if (a->phase == GA_LOG_SCROLL) {
        if (f == 1) ga_center(ui, a->log_rect);
        if (f > 1 && f % 4 == 0) cui_input_scroll(ui, 0, (f / 60) % 2 ? 1 : -1);
    }
    if (a->phase == GA_COUNTER && f % 10 == 0) a->counter++;
}

static void ga_build(gb_run *r, gb_anim *a, cui_ctx *ui) {
    double b = gb_wall();
    ga_frame(a, ui);
    double build_ms = (gb_wall() - b) * 1000;
    gb_record(r, build_ms);
    if (!r->timing) return;
    ga_phase_stats *s = &a->stats[a->phase];
    s->call_sum += r->call_ms; s->build_sum += build_ms; s->frames++;
    if (r->call_ms > s->call_max) s->call_max = r->call_ms;
}

gb_anim *gb_anim_new(void) {
    gb_anim *a = calloc(1, sizeof *a);
    if (!a) exit(1);
    return a;
}

int gb_anim_phases(void) { return GA_PHASES; }

void gb_anim_warmup_frame(gb_run *r, gb_anim *a, cui_ctx *ui) {
    a->phase = GA_IDLE;
    ga_build(r, a, ui);
}

bool gb_anim_phase(gb_run *r, gb_anim *a, int p, int frames) {
    a->phase = p % GA_PHASES;
    for (int f = 0; f < frames; f++) {
        cui_ctx *ui = gb_begin(r);
        if (!ui) return false;
        a->frame = f;
        a->progress = (float)f / (float)frames;
        ga_step(a, ui, f);
        ga_build(r, a, ui);
    }
    return true;
}

void gb_anim_report(gb_run *r, gb_anim *a, const gb_options *o) {
    (void)r;
    if (o->quiet) return;
    printf("%-26s %6s %9s %9s %9s\n", "phase", "frames", "call ms", "max ms", "build ms");
    for (int p = 0; p < GA_PHASES; p++) {
        const ga_phase_stats *s = &a->stats[p];
        if (s->frames) printf("%-26s %6d %9.2f %9.2f %9.3f\n", ga_phase_names[p], s->frames, s->call_sum / s->frames, s->call_max, s->build_sum / s->frames);
    }
}

void gb_anim_free(gb_anim *a) {
    free(a);
}
