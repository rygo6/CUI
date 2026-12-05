# Rendering

CUI turns every shape into a 40-byte record, and polygons, meshes and dither into vertices of a single format, in a few draw commands. A renderer needs one fragment shader, with a vertex shader for records and one for triangles.

## Draw data

```c
typedef struct cui_draw_data {
    const cui_vertex *vertices;
    int vertex_count;
    const uint32_t *indices;         /* triangles */
    int index_count;
    const cui_draw_cmd *commands;
    int command_count;
    const cui_instance *instances;   /* shapes, lines and arcs */
    int instance_count;
    int width_px, height_px;         /* framebuffer size */
    cui_color clear_color;           /* the theme background */
    cui_texture font_atlas;
} cui_draw_data;

typedef struct cui_draw_cmd {
    cui_rect clip;                   /* scissor in pixels, top left origin */
    cui_texture texture;             /* 0 = font atlas */
    uint32_t index_offset;
    uint32_t index_count;            /* triangles, or */
    uint32_t instance_offset;
    uint32_t instance_count;         /* instances: never both */
} cui_draw_cmd;
```

Draw commands in order. Each command changes at most the scissor and the texture, so a typical frame is a handful of draw calls.

## Vertex format (64 bytes)

| Field | Type | Meaning |
|---|---|---|
| `x, y` | float | Position in pixels |
| `u, v` | float | Texture coordinate |
| `lx, ly` | float | Position relative to the shape's center, pixels |
| `hw, hh` | float | Half width and half height of the shape |
| `r_tl, r_tr, r_br, r_bl` | float | Corner radii |
| `border` | float | Border width (rounded rectangles) or blur sigma (shadows) |
| `mode` | float | Shading mode, see below |
| `color` | 4 × u8 | Fill color, straight alpha, interpolated |
| `border_color` | 4 × u8 | Border color, constant per shape |

All fields except `x, y, u, v, lx, ly, color` are the same for every vertex of a shape and can be `flat` in shading languages.

| Mode | Value | Shading |
|---|---|---|
| `CUI_SHADE_TEXT` | 0 | `color` × atlas red channel (coverage) |
| `CUI_SHADE_RRECT` | 1 | Signed distance rounded rectangle with optional border |
| `CUI_SHADE_SHADOW` | 2 | Gaussian blurred rounded rectangle |
| `CUI_SHADE_IMAGE` | 3 | RGBA texture × `color`, masked by the rounded rectangle |
| `CUI_SHADE_SOLID` | 4 | `color` (anti-aliasing is in the geometry) |
| `CUI_SHADE_DITHER` | 5 | Ordered dither: `border_color` where `border` ≤ the 8×8 Bayer threshold of cell `floor(u, v)` < `color.a`, masked by the rounded rectangle |
| `CUI_SHADE_LINE` | 6 | Rounded segment signed distance field along a stroke (records) |
| `CUI_SHADE_ARC` | 7 | Stroked circular arc or ring signed distance field (records) |

Dither vertices carry the cell grid in `u, v` (in cells, interpolated), the density in `color.a` (interpolated) and a floor in `border`. Each cell is either the dot color or nothing, so the dither components (the dither progress bar, the pattern meter, dither area fills and the veil) look the same in every renderer. A renderer that skips mode 5 still draws everything else.

## Instances (40 bytes)

An axis-aligned shape (a rounded rectangle, a shadow, an image, a glyph) is one `cui_instance` in `cui_draw_data.instances`, as is each line segment and arc, and a draw command holds records or triangles, never both.

| Field | Type | Meaning |
|---|---|---|
| `x0, y0, x1, y1` | 4 × int16 | The shape's bounds to the nearest quarter pixel, clamped to ±8191 pixels |
| `u0, v0, u1, v1` | 4 × uint16 | Its texture rectangle in 65536ths of the texture (exact on the glyph atlas, whose sides are powers of two), so an image's `uv` past 0 or 1 is clamped to the edge. `RRECT` and `SHADOW` have no texture and keep the bounds' fractions here |
| `r_tl, r_tr, r_br, r_bl` | 4 × uint16 | Corner radii, as a length (below) |
| `param` | uint16 | Border width (RRECT) or blur sigma (SHADOW), as a length |
| `mode` | uint8 | `CUI_SHADE_TEXT`, `RRECT`, `SHADOW`, `IMAGE`, `LINE` or `ARC` |
| `shear` | int8 | Slant in 128ths: the quad leans right by `shear / 128` of its height above the bottom edge. Zero is upright |
| `color_top`, `color_bottom` | 2 × RGBA8 | The fill at the top and bottom edge (the same for a plain fill) |
| `border_color` | RGBA8 | The border of an `RRECT`. `TEXT`, `IMAGE` and `LINE` keep the bounds' fractions here; `ARC` keeps its centre's fractions in `r, g` |

**A shape is drawn where it was put, not on the nearest quarter pixel:** what a quarter pixel rounds away is kept in a field the mode does not use (`u0, v0, u1, v1` for `RRECT` and `SHADOW`, `border_color` for `TEXT`, `IMAGE`, `LINE` and an `ARC`'s centre).

**A length** (a radius, a border width, a blur, a line's thickness and how far its ends run on) is a uint16 in 64ths of a pixel below 32768, and `512 + (value - 32768) / 4` pixels from there, which reaches as far as the bounds do.

The quad a record stands for is its shape grown by a margin its mode decides, and `cui_instance_vertices`, which writes its four corners out as vertices, is the definition.

A `LINE` record is one segment of a stroke: `x0, y0` and `x1, y1` are its ends, `param` its thickness, `r_bl` and `r_br` how far it runs on past each end, and `r_tl` and `r_tr` how round those ends are.

The two records of a joint share its corners exactly, from the miter vector each keeps in `u0, v0` and `u1, v1` (int16 in 2048ths, zero at an open end), so no pixel is drawn twice where segments meet. A joint on a segment too short for its miters is left uncut (zero vectors) and the two records overlap there, which shows in a translucent stroke.

An `ARC` record is one stroked arc: `u0, v0` its centre in quarter pixels (int16), `u1, v1` the direction of its middle and `r_tr, r_br` the sine and cosine of half its sweep (all four int16 scaled by 32767), `r_tl` its radius, `param` its thickness and `r_bl` 1 for a full ring. `cui_instance_vertices` writes only an arc's quad, so the reference shader's mode 7 takes the rest from the record: `a_local` is the corner less the centre, which is `(u0, v0) / 4` plus `border_color.r, g` read as int8 over 1024, `a_half` is `(r_tl, max(param / 2, 0.5))` in pixels, `a_radii` is `(u1, v1, r_tr, r_br) / 32767` and `a_params.x` is `r_bl`.

Every renderer draws records as they are:

- **Vulkan, OpenGL (3.3 and ES 3.0), Direct3D 12 and Metal** upload each record once and draw it as an instanced quad, the corner picked by the vertex index (four copies with no instancing were [tried and dropped](performance-experiments.md#records-drawn-without-instancing)).
- **The software renderer** reads each record through the rasterizer its quads use.
- **The documentation site's WebGL 2 renderer** (`web/site/js/gl.js`) uploads the records as a texture and draws each as an instance that reads it with `texelFetch`.

## Damage

Unless `cui_app_desc.full_redraw` is set, a frame draws just what changed, with every renderer.

`cui_damage_track` compares a frame's records with the last frame's from the front and from the back while they match, and the bounding box of what is left in the middle is the damage when drawing from the records alone. The presenter and app also track pixels changed by `cui_image_update`. A surface that missed an update while hidden redraws its images when it returns.

`cui_gl_render_damaged` clears and redraws only what changed and returns false when nothing did: straight into the back buffer where the system tells its age (`cui_gl_buffer_age`; `EGL_EXT_buffer_age`, `GLX_EXT_buffer_age`), and into a kept picture copied to the window on Windows and macOS.

`cui_damage_boxes` gives the last frame's change as one box (over 60% of the window: the whole window), `cui_damage_clip_boxes` the draw data cut to it, and `cui_damage_clip` draw data cut to any rectangle.

After three frames in a row that each change 40% of the window or more, a renderer with a kept picture (Metal, and OpenGL on Windows and macOS) draws straight into the window until a frame changes less than 25% (`cui_damage_direct`). During a resize, OpenGL draws full frames directly into the window. It resizes its RGBA8 renderbuffer when it needs the kept picture again and refreshes that picture before resuming partial redraws.

### Vulkan, Direct3D 12 and Metal

`cui_gpu_render_damaged` is the same for Direct3D 12, Vulkan and Metal, and returns false when nothing changed.

| Renderer | Into the window |
|---|---|
| Direct3D 12 | The changed boxes, and those its back buffer missed, drawn straight into the back buffer (`FLIP_SEQUENTIAL`), and all of it past 60% of the window. |
| Vulkan | The changed boxes, and those each swapchain image missed since it was shown (up to 24, then all of it), drawn straight into the image. |
| Metal | The changed box into the kept picture, then all of that picture onto the drawable, which holds nothing of earlier frames. |

[Surfaces](#surfaces) are drawn as their table says.

## A device of the program's own (Vulkan)

A program that already draws with Vulkan hands the renderer its instance, device and queue in a `cui_gpu_device` with `cui_gpu_create_shared(window, vsync, &device)`; the device needs Vulkan 1.3 with `dynamicRendering`, `timelineSemaphore` and `VK_KHR_swapchain`, and the calling thread is the only one to use the queue.

`cui_gpu_texture_wrap(r, image_view)` makes a picture the program drew a texture for `cui_draw_image`, kept in `VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL` while drawn, and `cui_gpu_texture_unwrap` then `cui_gpu_flush` let go of it.

With `cui_x11_window.translucent` a frame whose clear color has no alpha leaves what lies below the surface visible wherever it draws nothing.

A program with its own Wayland window sets `cui_x11_window.host`, `wl_surface` (a surface of its own) and `scale`, and the renderer then behaves as with a `cui_metal_host` or a `cui_d3d12_host`:

- Each [surface](#surfaces) is a subsurface the renderer makes under the program's surface, drawn into dma-buf pictures from [the picture pool](#the-picture-pool), and the window's own list goes to one more of the window's size below them.
- `cui_gpu_surface_draw` redraws this frame's boxes and those its picture missed, and leaves the frame out (`cui_gpu_left_out`) when the compositor holds every picture.
- `cui_gpu_surface_place` moves or reorders a subsurface with nothing drawn, `cui_gpu_surface_hide` takes it off the screen, and `cui_gpu_surfaces_end` commits the frame's pictures and places together.
- Where the compositor cannot import the pictures, each surface has a swapchain of its own instead.
- A subsurface is placed and sized in whole points, so a box that does not fall on them is grown until it does.
- `cui_presenter_show(p, r, ui, force)` shows a finished frame in one call, and `cui_presenter_begin` and `cui_presenter_end` make a program's loop two calls.

The program's surface must be mapped, so the program gives it a buffer of its own (one clear pixel will do).

### Metal

`cui_gpu_create_shared(&host, vsync, &device)` takes a `cui_metal_host` in place of a window and an `id<MTLDevice>` and `id<MTLCommandQueue>` in `cui_gpu_device`.

`cui_metal_host` names a `CALayer` of the program's, the scale, and whether its coordinates start at the top left; each [surface](#surfaces) is a layer under it, with the window's own list in one more below.

`cui_gpu_texture_wrap(r, texture)` takes an `id<MTLTexture>`, retained until `cui_gpu_texture_unwrap`, and `cui_gpu_render_capture` returns false.

### Direct3D 12

`cui_gpu_create_shared(&host, vsync, &device)` takes a `cui_d3d12_host` in place of a window and an `ID3D12Device` and a direct `ID3D12CommandQueue` in `cui_gpu_device`.

`cui_d3d12_host` names the program's `IDCompositionDevice` and an `IDCompositionVisual` of its tree; each [surface](#surfaces) is a visual under it with a composition swap chain, with the window's own list in one more below.

`cui_gpu_surface_draw(r, slot, list, damage, x, y, order)` redraws a surface only inside the boxes that changed and those its other back buffer lacks, and `cui_gpu_surfaces_end(r)` follows a frame's surfaces.

`cui_gpu_texture_wrap(r, resource)` takes an `ID3D12Resource`, retained until `cui_gpu_texture_unwrap`, and `cui_gpu_render_capture` returns false.

## Surfaces

A surface is a rectangle of the window with a draw list of its own: set `surface` on a box, or call `cui_surface_begin(ui, id, rect)` and `cui_surface_end` in a paint callback, and what is drawn inside is cut to it and lies over the window.

The UI only says where the surfaces are, and the renderer chooses whether each list gets a picture of its own or all go into the window's.

Surfaces let one part of a window change without the rest being drawn again: each has its own damage tracker, and one that only moves is not drawn at all.

After `cui_end_frame`, `cui_get_draw_data` is the window's list and `cui_get_surface(ui, slot, &s)` gives each surface's place in pixels, order and draw data (`CUI_SURFACES` slots).

How the lists reach the screen:

| Path | How surfaces are shown |
| --- | --- |
| Wayland, OpenGL | Each surface is a subsurface over the window with pictures of its own: one that changed is drawn whole and shown, one that moved is placed again. |
| Other OpenGL windows | All into the window in order (`cui_gl_render_at`), or with damage tracking `cui_gl_render_lists` redraws the boxes that changed from every list that reaches into them. |
| macOS, Metal | Each surface is a `CALayer` whose `contents` is an IOSurface from the picture pool (below): one that changed is drawn into a picture the window server is not reading (`IOSurfaceIsInUse`), one that moved has its layer moved, and one plain color all over is the layer's `backgroundColor` with no picture. |
| Windows, Direct3D 12 | Each surface is a composition swap chain from the picture pool (below) shown by a DirectComposition visual: one that changed is drawn in its changed boxes and those its other back buffer missed, and one that moved has its visual moved. |
| Wayland, Vulkan on a program's device | Each surface is a subsurface the renderer makes under the program's surface, drawn into dma-buf pictures from the picture pool (below) or a swapchain of its own; see [A device of the program's own](#a-device-of-the-programs-own-vulkan). |
| Software, and a GPU renderer with no pictures to give (`cui_gpu_surfaces` false) | All into the window, from a copy of the lists made into one. |

### The picture pool

Which picture a surface draws into (a dma-buf image with Vulkan, an IOSurface with Metal, a composition swap chain with Direct3D 12) is decided by one pool, `src/render/cui_pool.c`: fixed tables addressed by slot, with no memory of its own and no calls into a graphics API.

- **Size buckets.** A picture is found by its size rounded up to 64 pixels each way.
- **Taking one.** A surface gets, in order, one of its own that the compositor has released, a spare last drawn for the same element, any other spare of the bucket, or a new one, and the frame is left out (`cui_gpu_left_out`) when the compositor holds all three it may have.
- **Sizes.** While the window is dragged to a new size (`cui_gpu_live_resize`) a surface keeps its picture while it fits, and a side that outgrows it gets a quarter more than it needs.
- **Giving back.** When a surface hides or leaves its bucket its pictures become spare with their pixels, so an element back within 5 seconds redraws only what changed.
- **The tracker lives with the pictures.** `cui_gpu_surface_damage(r, slot, id)` returns the tracker the pool keeps for an element (1024 records and 128 commands at most, or NULL with no pool). Larger lists use a separate tracker. Switching trackers starts with a full redraw.
- **Freeing.** Each frame frees at most one spare picture, sooner the more there are, and `cui_gpu_next_wakeup` says when the next is due.

## Reference shader (GLSL 330)

```glsl
// vertex
in vec2 a_pos, a_uv, a_local, a_half; in vec4 a_radii; in vec2 a_params;   // params = (border, mode)
in vec4 a_color, a_bcolor;                                                  // normalized u8
uniform vec2 u_viewport;                                                    // framebuffer size in pixels
out vec2 v_uv, v_local; flat out vec2 v_half; flat out vec4 v_radii; flat out vec2 v_params;
out vec4 v_color; flat out vec4 v_bcolor;
void main() {
    v_uv = a_uv; v_local = a_local; v_half = a_half; v_radii = a_radii; v_params = a_params;
    v_color = a_color; v_bcolor = a_bcolor;
    gl_Position = vec4(a_pos.x / u_viewport.x * 2.0 - 1.0, 1.0 - a_pos.y / u_viewport.y * 2.0, 0.0, 1.0);
}

// fragment
uniform sampler2D u_tex;
float sd_rrect(vec2 p, vec2 b, vec4 r) {           // r = (tl, tr, br, bl), y down
    float rr = p.x < 0.0 ? (p.y < 0.0 ? r.x : r.w) : (p.y < 0.0 ? r.y : r.z);
    rr = min(rr, min(b.x, b.y));
    vec2 q = abs(p) - b + rr;
    return min(max(q.x, q.y), 0.0) + length(max(q, 0.0)) - rr;
}
float erf_(float x) {                              // Abramowitz and Stegun 7.1.26
    float s = sign(x); x = abs(x);
    float t = 1.0 / (1.0 + 0.3275911 * x);
    return s * (1.0 - (((((1.061405429 * t - 1.453152027) * t) + 1.421413741) * t - 0.284496736) * t + 0.254829592) * t * exp(-x * x));
}
float bayer8(vec2 p) {                             // 8x8 Bayer threshold of cell p, from the bits of x ^ y and y
    ivec2 q = ivec2(mod(floor(p), 8.0));
    int a = q.x ^ q.y, y = q.y;
    int m = ((a & 1) << 5) | ((y & 1) << 4) | ((a & 2) << 2) | ((y & 2) << 1) | ((a & 4) >> 1) | ((y & 4) >> 2);
    return (float(m) + 0.5) / 64.0;
}
float sd_arc(vec2 p, vec2 m, vec2 sc, float r, float ht, bool closed) {
    vec2 q = vec2(abs(p.x * m.y - p.y * m.x), dot(p, m));
    if (closed || sc.y * q.x <= sc.x * q.y) return abs(length(q) - r) - ht;
    vec2 b = vec2(dot(q, vec2(sc.y, -sc.x)) - 0.5, abs(dot(q, sc) - r) - ht);
    return min(max(b.x, b.y), 0.0) + length(max(b, 0.0));
}
void main() {
    int mode = int(v_params.y + 0.5);
    vec4 c = v_color;
    if (mode == 6) {
        float rr = min(v_local.x < 0.0 ? v_radii.x : v_radii.y, min(v_half.x, v_half.y));
        vec2 q = abs(v_local) - v_half + rr;
        float d = q.x > 0.0 && q.y > 0.0 ? length(q) - rr : max(q.x, q.y) - rr;
        float a = c.a * clamp(0.5 - d, 0.0, 1.0);
        frag = vec4(c.rgb * a, a);
        return;
    }
    if (mode == 7) {
        float a = c.a * clamp(0.5 - sd_arc(v_local, v_radii.xy, v_radii.zw, v_half.x, v_half.y, v_params.x > 0.5), 0.0, 1.0);
        frag = vec4(c.rgb * a, a);
        return;
    }
    if (mode == 4) { frag = vec4(c.rgb * c.a, c.a); return; }
    if (mode == 0) { float a = c.a * texture(u_tex, v_uv).r; frag = vec4(c.rgb * a, a); return; }
    float d = sd_rrect(v_local, v_half, v_radii);
    if (mode == 1) {
        float outer = clamp(0.5 - d, 0.0, 1.0);
        float inner = v_params.x > 0.0 ? clamp(0.5 - (d + v_params.x), 0.0, 1.0) : outer;
        float fa = c.a * inner, ba = v_bcolor.a * (outer - inner);
        frag = vec4(c.rgb * fa + v_bcolor.rgb * ba, fa + ba);
    } else if (mode == 2) {
        float a = c.a * 0.5 * (1.0 - erf_(d / (max(v_params.x, 0.01) * 1.41421356)));
        frag = vec4(c.rgb * a, a);
    } else if (mode == 5) {
        float t = bayer8(v_uv);
        float k = t >= v_params.x && t < c.a ? v_bcolor.a * clamp(0.5 - d, 0.0, 1.0) : 0.0;
        frag = vec4(v_bcolor.rgb * k, k);
    } else {
        float k = c.a * clamp(0.5 - d, 0.0, 1.0);
        vec4 t = texture(u_tex, v_uv);
        frag = vec4(t.rgb * t.a * c.rgb * k, t.a * k);
    }
}
```

The output is premultiplied. Blend with `ONE, ONE_MINUS_SRC_ALPHA`. Sample textures with linear filtering and clamp to edge. The software renderer in `src/render/cui_render_sw.c` implements the same math in C and is a good second reference.
