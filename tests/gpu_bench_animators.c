/* Renderer bench: one small thing changing at a time (dots, a spinner, hovers, a caret, a panel scroll). */
#include "gpu_bench.h"

#define GA_PHASE_FRAMES 100     /* a phase is 100 frames, about 1.7 s at 60 frames a second */

int main(int argc, char **argv) {
    gb_options o = { 0 };
    static gb_run r;
    if (!gb_parse(argc, argv, &o, "cui_gpu_bench_animators", 20)) return 2;
    if (!gb_open(&r, &o, "CUI GPU bench: animators")) return 1;
    gb_anim *a = gb_anim_new();
    for (int i = 0; i < GB_WARMUP; i++) {
        cui_ctx *ui = gb_begin(&r);
        if (!ui) return 1;
        gb_anim_warmup_frame(&r, a, ui);
    }
    gb_start_timing(&r);
    for (int p = 0; p < gb_anim_phases() * o.repeat && gb_anim_phase(&r, a, p, GA_PHASE_FRAMES); p++) {}
    gb_anim_report(&r, a, &o);
    gb_report_totals(&r, &o);
    gb_close(&r);
    gb_anim_free(a);
    return 0;
}
