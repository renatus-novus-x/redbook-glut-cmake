/*
 * glut_shim.c - minimal GLUT replacement that renders ONE frame offscreen
 * through EGL and writes it to a PPM file. See docs/egl-shim.md.
 *
 * Why: on NetBSD/x68k the X server has no GLX, so no GLUT implementation
 * can open a window there. EGL with the surfaceless platform and a pbuffer
 * surface works, however, so this shim lets windowless Red Book samples
 * draw into a pbuffer and exports the result as an image instead.
 *
 * Behaviour:
 *   - glutCreateWindow() sets up EGL (platform display, config, OpenGL
 *     context, pbuffer of the glutInitWindowSize() size).
 *   - glutMainLoop() runs reshape (if registered) and display exactly
 *     once, reads the front buffer back with glReadPixels, writes a
 *     binary PPM (P6) and returns. Input/idle callbacks are accepted and
 *     never invoked; glutPostRedisplay() is a no-op; glutSwapBuffers()
 *     swaps only when GLUT_DOUBLE was requested.
 *
 * Output file: environment variable RB_SHIM_OUT, else "<title>.ppm"
 * (directory components of the title are stripped, so passing argv[0]
 * as the title is safe).
 *
 * Portability rules (the same binary is later built on NetBSD):
 *   - C99 only, no glibc extensions, no Linux-only headers.
 *   - EGL 1.4 core API only, plus eglGetProcAddress() lookups for
 *     eglGetPlatformDisplay / eglGetPlatformDisplayEXT so that EGL 1.4
 *     implementations (such as the Mesa 21.3.7 in NetBSD's base system)
 *     work unchanged.
 *   - Link with -lEGL -lGL -lGLU (the solid sphere/cone helpers use
 *     GLU quadrics; NetBSD's base system ships libGLU under /usr/X11R7).
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

#include <GL/glut.h> /* this shim's header (include path puts it first) */

#include <EGL/egl.h>

/* EGL_PLATFORM_SURFACELESS_MESA, from <EGL/eglext.h>. Defined locally so
 * this file does not depend on eglext.h being present. */
#ifndef RB_EGL_PLATFORM_SURFACELESS_MESA
#define RB_EGL_PLATFORM_SURFACELESS_MESA 0x31DD
#endif

typedef EGLDisplay (*RBGetPlatformDisplayProc)(EGLenum platform,
                                               void *native_display,
                                               const EGLint *attrib_list);

/* ------------------------------------------------------------------ state */

static unsigned int rb_display_mode = GLUT_SINGLE | GLUT_RGB;
static int rb_win_width  = 300; /* GLUT's usual default */
static int rb_win_height = 300;
static char rb_title[256] = "redbook";

static void (*rb_display_cb)(void) = NULL;
static void (*rb_reshape_cb)(int, int) = NULL;
static void (*rb_keyboard_cb)(unsigned char, int, int) = NULL;
static void (*rb_special_cb)(int, int, int) = NULL;
static void (*rb_mouse_cb)(int, int, int, int) = NULL;
static void (*rb_idle_cb)(void) = NULL;
static void (*rb_visibility_cb)(int) = NULL;
static void (*rb_timer_cb)(int) = NULL;
static int rb_timer_value = 0;
static int rb_current_menu = 0;

static EGLDisplay rb_dpy = EGL_NO_DISPLAY;
static EGLConfig  rb_config = NULL;
static EGLContext rb_ctx = EGL_NO_CONTEXT;
static EGLSurface rb_surf = EGL_NO_SURFACE;
static int rb_context_ready = 0;

static void rb_warn_ignored(const char *what)
{
    fprintf(stderr, "glut-shim: ignoring unsupported display-mode request: %s\n",
            what);
}

/* ------------------------------------------------------- EGL initialisation */

static EGLDisplay rb_get_display(void)
{
    /* Preferred: surfaceless platform display (no window system at all).
     * eglGetPlatformDisplay is EGL 1.5; the EXT variant is exposed by
     * Mesa (including the Mesa in NetBSD's base system) through
     * eglGetProcAddress, so look both up dynamically. */
    static const char *names[2] = { "eglGetPlatformDisplay",
                                    "eglGetPlatformDisplayEXT" };
    int i;
    for (i = 0; i < 2; i++) {
        RBGetPlatformDisplayProc fn =
            (RBGetPlatformDisplayProc)eglGetProcAddress(names[i]);
        if (fn != NULL) {
            EGLDisplay dpy = fn((EGLenum)RB_EGL_PLATFORM_SURFACELESS_MESA,
                                NULL, NULL);
            if (dpy != EGL_NO_DISPLAY)
                return dpy;
        }
    }
    /* Fallback: default display. On Mesa this honours the EGL_PLATFORM
     * environment variable (e.g. EGL_PLATFORM=surfaceless). */
    return eglGetDisplay(EGL_DEFAULT_DISPLAY);
}

/* Build the strict EGL config attribute list for the requested
 * display mode. This is both the first choice tried by rb_egl_setup()
 * and the list the GLUT_DISPLAY_MODE_POSSIBLE probe tests. */
static void rb_mode_attribs(EGLint *attribs, int *count)
{
    int n = 0;
    attribs[n++] = EGL_SURFACE_TYPE;    attribs[n++] = EGL_PBUFFER_BIT;
    attribs[n++] = EGL_RENDERABLE_TYPE; attribs[n++] = EGL_OPENGL_BIT;
    attribs[n++] = EGL_RED_SIZE;        attribs[n++] = 8;
    attribs[n++] = EGL_GREEN_SIZE;      attribs[n++] = 8;
    attribs[n++] = EGL_BLUE_SIZE;       attribs[n++] = 8;
    if (rb_display_mode & GLUT_ALPHA) {
        attribs[n++] = EGL_ALPHA_SIZE;  attribs[n++] = 8;
    }
    if (rb_display_mode & GLUT_DEPTH) {
        attribs[n++] = EGL_DEPTH_SIZE;  attribs[n++] = 24;
    }
    if (rb_display_mode & GLUT_STENCIL) {
        attribs[n++] = EGL_STENCIL_SIZE; attribs[n++] = 8;
    }
    attribs[n++] = EGL_NONE;
    *count = n;
}

static int rb_egl_setup(void)
{
    EGLint major = 0, minor = 0;
    EGLint num_config = 0;
    EGLint attribs[32];
    int n = 0;

    rb_dpy = rb_get_display();
    if (rb_dpy == EGL_NO_DISPLAY) {
        fprintf(stderr, "glut-shim: no EGL display available\n");
        return 0;
    }
    if (!eglInitialize(rb_dpy, &major, &minor)) {
        fprintf(stderr, "glut-shim: eglInitialize failed (0x%x)\n",
                (unsigned)eglGetError());
        return 0;
    }
    fprintf(stderr, "glut-shim: EGL %d.%d, vendor: %s\n",
            (int)major, (int)minor, eglQueryString(rb_dpy, EGL_VENDOR));

    if (rb_display_mode & GLUT_INDEX)
        rb_warn_ignored("GLUT_INDEX (color-index rendering)");
    if (rb_display_mode & GLUT_ACCUM)
        rb_warn_ignored("GLUT_ACCUM (EGL/Mesa exposes no accumulation buffer)");
    if (rb_display_mode & GLUT_MULTISAMPLE)
        rb_warn_ignored("GLUT_MULTISAMPLE");
    if (rb_display_mode & GLUT_STEREO)
        rb_warn_ignored("GLUT_STEREO");

    rb_mode_attribs(attribs, &n);

    if (!eglChooseConfig(rb_dpy, attribs, &rb_config, 1, &num_config) ||
        num_config < 1) {
        /* Relax: drop depth/stencil/alpha requirements and retry once. */
        EGLint relaxed[16];
        int m = 0;
        fprintf(stderr,
                "glut-shim: no exact EGL config; retrying with RGB only\n");
        relaxed[m++] = EGL_SURFACE_TYPE;    relaxed[m++] = EGL_PBUFFER_BIT;
        relaxed[m++] = EGL_RENDERABLE_TYPE; relaxed[m++] = EGL_OPENGL_BIT;
        relaxed[m++] = EGL_RED_SIZE;        relaxed[m++] = 1;
        relaxed[m++] = EGL_GREEN_SIZE;      relaxed[m++] = 1;
        relaxed[m++] = EGL_BLUE_SIZE;       relaxed[m++] = 1;
        relaxed[m++] = EGL_NONE;
        if (!eglChooseConfig(rb_dpy, relaxed, &rb_config, 1, &num_config) ||
            num_config < 1) {
            fprintf(stderr, "glut-shim: eglChooseConfig failed (0x%x)\n",
                    (unsigned)eglGetError());
            return 0;
        }
    }

    if (!eglBindAPI(EGL_OPENGL_API)) {
        fprintf(stderr, "glut-shim: eglBindAPI(EGL_OPENGL_API) failed\n");
        return 0;
    }
    rb_ctx = eglCreateContext(rb_dpy, rb_config, EGL_NO_CONTEXT, NULL);
    if (rb_ctx == EGL_NO_CONTEXT) {
        fprintf(stderr, "glut-shim: eglCreateContext failed (0x%x)\n",
                (unsigned)eglGetError());
        return 0;
    }

    {
        EGLint surf_attribs[5];
        surf_attribs[0] = EGL_WIDTH;  surf_attribs[1] = rb_win_width;
        surf_attribs[2] = EGL_HEIGHT; surf_attribs[3] = rb_win_height;
        surf_attribs[4] = EGL_NONE;
        rb_surf = eglCreatePbufferSurface(rb_dpy, rb_config, surf_attribs);
    }
    if (rb_surf == EGL_NO_SURFACE) {
        fprintf(stderr, "glut-shim: eglCreatePbufferSurface failed (0x%x)\n",
                (unsigned)eglGetError());
        return 0;
    }
    if (!eglMakeCurrent(rb_dpy, rb_surf, rb_surf, rb_ctx)) {
        fprintf(stderr, "glut-shim: eglMakeCurrent failed (0x%x)\n",
                (unsigned)eglGetError());
        return 0;
    }
    fprintf(stderr, "glut-shim: renderer: %s\n",
            (const char *)glGetString(GL_RENDERER));
    rb_context_ready = 1;
    return 1;
}

/* Probe for glutGet(GLUT_DISPLAY_MODE_POSSIBLE): does an EGL config
 * exist for the strict attribute list of the currently requested
 * display mode? This initialises the EGL display (but creates no
 * context or surface); rb_egl_setup() later reuses the same display.
 * The answer is the real eglChooseConfig() result, not a guess. */
static int rb_display_mode_possible(void)
{
    EGLDisplay dpy;
    EGLint attribs[32];
    EGLint num_config = 0;
    int n = 0;

    dpy = rb_get_display();
    if (dpy == EGL_NO_DISPLAY)
        return 0;
    if (!eglInitialize(dpy, NULL, NULL))
        return 0;
    rb_mode_attribs(attribs, &n);
    if (!eglChooseConfig(dpy, attribs, NULL, 0, &num_config))
        return 0;
    return num_config > 0;
}

/* ------------------------------------------------------------ PPM output */

static const char *rb_output_path(void)
{
    static char path[512];
    const char *env = getenv("RB_SHIM_OUT");
    const char *base;
    if (env != NULL && env[0] != '\0')
        return env;
    base = strrchr(rb_title, '/');
    base = (base != NULL) ? base + 1 : rb_title;
    if (base[0] == '\0')
        base = "redbook";
    snprintf(path, sizeof(path), "%s.ppm", base);
    return path;
}

static int rb_write_ppm(void)
{
    const char *path = rb_output_path();
    unsigned char *pixels;
    FILE *fp;
    int y;

    pixels = (unsigned char *)malloc((size_t)rb_win_width * rb_win_height * 3);
    if (pixels == NULL) {
        fprintf(stderr, "glut-shim: out of memory reading pixels\n");
        return 0;
    }
    glFinish();
    /* Drain any error the sample itself left pending (e.g. glAccum()
     * without an accumulation buffer raises GL_INVALID_OPERATION on
     * every call in the accanti / accpersp samples). Such errors are
     * the sample's business, not a readback failure. */
    while (glGetError() != GL_NO_ERROR)
        ;
    glReadBuffer(GL_FRONT);
    glPixelStorei(GL_PACK_ALIGNMENT, 1);
    glReadPixels(0, 0, rb_win_width, rb_win_height,
                 GL_RGB, GL_UNSIGNED_BYTE, pixels);
    if (glGetError() != GL_NO_ERROR) {
        fprintf(stderr, "glut-shim: glReadPixels failed\n");
        free(pixels);
        return 0;
    }
    fp = fopen(path, "wb");
    if (fp == NULL) {
        fprintf(stderr, "glut-shim: cannot open %s for writing\n", path);
        free(pixels);
        return 0;
    }
    fprintf(fp, "P6\n%d %d\n255\n", rb_win_width, rb_win_height);
    /* GL's origin is bottom-left; PPM is top-left: flip vertically. */
    for (y = rb_win_height - 1; y >= 0; y--)
        fwrite(pixels + (size_t)y * rb_win_width * 3, 1,
               (size_t)rb_win_width * 3, fp);
    fclose(fp);
    free(pixels);
    fprintf(stderr, "glut-shim: wrote %s (%dx%d)\n",
            path, rb_win_width, rb_win_height);
    return 1;
}

/* ------------------------------------------------------------- GLUT entry */

void glutInit(int *argcp, char **argv)
{
    (void)argcp; /* command-line parsing is not emulated */
    (void)argv;
}

void glutInitDisplayMode(unsigned int mode)
{
    rb_display_mode = mode;
}

void glutInitDisplayString(const char *string)
{
    unsigned int mode = 0;

    if (string == NULL) {
        rb_display_mode = GLUT_SINGLE | GLUT_RGB;
        return;
    }
    /* One whitespace-separated capability word at a time. A word may
     * carry a comparison and a value ("stencil>=2", "samples=4"):
     * the capability is honoured, the criterion is cut away (the
     * shim's config request is already "at least this much" for the
     * sizes it asks for). Unknown words are ignored. */
    while (*string != '\0') {
        char token[32];
        size_t len = 0;
        char *cut;
        while (*string == ' ' || *string == '\t')
            string++;
        if (*string == '\0')
            break;
        while (*string != '\0' && *string != ' ' && *string != '\t') {
            if (len < sizeof(token) - 1)
                token[len++] = *string;
            string++;
        }
        token[len] = '\0';
        cut = strpbrk(token, "<>=~");
        if (cut != NULL)
            *cut = '\0';
        if (strcmp(token, "rgb") == 0 || strcmp(token, "rgba") == 0)
            mode &= ~(unsigned int)GLUT_INDEX;
        else if (strcmp(token, "index") == 0)
            mode |= GLUT_INDEX;
        else if (strcmp(token, "single") == 0)
            mode &= ~(unsigned int)GLUT_DOUBLE;
        else if (strcmp(token, "double") == 0)
            mode |= GLUT_DOUBLE;
        else if (strcmp(token, "alpha") == 0)
            mode |= GLUT_ALPHA;
        else if (strcmp(token, "depth") == 0)
            mode |= GLUT_DEPTH;
        else if (strcmp(token, "stencil") == 0)
            mode |= GLUT_STENCIL;
        else if (strcmp(token, "accum") == 0)
            mode |= GLUT_ACCUM;
        else if (strcmp(token, "samples") == 0)
            mode |= GLUT_MULTISAMPLE;
        else if (strcmp(token, "stereo") == 0)
            mode |= GLUT_STEREO;
        else if (strcmp(token, "luminance") == 0)
            mode |= GLUT_LUMINANCE;
    }
    rb_display_mode = mode;
}

void glutInitWindowSize(int width, int height)
{
    if (width > 0)  rb_win_width = width;
    if (height > 0) rb_win_height = height;
}

void glutInitWindowPosition(int x, int y)
{
    (void)x; (void)y; /* no window to position */
}

int glutCreateWindow(const char *title)
{
    if (title != NULL) {
        strncpy(rb_title, title, sizeof(rb_title) - 1);
        rb_title[sizeof(rb_title) - 1] = '\0';
    }
    if (!rb_egl_setup()) {
        fprintf(stderr, "glut-shim: EGL setup failed; aborting\n");
        exit(1);
    }
    return 1;
}

void glutDisplayFunc(void (*func)(void))            { rb_display_cb = func; }
void glutReshapeFunc(void (*func)(int, int))        { rb_reshape_cb = func; }
void glutKeyboardFunc(void (*func)(unsigned char, int, int))
{
    rb_keyboard_cb = func;
}
void glutSpecialFunc(void (*func)(int, int, int))   { rb_special_cb = func; }
void glutMouseFunc(void (*func)(int, int, int, int)) { rb_mouse_cb = func; }
void glutMotionFunc(void (*func)(int, int))         { (void)func; }
void glutPassiveMotionFunc(void (*func)(int, int))  { (void)func; }
void glutIdleFunc(void (*func)(void))               { rb_idle_cb = func; }
void glutVisibilityFunc(void (*func)(int))           { rb_visibility_cb = func; }
void glutTimerFunc(unsigned int millis, void (*func)(int), int value)
{
    /* Stored and never invoked, like the idle callback: the shim
     * renders its single frame immediately, so no timer ever fires. */
    (void)millis;
    rb_timer_cb = func;
    rb_timer_value = value;
}

void glutPostRedisplay(void)
{
    /* One-shot rendering: a redisplay request has no effect. */
}

void glutSwapBuffers(void)
{
    if (!rb_context_ready)
        return;
    if (rb_display_mode & GLUT_DOUBLE)
        eglSwapBuffers(rb_dpy, rb_surf);
    else
        glFlush();
}

void glutMainLoop(void)
{
    if (!rb_context_ready) {
        fprintf(stderr, "glut-shim: glutMainLoop before glutCreateWindow\n");
        exit(1);
    }
    if (rb_reshape_cb != NULL)
        rb_reshape_cb(rb_win_width, rb_win_height);
    if (rb_display_cb != NULL)
        rb_display_cb();
    if (!rb_write_ppm())
        exit(1);
    /* Real GLUT never returns; the shim returns so main() can exit 0. */
}

int glutGet(GLenum query)
{
    switch (query) {
    case GLUT_WINDOW_WIDTH:  return rb_win_width;
    case GLUT_WINDOW_HEIGHT: return rb_win_height;
    case GLUT_WINDOW_X:      return 0;
    case GLUT_WINDOW_Y:      return 0;
    case GLUT_WINDOW_COLORMAP_SIZE: return 0; /* RGB rendering: no colormap */
    case GLUT_DISPLAY_MODE_POSSIBLE: return rb_display_mode_possible();
    default:                 return 0;
    }
}

void glutSetWindowTitle(const char *title)
{
    if (title != NULL) {
        strncpy(rb_title, title, sizeof(rb_title) - 1);
        rb_title[sizeof(rb_title) - 1] = '\0';
    }
}

void glutSetColor(int index, GLfloat red, GLfloat green, GLfloat blue)
{
    /* Colour-index mode is not supported (see rb_egl_setup): the palette
     * has no effect on RGB rendering. */
    (void)index; (void)red; (void)green; (void)blue;
}

int glutCreateMenu(void (*func)(int)) { (void)func; return 0; }
void glutAddMenuEntry(const char *label, int value)
{
    (void)label; (void)value;
}
void glutAttachMenu(int button) { (void)button; }
int glutAddSubMenu(const char *label, int menu)
{
    (void)label; (void)menu; return 0;
}
void glutSetMenu(int menu) { rb_current_menu = menu; }
int glutGetMenu(void) { return rb_current_menu; }
void glutChangeToMenuEntry(int entry, const char *label, int value)
{
    (void)entry; (void)label; (void)value;
}
void glutChangeToSubMenu(int entry, const char *label, int menu)
{
    (void)entry; (void)label; (void)menu;
}
void glutRemoveMenuItem(int entry) { (void)entry; }
void glutDetachMenu(int button) { (void)button; }

void glutSetCursor(int cursor)
{
    (void)cursor; /* no window, hence no cursor to shape */
}

int glutExtensionSupported(const char *extension)
{
    const char *exts;
    const char *p;
    size_t len;

    if (extension == NULL || extension[0] == '\0')
        return 0;
    if (!rb_context_ready)
        return 0; /* no context yet: nothing can be claimed */
    exts = (const char *)glGetString(GL_EXTENSIONS);
    if (exts == NULL)
        return 0;
    /* Whole-word search over the space-separated extension list,
     * the same matching real GLUT performs: a hit must be bounded
     * by spaces (or the ends of the string) on both sides. */
    len = strlen(extension);
    p = exts;
    while ((p = strstr(p, extension)) != NULL) {
        if ((p == exts || p[-1] == ' ') &&
            (p[len] == ' ' || p[len] == '\0'))
            return 1;
        p += len;
    }
    return 0;
}

int glutLayerGet(GLenum query)
{
    switch (query) {
    case GLUT_LAYER_IN_USE:     return GLUT_NORMAL;
    case GLUT_HAS_OVERLAY:      return 0;
    case GLUT_OVERLAY_POSSIBLE: return 0;
    case GLUT_TRANSPARENT_INDEX: return -1; /* no overlay in use */
    case GLUT_NORMAL_DAMAGED:   return 1; /* the one frame is drawn in full */
    case GLUT_OVERLAY_DAMAGED:  return 0;
    default:                    return 0;
    }
}

/* ------------------------------------------- EXT alias entry points
 * Definitions for the EXT-named GL entry points declared in the shim
 * header. Each forwards to the core entry point of the same signature
 * (the histogram pair forwards indirectly — see its comment below):
 * the EXT names below are the ones the SGI Advanced samples use that
 * the NetBSD 11.1 base libGL does not export (it exports the core
 * names only — checked against the libGL.so.3.0 symbol table, and
 * first hit in the field by adv_haloed / glPolygonOffsetEXT). On
 * libGL builds that do export the EXT names these definitions simply
 * interpose, with identical behaviour. */
void glPolygonOffsetEXT(GLfloat factor, GLfloat units)
{
    glPolygonOffset(factor, units);
}

void glCopyTexImage2DEXT(GLenum target, GLint level,
                         GLenum internalformat, GLint x, GLint y,
                         GLsizei width, GLsizei height, GLint border)
{
    glCopyTexImage2D(target, level, internalformat, x, y,
                     width, height, border);
}

void glCopyTexSubImage2DEXT(GLenum target, GLint level,
                            GLint xoffset, GLint yoffset,
                            GLint x, GLint y,
                            GLsizei width, GLsizei height)
{
    glCopyTexSubImage2D(target, level, xoffset, yoffset, x, y,
                        width, height);
}

void glTexSubImage2DEXT(GLenum target, GLint level,
                        GLint xoffset, GLint yoffset,
                        GLsizei width, GLsizei height,
                        GLenum format, GLenum type,
                        const GLvoid *pixels)
{
    glTexSubImage2D(target, level, xoffset, yoffset, width, height,
                    format, type, pixels);
}

/* The histogram pair is forwarded indirectly, through
 * eglGetProcAddress(): the core glHistogram / glGetHistogram are
 * imaging-subset entry points that some link setups do not export
 * (the GLVND libOpenGL this repository's root project links against
 * has neither), so a direct reference from this file would make
 * every program that links the shim fail to link there, whether or
 * not it uses histograms. The lookup happens on first use; if the
 * core entry point cannot be found the call is a no-op. That case
 * is not expected to be reached in practice: the one sample that
 * uses these entry points (occlude) checks
 * glutExtensionSupported("GL_EXT_histogram") first and exits before
 * calling them on implementations that lack the extension. */
typedef void (*RBHistogramProc)(GLenum target, GLsizei width,
                                GLenum internalformat, GLboolean sink);
typedef void (*RBGetHistogramProc)(GLenum target, GLboolean reset,
                                   GLenum format, GLenum type,
                                   GLvoid *values);

void glHistogramEXT(GLenum target, GLsizei width,
                    GLenum internalformat, GLboolean sink)
{
    static RBHistogramProc proc = NULL;
    static int tried = 0;
    if (!tried) {
        tried = 1;
        proc = (RBHistogramProc)eglGetProcAddress("glHistogram");
    }
    if (proc != NULL)
        proc(target, width, internalformat, sink);
}

void glGetHistogramEXT(GLenum target, GLboolean reset,
                       GLenum format, GLenum type, GLvoid *values)
{
    static RBGetHistogramProc proc = NULL;
    static int tried = 0;
    if (!tried) {
        tried = 1;
        proc = (RBGetHistogramProc)eglGetProcAddress("glGetHistogram");
    }
    if (proc != NULL)
        proc(target, reset, format, type, values);
}

/* Suppress "defined but not used" for callbacks we only store. */
static void rb_keep_refs(void)
{
    (void)rb_keyboard_cb; (void)rb_special_cb;
    (void)rb_mouse_cb;    (void)rb_idle_cb;
    (void)rb_visibility_cb;
    (void)rb_timer_cb;    (void)rb_timer_value;
    (void)rb_keep_refs;
}

/* --------------------------------------------------------- geometry helpers */

/* Same geometry as classic GLUT's glutWireCube: 6 faces, each a line loop. */
void glutWireCube(GLdouble size)
{
    static const GLfloat v[8][3] = {
        {-0.5f, -0.5f, -0.5f}, { 0.5f, -0.5f, -0.5f},
        { 0.5f,  0.5f, -0.5f}, {-0.5f,  0.5f, -0.5f},
        {-0.5f, -0.5f,  0.5f}, { 0.5f, -0.5f,  0.5f},
        { 0.5f,  0.5f,  0.5f}, {-0.5f,  0.5f,  0.5f}
    };
    static const int faces[6][4] = {
        {0, 1, 2, 3}, {4, 7, 6, 5}, {0, 4, 5, 1},
        {1, 5, 6, 2}, {2, 6, 7, 3}, {3, 7, 4, 0}
    };
    int f, i;
    glPushMatrix();
    glScaled(size, size, size);
    for (f = 0; f < 6; f++) {
        glBegin(GL_LINE_LOOP);
        for (i = 0; i < 4; i++)
            glVertex3fv(v[faces[f][i]]);
        glEnd();
    }
    glPopMatrix();
}

/* Wire sphere drawn the way GLU's GLU_LINE quadric style looks: one line
 * loop per latitude (stack) and one line strip per longitude (slice).
 * Like gluSphere, the polar axis is +Z, so a sphere viewed from the front
 * shows concentric latitude rings and radial longitude lines.
 * Implemented directly on GL so the shim needs no GLU quadric state. */
void glutWireSphere(GLdouble radius, GLint slices, GLint stacks)
{
    const double pi = 3.14159265358979323846;
    GLint i, j;

    if (slices < 2) slices = 2;
    if (stacks < 2) stacks = 2;

    /* Latitudes (skip the poles, where the circle degenerates). */
    for (j = 1; j < stacks; j++) {
        double phi = -pi / 2.0 + pi * (double)j / (double)stacks;
        double z = radius * sin(phi);
        double r = radius * cos(phi);
        glBegin(GL_LINE_LOOP);
        for (i = 0; i < slices; i++) {
            double theta = 2.0 * pi * (double)i / (double)slices;
            glVertex3d(r * cos(theta), r * sin(theta), z);
        }
        glEnd();
    }
    /* Longitudes, pole to pole. */
    for (i = 0; i < slices; i++) {
        double theta = 2.0 * pi * (double)i / (double)slices;
        double ct = cos(theta), st = sin(theta);
        glBegin(GL_LINE_STRIP);
        for (j = 0; j <= stacks; j++) {
            double phi = -pi / 2.0 + pi * (double)j / (double)stacks;
            glVertex3d(radius * cos(phi) * ct,
                       radius * cos(phi) * st,
                       radius * sin(phi));
        }
        glEnd();
    }
}

/* --------------------------------------------------------- solid helpers */

/* Solid sphere via a GLU quadric with smooth normals — the same picture
 * classic GLUT's glutSolidSphere produces (it is also GLU-based). */
void glutSolidSphere(GLdouble radius, GLint slices, GLint stacks)
{
    GLUquadric *q = gluNewQuadric();
    if (q == NULL)
        return;
    gluQuadricDrawStyle(q, GLU_FILL);
    gluQuadricNormals(q, GLU_SMOOTH);
    gluQuadricTexture(q, GL_FALSE);
    gluSphere(q, radius, slices, stacks);
    gluDeleteQuadric(q);
}

/* Solid cube: same vertex/face tables as glutWireCube above, drawn as
 * quads with per-face outward normals (classic GLUT's solid cube). */
void glutSolidCube(GLdouble size)
{
    static const GLfloat v[8][3] = {
        {-0.5f, -0.5f, -0.5f}, { 0.5f, -0.5f, -0.5f},
        { 0.5f,  0.5f, -0.5f}, {-0.5f,  0.5f, -0.5f},
        {-0.5f, -0.5f,  0.5f}, { 0.5f, -0.5f,  0.5f},
        { 0.5f,  0.5f,  0.5f}, {-0.5f,  0.5f,  0.5f}
    };
    static const GLfloat n[6][3] = {
        { 0.0f,  0.0f, -1.0f}, { 0.0f,  0.0f,  1.0f},
        { 0.0f, -1.0f,  0.0f}, { 1.0f,  0.0f,  0.0f},
        { 0.0f,  1.0f,  0.0f}, {-1.0f,  0.0f,  0.0f}
    };
    static const int faces[6][4] = {
        {0, 3, 2, 1}, {4, 5, 6, 7}, {0, 1, 5, 4},
        {1, 2, 6, 5}, {2, 3, 7, 6}, {3, 0, 4, 7}
    };
    int f, i;
    glPushMatrix();
    glScaled(size, size, size);
    for (f = 0; f < 6; f++) {
        glBegin(GL_QUADS);
        glNormal3fv(n[f]);
        for (i = 0; i < 4; i++)
            glVertex3fv(v[faces[f][i]]);
        glEnd();
    }
    glPopMatrix();
}

/* Cone along +Z, centred on the origin (base at z = -height/2, apex at
 * z = +height/2), as in classic GLUT. GLU cylinders run from z = 0, so
 * translate by -height/2 first. */
void glutWireCone(GLdouble base, GLdouble height, GLint slices, GLint stacks)
{
    GLUquadric *q = gluNewQuadric();
    if (q == NULL)
        return;
    gluQuadricDrawStyle(q, GLU_LINE);
    gluQuadricNormals(q, GLU_NONE);
    glPushMatrix();
    glTranslated(0.0, 0.0, -height / 2.0);
    gluCylinder(q, base, 0.0, height, slices, stacks);
    glPopMatrix();
    gluDeleteQuadric(q);
}

void glutSolidCone(GLdouble base, GLdouble height, GLint slices, GLint stacks)
{
    GLUquadric *q = gluNewQuadric();
    if (q == NULL)
        return;
    gluQuadricDrawStyle(q, GLU_FILL);
    gluQuadricNormals(q, GLU_SMOOTH);
    gluQuadricTexture(q, GL_FALSE);
    glPushMatrix();
    glTranslated(0.0, 0.0, -height / 2.0);
    gluCylinder(q, base, 0.0, height, slices, stacks);
    /* Base cap: a disk at z = 0 (local) facing -Z. */
    glPushMatrix();
    glRotated(180.0, 1.0, 0.0, 0.0);
    gluDisk(q, 0.0, base, slices, 1);
    glPopMatrix();
    glPopMatrix();
    gluDeleteQuadric(q);
}

/* Torus around the Z axis, tessellated directly. innerRadius is the
 * tube radius, outerRadius the centreline radius (freeglut convention).
 * Point on the surface for ring angle u and tube angle v:
 *   ((R + r cos v) cos u, (R + r cos v) sin u, r sin v),
 * with the matching analytic normal (cos v cos u, cos v sin u, sin v). */
static void rb_torus_vertex(GLdouble R, GLdouble r, double u, double v)
{
    double cv = cos(v);
    glNormal3d(cv * cos(u), cv * sin(u), sin(v));
    glVertex3d((R + r * cv) * cos(u), (R + r * cv) * sin(u), r * sin(v));
}

void glutWireTorus(GLdouble innerRadius, GLdouble outerRadius,
                   GLint nsides, GLint rings)
{
    const double pi = 3.14159265358979323846;
    GLint i, j;
    if (nsides < 2) nsides = 2;
    if (rings < 3)  rings = 3;
    /* Tube circles, one per ring step. */
    for (i = 0; i < rings; i++) {
        double u = 2.0 * pi * (double)i / (double)rings;
        glBegin(GL_LINE_LOOP);
        for (j = 0; j < nsides; j++) {
            double v = 2.0 * pi * (double)j / (double)nsides;
            rb_torus_vertex(outerRadius, innerRadius, u, v);
        }
        glEnd();
    }
    /* Centreline circles, one per tube step. */
    for (j = 0; j < nsides; j++) {
        double v = 2.0 * pi * (double)j / (double)nsides;
        glBegin(GL_LINE_LOOP);
        for (i = 0; i < rings; i++) {
            double u = 2.0 * pi * (double)i / (double)rings;
            rb_torus_vertex(outerRadius, innerRadius, u, v);
        }
        glEnd();
    }
}

void glutSolidTorus(GLdouble innerRadius, GLdouble outerRadius,
                    GLint nsides, GLint rings)
{
    const double pi = 3.14159265358979323846;
    GLint i, j;
    if (nsides < 2) nsides = 2;
    if (rings < 3)  rings = 3;
    for (i = 0; i < rings; i++) {
        double u0 = 2.0 * pi * (double)i / (double)rings;
        double u1 = 2.0 * pi * (double)(i + 1) / (double)rings;
        glBegin(GL_QUAD_STRIP);
        for (j = 0; j <= nsides; j++) {
            double v = 2.0 * pi * (double)j / (double)nsides;
            rb_torus_vertex(outerRadius, innerRadius, u0, v);
            rb_torus_vertex(outerRadius, innerRadius, u1, v);
        }
        glEnd();
    }
}

/* ------------------------------------------------------- Platonic solids */

/* Table-driven regular polyhedra. Vertices are given on the unit sphere
 * and scaled by the radius the caller passes through the current matrix
 * (classic GLUT's *Tetrahedron / *Octahedron / *Icosahedron take no size
 * argument: GLUT draws them with a fixed radius of 1, and samples scale
 * with glScalef — so these draw at radius 1).
 *
 * For the solid variants the face normal is computed geometrically and
 * the winding is flipped when it points toward the origin, so the
 * tables below only need the correct *sets* of vertices per face, not
 * a guaranteed orientation. */
static void rb_poly_faces(const GLdouble *verts, const int *faces,
                          int nfaces, int wire)
{
    int f, i;
    for (f = 0; f < nfaces; f++) {
        const int *idx = faces + (size_t)f * 3;
        if (wire) {
            glBegin(GL_LINE_LOOP);
            for (i = 0; i < 3; i++)
                glVertex3dv(verts + (size_t)idx[i] * 3);
            glEnd();
        } else {
            const GLdouble *a = verts + (size_t)idx[0] * 3;
            const GLdouble *b = verts + (size_t)idx[1] * 3;
            const GLdouble *c = verts + (size_t)idx[2] * 3;
            double ux = b[0] - a[0], uy = b[1] - a[1], uz = b[2] - a[2];
            double vx = c[0] - a[0], vy = c[1] - a[1], vz = c[2] - a[2];
            double nx = uy * vz - uz * vy;
            double ny = uz * vx - ux * vz;
            double nz = ux * vy - uy * vx;
            double cx = (a[0] + b[0] + c[0]) / 3.0;
            double cy = (a[1] + b[1] + c[1]) / 3.0;
            double cz = (a[2] + b[2] + c[2]) / 3.0;
            double len = sqrt(nx * nx + ny * ny + nz * nz);
            if (len == 0.0)
                continue;
            if (nx * cx + ny * cy + nz * cz < 0.0) {
                /* Outward is away from the centre: reverse the winding. */
                const int *rev = idx;
                glNormal3d(-nx / len, -ny / len, -nz / len);
                glBegin(GL_TRIANGLES);
                glVertex3dv(verts + (size_t)rev[0] * 3);
                glVertex3dv(verts + (size_t)rev[2] * 3);
                glVertex3dv(verts + (size_t)rev[1] * 3);
                glEnd();
            } else {
                glNormal3d(nx / len, ny / len, nz / len);
                glBegin(GL_TRIANGLES);
                glVertex3dv(a);
                glVertex3dv(b);
                glVertex3dv(c);
                glEnd();
            }
        }
    }
}

static const GLdouble rb_tetra_v[4][3] = {
    { 0.5773502691896258,  0.5773502691896258,  0.5773502691896258},
    { 0.5773502691896258, -0.5773502691896258, -0.5773502691896258},
    {-0.5773502691896258,  0.5773502691896258, -0.5773502691896258},
    {-0.5773502691896258, -0.5773502691896258,  0.5773502691896258}
};
static const int rb_tetra_f[4][3] = {
    {0, 1, 2}, {0, 1, 3}, {0, 2, 3}, {1, 2, 3}
};

void glutWireTetrahedron(void)
{
    rb_poly_faces(&rb_tetra_v[0][0], &rb_tetra_f[0][0], 4, 1);
}
void glutSolidTetrahedron(void)
{
    rb_poly_faces(&rb_tetra_v[0][0], &rb_tetra_f[0][0], 4, 0);
}

static const GLdouble rb_octa_v[6][3] = {
    { 1.0,  0.0,  0.0}, {-1.0,  0.0,  0.0},
    { 0.0,  1.0,  0.0}, { 0.0, -1.0,  0.0},
    { 0.0,  0.0,  1.0}, { 0.0,  0.0, -1.0}
};
static const int rb_octa_f[8][3] = {
    {0, 2, 4}, {2, 1, 4}, {1, 3, 4}, {3, 0, 4},
    {2, 0, 5}, {1, 2, 5}, {3, 1, 5}, {0, 3, 5}
};

void glutWireOctahedron(void)
{
    rb_poly_faces(&rb_octa_v[0][0], &rb_octa_f[0][0], 8, 1);
}
void glutSolidOctahedron(void)
{
    rb_poly_faces(&rb_octa_v[0][0], &rb_octa_f[0][0], 8, 0);
}

/* Icosahedron: the standard vertex/face tables (golden ratio t),
 * vertices normalised onto the unit sphere. */
#define RB_ICOSA_T 1.6180339887498949
#define RB_ICOSA_S 0.5257311121191336  /* 1/sqrt(1+t*t) */
#define RB_ICOSA_C 0.8506508083520400  /* t/sqrt(1+t*t) */
static const GLdouble rb_icosa_v[12][3] = {
    {-RB_ICOSA_S,  RB_ICOSA_C,  0.0},
    { RB_ICOSA_S,  RB_ICOSA_C,  0.0},
    {-RB_ICOSA_S, -RB_ICOSA_C,  0.0},
    { RB_ICOSA_S, -RB_ICOSA_C,  0.0},
    { 0.0, -RB_ICOSA_S,  RB_ICOSA_C},
    { 0.0,  RB_ICOSA_S,  RB_ICOSA_C},
    { 0.0, -RB_ICOSA_S, -RB_ICOSA_C},
    { 0.0,  RB_ICOSA_S, -RB_ICOSA_C},
    { RB_ICOSA_C,  0.0, -RB_ICOSA_S},
    { RB_ICOSA_C,  0.0,  RB_ICOSA_S},
    {-RB_ICOSA_C,  0.0, -RB_ICOSA_S},
    {-RB_ICOSA_C,  0.0,  RB_ICOSA_S}
};
static const int rb_icosa_f[20][3] = {
    {0, 11, 5}, {0, 5, 1}, {0, 1, 7}, {0, 7, 10}, {0, 10, 11},
    {1, 5, 9}, {5, 11, 4}, {11, 10, 2}, {10, 7, 6}, {7, 1, 8},
    {3, 9, 4}, {3, 4, 2}, {3, 2, 6}, {3, 6, 8}, {3, 8, 9},
    {4, 9, 5}, {2, 4, 11}, {6, 2, 10}, {8, 6, 7}, {9, 8, 1}
};

void glutWireIcosahedron(void)
{
    rb_poly_faces(&rb_icosa_v[0][0], &rb_icosa_f[0][0], 20, 1);
}
void glutSolidIcosahedron(void)
{
    rb_poly_faces(&rb_icosa_v[0][0], &rb_icosa_f[0][0], 20, 0);
}
#undef RB_ICOSA_T
#undef RB_ICOSA_S
#undef RB_ICOSA_C

/* ------------------------------------------------------- dodecahedron */

/* Vertex and face tables from freeglut 3.4.0's fg_geometry.c
 * (dodecahedron_v / dodecahedron_vi), used under freeglut's license
 * (see NOTICE.md). The vertices lie on the sphere of radius sqrt(3)
 * and are emitted unscaled: that is the size both classic GLUT and
 * freeglut draw glutSolidDodecahedron() at (unlike the other
 * Platonic solids here, which sit on the unit sphere). Verified
 * against the freeglut build of the decal sample, whose frame the
 * solid fills at this scale. */
static const GLdouble rb_dodec_v[20][3] = {
    { 0.0,            1.61803398875,  0.61803398875},
    {-1.0,            1.0,            1.0},
    {-0.61803398875,   0.0,            1.61803398875},
    { 0.61803398875,   0.0,            1.61803398875},
    { 1.0,            1.0,            1.0},
    { 0.0,            1.61803398875, -0.61803398875},
    { 1.0,            1.0,           -1.0},
    { 0.61803398875,   0.0,           -1.61803398875},
    {-0.61803398875,   0.0,           -1.61803398875},
    {-1.0,            1.0,           -1.0},
    { 0.0,           -1.61803398875,  0.61803398875},
    { 1.0,           -1.0,            1.0},
    {-1.0,           -1.0,            1.0},
    { 0.0,           -1.61803398875, -0.61803398875},
    {-1.0,           -1.0,           -1.0},
    { 1.0,           -1.0,           -1.0},
    { 1.61803398875,  -0.61803398875,  0.0},
    { 1.61803398875,   0.61803398875,  0.0},
    {-1.61803398875,   0.61803398875,  0.0},
    {-1.61803398875,  -0.61803398875,  0.0}
};
static const int rb_dodec_f[12][5] = {
    { 0,  1,  2,  3,  4}, { 5,  6,  7,  8,  9},
    {10, 11,  3,  2, 12}, {13, 14,  8,  7, 15},
    { 3, 11, 16, 17,  4}, { 2,  1, 18, 19, 12},
    { 7,  6, 17, 16, 15}, { 8, 14, 19, 18,  9},
    {17,  6,  5,  0,  4}, {16, 11, 10, 13, 15},
    {18,  1,  0,  5,  9}, {19, 14, 13, 10, 12}
};

static void rb_dodec_vertex(const GLdouble *v)
{
    glVertex3d(v[0], v[1], v[2]);
}

static void rb_dodec_faces(int wire)
{
    int f, i;
    for (f = 0; f < 12; f++) {
        const int *idx = rb_dodec_f[f];
        if (wire) {
            glBegin(GL_LINE_LOOP);
            for (i = 0; i < 5; i++)
                rb_dodec_vertex(rb_dodec_v[idx[i]]);
            glEnd();
        } else {
            const GLdouble *a = rb_dodec_v[idx[0]];
            const GLdouble *b = rb_dodec_v[idx[1]];
            const GLdouble *c = rb_dodec_v[idx[2]];
            double ux = b[0] - a[0], uy = b[1] - a[1], uz = b[2] - a[2];
            double vx = c[0] - a[0], vy = c[1] - a[1], vz = c[2] - a[2];
            double nx = uy * vz - uz * vy;
            double ny = uz * vx - ux * vz;
            double nz = ux * vy - uy * vx;
            double cx = 0.0, cy = 0.0, cz = 0.0;
            double len = sqrt(nx * nx + ny * ny + nz * nz);
            if (len == 0.0)
                continue;
            for (i = 0; i < 5; i++) {
                cx += rb_dodec_v[idx[i]][0];
                cy += rb_dodec_v[idx[i]][1];
                cz += rb_dodec_v[idx[i]][2];
            }
            glNormal3d(nx / len, ny / len, nz / len);
            glBegin(GL_TRIANGLE_FAN);
            if (nx * cx + ny * cy + nz * cz < 0.0) {
                /* Outward is away from the centre: reverse the fan. */
                glNormal3d(-nx / len, -ny / len, -nz / len);
                rb_dodec_vertex(rb_dodec_v[idx[0]]);
                for (i = 4; i >= 1; i--)
                    rb_dodec_vertex(rb_dodec_v[idx[i]]);
            } else {
                for (i = 0; i < 5; i++)
                    rb_dodec_vertex(rb_dodec_v[idx[i]]);
            }
            glEnd();
        }
    }
}

void glutWireDodecahedron(void)
{
    rb_dodec_faces(1);
}
void glutSolidDodecahedron(void)
{
    rb_dodec_faces(0);
}
