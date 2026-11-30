# Rendering

CUI turns every shape into a 40-byte record, and polygons, meshes and dither into vertices of a single format, in a few draw commands. A renderer needs one fragment shader, with a vertex shader for records and one for triangles.

## Draw data

```c
typedef struct cui_draw_data {
    const cui_vertex *vertices;
    const uint32_t *indices;                         /* triangles */
    const cui_draw_cmd *commands;
    const cui_instance *instances;                   /* shapes, lines and arcs */
    cui_texture font_atlas;
    int vertex_count, index_count, command_count, instance_count;
    int width_px, height_px;                         /* framebuffer size */
    cui_color clear_color;                           /* the theme background */
} cui_draw_data;

typedef struct cui_draw_cmd {
    cui_rect clip;            /* scissor in pixels, top left origin */
    cui_texture texture;      /* 0 = font atlas */
    uint32_t index_offset, index_count;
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

Dither vertices carry the cell grid in `u, v` (in cells, interpolated), the density in `color.a` (interpolated) and a floor in `border`. Each cell is either the dot color or nothing, so the dither components (the dither progress bar, the pattern meter, dither area fills and the veil) look the same in every renderer. A renderer that skips mode 5 still draws everything else.

## Instances (40 bytes)

An axis-aligned shape (a rounded rectangle, a shadow, an image, a glyph) is one `cui_instance` in `cui_draw_data.instances`, and so is each segment of a line and each arc. Polygons, triangle meshes and dither meshes are vertices, in the same draw data. A shape reaching past a record's range (±8192 pixels) is clamped to it, which changes only its part far off the window. A draw command is one kind or the other: `index_count` or `instance_count`, never both, and the commands are still in draw order.

| Field | Type | Meaning |
|---|---|---|
| `x0, y0, x1, y1` | 4 × int16 | The shape's bounds in quarter pixels |
| `u0, v0, u1, v1` | 4 × uint16 | Its texture rectangle in 65536ths of the texture (exact on the glyph atlas, whose sides are powers of two) |
| `r_tl, r_tr, r_br, r_bl` | 4 × uint16 | Corner radii in quarter pixels |
| `param` | uint16 | Border width (RRECT) or blur sigma (SHADOW), quarter pixels |
| `mode` | uint8 | `CUI_SHADE_TEXT`, `RRECT`, `SHADOW`, `IMAGE`, `LINE` or `ARC` |
| `shear` | int8 | Slant in 128ths: the quad leans right by `shear / 128` of its height above the bottom edge. Zero is upright |
| `color_top`, `color_bottom` | 2 × RGBA8 | The fill at the top and bottom edge (the same for a plain fill) |
| `border_color` | RGBA8 | |

The quad a record stands for is its shape grown on every side by a margin the mode decides: 1 pixel for RRECT and IMAGE, three times the blur sigma for SHADOW, none for TEXT. Its four corners feed the fragment shader exactly what four vertices would: `cui_instance_vertices` writes them out, and is the definition.

A `LINE` record is one straight stroke: `x0, y0` and `x1, y1` are its two ends, `param` its thickness, `r_bl` and `r_br` how far it runs on past the first and the second end, and `r_tl` and `r_tr` how round those ends are. Its quad lies along the stroke and is shaded as an `RRECT`. A line of several points is one record a segment: an open end runs on half a pixel and stops flat, as the vertices' soft end does, and a joint runs each end on to where a mitred joint would reach, taken from the points as the records keep them.

Two segments must not both cover a pixel where they meet: a translucent line would be twice as dense there, and two soft edges laid over each other make a bump at every joint of a curve. So the two records of a joint share its corners exactly. `u0, v0` and `u1, v1` hold, as int16 in 2048ths, the joint's miter vector at the first and the second end: the offset to the left of the line, per unit of distance from it, that reaches both segments' edges (zero: no joint, as at an open end). The quad's corners at that end are `(x, y) ± (h + 1) * miter`, where `h` is half the thickness, and both records compute them from the same point and the same vector, so they are the same corners and the GPU gives every pixel on their shared edge to exactly one of the two, as it does for triangles. The software renderer draws the same split with a test of each pixel centre against the line through those corners. A joint stays mitred up to a turn of about 157 degrees, the vertices' miter limit, and is rounded beyond. A turn past about 170 degrees, or a joint whose corners would cross on a segment shorter than its miters reach, is left uncut: its segments end rounded and overlap there, as the vertices' do.

An `ARC` record is one stroked arc, shaded by its distance from the ring. `x0, y0, x1, y1` are the bounds of its quad, already grown by the stroke and a pixel; `u0, v0` its centre as int16 quarter pixels; `u1, v1` the direction of its middle and `r_tr, r_br` the sine and cosine of half its sweep, each as int16 scaled by 32767; `r_tl` its radius and `param` its thickness in quarter pixels, and `r_bl` 1 for a full ring. Its ends are square and run on half a pixel, as an open line's do, so an arc looks as the polyline of chords it replaces did, without the chords.

Every renderer draws records as they are:

- **Vulkan and OpenGL (3.3 and ES 3.0) draw a record as two triangles, without instancing.** A fixed index buffer names the four corners of each quad, and the low two bits of the vertex index pick the corner. Every record is uploaded four times, once a corner, as ordinary vertex input; a draw's vertex offset (Vulkan) or the offsets of the attributes (OpenGL) pick a command's first record. One instance per quad cost an Adreno 690 6 to 16% more GPU time for the same pixels; see [what was tried](performance-experiments.md#records-drawn-without-instancing).
- **Metal and Direct3D 12 draw them as instances.** One four vertex strip per record, with the corner from the vertex index. Direct3D 12 reads a record as per instance vertex input and picks a command's first record with the draw's start instance. Metal reads record `instance_id` from a buffer, and a draw's base instance picks the first. On Apple's GPU the two ways measured the same.
- **The software renderer reads each record from its own numbers**, through the same rasterizer its quads use, so the pixels are the same with nothing written out.
- **The documentation site's WebGL 2 renderer** (`web/site/js/gl.js`) uses the OpenGL renderer's fragment shader word for word. It uploads the records as a texture of 32 bit words, straight from the module's memory with no copy in JavaScript, and draws one four vertex strip per record as an instance that reads record `first + gl_InstanceID` with `texelFetch`.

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
void main() {
    int mode = int(v_params.y + 0.5);
    vec4 c = v_color;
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
