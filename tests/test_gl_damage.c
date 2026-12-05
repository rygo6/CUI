#include <cui/cui_render.h>
#include <EGL/egl.h>
#include <GLES2/gl2.h>
#include <stdio.h>
#include <string.h>

static int allocations, failures;

#define CHECK(expr) do { if (!(expr)) { fprintf(stderr, "line %d: %s\n", __LINE__, #expr); failures++; } } while (0)

static void storage(GLenum target, GLenum format, GLsizei w, GLsizei h) {
    allocations++;
    glRenderbufferStorage(target, format, w, h);
}

static void image(GLenum target, GLint level, GLint format, GLsizei w, GLsizei h, GLint border, GLenum channels, GLenum type, const void *data) {
    if (!data) allocations++;
    glTexImage2D(target, level, format, w, h, border, channels, type, data);
}

static void *load(const char *name) {
    if (!strcmp(name, "glTexImage2D")) return (void *)image;
    if (!strcmp(name, "glRenderbufferStorage")) return (void *)storage;
    return (void *)eglGetProcAddress(name);
}

static void resize_window(int count, int age) {
    cui_gl_renderer *r = cui_gl_create(load);
    CHECK(r);
    if (!r) return;
    cui_draw_data window = { .height_px = 64, .clear_color = { 0, 0, 0, 255 } };
    cui_draw_data overlay = { .width_px = 20, .height_px = 10 };
    cui_render_list lists[] = { { &window, cui_damage_create(), 0, 0, 0 }, { &overlay, cui_damage_create(), 7, 8, 1 } };
    GLuint color;
    glGenRenderbuffers(1, &color);
    glBindRenderbuffer(GL_RENDERBUFFER, color);
    allocations = 0;
    for (int i = 0; i < 8; i++) {
        window.width_px = 80 + i;
        window.clear_color.r = (uint8_t)(20 + i);
        cui_gl_buffer_age(r, age);
        CHECK(cui_gl_render_lists(r, lists, count, false));
        if (i >= 2) CHECK(cui_damage_direct(lists[0].damage));
        CHECK(allocations == (age >= 0 ? 0 : 1));
    }
    CHECK(!cui_gl_render_lists(r, lists, count, false));
    CHECK(allocations == (age >= 0 ? 0 : 1));
    glClearColor(0, 0, 0, 1);
    glClear(GL_COLOR_BUFFER_BIT);
    CHECK(cui_gl_render_lists(r, lists, count, true));
    CHECK(allocations == (age >= 0 ? 0 : 2));
    CHECK(!cui_gl_render_lists(r, lists, count, false));
    CHECK(cui_gl_render_lists(r, lists, count, true));
    CHECK(allocations == (age >= 0 ? 0 : 2));
    unsigned char pixel[4] = { 0 };
    glReadPixels(85, 10, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, pixel);
    CHECK(pixel[0] == window.clear_color.r);
    GLint bound = 0;
    glGetIntegerv(GL_RENDERBUFFER_BINDING, &bound);
    CHECK((GLuint)bound == color);
    glDeleteRenderbuffers(1, &color);
    CHECK(glGetError() == GL_NO_ERROR);
    cui_damage_destroy(lists[0].damage);
    cui_damage_destroy(lists[1].damage);
    cui_gl_destroy(r);
}

int main(void) {
    EGLDisplay display = eglGetDisplay(EGL_DEFAULT_DISPLAY);
    if (!eglInitialize(display, NULL, NULL)) return 77;
    const EGLint config_attrs[] = { EGL_SURFACE_TYPE, EGL_PBUFFER_BIT, EGL_RENDERABLE_TYPE, EGL_OPENGL_ES2_BIT,
                                    EGL_RED_SIZE, 8, EGL_GREEN_SIZE, 8, EGL_BLUE_SIZE, 8, EGL_ALPHA_SIZE, 8, EGL_NONE };
    const EGLint size[] = { EGL_WIDTH, 96, EGL_HEIGHT, 64, EGL_NONE };
    const EGLint version[] = { EGL_CONTEXT_CLIENT_VERSION, 3, EGL_NONE };
    EGLConfig config;
    EGLint n = 0;
    int result = 77;
    if (eglChooseConfig(display, config_attrs, &config, 1, &n) && n) {
        EGLContext ctx = eglCreateContext(display, config, EGL_NO_CONTEXT, version);
        EGLSurface surface = eglCreatePbufferSurface(display, config, size);
        if (ctx && surface && eglMakeCurrent(display, surface, surface, ctx)) {
            for (int count = 1; count <= 2; count++)
                for (int age = -1; age <= 1; age++) resize_window(count, age);
            result = failures ? 1 : 0;
            eglMakeCurrent(display, EGL_NO_SURFACE, EGL_NO_SURFACE, EGL_NO_CONTEXT);
        }
        if (surface) eglDestroySurface(display, surface);
        if (ctx) eglDestroyContext(display, ctx);
    }
    eglTerminate(display);
    return result;
}
