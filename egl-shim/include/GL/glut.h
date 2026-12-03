/*
 * glut.h - minimal GLUT compatibility header for the redbook-glut-cmake
 * EGL offscreen shim (see egl-shim/glut_shim.c and docs/egl-shim.md).
 *
 * This header is NOT a full GLUT replacement. It declares only the subset
 * of the GLUT API that the Red Book samples need in order to render one
 * deterministic frame offscreen through EGL (surfaceless platform +
 * pbuffer) and write it out as a PPM image. There is no window, no event
 * loop and no user input: registered input callbacks are stored and never
 * invoked.
 *
 * Place this directory's parent "include" directory at the FRONT of the
 * include path so that a sample's #include <GL/glut.h> picks this header
 * instead of a real GLUT header.
 *
 * Portability: plain C99 declarations only; no platform-specific
 * extensions. The companion implementation uses only EGL 1.4 core calls
 * plus eglGetProcAddress() to look up the platform-display entry points.
 */
#ifndef RB_GLUT_SHIM_H
#define RB_GLUT_SHIM_H

#include <GL/gl.h>
#include <GL/glu.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Display mode bit masks (same values as real GLUT). */
#define GLUT_RGB            0
#define GLUT_RGBA           0
#define GLUT_INDEX          1
#define GLUT_SINGLE         0
#define GLUT_DOUBLE         2
#define GLUT_ACCUM          4
#define GLUT_ALPHA          8
#define GLUT_DEPTH          16
#define GLUT_STENCIL        32
#define GLUT_MULTISAMPLE    128
#define GLUT_STEREO         256
#define GLUT_LUMINANCE      512

/* Mouse buttons and state (declared for source compatibility; the shim
 * never delivers mouse events). */
#define GLUT_LEFT_BUTTON    0
#define GLUT_MIDDLE_BUTTON  1
#define GLUT_RIGHT_BUTTON   2
#define GLUT_DOWN           0
#define GLUT_UP             1
#define GLUT_LEFT           4
#define GLUT_ENTERED        5

/* Visibility states (for glutVisibilityFunc; the shim never delivers
 * visibility events either, but samples compare against these). */
#define GLUT_NOT_VISIBLE    0
#define GLUT_VISIBLE        1

/* Cursor shapes (for glutSetCursor; there is no cursor offscreen, the
 * call is accepted and ignored). Same values as real GLUT. */
#define GLUT_CURSOR_RIGHT_ARROW         0
#define GLUT_CURSOR_LEFT_ARROW          1
#define GLUT_CURSOR_INFO                2
#define GLUT_CURSOR_DESTROY             3
#define GLUT_CURSOR_HELP                4
#define GLUT_CURSOR_CYCLE               5
#define GLUT_CURSOR_SPRAY               6
#define GLUT_CURSOR_WAIT                7
#define GLUT_CURSOR_TEXT                8
#define GLUT_CURSOR_CROSSHAIR           9
#define GLUT_CURSOR_UP_DOWN             10
#define GLUT_CURSOR_LEFT_RIGHT          11
#define GLUT_CURSOR_TOP_SIDE            12
#define GLUT_CURSOR_BOTTOM_SIDE         13
#define GLUT_CURSOR_LEFT_SIDE           14
#define GLUT_CURSOR_RIGHT_SIDE          15
#define GLUT_CURSOR_TOP_LEFT_CORNER     16
#define GLUT_CURSOR_TOP_RIGHT_CORNER    17
#define GLUT_CURSOR_BOTTOM_RIGHT_CORNER 18
#define GLUT_CURSOR_BOTTOM_LEFT_CORNER  19
#define GLUT_CURSOR_INHERIT             100
#define GLUT_CURSOR_NONE                101
#define GLUT_CURSOR_FULL_CROSSHAIR      102

/* Layer identifiers and glutLayerGet() queries. The shim has a single
 * normal plane and no overlay planes; glutLayerGet() reports exactly
 * that (see glut_shim.c). */
#define GLUT_NORMAL             0
#define GLUT_OVERLAY            1
#define GLUT_OVERLAY_POSSIBLE   800
#define GLUT_LAYER_IN_USE       801
#define GLUT_HAS_OVERLAY        802
#define GLUT_TRANSPARENT_INDEX  803
#define GLUT_NORMAL_DAMAGED     804
#define GLUT_OVERLAY_DAMAGED    805

/* Special keys (declared for source compatibility). */
#define GLUT_KEY_F1         1
#define GLUT_KEY_F2         2
#define GLUT_KEY_F3         3
#define GLUT_KEY_F4         4
#define GLUT_KEY_F5         5
#define GLUT_KEY_F6         6
#define GLUT_KEY_F7         7
#define GLUT_KEY_F8         8
#define GLUT_KEY_F9         9
#define GLUT_KEY_F10        10
#define GLUT_KEY_F11        11
#define GLUT_KEY_F12        12
#define GLUT_KEY_LEFT       100
#define GLUT_KEY_UP         101
#define GLUT_KEY_RIGHT      102
#define GLUT_KEY_DOWN       103
#define GLUT_KEY_PAGE_UP    104
#define GLUT_KEY_PAGE_DOWN  105
#define GLUT_KEY_HOME       106
#define GLUT_KEY_END        107
#define GLUT_KEY_INSERT     108

/* glutGet() queries supported by the shim. */
#define GLUT_WINDOW_X               100
#define GLUT_WINDOW_Y               101
#define GLUT_WINDOW_WIDTH           102
#define GLUT_WINDOW_HEIGHT          103
#define GLUT_WINDOW_DEPTH_SIZE      106
#define GLUT_WINDOW_STENCIL_SIZE    107
#define GLUT_WINDOW_COLORMAP_SIZE   119
#define GLUT_ELAPSED_TIME           700
#define GLUT_DISPLAY_MODE_POSSIBLE  400

/* --- Initialisation / window creation ----------------------------------- */
void glutInit(int *argcp, char **argv);
void glutInitDisplayMode(unsigned int mode);
/* Parses a GLUT display-mode string ("stencil>=2 rgb double depth
 * samples") into the same mode bits glutInitDisplayMode() takes.
 * Capability words (rgb, double, depth, stencil, alpha, accum,
 * samples, ...) are honoured; the numeric criteria are not (the shim's
 * config choice is "at least this much" already). */
void glutInitDisplayString(const char *string);
void glutInitWindowSize(int width, int height);
void glutInitWindowPosition(int x, int y);
int  glutCreateWindow(const char *title);

/* --- Callback registration (stored; input callbacks never fire) --------- */
void glutDisplayFunc(void (*func)(void));
void glutReshapeFunc(void (*func)(int width, int height));
void glutKeyboardFunc(void (*func)(unsigned char key, int x, int y));
void glutSpecialFunc(void (*func)(int key, int x, int y));
void glutMouseFunc(void (*func)(int button, int state, int x, int y));
void glutMotionFunc(void (*func)(int x, int y));
void glutPassiveMotionFunc(void (*func)(int x, int y));
void glutIdleFunc(void (*func)(void));
void glutVisibilityFunc(void (*func)(int state));
void glutTimerFunc(unsigned int millis, void (*func)(int value), int value);

/* --- Main loop / redisplay ---------------------------------------------- */
/* Deterministic one-shot "loop": calls the reshape callback once (if
 * registered), then the display callback once, reads the rendered pixels
 * back with glReadPixels and writes them to a PPM (P6) file, then returns.
 * Output path: $RB_SHIM_OUT, or "<window title>.ppm" by default. */
void glutMainLoop(void);
void glutPostRedisplay(void);
void glutSwapBuffers(void);

/* --- Miscellaneous ------------------------------------------------------- */
int  glutGet(GLenum query);
void glutSetWindowTitle(const char *title);
void glutSetCursor(int cursor); /* accepted and ignored: no cursor */
/* Colour-index palette entry: accepted and ignored (the shim always
 * renders RGB; EGL/Mesa offers no colour-index config). Declared so the
 * colour-index samples (aaindex, fogindex) still link. */
void glutSetColor(int index, GLfloat red, GLfloat green, GLfloat blue);
/* Extension query, answered honestly from the current context's
 * glGetString(GL_EXTENSIONS) with the same whole-word matching real
 * GLUT uses. Returns 0 before a window (context) exists. */
int  glutExtensionSupported(const char *extension);
/* Layer query. The shim has a normal plane only: GLUT_LAYER_IN_USE
 * reports GLUT_NORMAL, GLUT_HAS_OVERLAY and GLUT_OVERLAY_POSSIBLE
 * report 0, GLUT_TRANSPARENT_INDEX reports -1, GLUT_NORMAL_DAMAGED
 * reports 1 (the single rendered frame is always drawn in full) and
 * GLUT_OVERLAY_DAMAGED reports 0. There is deliberately no overlay
 * support (no glutEstablishOverlay / glutUseLayer): samples whose
 * whole picture lives in an overlay plane cannot be rendered by the
 * shim and are not made to link. */
int  glutLayerGet(GLenum query);

/* --- OpenGL EXT entry points supplied by the shim -------------------------
 * These are GL entry points, not GLUT ones; they are declared here
 * because the shim defines them (see glut_shim.c). Some libGL builds
 * export only the core name of an entry point that also exists under
 * an older EXT name — the NetBSD 11.1 base libGL (Mesa 21.3.7) is
 * such a build (verified against its libGL.so.3.0 symbol table) — so
 * a sample written against the EXT name fails to link there even
 * though the functionality itself is present. For each EXT name the
 * samples in this repository actually use and that libGL build lacks,
 * the shim provides a definition forwarding to the core entry point,
 * whose signature is identical (the histogram pair is resolved
 * lazily through eglGetProcAddress — see glut_shim.c for why).
 * No speculative aliases: the EXT names
 * that build already exports (glBindTextureEXT, glTexImage3DEXT,
 * glBlendEquationEXT, ...) are deliberately not redefined. */
void glPolygonOffsetEXT(GLfloat factor, GLfloat units);
void glCopyTexImage2DEXT(GLenum target, GLint level,
                         GLenum internalformat, GLint x, GLint y,
                         GLsizei width, GLsizei height, GLint border);
void glCopyTexSubImage2DEXT(GLenum target, GLint level,
                            GLint xoffset, GLint yoffset,
                            GLint x, GLint y,
                            GLsizei width, GLsizei height);
void glTexSubImage2DEXT(GLenum target, GLint level,
                        GLint xoffset, GLint yoffset,
                        GLsizei width, GLsizei height,
                        GLenum format, GLenum type,
                        const GLvoid *pixels);
void glHistogramEXT(GLenum target, GLsizei width,
                    GLenum internalformat, GLboolean sink);
void glGetHistogramEXT(GLenum target, GLboolean reset,
                       GLenum format, GLenum type, GLvoid *values);

/* --- Menus (registered and ignored: the shim has no interaction, so
 * no menu can ever be shown or picked; this matches the treatment of
 * the input callbacks above) ------------------------------------------- */
int  glutCreateMenu(void (*func)(int value)); /* stub, returns 0 */
void glutAddMenuEntry(const char *label, int value); /* stub */
void glutAttachMenu(int button);                     /* stub */
int  glutAddSubMenu(const char *label, int menu);    /* stub, returns 0 */
void glutSetMenu(int menu);                          /* stub */
int  glutGetMenu(void);                              /* stub */
void glutChangeToMenuEntry(int entry, const char *label, int value);
void glutChangeToSubMenu(int entry, const char *label, int menu);
void glutRemoveMenuItem(int entry);                  /* stub */
void glutDetachMenu(int button);                     /* stub */

/* --- Fonts ---------------------------------------------------------------
 * The GLUT bitmap and stroke fonts, with freeglut 3.4.0's real glyph
 * data and metrics (imported fg_font.c / fg_font_data.c /
 * fg_stroke_roman.c / fg_stroke_mono_roman.c — see NOTICE.md). The
 * font identifiers are the addresses of the storage variables below,
 * exactly as freeglut's own header defines them on non-Windows
 * builds. */
extern void *glutStrokeRoman;
extern void *glutStrokeMonoRoman;
extern void *glutBitmap9By15;
extern void *glutBitmap8By13;
extern void *glutBitmapTimesRoman10;
extern void *glutBitmapTimesRoman24;
extern void *glutBitmapHelvetica10;
extern void *glutBitmapHelvetica12;
extern void *glutBitmapHelvetica18;
#define GLUT_STROKE_ROMAN           ((void *)&glutStrokeRoman)
#define GLUT_STROKE_MONO_ROMAN      ((void *)&glutStrokeMonoRoman)
#define GLUT_BITMAP_9_BY_15         ((void *)&glutBitmap9By15)
#define GLUT_BITMAP_8_BY_13         ((void *)&glutBitmap8By13)
#define GLUT_BITMAP_TIMES_ROMAN_10  ((void *)&glutBitmapTimesRoman10)
#define GLUT_BITMAP_TIMES_ROMAN_24  ((void *)&glutBitmapTimesRoman24)
#define GLUT_BITMAP_HELVETICA_10    ((void *)&glutBitmapHelvetica10)
#define GLUT_BITMAP_HELVETICA_12    ((void *)&glutBitmapHelvetica12)
#define GLUT_BITMAP_HELVETICA_18    ((void *)&glutBitmapHelvetica18)

void    glutBitmapCharacter(void *font, int character);
int     glutBitmapWidth(void *font, int character);
int     glutBitmapLength(void *font, const unsigned char *string);
int     glutBitmapHeight(void *font);
void    glutBitmapString(void *font, const unsigned char *string);
void    glutStrokeCharacter(void *font, int character);
int     glutStrokeWidth(void *font, int character);
GLfloat glutStrokeWidthf(void *font, int character);
int     glutStrokeLength(void *font, const unsigned char *string);
GLfloat glutStrokeLengthf(void *font, const unsigned char *string);
GLfloat glutStrokeHeight(void *font);
void    glutStrokeString(void *font, const unsigned char *string);

/* --- Geometry helpers used by some samples --------------------------------
 * Wire and solid variants, modelled on classic GLUT / freeglut geometry.
 * Sphere and cone go through GLU quadrics (so the shim links GLU);
 * cube and torus are tessellated directly. For the torus, innerRadius
 * is the tube radius and outerRadius the centreline radius (the
 * freeglut convention). */
void glutWireCube(GLdouble size);
void glutSolidCube(GLdouble size);
void glutWireSphere(GLdouble radius, GLint slices, GLint stacks);
void glutSolidSphere(GLdouble radius, GLint slices, GLint stacks);
void glutWireCone(GLdouble base, GLdouble height, GLint slices, GLint stacks);
void glutSolidCone(GLdouble base, GLdouble height, GLint slices, GLint stacks);
void glutWireTorus(GLdouble innerRadius, GLdouble outerRadius,
                   GLint nsides, GLint rings);
void glutSolidTorus(GLdouble innerRadius, GLdouble outerRadius,
                    GLint nsides, GLint rings);
/* Platonic solids (classic GLUT convention). The tetrahedron,
 * octahedron and icosahedron sit on the unit sphere and share the
 * same table-driven implementation. The dodecahedron uses the vertex
 * and face tables of freeglut's fg_geometry.c at their native scale
 * (circumscribed radius sqrt(3), as in both classic GLUT and
 * freeglut) and is needed by the SGI Advanced samples (decal,
 * redblue_stereo). */
void glutWireTetrahedron(void);
void glutSolidTetrahedron(void);
void glutWireOctahedron(void);
void glutSolidOctahedron(void);
void glutWireIcosahedron(void);
void glutSolidIcosahedron(void);
void glutWireDodecahedron(void);
void glutSolidDodecahedron(void);
/* Teapot: the implementation is imported from freeglut 3.4.0
 * (egl-shim/fg_teapot.c with the unmodified data header
 * egl-shim/fg_teapot_data.h) and is used under freeglut's license —
 * see egl-shim/NOTICE.md for the attribution and the list of shim-side
 * modifications. The geometry is freeglut's own Bézier-patch
 * evaluation of the Utah teapot, so the picture matches the real
 * freeglut/GLUT builds. The teacup and teaspoon entry points are
 * freeglut extensions defined in the same imported file. */
void glutWireTeapot(GLdouble size);
void glutSolidTeapot(GLdouble size);
void glutWireTeacup(GLdouble size);
void glutSolidTeacup(GLdouble size);
void glutWireTeaspoon(GLdouble size);
void glutSolidTeaspoon(GLdouble size);

#ifdef __cplusplus
}
#endif

#endif /* RB_GLUT_SHIM_H */
