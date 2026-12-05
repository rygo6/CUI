# Performance experiments

Things built to lower the cost of drawing and measured: those kept are under Adopted, those removed under Dismissed, recorded so they are not built twice. Unless a section says otherwise, the numbers are from the forms benchmark (a five-panel forms app driven by a fixed script of hovers, presses, panel changes, scrolling, dialogs and typing; not part of this repository): the same session in every entry, per-process counters sampled outside the app, the idle desktop as baseline. CPU is percent of one core, GPU percent of the GPU, and "together" is the app plus the system compositor less the baseline.

The dismissed code was removed on 2026-11-17 and was never committed.

## Adopted

### Dirty tracking

**What it is.** Only the box that changed since the last frame is drawn and presented, and nothing when nothing changed; on by default, built on 2026-12-02.

**One thing changing.** `cui_gpu_bench_animators`: the original vertices, records, and records with dirty tracking, mean of 8 alternated pinned runs (15 for the full bench) on 2026-12-10, as in the two tables after it; WebGL 2 rows are a browser's whole cost.

| Machine | Renderer | Build | App CPU % | GPU busy % | Peak RAM MB | GPU memory MB |
|---|---|---|---|---|---|---|
| HX370-890M-Arch | Vulkan | original | 3.4 | 4.3 | 106 | 30.6 |
|  |  | records | 2.9 | 4.3 | 105 | 30.6 |
|  |  | records + dirty tracking | 3.6 | 1.5 | 107 | 30.6 |
|  | OpenGL | original | 3.8 | 4.1 | 160 | 46.1 |
|  |  | records | 3.8 | 4.1 | 160 | 46.1 |
|  |  | records + dirty tracking | 3.8 | 1.4 | 160 | 46.1 |
|  | WebGL 2 | original | 17.4 | 4.7 | 474 | 153.1 |
|  |  | records | 17.8 | 4.8 | 473 | 154.8 |
|  |  | records + dirty tracking | 16.5 | 2.5 | 474 | 149.3 |
| C7-350-Fedora | Vulkan | original | 2.0 | 4.2 | 60 | 74.1 |
|  |  | records | 2.0 | 4.2 | 60 | 76.1 |
|  |  | records + dirty tracking | 1.9 | 0.32 | 60 | 76.1 |
|  | OpenGL | original | 2.9 | 4.3 | 61 | 35.6 |
|  |  | records | 2.5 | 4.3 | 62 | 33.6 |
|  |  | records + dirty tracking | 2.0 | 0.31 | 62 | 31.6 |
|  | WebGL 2 | original | 16.1 | 6.6 | 631 | 92.6 |
|  |  | records | 16.0 | 6.7 | 632 | 89.2 |
|  |  | records + dirty tracking | 12.1 | 2.6 | 629 | 79.4 |
| 5950X-6650XT-Win | Direct3D 12 | original | 2.5 | 1.8 | 61 | 18.9 |
|  |  | records | 2.3 | 1.8 | 60 | 18.9 |
|  |  | records + dirty tracking | 2.0 | 0.91 | 60 | 18.9 |
|  | OpenGL | original | 5.2 | 2.3 | 96 | 31.7 |
|  |  | records | 4.6 | 2.3 | 101 | 35.7 |
|  |  | records + dirty tracking | 3.2 | 1.1 | 97 | 34.2 |
|  | WebGL 2 | original | 18.9 | 2.8 | 927 | 123.4 |
|  |  | records | 17.4 | 2.6 | 908 | 99.5 |
|  |  | records + dirty tracking | 14.6 | 1.3 | 917 | 113.2 |
| 12900KF-2080Ti-Win | Direct3D 12 | original | 2.0 | 28.5 | 88 | 45.4 |
|  |  | records | 2.0 | 24.0 | 88 | 45.4 |
|  |  | records + dirty tracking | 1.6 | 14.2 | 87 | 45.4 |
|  | OpenGL | original | 2.3 | 0.22 | 70 | 46.8 |
|  |  | records | 2.3 | 0.06 | 66 | 44.3 |
|  |  | records + dirty tracking | 2.2 | 0.17 | 68 | 63.7 |
|  | WebGL 2 | original | 11.2 | 2.9 | 908 | 189.4 |
|  |  | records | 11.1 | 2.9 | 896 | 199.7 |
|  |  | records + dirty tracking | 9.3 | 1.6 | 900 | 220.3 |
| A18Pro-A18Pro-macOS | Metal | original | 12.7 | 33.5 | 89 | n/a |
|  |  | records | 12.3 | 35.8 | 88 | n/a |
|  |  | records + dirty tracking | 9.2 | 15.3 | 88 | n/a |
|  | OpenGL | original | 13.4 | 44.3 | 91 | n/a |
|  |  | records | 13.1 | 47.2 | 90 | n/a |
|  |  | records + dirty tracking | 10.0 | 15.1 | 90 | n/a |
| M5-M5-macOS | Metal | original | 7.4 | 16.8 | 90 | n/a |
|  |  | records | 7.2 | 17.4 | 89 | n/a |
|  |  | records + dirty tracking | 5.9 | 7.8 | 89 | n/a |
|  | OpenGL | original | 9.3 | 25.4 | 92 | n/a |
|  |  | records | 9.1 | 27.2 | 91 | n/a |
|  |  | records + dirty tracking | 7.1 | 10.6 | 92 | n/a |
|  | WebGL 2 | original | 18.1 | 11.5 | 1229 | n/a |
|  |  | records | 17.7 | 10.2 | 1201 | n/a |
|  |  | records + dirty tracking | 14.3 | 3.7 | 1205 | n/a |

GPU busy at least halves (up to 93% less) and CPU is level or up to 39% lower.

**A mix.** `cui_gpu_bench_mixed`: the bench above between gallery pages.

| Machine | Renderer | Build | App CPU % | GPU busy % | Peak RAM MB | GPU memory MB |
|---|---|---|---|---|---|---|
| HX370-890M-Arch | Vulkan | original | 4.5 | 3.2 | 111 | 40.7 |
|  |  | records | 3.6 | 3.2 | 110 | 40.7 |
|  |  | records + dirty tracking | 4.2 | 1.8 | 113 | 40.7 |
|  | OpenGL | original | 4.3 | 3.4 | 166 | 58.6 |
|  |  | records | 4.8 | 3.6 | 168 | 60.6 |
|  |  | records + dirty tracking | 4.4 | 2.1 | 168 | 60.3 |
|  | WebGL 2 | original | 20.1 | 4.3 | 492 | 169.7 |
|  |  | records | 20.4 | 4.4 | 493 | 170.2 |
|  |  | records + dirty tracking | 19.3 | 3.2 | 491 | 165.4 |
| C7-350-Fedora | Vulkan | original | 2.2 | 3.1 | 60 | 82.2 |
|  |  | records | 2.0 | 3.1 | 60 | 84.2 |
|  |  | records + dirty tracking | 2.1 | 1.1 | 60 | 84.2 |
|  | OpenGL | original | 3.0 | 3.6 | 66 | 301.7 |
|  |  | records | 2.9 | 3.6 | 66 | 329.0 |
|  |  | records + dirty tracking | 2.5 | 1.5 | 66 | 286.7 |
|  | WebGL 2 | original | 18.5 | 5.8 | 645 | 143.0 |
|  |  | records | 18.6 | 5.8 | 649 | 141.8 |
|  |  | records + dirty tracking | 16.0 | 3.9 | 651 | 142.4 |
| 5950X-6650XT-Win | Direct3D 12 | original | 3.8 | 1.7 | 67 | 23.3 |
|  |  | records | 3.7 | 1.6 | 66 | 23.3 |
|  |  | records + dirty tracking | 3.3 | 1.0 | 67 | 23.4 |
|  | OpenGL | original | 6.2 | 2.2 | 102 | 55.8 |
|  |  | records | 5.7 | 2.2 | 104 | 60.5 |
|  |  | records + dirty tracking | 4.8 | 1.6 | 106 | 81.8 |
|  | WebGL 2 | original | 21.1 | 2.7 | 926 | 255.3 |
|  |  | records | 20.2 | 2.6 | 930 | 250.1 |
|  |  | records + dirty tracking | 19.0 | 1.7 | 931 | 243.6 |
| 12900KF-2080Ti-Win | Direct3D 12 | original | 2.9 | 24.4 | 95 | 52.8 |
|  |  | records | 2.9 | 34.3 | 94 | 53.2 |
|  |  | records + dirty tracking | 2.6 | 17.5 | 95 | 52.9 |
|  | OpenGL | original | 3.9 | 0.20 | 91 | 57.9 |
|  |  | records | 3.9 | 0.08 | 85 | 56.7 |
|  |  | records + dirty tracking | 3.9 | 0.19 | 85 | 75.8 |
|  | WebGL 2 | original | 14.7 | 3.0 | 913 | 332.8 |
|  |  | records | 14.8 | 2.9 | 914 | 329.4 |
|  |  | records + dirty tracking | 14.4 | 2.3 | 913 | 338.0 |
| A18Pro-A18Pro-macOS | Metal | original | 17.6 | 31.5 | 108 | n/a |
|  |  | records | 17.3 | 33.4 | 106 | n/a |
|  |  | records + dirty tracking | 15.4 | 22.4 | 106 | n/a |
|  | OpenGL | original | 17.8 | 38.1 | 117 | n/a |
|  |  | records | 17.8 | 39.2 | 109 | n/a |
|  |  | records + dirty tracking | 15.6 | 25.6 | 110 | n/a |
| M5-M5-macOS | Metal | original | 11.6 | 15.3 | 109 | n/a |
|  |  | records | 11.6 | 15.3 | 108 | n/a |
|  |  | records + dirty tracking | 10.7 | 10.0 | 107 | n/a |
|  | OpenGL | original | 13.2 | 23.5 | 117 | n/a |
|  |  | records | 13.3 | 23.9 | 110 | n/a |
|  |  | records + dirty tracking | 12.0 | 15.9 | 111 | n/a |
|  | WebGL 2 | original | 17.8 | 6.7 | 1240 | n/a |
|  |  | records | 18.0 | 6.8 | 1236 | n/a |
|  |  | records + dirty tracking | 16.0 | 6.3 | 1235 | n/a |

GPU busy is 6% to 64% lower, CPU level or up to 23% lower.

**Most of the window changing.** `cui_gpu_bench_full`: the gallery clicked, scrolled and resized.

| Machine | Renderer | Build | App CPU % | GPU busy % | Peak RAM MB | GPU memory MB |
|---|---|---|---|---|---|---|
| HX370-890M-Arch | Vulkan | original | 5.2 | 2.7 | 116 | 40.7 |
|  |  | records | 5.2 | 2.7 | 116 | 40.7 |
|  |  | records + dirty tracking | 5.2 | 2.6 | 118 | 40.7 |
|  | OpenGL | original | 5.1 | 3.7 | 171 | 59.6 |
|  |  | records | 5.2 | 3.8 | 173 | 61.6 |
|  |  | records + dirty tracking | 5.3 | 3.6 | 173 | 61.6 |
|  | WebGL 2 | original | 21.5 | 4.6 | 503 | 175.0 |
|  |  | records | 21.8 | 4.7 | 502 | 176.4 |
|  |  | records + dirty tracking | 21.9 | 4.8 | 502 | 175.8 |
| C7-350-Fedora | Vulkan | original | 2.7 | 2.5 | 60 | 84.2 |
|  |  | records | 2.5 | 2.5 | 60 | 84.2 |
|  |  | records + dirty tracking | 2.6 | 2.2 | 60 | 84.2 |
|  | OpenGL | original | 3.8 | 3.8 | 67 | 302.0 |
|  |  | records | 3.8 | 3.8 | 68 | 298.9 |
|  |  | records + dirty tracking | 3.6 | 3.5 | 68 | 205.6 |
|  | WebGL 2 | original | 24.2 | 6.3 | 657 | 146.1 |
|  |  | records | 24.3 | 6.5 | 653 | 145.9 |
|  |  | records + dirty tracking | 24.9 | 6.8 | 657 | 140.1 |
| 5950X-6650XT-Win | Direct3D 12 | original | 6.2 | 1.8 | 69 | 22.6 |
|  |  | records | 6.1 | 1.7 | 68 | 22.8 |
|  |  | records + dirty tracking | 5.9 | 1.3 | 70 | 23.6 |
|  | OpenGL | original | 8.4 | 2.5 | 109 | 58.3 |
|  |  | records | 8.0 | 2.6 | 106 | 63.0 |
|  |  | records + dirty tracking | 8.0 | 2.5 | 108 | 87.1 |
|  | WebGL 2 | original | 30.1 | 2.9 | 1019 | 304.6 |
|  |  | records | 29.5 | 3.0 | 1006 | 294.9 |
|  |  | records + dirty tracking | 30.9 | 2.7 | 1018 | 289.1 |
| 12900KF-2080Ti-Win | Direct3D 12 | original | 4.7 | 17.8 | 105 | 53.5 |
|  |  | records | 4.6 | 21.7 | 104 | 53.9 |
|  |  | records + dirty tracking | 4.5 | 22.7 | 103 | 54.0 |
|  | OpenGL | original | 6.4 | 0.30 | 99 | 60.4 |
|  |  | records | 6.5 | 0.17 | 89 | 58.7 |
|  |  | records + dirty tracking | 7.8 | 0.30 | 92 | 77.8 |
|  | WebGL 2 | original | 23.9 | 2.8 | 993 | 348.2 |
|  |  | records | 23.4 | 2.8 | 1009 | 348.7 |
|  |  | records + dirty tracking | 24.3 | 2.9 | 1474 | 361.1 |
| A18Pro-A18Pro-macOS | Metal | original | 27.5 | 35.7 | 114 | n/a |
|  |  | records | 27.4 | 37.0 | 109 | n/a |
|  |  | records + dirty tracking | 27.7 | 36.4 | 109 | n/a |
|  | OpenGL | original | 25.6 | 42.0 | 123 | n/a |
|  |  | records | 25.8 | 43.7 | 112 | n/a |
|  |  | records + dirty tracking | 26.1 | 42.0 | 112 | n/a |
| M5-M5-macOS | Metal | original | 22.1 | 17.5 | 115 | n/a |
|  |  | records | 21.7 | 17.5 | 110 | n/a |
|  |  | records + dirty tracking | 21.9 | 17.9 | 110 | n/a |
|  | OpenGL | original | 22.9 | 25.1 | 126 | n/a |
|  |  | records | 22.8 | 25.9 | 113 | n/a |
|  |  | records + dirty tracking | 23.3 | 25.1 | 113 | n/a |
|  | WebGL 2 | original | 24.9 | 13.7 | 1245 | n/a |
|  |  | records | 24.6 | 13.5 | 1244 | n/a |
|  |  | records + dirty tracking | 24.2 | 13.7 | 1241 | n/a |

Level with the original, except 10% to 22% more CPU for OpenGL on the 12900KF-2080Ti-Win and 3% to 8% more GPU time for a browser on Linux.

The 12900KF-2080Ti-Win's Direct3D 12 busy cells are not a measure (driver 621.47 reads 4% to 44% from run to run), and OpenGL on Windows holds 2.5 to 29 MB more GPU memory for its kept picture.

**Drawing into the window's buffers.** Vulkan and Direct3D 12 draw what changed straight into the window's buffers and keep no picture; GPU busy %, then GPU memory MB, old → new, mean of 8 runs:

| Machine | Renderer | animators | mixed | full |
|---|---|---|---|---|
| C7-350-Fedora | Vulkan | 0.35 → 0.31, 82.1 → 76.1 | 1.16 → 1.09, 90.2 → 84.2 | 2.37 → 2.25, 90.2 → 84.2 |
| 5950X-6650XT-Win | Direct3D 12 | 1.67 → 1.64, 23.5 → 18.9 | 1.84 → 1.81, 29.1 → 23.2 | 1.76 → 1.78, 30.2 → 23.9 |
| 12900KF-2080Ti-Win | Direct3D 12 | 0.46 → 0.36, 54.3 → 45.1 | 1.00 → 0.93, 63.6 → 52.6 | 1.36 → 1.38, 65.1 → 53.9 |

GPU memory is 7% to 21% lower and GPU time level or up to 23% lower.

### OpenGL by the back buffer's age

**What it is.** Where the system tells a back buffer's age (`EGL_EXT_buffer_age`, `GLX_EXT_buffer_age`), OpenGL draws straight into the back buffer and keeps no picture; built on 2026-12-09.

**Results.** OpenGL on the two Linux machines, kept picture to buffer age, mean of 8 runs (15 for the full bench).

| Machine | Bench | App CPU % | GPU busy % | GPU memory MB |
|---|---|---|---|---|
| HX370-890M-Arch | animators | 3.7 to 3.7 | 1.78 to 1.33 | 46.1 to 46.1 |
|  | mixed | 4.0 to 3.7 | 2.31 to 2.10 | 83.5 to 60.3 |
|  | full | 4.6 to 4.4 | 3.77 to 3.70 | 87.3 to 61.6 |
| C7-350-Fedora | animators | 2.0 to 2.0 | 1.10 to 0.31 | 39.8 to 31.8 |
|  | mixed | 2.6 to 2.5 | 1.92 to 1.46 | 256.5 to 250.6 |
|  | full | 3.5 to 3.4 | 3.62 to 3.46 | 195.6 to 193.8 |

GPU time is 2% to 72% lower and the picture's memory is gone; Windows and macOS tell no age and keep the picture.

### Records for shapes, lines and arcs

**What it is.** One 40-byte record per rounded rect, shadow, image, glyph, line segment and arc (now how CUI draws every such shape), drawn by the vertices' own shader in the same order, built on 2026-12-02.

**Gallery.** Vertices against records are the original and records rows of the full bench table under [Dirty tracking](#dirty-tracking): level within 5% (the 12900KF-2080Ti-Win Direct3D 12 busy cells are not a measure).

**Arcs and lines.** Milliseconds per frame for 100 copies of 432 arcs, 30 zigzag lines or 30 smooth curves, old records (arcs as chords) against new, on 2026-12-02.

| Machine | Renderer | Arcs | Translucent lines | Opaque lines | Smooth curves | All |
|---|---|---|---|---|---|---|
| C7-350-Fedora | Vulkan | 61.9 → 21.4 | 26.8 → 18.5 | 39.5 → 39.2 | 66.9 → 29.6 | 98.4 → 50.1 |
|  | OpenGL | 80.1 → 22.7 | 33.8 → 20.9 | 43.0 → 42.3 | 71.1 → 24.0 | 127.1 → 57.7 |
| 5950X-6650XT-Win | Direct3D 12 | 50.7 → 8.6 | 18.4 → 11.7 | 16.3 → 11.7 | 50.8 → 35.1 | 83.7 → 27.2 |
|  | OpenGL | 67.6 → 8.6 | 19.9 → 11.9 | 16.4 → 11.9 | 60.1 → 33.0 | 85.9 → 27.4 |
| 12900KF-2080Ti-Win | Direct3D 12 | 56.3 → 8.7 | 17.4 → 10.8 | 13.5 → 10.8 | 47.0 → 32.2 | 87.6 → 24.8 |
|  | OpenGL | 113.6 → 8.8 | 28.9 → 11.1 | 13.8 → 11.1 | 93.1 → 32.4 | 188.1 → 25.3 |
| A18Pro-A18Pro-macOS | Metal | 76.7 → 75.0 | 66.8 → 71.3 | 77.4 → 72.2 | 85.2 → 77.0 | 135.5 → 103.4 |
|  | OpenGL | 169.4 → 84.7 | 75.0 → 78.9 | 84.2 → 78.8 | 105.8 → 25.4 | 203.5 → 107.7 |
| M5-M5-macOS | Metal | 29.6 → 26.9 | 24.0 → 25.2 | 27.9 → 25.5 | 30.8 → 28.5 | 47.6 → 39.0 |
|  | OpenGL | 97.2 → 32.2 | 29.6 → 29.3 | 31.2 → 29.3 | 53.3 → 16.8 | 124.2 → 40.7 |

Arcs and curves draw up to 13 times faster; translucent lines on Apple's GPUs read 5% to 7% slower here, and Metal has since taken that back by interpolating without perspective correction (4% faster lines and arcs on the A18Pro-A18Pro-macOS with pictures identical, 3% to 4% on the M5-M5-macOS).

**Browsers.** The WebGL 2 build, milliseconds per frame, vertices against records, mean of 3 runs of 300 frames on 2026-12-08.

| Machine | Browser | Gallery | Arcs | Translucent lines | Opaque lines | All |
|---|---|---|---|---|---|---|
| HX370-890M-Arch | Chromium 158 | 1.34 → 1.16 | 18.45 → 3.64 | 8.96 → 5.55 | 8.91 → 5.67 | 36.83 → 12.42 |
| C7-350-Fedora | Chromium 158 | 1.96 → 2.02 | 37.05 → 5.39 | 16.74 → 8.29 | 17.55 → 10.18 | 85.80 → 21.14 |
|  | Firefox 158 | 2.33 → 2.41 | 46.16 → 4.22 | 21.24 → 7.48 | 23.38 → 9.22 | 92.71 → 16.27 |
| 5950X-6650XT-Win | Edge 158 | 10.88 → 1.08 | 39.43 → 3.76 | 14.86 → 6.23 | 15.96 → 6.19 | 69.07 → 14.21 |
| 12900KF-2080Ti-Win | Edge 158 | 1.77 → 2.16 | 43.60 → 3.32 | 17.12 → 5.24 | 16.85 → 5.10 | 83.48 → 12.65 |
|  | Firefox 160 | 1.86 → 2.52 | 72.76 → 3.02 | 28.50 → 5.31 | 28.56 → 5.32 | 130.29 → 11.86 |
| M5-M5-macOS | Chrome 158 | 2.78 → 2.76 | 15.15 → 7.87 | 11.55 → 10.99 | 11.61 → 10.97 | 27.80 → 12.65 |
|  | Safari 27 | 2.82 → 2.84 | 19.58 → 8.00 | 12.38 → 8.69 | 12.30 → 8.64 | 37.09 → 12.58 |

Arcs draw 2 to 24 times faster and the gallery is level (Edge's 10.88 is vertices missing a display frame).

**The Windows clock.** The benches count CPU cycles on Windows (`QueryProcessCycleTime`), since the 15.6 ms process clock made records look 9% to 13% slower.

### Records that keep a shape's exact place

**What it is.** A record keeps the fraction its quarter pixel bounds round away in a field its mode leaves free, so a shape is drawn exactly where the vertices drew it; built on 2026-12-05.

**Results.** Across 377 component images, pixels more than 8 levels off the vertices fell from 116,751 to 3,269.

**Cost.** GPU busy %, before and after, mean of 8 runs:

| Machine | Renderer | animators | mixed | full |
|---|---|---|---|---|
| C7-350-Fedora | Vulkan | 0.35, 0.35 | 1.15, 1.16 | 2.35, 2.35 |
|  | OpenGL | 1.10, 1.10 | 1.92, 1.93 | 3.62, 3.62 |

No change past noise.

## Dismissed

### Instanced shape rendering

Superseded on 2026-12-02 by [Records for shapes, lines and arcs](#records-for-shapes-lines-and-arcs).

**What it was.** A second path through the library. In place of four vertices per shape, CUI wrote one 36-byte record per rect, glyph, shadow, stroke segment, arc and triangle (positions in whole pixels) into mapped GPU memory, batched by layer and kind and drawn with one instanced draw per kind, so a frame was a few dozen draws. Because a kind's shapes draw together, components declared draw layers for whatever had to cover an earlier shape. Lines and arcs became distance fields in the shader. Built for OpenGL, Direct3D 12, Vulkan and Metal.

**Results.** One pass of the 120 s session per row, the display at 60 Hz. First OpenGL with and without it, in the same window:

| Machine | Entry | Frames | App CPU | Compositor CPU | App GPU | App RAM peak MB | App VRAM MB |
|---|---|---|---|---|---|---|---|
| 5950X-6650XT-Win, 1000 x 720 | vertices | 7201 | 3.23 | 6.02 | 1.35 | 97 | 27 |
| | instanced | 7211 | 3.31 | 5.84 | 1.54 | 155 | 23 |
| 12900KF-2080Ti-Win, 1500 x 1080 | vertices | 7122 | 2.16 | 4.34 | 0.95 | 73 | 33 |
| | instanced | 7126 | 2.02 | 3.99 | 1.77 | 123 | 32 |
| HX370-5070-Ubuntu, Wayland, 1000 x 720 | vertices | 7090 | 3.67 | 10.1 | | 136 | 10 |
| | instanced | 7097 | 3.69 | 10.5 | | 189 | 7 |
| M5-M5-macOS, 2000 x 1440 | vertices | 6257 | 8.70 | 43.1 | | 93 | 104 |
| | instanced | 6256 | 8.09 | 43.7 | | 94 | 104 |
| SC8280XP-A690-Arch, Wayland, 1000 x 720 | vertices | 5049 | 2.47 | 43.0 | 0.41 | 57 | 22 |
| | instanced | 5045 | 2.47 | 42.6 | 0.32 | 64 | 22 |

The M5-M5-macOS and HX370-5070-Ubuntu were busy during this run (the idle baseline already had the window server at 43% of a core on one and the GPU at 41% on the other), and the SC8280XP-A690-Arch's rows had the sampler fault described below; both entries of a machine were affected alike.

Then the same API with CUI's vertices and with instances, differing in nothing else:

| Machine | Entry | Frames | App CPU | Compositor CPU | App GPU | App RAM peak MB | App VRAM MB |
|---|---|---|---|---|---|---|---|
| 5950X-6650XT-Win, Direct3D 12 | vertices | 7104 | 1.84 | 0.78 | 3.34 | 67 | 14 |
| | instanced | 7102 | 1.91 | 0.63 | 3.42 | 68 | 14 |
| 5950X-6650XT-Win, Direct3D 12, the other order | instanced | 7099 | 1.89 | 0.58 | 3.31 | 69 | 14 |
| | vertices | 7101 | 1.82 | 0.59 | 3.30 | 67 | 14 |
| M5-M5-macOS, Metal | vertices | 7118 | 5.64 | 15.8 | 2.33 (all) | 90 | 83 |
| | instanced | 7117 | 5.64 | 16.4 | 1.78 (all) | 90 | 80 |
| SC8280XP-A690-Arch, Vulkan on Wayland | vertices | 7107 | 2.91 | 16.5 | 0.67 | 20 | 13 |
| | instanced | 7106 | 2.94 | 16.6 | 0.61 | 19 | 14 |

Baselines for the second table: compositor CPU 0.19 (5950X-6650XT-Win), 0.87 (M5-M5-macOS), 0.33 (SC8280XP-A690-Arch).

**Why it failed.** Level with the vertex path on CPU and GPU on every machine and API; with OpenGL it took about 50 MB more memory on three of the five machines (not looked into). The vertex path already shades every rounded rect, border, shadow, glyph and image per pixel from one quad (its vertices carry the size and radii, and the fragment shader computes the distance). So instancing changed only how the same numbers reach the shader (36 bytes once, not about 250 in four vertices and six indices), how draws are grouped and who tessellates lines and arcs, none of it measurable at this UI size. The earlier gains with the instanced Direct3D 12 and Metal renderers came from how those APIs present a window, which the vertex path gets too ([Performance](performance.md#direct3d-12-vulkan-and-metal-against-opengl)). Against that stood a second path through every drawing function, layers every component had to declare, and rules a reviewer had to check by hand.

Not established: whether it gains with far more shapes than these sessions draw (the gallery's fullest pages are a few thousand), and why OpenGL took more memory with it.

### Partial redraw

Superseded by [Dirty tracking](#dirty-tracking), which draws only what changed in every renderer.

**What it was.** The instanced renderers drew and presented only what had changed. Each frame's shape records were hashed in draw order into 32 pixel tiles; differing tiles became one box (four at first), and a frame that changed nothing was neither drawn nor presented. A back buffer two or three frames old was brought up to date by clearing and drawing the boxes it had missed. Direct3D 12 used `Present1` with dirty rectangles on a flip-sequential swapchain, Vulkan `VK_KHR_incremental_present`, and OpenGL drew into a texture it kept. It was off unless asked for.

**Results.** The gallery session (105 s of replayed pointer input over every page), two or three rounds, the display at its own rate:

| Machine, renderer | | App CPU | Compositor CPU | App GPU | Compositor GPU |
|---|---|---|---|---|---|
| HX370-890M-Arch, Vulkan through Xwayland, 1860 x 1230 | off | 3.09 | 6.99 | 4.18 | 5.50 |
| | on | 3.57 | 6.85 | 2.59 | 3.59 |
| 5950X-6650XT-Win, Direct3D 12, 1240 x 820 | off | 3.10 | 0.56 | 3.60 | 0.00 |
| | on | 3.41 | 0.69 | 3.19 | 0.00 |
| 5950X-6650XT-Win, instanced OpenGL | off | 4.28 | 5.45 | 2.23 | 2.36 |
| | on | 4.63 | 5.11 | 1.82 | 2.28 |
| M4Max-M4Max-macOS, Metal, 2480 x 1640 at 120 Hz | off | 16.5 | 47.5 | 6.90 (all) | |
| | on (unchanged frames left out) | 16.8 | 45.6 | 6.89 (all) | |

In that session 14% of the frames changed nothing, and a frame that did drew 40% of the window (21% had really changed; the rest was what an older back buffer had missed). In the forms session (the scroll copy table below) it was level with drawing whole on 5950X-6650XT-Win and half a point less GPU on HX370-890M-Arch.

**Why it was removed.** It did what it was for where the GPU is scarce: 38% less GPU in the app and 35% less in the compositor on an integrated GPU at a high resolution. On a desktop card it was 11 to 18% less of a load that is next to nothing, and everywhere it cost 0.3 to 0.5 points of a core, since the shapes had to stay in CUI's memory to be compared and were then copied. It compared shape records, so it went with the instanced path. The same idea for the vertex path was not tried: the software renderer already hashes tiles from the triangles over them, and a GPU renderer could take its damage the same way.

Not established: what one damage box costs against four (in the forms session a drawn frame covered 43% of the window with one and 30% with four; the cost was not measured), and whether Direct3D 12 needs to draw what an older buffer missed (`Present1` with dirty rectangles appeared to bring the buffers up to date itself).

### Records drawn without instancing

**What it was.** Vulkan and OpenGL uploaded each record four times, once a corner, and drew two triangles a record with no instancing; built on 2026-12-03.

**Results.** GPU busy %, mean of 6 runs.

| Machine | Renderer | Bench | Vertices | Instanced | Not instanced |
|---|---|---|---|---|---|
| C7-350-Fedora | Vulkan | animators | 4.16 | 4.13 | 4.13 |
|  |  | mixed | 3.06 | 3.06 | 3.06 |
|  |  | full | 2.51 | 2.51 | 2.51 |
|  | OpenGL | animators | 4.28 | 4.38 | 4.24 |
|  |  | mixed | 3.56 | 3.69 | 3.57 |
|  |  | full | 3.78 | 3.89 | 3.78 |
| A18Pro-A18Pro-macOS | Metal (tried, not kept) | animators | 34.2 | 35.6 | 35.3 |
|  |  | mixed | 31.8 | 32.8 | 33.2 |
|  |  | full | 34.5 | 35.8 | 35.8 |

GPU time moved at most 4% and CPU not at all.

**Changed back on 2026-12-06.** Vulkan and OpenGL instance the records again; GPU busy %, mean of 8 runs:

| Machine | Renderer | Bench | Four copies | Instanced |
|---|---|---|---|---|
| C7-350-Fedora | Vulkan | animators | 0.35 | 0.35 |
|  |  | mixed | 1.16 | 1.16 |
|  |  | full | 2.35 | 2.35 |
|  | OpenGL | animators | 1.10 | 1.10 |
|  |  | mixed | 1.93 | 1.92 |
|  |  | full | 3.61 | 3.62 |
| 5950X-6650XT-Win | OpenGL | animators | 1.16 | 1.19 |
|  |  | mixed | 1.63 | 1.64 |
|  |  | full | 2.54 | 2.50 |
| A18Pro-A18Pro-macOS | OpenGL | animators | 17.4 | 17.5 |
|  |  | mixed | 26.7 | 26.4 |
|  |  | full | 43.3 | 43.1 |

Level, so instancing was kept for its smaller upload.

### Scroll copy

**What it was.** With partial redraw (drawing and presenting only what changed) a scroll makes the whole scroll area damage, though most of its pixels only moved. Scroll copy copied the area from the last frame's back buffer, offset by the scroll, and drew only the strip that came into view and what had not moved with the content (scrollbars, hover, popups). Built for Direct3D 12 and for Vulkan on X11 and Wayland.

**Results.** The 90 s session, three interleaved rounds.

| Machine | Entry | App CPU | Compositor CPU | App GPU | Compositor GPU | App VRAM MB | Late, worst ms | CPU together | GPU together |
|---|---|---|---|---|---|---|---|---|---|
| 5950X-6650XT-Win, Direct3D 12, 1000 x 720 | drawn whole | 1.74 | 0.48 | 3.06 | 0.07 | 14.4 | 30 | 2.2 | 3.1 |
| | partial redraw | 1.77 | 0.44 | 2.77 | 0.00 | 14.4 | 18 | 2.2 | 2.8 |
| | scroll copy | 1.63 | 0.57 | 2.68 | 0.00 | 14.4 | 33 | 2.2 | 2.7 |
| HX370-890M-Arch, Vulkan on Wayland, 1500 x 1080 | drawn whole | 1.55 | 6.08 | 3.88 | 1.74 | 27.8 | 17 | 7.4 | 5.6 |
| | partial redraw | 2.05 | 6.41 | 3.31 | 1.74 | 27.0 | 12 | 8.2 | 5.1 |
| | scroll copy | 2.08 | 5.47 | 3.56 | 1.91 | 27.0 | 17 | 7.3 | 5.5 |
| SC8280XP-A690-Arch, Vulkan on Wayland, 1000 x 720 | drawn whole (two rounds) | 2.02 | 40.4 | 0.36 | 0.33 | | 2216 | 42.3 | 0.7 |
| | partial redraw | 2.11 | 37.8 | 0.24 | 0.61 | | 2073 | 39.8 | 0.9 |
| | scroll copy | 2.09 | 37.1 | 0.30 | 0.29 | | 2097 | 39.1 | 0.6 |

Baselines: compositor CPU 0.01 (5950X-6650XT-Win), 0.22 (HX370-890M-Arch), 0.07 (SC8280XP-A690-Arch); compositor GPU 0. The SC8280XP-A690-Arch's rows, here and in the next table, had the sampler fault described at the end: its compositor CPU and lateness are the sampler's, alike in every entry. On X11 (through Xwayland) the comparison gave the same answer, but that path presented a different number of frames with and without the copy, so its rows are not the same work.

**Why it failed.** Level with partial redraw on every machine: the differences are inside the spread between rounds (on HX370-890M-Arch, compositor CPU ranged over 1.6 points for one entry). Three causes, the first two established and the third likely:

- The session scrolls fast, about 120 pixels a frame, a ninth of the viewport, so the strip that comes into view is large in every scrolling frame.
- The copy still touches every pixel of the area, and the copied area is still presented as changed.
- On a desktop card at this size the GPU's cost follows the number of frames, not the pixels in them: drawing whole and drawing a tenth cost about the same.

Not established: whether a slow scroll gains (not measured), and why 20 of 226 frames differed from a full redraw by 1 to 26 pixels at a display scale of 1.5 (none at a scale of 1). The Vulkan path also read a swapchain image after presenting it, which the specification does not allow; it worked on the three drivers tried.

### A scroll surface moved by the compositor

**What it was.** The scroll area's content was drawn into a surface of its own, taller than the viewport, which the system compositor showed through a hole in the window. A scroll was then a new offset for the compositor and no drawing by the app until the content ran out. Built for Direct3D 12 with DirectComposition and for Vulkan with a Wayland subsurface cropped by a viewport.

**Results.** The same session and rounds; the other entries are in the table above.

| Machine | Entry | App CPU | Compositor CPU | App GPU | Compositor GPU | App VRAM MB | Late, worst ms | CPU together | GPU together |
|---|---|---|---|---|---|---|---|---|---|
| 5950X-6650XT-Win, Direct3D 12 | scroll surface, as first built | 1.14 | 2.76 | 1.00 | 1.05 | 29.7 | 12762 | 3.9 | 2.1 |
| | scroll surface, pacing changed (one run) | 1.77 | 5.23 | 0.98 | 1.94 | | 400 | 7.0 | 2.9 |
| HX370-890M-Arch, Vulkan on Wayland | scroll surface | 2.59 | 6.39 | 2.77 | 3.77 | 99.6 | 19 | 8.8 | 6.5 |
| SC8280XP-A690-Arch, Vulkan on Wayland | scroll surface | 2.65 | 38.0 | 0.42 | 0.41 | | 1539 | 40.6 | 0.8 |

On HX370-890M-Arch the compositor's video memory rose from 471 MB to 608 MB with it.

**Why it failed.** The work moves into the compositor and does not go away. The app's GPU share fell (to a third on Windows, by 0.8 of a point on HX370-890M-Arch) and the compositor's rose by more: dwm went from nothing to 1 to 2% of the GPU and from half a percent of a core to 3 to 5, and gnome-shell's GPU share doubled. Add the surface's own memory (15 MB of video memory on Windows; 72 MB in the app plus about 140 MB in the compositor on HX370-890M-Arch) and the CPU to build the rows held past the viewport. On Direct3D 12 its pacing was never settled: the first build ran up to 12 s behind the script, a later one 0.4 s in a clean run and 3.6 s on a busy desktop. Not tried: a scroll the compositor runs by itself, with no app frames during a fling, which is what a surface is for.

### Drawing only the damage on Metal

**What it was.** Partial redraw on Direct3D 12 and Vulkan kept a back buffer's contents and drew only the changed box into it. A second mode did the same on Metal; the default there only left out the frames that changed nothing.

**Results.** The gallery session, three rounds, M4Max-M4Max-macOS, 2480 x 1640 at 120 Hz; the GPU figure is the whole machine's.

| Entry | App CPU | WindowServer CPU | GPU, all |
|---|---|---|---|
| drawn whole | 16.5 | 47.5 | 6.90 |
| unchanged frames left out | 16.8 | 45.6 | 6.89 |
| only the damage drawn | 17.2 | 46.9 | 9.26 |

**Why it failed.** 34% more GPU, not less. Apple's GPUs render in tiles, and a pass that keeps its target's contents loads them into tile memory first, which a clearing pass does not; loading the frame costs more than drawing the UI again. This is the documented behaviour of load actions on these GPUs; it was not confirmed with a GPU trace.

### Vulkan on macOS through MoltenVK

**What it was.** The Vulkan renderer on macOS: a `CAMetalLayer` on the window, a surface from `VK_EXT_metal_surface`, and MoltenVK translating to Metal. The renderer needed no change.

**Results.** One pass of the 120 s session, M5-M5-macOS, 2000 x 1440; the GPU figure is the whole machine's. Baseline WindowServer CPU 1.60.

| Entry | Frames | App CPU | WindowServer CPU | GPU, all | GPU-visible memory MB | CPU together |
|---|---|---|---|---|---|---|
| Metal | 7118 | 5.78 | 15.3 | 1.33 | 82 | 19.5 |
| Vulkan through MoltenVK | 7114 | 9.28 | 19.7 | 10.0 | 119 | 27.4 |

The pictures were byte-identical.

**Why it failed.** A translation layer over Metal costs CPU in the app and the window server and several times the GPU load for the same frames. One possible part of the GPU difference was not tested: the Vulkan renderer asks for readable swapchain images, so MoltenVK's drawables were not framebuffer-only, while the Metal renderer's are. Single pass; the difference is far outside what a pass varies by.

### Vulkan on Windows

**What it was.** The Vulkan renderer on a Win32 window, beside Direct3D 12.

**Results.** One pass of the 120 s session on each machine. Baseline dwm CPU 0.39 (5950X-6650XT-Win) and 0.97 (12900KF-2080Ti-Win).

| Machine | Entry | App CPU | dwm CPU | App GPU | App RAM peak MB | App VRAM MB |
|---|---|---|---|---|---|---|
| 5950X-6650XT-Win, 1000 x 720 | Direct3D 12 | 1.72 | 0.59 | 2.91 | 69 | 14 |
| | Vulkan | 2.85 | 0.60 | 2.35 | 110 | 38 |
| 12900KF-2080Ti-Win, 1500 x 1080 | Direct3D 12 | 3.36 | 7.71 | 3.45 | 86 | 37 |
| | Vulkan | 3.57 | 7.61 | 4.47 | 155 | 64 |

**Why it failed.** The frames and the compositor's cost were the same, but Vulkan took 40 to 70 MB more memory and about 25 MB more video memory on both cards, and 1.1 points more CPU on the AMD card. The GPU share went either way (a point or less, single passes). Nothing gained would pay for a second renderer on Windows, so Direct3D 12 is the Windows renderer and Vulkan is for Linux.

### Writing draw data straight into GPU memory

**What it was.** The renderer lent the draw list a region of its mapped upload buffer before each frame, so vertices and indices were written straight into GPU memory and the per-frame copy from the heap buffer went away. Three lent buffers in rotation, each twice the last frame's size; a frame that outgrew its region moved to a heap buffer and was copied as before. Run on Direct3D 12 and Vulkan; the Metal version was never built.

**Results.** One pass of the 120 s session per row, the same binary with the copy and with direct writes. Every frame of the direct rows was written direct.

| Machine | Entry | Frames | App CPU | Compositor CPU | App GPU | App RAM peak MB | App VRAM MB |
|---|---|---|---|---|---|---|---|
| 5950X-6650XT-Win, Direct3D 12 | Copy | 7100 | 1.91 | 0.68 | 3.29 | 67.1 | 14.4 |
| | Direct | 7099 | 1.90 | 0.56 | 3.33 | 66.7 | 14.4 |
| | Direct, again | 7100 | 1.82 | 0.65 | 3.34 | 66.7 | 14.4 |
| SC8280XP-A690-Arch, Vulkan on Wayland | Copy | 7114 | 2.89 | 16.7 | 0.67 | 30.2 | 13.1 |
| | Direct | 7117 | 2.92 | 17.0 | 0.67 | 30.2 | 14.0 |

**Why it failed.** A frame of the session is about 100 KB of vertices and indices (148 KB at most), so the copy is about 6 MB a second at 60 Hz, which no counter can see. The heap buffer it removes is a few hundred KB, and the rotating GPU buffers that replace it are about as large: 0.4 MB less memory on 5950X-6650XT-Win, nothing on the SC8280XP-A690-Arch. It also put a hook into the draw list for the renderer to reach, for no gain.

### A lag that was the benchmark's

On the SC8280XP-A690-Arch every renderer ran about two seconds behind the session with the compositor at 35 to 45% of a core, and for a day that was taken for a cost of drawing there. It was the sampler: it read the compositor's DRM fdinfo once a second, and on that board's msm driver the read takes about half a second and stalls gnome-shell's rendering. The same binary and session with nothing reading fdinfo: 7106 frames, 35 ms late at worst, compositor at 16.8%. With the read once a second: 5056 frames, 2003 ms late, 43.6%. The sampler now times its first read and, where it is slow, reads the compositor's figures only before and after the app runs. SC8280XP-A690-Arch rows above that show the compositor near 40% predate that.

## Considered and not built

An oversized X11 child window moved with `XMoveWindow`, as a scroll done by the X server. The server moves only the pixels that were on screen: a child window has no storage for what its parent clips, so what comes into view is exposed and has to be presented again, and Vulkan cannot present a strip, only a whole image. The move and the present are not one step, so the strip would flash, and scrollbars and popups could not be drawn over the child from the parent's swapchain.
