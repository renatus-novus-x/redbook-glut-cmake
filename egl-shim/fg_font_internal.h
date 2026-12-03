/*
 * fg_font_internal.h - font data structures shared by the freeglut
 * font files imported into the EGL offscreen shim (fg_font.c,
 * fg_font_data.c, fg_stroke_roman.c, fg_stroke_mono_roman.c).
 *
 * The structure definitions below are copied verbatim from freeglut
 * 3.4.0's src/fg_internal.h (the tagSFG_Font / tagSFG_StrokeVertex /
 * tagSFG_StrokeStrip / tagSFG_StrokeChar / tagSFG_StrokeFont types).
 * freeglut is Copyright (c) 1999-2000 Pawel W. Olszta and is used
 * under freeglut's license; see NOTICE.md in this directory for the
 * full attribution. Everything else in this header is shim glue.
 */
#ifndef RB_FG_FONT_INTERNAL_H
#define RB_FG_FONT_INTERNAL_H

#include <stddef.h> /* NULL, used by the imported data tables */
#include <GL/gl.h>

/* The bitmap font structure */
typedef struct tagSFG_Font SFG_Font;
struct tagSFG_Font
{
    char*           Name;         /* The source font name             */
    int             Quantity;     /* Number of chars in font          */
    int             Height;       /* Height of the characters         */
    const GLubyte** Characters;   /* The characters mapping           */

    float           xorig, yorig; /* Relative origin of the character */
};

/* The stroke font structures */

typedef struct tagSFG_StrokeVertex SFG_StrokeVertex;
struct tagSFG_StrokeVertex
{
    GLfloat         X, Y;
};

typedef struct tagSFG_StrokeStrip SFG_StrokeStrip;
struct tagSFG_StrokeStrip
{
    int             Number;
    const SFG_StrokeVertex* Vertices;
};

typedef struct tagSFG_StrokeChar SFG_StrokeChar;
struct tagSFG_StrokeChar
{
    GLfloat         Right;
    int             Number;
    const SFG_StrokeStrip* Strips;
};

typedef struct tagSFG_StrokeFont SFG_StrokeFont;
struct tagSFG_StrokeFont
{
    char*           Name;                       /* The source font name      */
    int             Quantity;                   /* Number of chars in font   */
    GLfloat         Height;                     /* Height of the characters  */
    const SFG_StrokeChar** Characters;          /* The characters mapping    */
};

#endif /* RB_FG_FONT_INTERNAL_H */
