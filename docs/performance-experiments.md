# Performance experiments

Things built to lower the cost of drawing and measured: those kept are under Adopted, those removed under Dismissed, recorded so they are not built twice. Unless a section says otherwise, the numbers are from the forms benchmark (a five-panel forms app driven by a fixed script of hovers, presses, panel changes, scrolling, dialogs and typing; not part of this repository): the same session in every entry, per-process counters sampled outside the app, the idle desktop as baseline. CPU is percent of one core, GPU percent of the GPU, and "together" is the app plus the system compositor less the baseline.

The dismissed code was removed on 2026-11-17 and was never committed. What did lower the cost is in [Performance and memory](performance.md#direct3d-12-vulkan-and-metal-against-opengl).

## Adopted

### Dirty tracking

**What it is.** Each frame is compared with the one before, and only the box that changed is drawn and presented, nothing when nothing changed; on by default, with records, surfaces and the shared picture pool, built on 2026-12-02.

**One thing changing.** `cui_gpu_bench_animators` (blinking dots, a spinner, hovers, a caret, a scroll inside one panel) with the original vertices, with records, and with records and dirty tracking, mean of alternated runs. The C7-350-Fedora, SC8280XP-A690-Arch and A18Pro-A18Pro-macOS rows are from 2026-12-03 (6 to 8 runs), with records drawn [without instancing](#records-drawn-without-instancing) by Vulkan and OpenGL. The other machines' rows are from the day before (10 runs), when every renderer instanced them; their Direct3D 12 and Metal rows are still how those renderers draw.

| Machine | Renderer | Build | App CPU % | GPU busy % | Peak RAM MB | GPU memory MB |
|---|---|---|---|---|---|---|
| HX370-890M-Arch | Vulkan | original | 3.2 | 4.4 | 105 | 30.6 |
|  |  | records | 2.9 | 4.3 | 105 | 30.6 |
|  |  | records + dirty tracking | 3.5 | 1.6 | 106 | 40.0 |
|  | OpenGL | original | 3.5 | 4.0 | 160 | 46.1 |
|  |  | records | 3.8 | 4.1 | 157 | 46.1 |
|  |  | records + dirty tracking | 3.8 | 2.0 | 158 | 46.7 |
| C7-350-Fedora | Vulkan | original | 2.5 | 4.2 | 60 | 74.1 |
|  |  | records | 2.3 | 4.1 | 60 | 76.1 |
|  |  | records + dirty tracking | 2.2 | 0.35 | 60 | 82.1 |
|  | OpenGL | original | 2.5 | 4.3 | 61 | 35.6 |
|  |  | records | 2.5 | 4.2 | 62 | 35.4 |
|  |  | records + dirty tracking | 2.4 | 1.1 | 62 | 43.6 |
| SC8280XP-A690-Arch | Vulkan | original | 4.1 | 1.8 | 23 | 17.8 |
|  |  | records | 4.0 | 1.9 | 23 | 18.0 |
|  |  | records + dirty tracking | 3.9 | 0.12 | 23 | 21.1 |
|  | OpenGL | original | 4.7 | 2.0 | 66 | 28.3 |
|  |  | records | 4.7 | 2.0 | 66 | 28.3 |
|  |  | records + dirty tracking | 3.8 | 0.33 | 69 | 34.3 |
| 5950X-6650XT-Win | Direct3D 12 | original | 2.9 | 3.5 | 61 | 18.9 |
|  |  | records | 2.9 | 3.5 | 60 | 18.9 |
|  |  | records + dirty tracking | 2.4 | 1.6 | 60 | 23.5 |
|  | OpenGL | original | 5.0 | 2.2 | 96 | 31.7 |
|  |  | records | 3.1 | 2.3 | 101 | 27.7 |
|  |  | records + dirty tracking | 2.5 | 1.2 | 98 | 27.0 |
| 12900KF-2080Ti-Win | Direct3D 12 | original | 2.3 | 2.8 | 79 | 45.1 |
|  |  | records | 2.7 | 2.9 | 79 | 45.1 |
|  |  | records + dirty tracking | 1.7 | 0.48 | 78 | 54.3 |
|  | OpenGL | original | 2.6 | 0.42 | 65 | 46.6 |
|  |  | records | 2.0 | 0.39 | 66 | 43.3 |
|  |  | records + dirty tracking | 1.8 | 0.90 | 69 | 64.8 |
| M5-M5-macOS | Metal | original | 7.3 | 18.0 | 90 | n/a |
|  |  | records | 7.2 | 17.7 | 89 | n/a |
|  |  | records + dirty tracking | 5.9 | 8.0 | 89 | n/a |
|  | OpenGL | original | 9.2 | 26.4 | 92 | n/a |
|  |  | records | 9.2 | 27.0 | 92 | n/a |
|  |  | records + dirty tracking | 7.1 | 10.9 | 93 | n/a |
| A18Pro-A18Pro-macOS | Metal | original | 12.4 | 33.1 | 88 | n/a |
|  |  | records | 12.1 | 35.9 | 88 | n/a |
|  |  | records + dirty tracking | 9.2 | 15.2 | 88 | n/a |
|  | OpenGL | original | 13.6 | 43.3 | 91 | n/a |
|  |  | records | 13.4 | 46.5 | 91 | n/a |
|  |  | records + dirty tracking | 10.3 | 15.0 | 91 | n/a |

**A mix.** `cui_gpu_bench_mixed`, phases of the bench above between gallery pages with their resizes.

| Machine | Renderer | Build | App CPU % | GPU busy % | Peak RAM MB | GPU memory MB |
|---|---|---|---|---|---|---|
| HX370-890M-Arch | Vulkan | original | 3.3 | 3.3 | 110 | 40.7 |
|  |  | records | 3.5 | 3.3 | 109 | 40.7 |
|  |  | records + dirty tracking | 3.8 | 2.0 | 112 | 52.4 |
|  | OpenGL | original | 3.8 | 3.6 | 164 | 58.3 |
|  |  | records | 4.3 | 3.6 | 166 | 60.1 |
|  |  | records + dirty tracking | 4.1 | 2.5 | 166 | 79.1 |
| C7-350-Fedora | Vulkan | original | 2.5 | 3.1 | 60 | 82.2 |
|  |  | records | 2.5 | 3.1 | 60 | 84.2 |
|  |  | records + dirty tracking | 2.5 | 1.1 | 60 | 90.2 |
|  | OpenGL | original | 3.0 | 3.6 | 65 | 329.2 |
|  |  | records | 3.0 | 3.6 | 66 | 323.0 |
|  |  | records + dirty tracking | 3.0 | 1.9 | 66 | 179.8 |
| SC8280XP-A690-Arch | Vulkan | original | 4.3 | 1.4 | 28 | 24.5 |
|  |  | records | 4.5 | 1.4 | 27 | 24.6 |
|  |  | records + dirty tracking | 4.3 | 0.49 | 27 | 28.2 |
|  | OpenGL | original | 6.0 | 1.6 | 70 | 31.5 |
|  |  | records | 6.1 | 1.6 | 70 | 31.1 |
|  |  | records + dirty tracking | 5.4 | 0.80 | 72 | 40.0 |
| 5950X-6650XT-Win | Direct3D 12 | original | 3.8 | 3.0 | 69 | 23.6 |
|  |  | records | 3.5 | 3.0 | 68 | 23.4 |
|  |  | records + dirty tracking | 3.2 | 1.7 | 68 | 29.8 |
|  | OpenGL | original | 5.2 | 2.2 | 101 | 56.2 |
|  |  | records | 3.6 | 2.3 | 103 | 52.9 |
|  |  | records + dirty tracking | 3.9 | 1.7 | 104 | 64.4 |
| 12900KF-2080Ti-Win | Direct3D 12 | original | 3.1 | 2.3 | 87 | 52.9 |
|  |  | records | 2.8 | 2.3 | 86 | 52.9 |
|  |  | records + dirty tracking | 3.2 | 1.0 | 86 | 64.0 |
|  | OpenGL | original | 5.0 | 0.52 | 85 | 59.0 |
|  |  | records | 4.7 | 0.42 | 82 | 57.1 |
|  |  | records + dirty tracking | 5.1 | 1.3 | 85 | 108.0 |
| M5-M5-macOS | Metal | original | 11.7 | 14.8 | 110 | n/a |
|  |  | records | 11.5 | 15.7 | 108 | n/a |
|  |  | records + dirty tracking | 10.8 | 9.9 | 107 | n/a |
|  | OpenGL | original | 13.5 | 23.3 | 117 | n/a |
|  |  | records | 13.8 | 23.5 | 111 | n/a |
|  |  | records + dirty tracking | 12.3 | 15.8 | 112 | n/a |
| A18Pro-A18Pro-macOS | Metal | original | 17.6 | 30.5 | 108 | n/a |
|  |  | records | 17.3 | 32.5 | 106 | n/a |
|  |  | records + dirty tracking | 15.3 | 22.3 | 106 | n/a |
|  | OpenGL | original | 17.8 | 37.6 | 116 | n/a |
|  |  | records | 17.6 | 40.2 | 111 | n/a |
|  |  | records + dirty tracking | 15.8 | 25.3 | 111 | n/a |

**Most of the window changing.** `cui_gpu_bench_full`, the gallery clicked, scrolled and resized: the case with the least to skip.

| Machine | Renderer | Build | App CPU % | GPU busy % | Peak RAM MB | GPU memory MB |
|---|---|---|---|---|---|---|
| HX370-890M-Arch | Vulkan | original | 4.5 | 2.9 | 114 | 40.7 |
|  |  | records | 4.5 | 2.8 | 114 | 40.7 |
|  |  | records + dirty tracking | 4.6 | 2.8 | 114 | 52.4 |
|  | OpenGL | original | 5.0 | 3.9 | 169 | 59.6 |
|  |  | records | 4.7 | 4.0 | 171 | 61.6 |
|  |  | records + dirty tracking | 5.6 | 3.9 | 171 | 85.2 |
| C7-350-Fedora | Vulkan | original | 3.2 | 2.5 | 60 | 84.2 |
|  |  | records | 3.0 | 2.5 | 60 | 84.2 |
|  |  | records + dirty tracking | 3.2 | 2.3 | 60 | 91.2 |
|  | OpenGL | original | 4.3 | 3.8 | 67 | 323.3 |
|  |  | records | 4.3 | 3.8 | 68 | 337.8 |
|  |  | records + dirty tracking | 4.1 | 3.6 | 69 | 209.8 |
| SC8280XP-A690-Arch | Vulkan | original | 5.1 | 1.3 | 29 | 25.6 |
|  |  | records | 5.0 | 1.4 | 29 | 25.6 |
|  |  | records + dirty tracking | 5.7 | 1.2 | 29 | 28.5 |
|  | OpenGL | original | 8.9 | 1.8 | 71 | 34.8 |
|  |  | records | 8.7 | 1.9 | 72 | 34.8 |
|  |  | records + dirty tracking | 9.0 | 1.8 | 75 | 54.0 |
| 5950X-6650XT-Win | Direct3D 12 | original | 5.4 | 2.3 | 71 | 21.3 |
|  |  | records | 5.4 | 2.3 | 72 | 24.7 |
|  |  | records + dirty tracking | 5.0 | 1.7 | 70 | 28.5 |
|  | OpenGL | original | 7.5 | 2.5 | 109 | 57.9 |
|  |  | records | 6.0 | 2.6 | 108 | 57.8 |
|  |  | records + dirty tracking | 5.5 | 2.6 | 109 | 70.0 |
| 12900KF-2080Ti-Win | Direct3D 12 | original | 4.3 | 2.0 | 96 | 53.9 |
|  |  | records | 5.1 | 2.2 | 97 | 53.8 |
|  |  | records + dirty tracking | 4.2 | 1.4 | 95 | 65.2 |
|  | OpenGL | original | 9.6 | 0.79 | 92 | 59.3 |
|  |  | records | 9.7 | 1.1 | 87 | 58.1 |
|  |  | records + dirty tracking | 9.4 | 0.91 | 90 | 104.7 |
| M5-M5-macOS | Metal | original | 20.3 | 16.9 | 114 | n/a |
|  |  | records | 20.3 | 17.4 | 110 | n/a |
|  |  | records + dirty tracking | 20.8 | 18.1 | 110 | n/a |
|  | OpenGL | original | 22.3 | 24.2 | 126 | n/a |
|  |  | records | 22.0 | 25.2 | 113 | n/a |
|  |  | records + dirty tracking | 22.1 | 24.6 | 113 | n/a |
| A18Pro-A18Pro-macOS | Metal | original | 26.5 | 35.1 | 114 | n/a |
|  |  | records | 26.4 | 36.7 | 109 | n/a |
|  |  | records + dirty tracking | 27.2 | 35.9 | 109 | n/a |
|  | OpenGL | original | 26.0 | 42.2 | 123 | n/a |
|  |  | records | 26.1 | 43.6 | 116 | n/a |
|  |  | records + dirty tracking | 26.6 | 41.8 | 117 | n/a |

**What it shows.** Where one thing changes, dirty tracking leaves the GPU a half to a fifteenth of the work and the CPU the same or less; in a mix, a third to two thirds less GPU work. Where most of the window changes, GPU time is level or lower on the three machines measured again. CPU there is 12% more with Vulkan on the SC8280XP-A690-Arch (5.7 against 5.1) and within the spread of the runs elsewhere. That cost has no single cause: a profile shows heavier submissions (a changed frame that is not most of the window is two passes, into the kept frame and then into the window), more waking to pace frames by the clock where a swap used to, and the compare itself. The earlier rows show 7% more GPU time with Metal on the M5-M5-macOS, which the A18Pro-A18Pro-macOS does not (2%, inside its spread). OpenGL on the 12900KF-2080Ti-Win reads more GPU time with dirty tracking, under 1.5% of that GPU and not steady between sessions. The kept frame is 2 to 12 MB of GPU memory with the GPU renderers and up to 49 MB with OpenGL.

### Records for shapes, lines and arcs

**What it is.** One 40-byte record per rounded rect, shadow, image, glyph, line segment and arc (now how CUI draws every such shape), drawn by the vertices' own shader in the same order, built on 2026-12-02.

**Gallery.** The [Performance](performance.md#direct3d-12-vulkan-and-metal-against-opengl) benchmark with vertices and with records, mean of 15 alternated runs.

| Machine | Renderer | Path | App CPU % | GPU busy % | Peak RAM MB | GPU memory MB |
|---|---|---|---|---|---|---|
| HX370-890M-Ubuntu | Vulkan | vertices | 4.5 | 1.6 | 119 | 29.2 |
|  |  | records | 4.5 | 1.6 | 119 | 29.2 |
|  | OpenGL | vertices | 5.5 | 2.2 | 93 | 47.1 |
|  |  | records | 5.8 | 2.3 | 95 | 48.7 |
| HX370-5070-Ubuntu | Vulkan | vertices | 5.8 | 4.4 | 229 | 34.0 |
|  |  | records | 5.9 | 5.5 | 227 | 34.0 |
|  | OpenGL | vertices | 9.9 | 7.5 | 106 | 20.1 |
|  |  | records | 9.0 | 8.0 | 113 | 15.1 |
| C7-350-Fedora | Vulkan | vertices | 3.2 | 2.5 | 60 | 84.2 |
|  |  | records | 3.1 | 2.5 | 60 | 82.2 |
|  | OpenGL | vertices | 4.2 | 3.8 | 67 | 306.4 |
|  |  | records | 4.3 | 3.9 | 67 | 243.3 |
| SC8280XP-A690-Arch | Vulkan | vertices | 5.1 | 1.3 | 30 | 26.3 |
|  |  | records | 5.2 | 1.5 | 30 | 26.4 |
|  | OpenGL | vertices | 8.6 | 1.8 | 71 | 34.8 |
|  |  | records | 9.0 | 2.2 | 71 | 32.1 |
| 5950X-6650XT-Win | Direct3D 12 | vertices | 5.6 | 2.4 | 71 | 22.9 |
|  |  | records | 5.5 | 2.3 | 70 | 22.5 |
|  | OpenGL | vertices | 7.1 | 2.6 | 111 | 58.2 |
|  |  | records | 6.1 | 2.6 | 106 | 58.5 |
| 12900KF-2080Ti-Win | Direct3D 12 | vertices | 4.6 | 2.1 | 99 | 54.0 |
|  |  | records | 5.0 | 2.2 | 98 | 54.0 |
|  | OpenGL | vertices | 9.3 | 0.6 | 95 | 59.9 |
|  |  | records | 8.8 | 0.6 | 89 | 56.7 |
| A18Pro-A18Pro-macOS | Metal | vertices | 28.2 | 35.8 | 114 | n/a |
|  |  | records | 28.3 | 35.8 | 109 | n/a |
|  | OpenGL | vertices | 26.3 | 44.4 | 124 | n/a |
|  |  | records | 26.2 | 44.4 | 112 | n/a |
| M5-M5-macOS | Metal | vertices | 17.8 | 15.7 | 115 | n/a |
|  |  | records | 18.1 | 15.4 | 110 | n/a |
|  | OpenGL | vertices | 19.6 | 21.1 | 126 | n/a |
|  |  | records | 20.2 | 21.3 | 114 | n/a |

**Arcs and lines.** Milliseconds per frame, old records (arcs as chords, translucent lines as vertices) against new, drawing 100 copies of 432 arcs, 30 zigzag lines or 30 smooth curves; the HX370's 6 to 7 ms is its display's frame cap.

| Machine | Renderer | Arcs | Translucent lines | Opaque lines | Smooth curves | All |
|---|---|---|---|---|---|---|
| HX370-890M-Ubuntu | Vulkan | 49.6 → 6.7 | 23.6 → 10.2 | 11.9 → 10.2 | 47.8 → 27.1 | 78.0 → 21.0 |
|  | OpenGL | 61.4 → 6.2 | 25.7 → 11.2 | 12.2 → 11.2 | 49.4 → 21.5 | 98.8 → 22.7 |
| HX370-5070-Ubuntu | Vulkan | 59.1 → 6.5 | 17.1 → 8.3 | 10.5 → 8.2 | 41.6 → 23.9 | 97.1 → 18.4 |
|  | OpenGL | 85.6 → 6.6 | 27.9 → 8.2 | 10.9 → 8.2 | 62.6 → 23.7 | 123.7 → 18.1 |
| C7-350-Fedora | Vulkan | 61.9 → 21.4 | 26.8 → 18.5 | 39.5 → 39.2 | 66.9 → 29.6 | 98.4 → 50.1 |
|  | OpenGL | 80.1 → 22.7 | 33.8 → 20.9 | 43.0 → 42.3 | 71.1 → 24.0 | 127.1 → 57.7 |
| SC8280XP-A690-Arch | Vulkan | 139.7 → 14.9 | 24.1 → 14.8 | 18.7 → 14.9 | 63.1 → 40.8 | 158.0 → 34.2 |
|  | OpenGL | 209.0 → 9.6 | 24.9 → 15.9 | 19.6 → 16.0 | 71.9 → 38.2 | 240.5 → 36.0 |
| 5950X-6650XT-Win | Direct3D 12 | 50.7 → 8.6 | 18.4 → 11.7 | 16.3 → 11.7 | 50.8 → 35.1 | 83.7 → 27.2 |
|  | OpenGL | 67.6 → 8.6 | 19.9 → 11.9 | 16.4 → 11.9 | 60.1 → 33.0 | 85.9 → 27.4 |
| 12900KF-2080Ti-Win | Direct3D 12 | 56.3 → 8.7 | 17.4 → 10.8 | 13.5 → 10.8 | 47.0 → 32.2 | 87.6 → 24.8 |
|  | OpenGL | 113.6 → 8.8 | 28.9 → 11.1 | 13.8 → 11.1 | 93.1 → 32.4 | 188.1 → 25.3 |
| A18Pro-A18Pro-macOS | Metal | 76.7 → 75.0 | 66.8 → 71.3 | 77.4 → 72.2 | 85.2 → 77.0 | 135.5 → 103.4 |
|  | OpenGL | 169.4 → 84.7 | 75.0 → 78.9 | 84.2 → 78.8 | 105.8 → 25.4 | 203.5 → 107.7 |
| M5-M5-macOS | Metal | 29.6 → 26.9 | 24.0 → 25.2 | 27.9 → 25.5 | 30.8 → 28.5 | 47.6 → 39.0 |
|  | OpenGL | 97.2 → 32.2 | 29.6 → 29.3 | 31.2 → 29.3 | 53.3 → 16.8 | 124.2 → 40.7 |

**Browsers.** The WebGL2 build on HX370-890M-Ubuntu, milliseconds per frame, vertices against records: the gallery scrolling, and 20 copies of the arcs and lines above.

| Browser | Gallery | Arcs | Translucent lines | Opaque lines | All |
|---|---|---|---|---|---|
| Chrome 158 | 1.13 → 1.08 | 18.75 → 3.20 | 9.53 → 6.56 | 9.53 → 6.34 | 37.12 → 14.53 |
| Firefox 161 | 1.22 → 1.16 | 29.87 → 2.34 | 13.92 → 6.54 | 13.71 → 6.21 | 58.92 → 12.05 |

**What it shows.** Records are level with vertices in the gallery, except more GPU time with Vulkan on the RTX 5070 and the SC8280XP-A690-Arch, and far faster for arcs and curves; only translucent lines on Apple's GPUs are slower (5% to 7%).

### Records drawn without instancing

**What it is.** Vulkan and OpenGL drew each record as one instance of a four vertex strip, OpenGL reading the records from a texture. They now upload each record four times, once a corner, and draw two triangles a record through a fixed index buffer. Built on 2026-12-03, after records measured 11% to 22% more GPU time than vertices on the SC8280XP-A690-Arch.

**Results.** GPU busy %, mean of 6 alternated runs: the original vertices, records as instances, records without instancing.

| Machine | Renderer | Bench | Vertices | Instanced | Not instanced |
|---|---|---|---|---|---|
| SC8280XP-A690-Arch | Vulkan | animators | 1.84 | 2.07 | 1.87 |
|  |  | mixed | 1.35 | 1.50 | 1.39 |
|  |  | full | 1.26 | 1.45 | 1.36 |
|  | OpenGL | animators | 1.99 | 2.28 | 1.98 |
|  |  | mixed | 1.60 | 1.87 | 1.61 |
|  |  | full | 1.83 | 2.24 | 1.89 |
| C7-350-Fedora | Vulkan | animators | 4.16 | 4.13 | 4.13 |
|  |  | mixed | 3.06 | 3.06 | 3.06 |
|  |  | full | 2.51 | 2.51 | 2.51 |
|  | OpenGL | animators | 4.28 | 4.38 | 4.24 |
|  |  | mixed | 3.56 | 3.69 | 3.57 |
|  |  | full | 3.78 | 3.89 | 3.78 |
| A18Pro-A18Pro-macOS | Metal (tried, not kept) | animators | 34.2 | 35.6 | 35.3 |
|  |  | mixed | 31.8 | 32.8 | 33.2 |
|  |  | full | 34.5 | 35.8 | 35.8 |

CPU is level on all three. Four copies of a record are 160 bytes where the vertices were 280 with their indices and the instance 40: GPU memory is back at the original's on the C7-350-Fedora with Vulkan (84.2 MB, 82.2 instanced).

**How it was found.** Each of these alone on the SC8280XP-A690-Arch with Vulkan, the animators bench, GPU busy %: vertices 1.84, instanced records 2.07.

- The same number of draw calls in both (7,063 in 1,000 frames), and fewer quads with records.
- The fragment shader without its line and arc branches: no change (full bench, 1.43 against 1.45).
- The vertex shader without its line and arc branches: 2.06. A vertex shader that does next to nothing: 2.04.
- The driver made to render tiled, or straight to the target: the same gap either way.
- The records turned back into vertices before drawing, so the same pixels by the old path: 1.85.
- The same records and shader, four vertices a record and no instancing: 1.87.

**What is left.** On the full bench the SC8280XP-A690-Arch still takes 8% more GPU time with Vulkan than vertices did, and 3% with OpenGL. That is the record vertex shader, which does on the GPU what building vertices did on the CPU: without the line and arc math 1.33, with a shader that does next to nothing 1.31, with the records turned into vertices on the CPU 1.27. Skipping the vertex draws, so that the two pipelines never alternate, and moving the buffer binding where the vertex offset moved, changed nothing. With dirty tracking the same bench is below the original (1.17). On the A18Pro-A18Pro-macOS records take about 4% more GPU time with Metal whether instanced or not, so Metal keeps its instances. Direct3D 12 was not tried and still instances.

**Tried against what is left.** Each alone on the SC8280XP-A690-Arch with Vulkan, the full bench, GPU busy %, mean of 10 alternated runs (spread 0.01): vertices 1.26, records 1.36.

- Cheaper vertex shader math (no `floor` or divide for the texture coordinate where the quad has no padding, the shear skipped when zero, `2 / viewport` passed in): 1.35.
- The integer attributes read as floats (`SSCALED` and `USCALED` formats): 1.36.
- No vertex input at all, the shader reading the record from a storage buffer by `gl_VertexIndex >> 2`, each record uploaded once: 1.43, close to what instancing took.
- The renderer turning each record into four vertices as it uploads, drawn by the vertex pipeline through the fixed index buffer: 1.28 (OpenGL 1.84 against 1.83 and 1.88).

The last one takes the GPU time back and puts it on the CPU. Over the three benches, both renderers, this machine and the C7-350-Fedora (12 comparisons of 8 runs), app CPU against vertices was 1.4% lower with records as they are (standard error 0.7) and 2.0% higher with the renderer building vertices (0.8); the C7-350-Fedora's GPU time did not change, and its GPU memory rose 2 MB. So what is left is the price of the vertices being built on the GPU: about 0.1% of the SC8280XP-A690-Arch's GPU for about 0.1% of one of its cores. Records stay as they are.

## Dismissed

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
