/* Renderer bench: phases of cui_gpu_bench_animators between pages of cui_gpu_bench_full, in turn. */
#include "gpu_bench.h"

#define GM_ROUNDS 20            /* each round is one animators phase, then one gallery page */
#define GM_PHASE_FRAMES 50      /* a phase is 50 frames, under a second at 60 frames a second */

int main(int argc, char **argv) {
    gb_options o = { 0 };
    static gb_run r;
    if (!gb_parse(argc, argv, &o, "cui_gpu_bench_mixed", 30)) return 2;
    if (!gb_open(&r, &o, "CUI GPU bench: mixed")) return 1;
    gb_anim *a = gb_anim_new();
    gb_gallery *g = gb_gallery_new();
    for (int i = 0; i < GB_WARMUP; i++) {
        cui_ctx *ui = gb_begin(&r);
        if (!ui) return 1;
        if (i % 2) gb_gallery_warmup_frame(&r, g, ui);
        else gb_anim_warmup_frame(&r, a, ui);
    }
    gb_start_timing(&r);
    for (int n = 0; n < GM_ROUNDS * o.repeat; n++)
        if (!gb_anim_phase(&r, a, n, GM_PHASE_FRAMES) || !gb_gallery_page(&r, g, n)) break;
    gb_anim_report(&r, a, &o);
    gb_gallery_report(&r, g, &o);
    gb_report_totals(&r, &o);
    gb_close(&r);
    gb_anim_free(a);
    gb_gallery_free(g);
    return 0;
}
