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
#define GLUT_ELAPSED_TIME           700

/* --- Initialisation / window creation ----------------------------------- */
void glutInit(int *argcp, char **argv);
void glutInitDisplayMode(unsigned int mode);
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
/* Colour-index palette entry: accepted and ignored (the shim always
 * renders RGB; EGL/Mesa offers no colour-index config). Declared so the
 * colour-index samples (aaindex, fogindex) still link. */
void glutSetColor(int index, GLfloat red, GLfloat green, GLfloat blue);
int  glutCreateMenu(void (*func)(int value)); /* stub, returns 0 */
void glutAddMenuEntry(const char *label, int value); /* stub */
void glutAttachMenu(int button);                     /* stub */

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
/* Platonic solids, vertices on the sphere of the given radius (classic
 * GLUT convention). Only the octahedron is used by the samples
 * (accanti / accpersp); the tetrahedron and icosahedron share the same
 * table-driven implementation and are included for completeness. The
 * dodecahedron is deliberately not provided: no sample uses it. */
void glutWireTetrahedron(void);
void glutSolidTetrahedron(void);
void glutWireOctahedron(void);
void glutSolidOctahedron(void);
void glutWireIcosahedron(void);
void glutSolidIcosahedron(void);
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
