#if !defined(_WIN32) && !defined(__APPLE__) && !defined(_POSIX_C_SOURCE)
#define _POSIX_C_SOURCE 200809L
#endif
/* Renderer bench (see gpu_bench.h for the others): the component gallery in a real window, driven fast, so that every renderer
 * draws the same busy mix of hovers, presses, scrolling, page changes and window resizes.
 *
 * Each page is four slots: the pointer moves onto a control (a hover), moves
 * onto another and clicks it, scrolls the content, and moves onto a third and clicks it. One
 * idle frame follows each action. A pass over all
 * pages is 17 frames a page, about 8 seconds at 60 frames a second.
 *
 * The window is resized as well. Every other page it enters jumps to the next of six sizes
 * (desktop, tablet and phone widths). Four pages (every seventh, from the fourth) instead
 * drag to the next size over one second of wall time, a step every frame, as if the corner
 * were held: that is 4 seconds more a pass.
 *
 *   cui_gpu_bench_full [options]
 *     --renderer R    gpu (default), opengl, software or auto: what cui_app_desc.renderer asks for
 *     --fps N         frames a second the script is held to, default 60; 0 for as fast as the display allows
 *     --uncapped      do not wait for the display (cui_app_desc.no_vsync): the time a frame takes
 *     --size WxH      window size to start at in points, default 1240x820
 *     --repeat N      N passes over the pages, default 1
 *     --seconds S     stop the script after S seconds, default 20
 *     --quiet         only the totals
 *
 * It reports, for the run: wall time, frames, the time cui_app_frame takes (which is where the
 * frame before is drawn and presented, and the wait for the display), the time the gallery takes
 * to build a frame, the process's CPU time and its peak memory. Those are what one process can
 * read about itself. The GPU's load and the system compositor's are not, and they are most of
 * what a renderer changes: sample them from outside while this runs. It also counts the moves
 * that ended over a control, the clicks that pressed one, the resizes that reached the size
 * asked for, and times the frames drawn right after a resize, and the resize calls, on their own.
 *
 * The same pages get the same moves and sizes every run (the targets come from a fixed seed
 * and the layout), so runs with different renderers do the same work. Not run by ctest: it
 * needs a window. */
#include "gpu_bench.h"

int main(int argc, char **argv) {
    gb_options o = { 0 };
    static gb_run r;
    if (!gb_parse(argc, argv, &o, "cui_gpu_bench_full", 20)) return 2;
    if (!gb_open(&r, &o, "CUI GPU bench: full")) return 1;
    gb_gallery *g = gb_gallery_new();
    for (int i = 0; i < GB_WARMUP; i++) {
        cui_ctx *ui = gb_begin(&r);
        if (!ui) return 1;
        gb_gallery_warmup_frame(&r, g, ui);
    }
    gb_start_timing(&r);
    for (int n = 0; n < gb_gallery_pages() * o.repeat && gb_gallery_page(&r, g, n); n++) {}
    gb_gallery_report(&r, g, &o);
    gb_report_totals(&r, &o);
    gb_close(&r);
    gb_gallery_free(g);
    return 0;
}
