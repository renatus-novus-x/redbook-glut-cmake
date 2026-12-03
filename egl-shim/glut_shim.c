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

/* Suppress "defined but not used" for callbacks we only store. */
static void rb_keep_refs(void)
{
    (void)rb_keyboard_cb; (void)rb_special_cb;
    (void)rb_mouse_cb;    (void)rb_idle_cb;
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
