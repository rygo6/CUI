/* The renderer benches' shared window, frame clock and self-measurements; each bench is a script. */
#ifndef CUI_GPU_BENCH_H
#define CUI_GPU_BENCH_H

#include "../src/cui_internal.h"
#include <cui/cui_app.h>

#define GB_WARMUP 10            /* frames before the script, not timed: pipelines and glyph atlas */

typedef struct gb_samples {
    double *v;
    int n, cap;
} gb_samples;

typedef struct gb_summary {
    double mean, p50, p99, max;
} gb_summary;

typedef struct gb_options {
    const char *renderer;
    bool uncapped, quiet;
    double fps;
    int width, height, repeat;
    double seconds;
} gb_options;

typedef struct gb_run {
    cui_app *app;
    double seconds, wall0, cpu0;
    double period, next;        /* the time a frame is given (0: as fast as the display allows), next start */
    bool timing, cut;           /* timing: the script has started, the numbers count */
    double call_ms;             /* what cui_app_frame took this frame */
    double startup_ms;
    cui_vec2 start_size;
    gb_samples calls, builds;
} gb_run;

double gb_wall(void);
double gb_cpu(void);
double gb_peak_mb(void);
void gb_add(gb_samples *s, double x);
gb_summary gb_summarize(gb_samples *s);

bool gb_parse(int argc, char **argv, gb_options *o, const char *name, double seconds);   /* false: usage */
bool gb_open(gb_run *r, const gb_options *o, const char *title);
cui_ctx *gb_begin(gb_run *r);   /* waits for the frame's slot; NULL when closed or out of time */
void gb_record(gb_run *r, double build_ms);
void gb_start_timing(gb_run *r);
void gb_report_totals(gb_run *r, const gb_options *o);   /* printed last; ends with process CPU and memory */
void gb_close(gb_run *r);

typedef struct gb_gallery gb_gallery;   /* the gallery clicked, scrolled and resized (gpu_bench_gallery.c) */
gb_gallery *gb_gallery_new(void);
int gb_gallery_pages(void);
void gb_gallery_warmup_frame(gb_run *r, gb_gallery *g, cui_ctx *ui);
bool gb_gallery_page(gb_run *r, gb_gallery *g, int n);   /* page n % pages; false when the run is over */
void gb_gallery_report(gb_run *r, gb_gallery *g, const gb_options *o);
void gb_gallery_free(gb_gallery *g);

typedef struct gb_anim gb_anim;         /* one small thing moving at a time (gpu_bench_anim.c) */
gb_anim *gb_anim_new(void);
int gb_anim_phases(void);
void gb_anim_warmup_frame(gb_run *r, gb_anim *a, cui_ctx *ui);
bool gb_anim_phase(gb_run *r, gb_anim *a, int p, int frames);   /* phase p % phases; false when over */
void gb_anim_report(gb_run *r, gb_anim *a, const gb_options *o);
void gb_anim_free(gb_anim *a);

#endif
