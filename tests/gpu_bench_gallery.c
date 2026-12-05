/* The gallery script of cui_gpu_bench_full and cui_gpu_bench_mixed (see gpu_bench_full.c). */
#include "gpu_bench.h"
#include "../examples/gallery_ui.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define GB_SLOTS 4              /* what the pointer does on a page, in turn: see gb_step */
#define GB_IDLE_FRAMES 1        /* idle frames after each action */
#define GB_PAGE_FRAMES (2 + 3 + 4 + 3 + GB_SLOTS * GB_IDLE_FRAMES)
#define GB_SIDEBAR 240          /* the gallery's page list: moves stay out of it, or a click changes the page */
#define GB_NARROW 760           /* below this width the gallery has no page list, only a drawer */
#define GB_DRAG_SECONDS 1.0     /* how long a dragged resize takes */
#define GB_MAX_PAGES 128
#define GB_MAX_TARGETS 512

/* the window sizes the pages are shown at in turn, in points: desktop, tablet and phone widths */
static const int gb_sizes[][2] = { { 1240, 820 }, { 960, 700 }, { 700, 860 }, { 1400, 900 }, { 800, 600 }, { 1100, 780 } };
#define GB_SIZE_COUNT ((int)(sizeof gb_sizes / sizeof gb_sizes[0]))

typedef struct gb_page_stats {
    double call_sum, call_max, build_sum;
    int frames;
    int moves, hovered, clicks, pressed;   /* moves onto a control, ended over one, clicks, pressed one */
} gb_page_stats;

struct gb_gallery {
    gallery g;
    gb_page_stats page[GB_MAX_PAGES];
    gb_samples after_resize, set_sizes;    /* set_sizes: what each cui_app_set_size call took */
    bool resized_now, resized_before;      /* the window was resized this frame, or on the one before */
    int size_index;                        /* the next of gb_sizes */
    int jumps, jumps_ok, drags, drag_steps;
    int expect_w, expect_h;                /* the size a jump asked for, until the next frame has checked it */
    cui_rect targets[GB_MAX_TARGETS];
    int target_count;
    uint32_t rng;
};

static uint32_t gb_rand(gb_gallery *g) {
    g->rng ^= g->rng << 13;
    g->rng ^= g->rng >> 17;
    g->rng ^= g->rng << 5;
    return g->rng;
}

/* The width of the page list at the left of the gallery, which is a drawer when narrow. */
static float gb_side(float vw) {
    return vw < GB_NARROW ? 0 : GB_SIDEBAR;
}

/* The controls of the last frame that are worth a visit: a button's size, wholly inside the
 * content, and not a scroll area. */
static void gb_collect(gb_gallery *g, cui_ctx *ui, float vw, float vh) {
    g->target_count = 0;
    for (int i = 0; i < ui->prev_hit_count && g->target_count < GB_MAX_TARGETS; i++) {
        const cui_hit *h = &ui->prev_hits[i];
        if (h->rect.w < 8 || h->rect.h < 8 || h->rect.w > vw * 0.6f || h->rect.h > vh * 0.5f) continue;
        if (h->flags & (CUI_NF_SCROLL_X | CUI_NF_SCROLL_Y)) continue;
        if (h->rect.x < (gb_side(vw) ? GB_SIDEBAR + 4 : 0) || h->rect.x + h->rect.w > vw || h->rect.y < 0 || h->rect.y + h->rect.h > vh) continue;
        g->targets[g->target_count++] = h->rect;
    }
}

/* The start of a frame: checks the size a jump asked for, and finds the controls to visit. */
static cui_ctx *gb_gbegin(gb_run *r, gb_gallery *g) {
    cui_ctx *ui = gb_begin(r);
    if (!ui) return NULL;
    cui_vec2 size = cui_app_size(r->app);
    if (g->expect_w) {
        if ((int)(size.x + 0.5f) == g->expect_w && (int)(size.y + 0.5f) == g->expect_h) g->jumps_ok++;
        g->expect_w = 0;
    }
    gb_collect(g, ui, size.x, size.y);
    return ui;
}

/* The end of a frame: builds it, and keeps the numbers of the page it was on. */
static void gb_gend(gb_run *r, gb_gallery *g, cui_ctx *ui, int page) {
    double b = gb_wall();
    gallery_frame(ui, &g->g);
    double build_ms = (gb_wall() - b) * 1000;
    gb_record(r, build_ms);
    if (r->timing) {
        gb_page_stats *p = &g->page[page];
        if (g->resized_before) gb_add(&g->after_resize, r->call_ms);   /* the frame resized before is drawn in this call */
        p->call_sum += r->call_ms; p->build_sum += build_ms; p->frames++;
        if (r->call_ms > p->call_max) p->call_max = r->call_ms;
    }
    g->resized_before = g->resized_now;
    g->resized_now = false;
}

/* Moves the pointer to the middle of a random control. */
static void gb_move_to_control(gb_gallery *g, cui_ctx *ui, int page) {
    g->page[page].moves++;
    if (!g->target_count) return;
    cui_rect c = g->targets[gb_rand(g) % (uint32_t)g->target_count];
    cui_input_mouse_move(ui, c.x + c.w * 0.5f, c.y + c.h * 0.5f);
}

/* A control is hot once the pointer has rested over it for a frame, so this reads where the
 * last move left the pointer. */
static void gb_note_hover(gb_gallery *g, cui_ctx *ui, int page) {
    if (ui->hot) g->page[page].hovered++;
}

static void gb_new_page(gb_gallery *g, cui_ctx *ui, int page) {
    cui_input_mouse_button(ui, CUI_MOUSE_LEFT, false);   /* lets go of anything held, and closes what a click opened */
    cui_input_key(ui, CUI_KEY_ESCAPE, true, 0);
    cui_input_key(ui, CUI_KEY_ESCAPE, false, 0);
    g->g.page = page;
    g->rng = 2463534242u + (uint32_t)page * 7919u;
}

/* Frame f (1 to GB_PAGE_FRAMES) of a page, in four slots, each starting with a move, then
 * the frames its action needs, then GB_IDLE_FRAMES idle frames:
 *   0  hover: onto a control (2 frames)
 *   1  click: onto a control, press on the next frame, release on the one after (3 frames)
 *   2  scroll: onto the middle of the content, three wheel steps on the next three frames (4 frames)
 *   3  click: as slot 1, on what the scroll brought into view (3 frames)
 * A press needs the control to be hot already, which it is the frame after the move. */
static void gb_step(gb_run *r, gb_gallery *g, cui_ctx *ui, int page, int f) {
    static const int len[GB_SLOTS] = {2, 3, 4, 3};
    cui_vec2 size = cui_app_size(r->app);
    int slot = 0, k = f - 1;
    while (k >= len[slot] + GB_IDLE_FRAMES) k -= len[slot++] + GB_IDLE_FRAMES;
    if (k >= len[slot]) return;   /* idle frame */
    if (k == 0) {
        if (slot == 2) cui_input_mouse_move(ui, gb_side(size.x) + (size.x - gb_side(size.x)) * 0.5f, size.y * 0.5f);   /* (not onto a control: not counted) */
        else gb_move_to_control(g, ui, page);
        return;
    }
    if (slot == 0 && k == 1) gb_note_hover(g, ui, page);
    if (slot == 2 && k >= 1 && k <= 3) cui_input_scroll(ui, 0, -3);
    if (slot == 1 || slot == 3) {
        if (k == 1) {
            gb_note_hover(g, ui, page);
            g->page[page].clicks++;
            cui_input_mouse_button(ui, CUI_MOUSE_LEFT, true);
        } else if (k == 2) {
            if (ui->active) g->page[page].pressed++;
            cui_input_mouse_button(ui, CUI_MOUSE_LEFT, false);
        }
    }
}

/* cui_app_set_size, timed: a window resize is done inside this call, and what the renderers
 * have to do for it (new swapchain or context size) is part of its cost. */
static void gb_set_size(gb_run *r, gb_gallery *g, int w, int h) {
    double a = gb_wall();
    cui_app_set_size(r->app, w, h);
    if (r->timing) gb_add(&g->set_sizes, (gb_wall() - a) * 1000);
}

static void gb_next_size(gb_gallery *g, int *w, int *h) {
    g->size_index = (g->size_index + 1) % GB_SIZE_COUNT;
    *w = gb_sizes[g->size_index][0];
    *h = gb_sizes[g->size_index][1];
}

/* The window jumps to the next size; the next frame checks that it got there. */
static void gb_jump(gb_run *r, gb_gallery *g) {
    gb_next_size(g, &g->expect_w, &g->expect_h);
    gb_set_size(r, g, g->expect_w, g->expect_h);
    g->resized_now = true;
    g->jumps++;
}

/* The window is dragged to the next size over GB_DRAG_SECONDS: a size every frame, easing in
 * and out as a hand would. A frame of the page is drawn at each. False when the run is over. */
static bool gb_drag(gb_run *r, gb_gallery *g, int page) {
    cui_vec2 from = cui_app_size(r->app);
    int to_w, to_h, last_w = (int)(from.x + 0.5f), last_h = (int)(from.y + 0.5f);
    gb_next_size(g, &to_w, &to_h);
    g->drags++;
    double t0 = gb_wall();
    for (;;) {
        cui_ctx *ui = gb_gbegin(r, g);
        if (!ui) return false;
        double t = (gb_wall() - t0) / GB_DRAG_SECONDS;
        bool last = t >= 1;
        double e = last ? 1 : t * t * (3 - 2 * t);
        int w = (int)(from.x + (to_w - from.x) * e + 0.5), h = (int)(from.y + (to_h - from.y) * e + 0.5);
        if (w != last_w || h != last_h) {
            gb_set_size(r, g, w, h);
            last_w = w; last_h = h;
            g->resized_now = true;
            g->drag_steps++;
        }
        gb_gend(r, g, ui, page);
        if (last) return true;
    }
}

gb_gallery *gb_gallery_new(void) {
    gb_gallery *g = calloc(1, sizeof *g);
    if (!g) exit(1);
    gallery_init(&g->g);
    return g;
}

int gb_gallery_pages(void) {
    int pages = gallery_page_total();
    return pages > GB_MAX_PAGES ? GB_MAX_PAGES : pages;
}

void gb_gallery_warmup_frame(gb_run *r, gb_gallery *g, cui_ctx *ui) {
    cui_vec2 size = cui_app_size(r->app);
    gb_collect(g, ui, size.x, size.y);
    gb_gend(r, g, ui, 0);
}

bool gb_gallery_page(gb_run *r, gb_gallery *g, int n) {
    int page = n % gb_gallery_pages();
    bool drag = page % 7 == 3;   /* four pages of the gallery's thirty */
    cui_ctx *ui = gb_gbegin(r, g);
    if (!ui) return false;
    gb_new_page(g, ui, page);
    if (!drag && n % 2 == 1) gb_jump(r, g);   /* every other page */
    gb_gend(r, g, ui, page);
    if (drag && !gb_drag(r, g, page)) return false;
    for (int f = 1; f <= GB_PAGE_FRAMES; f++) {
        ui = gb_gbegin(r, g);
        if (!ui) return false;
        gb_step(r, g, ui, page, f);
        gb_gend(r, g, ui, page);
    }
    return true;
}

void gb_gallery_report(gb_run *r, gb_gallery *g, const gb_options *o) {
    (void)r;
    int pages = gb_gallery_pages();
    if (!o->quiet) {
        printf("%-24s %6s %9s %9s %9s %6s %8s %7s %8s\n", "page", "frames", "call ms", "max ms", "build ms", "moves", "hovered", "clicks", "pressed");
        for (int p = 0; p < pages; p++) {
            const gb_page_stats *s = &g->page[p];
            if (s->frames) printf("%-24s %6d %9.2f %9.2f %9.3f %6d %8d %7d %8d\n", gallery_page_name(p), s->frames, s->call_sum / s->frames, s->call_max,
                                  s->build_sum / s->frames, s->moves, s->hovered, s->clicks, s->pressed);
        }
    }
    int moves = 0, hovered = 0, clicks = 0, pressed = 0;
    for (int p = 0; p < pages; p++) { moves += g->page[p].moves; hovered += g->page[p].hovered; clicks += g->page[p].clicks; pressed += g->page[p].pressed; }
    gb_summary a = gb_summarize(&g->after_resize), z = gb_summarize(&g->set_sizes);
    printf("resizes: %d jumps (%d reached the size asked for), %d drags of %d steps\n", g->jumps, g->jumps_ok, g->drags, g->drag_steps);
    printf("frames drawn right after a resize: %d, ms mean %.2f  p50 %.2f  p99 %.2f  max %.2f\n", g->after_resize.n, a.mean, a.p50, a.p99, a.max);
    printf("cui_app_set_size ms (the window resize itself): %d calls, mean %.2f  p50 %.2f  p99 %.2f  max %.2f\n", g->set_sizes.n, z.mean, z.p50, z.p99, z.max);
    printf("pointer: %d moves, %d ended over a control; %d clicks, %d pressed one\n", moves, hovered, clicks, pressed);
}

void gb_gallery_free(gb_gallery *g) {
    free(g->after_resize.v);
    free(g->set_sizes.v);
    free(g);
}
