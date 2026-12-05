/* The three renderer benches for the browser, where a script cannot hold a loop of frames: the page
 * builds one frame a call and this steps the same scripts (gpu_bench_anim.c, gpu_bench_gallery.c).
 * Built with web/tools/build.sh app; run through tests/gpu_bench_web.html. */
#include "gpu_bench.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define EXPORT(name) __attribute__((export_name(#name)))
#define printf(...) ((void)0)   /* the scripts' reports: the page reports instead */

double js_perf_now(void) __attribute__((import_module("env"), import_name("js_perf_now")));

static cui_ctx *gw_ui;   /* the frame being built */

double gb_wall(void) { return js_perf_now() / 1000.0; }
void gb_add(gb_samples *s, double x) { (void)s; (void)x; }
gb_summary gb_summarize(gb_samples *s) { (void)s; return (gb_summary){ 0 }; }
cui_ctx *gb_begin(gb_run *r) { (void)r; return gw_ui; }
void gb_record(gb_run *r, double build_ms) { (void)r; (void)build_ms; }

#include "gpu_bench_anim.c"
#include "gpu_bench_gallery.c"

enum { GW_ANIMATORS, GW_MIXED, GW_FULL };
enum { GW_WARMUP, GW_ANIM, GW_PAGE_FIRST, GW_PAGE_DRAG, GW_PAGE_STEPS, GW_DONE };
#define GW_ANIM_FRAMES 100      /* gpu_bench_animators.c's GA_PHASE_FRAMES */
#define GW_MIXED_FRAMES 50      /* gpu_bench_mixed.c's GM_PHASE_FRAMES */
#define GW_MIXED_ROUNDS 20      /* gpu_bench_mixed.c's GM_ROUNDS */

static struct {
    int kind, stage, n, f, frames;
    gb_run run;
    gb_anim *anim;
    gb_gallery *gallery;
    cui_vec2 drag_from;
    int drag_w, drag_h, last_w, last_h;
    double drag_t0;
} gw;

/* Called once the module is up, before the first frame that counts: the warm-up starts again. */
EXPORT(bench_kind) void bench_kind(int kind) { gw.kind = kind; gw.stage = GW_WARMUP; gw.f = 0; }
EXPORT(bench_timing) int bench_timing(void) { return gw.stage != GW_WARMUP; }
EXPORT(bench_done) int bench_done(void) { return gw.stage == GW_DONE; }
EXPORT(bench_frames) int bench_frames(void) { return gw.frames; }

static int gw_rounds(void) {
    return gw.kind == GW_ANIMATORS ? gb_anim_phases() : gw.kind == GW_MIXED ? GW_MIXED_ROUNDS : gb_gallery_pages();
}

/* The next round, or the end: an animators phase first where the bench has them. */
static void gw_round(void) {
    gw.f = 0;
    gw.stage = gw.n >= gw_rounds() ? GW_DONE : gw.kind == GW_FULL ? GW_PAGE_FIRST : GW_ANIM;
}

static void gw_warmup(cui_ctx *ui) {
    bool gallery = gw.kind == GW_FULL || (gw.kind == GW_MIXED && gw.f % 2);
    if (gallery) gb_gallery_warmup_frame(&gw.run, gw.gallery, ui);
    else gb_anim_warmup_frame(&gw.run, gw.anim, ui);
    if (++gw.f == GB_WARMUP) { gw.run.timing = true; gw.n = 0; gw_round(); }
}

/* gb_anim_phase, a frame a call. */
static void gw_anim(cui_ctx *ui) {
    int frames = gw.kind == GW_MIXED ? GW_MIXED_FRAMES : GW_ANIM_FRAMES;
    gb_anim *a = gw.anim;
    a->phase = gw.n % GA_PHASES;
    a->frame = gw.f;
    a->progress = (float)gw.f / (float)frames;
    ga_step(a, ui, gw.f);
    ga_build(&gw.run, a, ui);
    if (++gw.f < frames) return;
    if (gw.kind == GW_MIXED) { gw.stage = GW_PAGE_FIRST; gw.f = 0; }
    else { gw.n++; gw_round(); }
}

/* gb_gallery_page and gb_drag, a frame a call. */
static void gw_page(cui_ctx *ui) {
    gb_gallery *g = gw.gallery;
    int page = gw.n % gb_gallery_pages();
    bool drag = page % 7 == 3;
    gb_gbegin(&gw.run, g);
    if (gw.stage == GW_PAGE_FIRST) {
        gb_new_page(g, ui, page);
        if (!drag && gw.n % 2 == 1) gb_jump(&gw.run, g);
        gb_gend(&gw.run, g, ui, page);
        gw.stage = drag ? GW_PAGE_DRAG : GW_PAGE_STEPS;
        gw.f = 0;
        return;
    }
    if (gw.stage == GW_PAGE_DRAG) {
        if (gw.f++ == 0) {
            gw.drag_from = cui_app_size(NULL);
            gw.last_w = (int)(gw.drag_from.x + 0.5f); gw.last_h = (int)(gw.drag_from.y + 0.5f);
            gb_next_size(g, &gw.drag_w, &gw.drag_h);
            g->drags++;
            gw.drag_t0 = gb_wall();
        }
        double t = (gb_wall() - gw.drag_t0) / GB_DRAG_SECONDS;
        bool last = t >= 1;
        double e = last ? 1 : t * t * (3 - 2 * t);
        int w = (int)(gw.drag_from.x + (gw.drag_w - gw.drag_from.x) * e + 0.5), h = (int)(gw.drag_from.y + (gw.drag_h - gw.drag_from.y) * e + 0.5);
        if (w != gw.last_w || h != gw.last_h) {
            gb_set_size(&gw.run, g, w, h);
            gw.last_w = w; gw.last_h = h;
            g->resized_now = true;
            g->drag_steps++;
        }
        gb_gend(&gw.run, g, ui, page);
        if (last) { gw.stage = GW_PAGE_STEPS; gw.f = 0; }
        return;
    }
    gb_step(&gw.run, g, ui, page, ++gw.f);
    gb_gend(&gw.run, g, ui, page);
    if (gw.f == GB_PAGE_FRAMES) { gw.n++; gw_round(); }
}

static void gw_frame(cui_ctx *ui, void *user) {
    (void)user;
    gw_ui = ui;
    if (!gw.anim) { gw.anim = gb_anim_new(); gw.gallery = gb_gallery_new(); }
    if (gw.stage == GW_WARMUP) { gw_warmup(ui); return; }
    if (gw.stage != GW_DONE) gw.frames++;
    if (gw.stage == GW_ANIM) gw_anim(ui);
    else if (gw.stage == GW_DONE) gb_anim_warmup_frame(&gw.run, gw.anim, ui);   /* something to show while the page finishes */
    else gw_page(ui);
}

int main(void) { return cui_app_run(&(cui_app_desc){ .title = "CUI GPU bench", .width = 1240, .height = 820 }, gw_frame, NULL); }
