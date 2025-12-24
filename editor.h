#ifndef EDITOR_H
#define EDITOR_H

#include "buffer.h"
#include "syntax.h"
#include <time.h>

/* Forward declaration for CommandHistory - will be included in .c files */
struct CommandHistory;

#define TAB_STOP 4
#define QUIT_TIMES 3

typedef struct {
    char *chars;          /* Row content */
    char *render;         /* Rendered content (with tabs expanded) */
    int size;             /* Size of chars */
    int rsize;            /* Size of render */
    unsigned char *hl;    /* Highlight array */
    int hl_open_comment;  /* Whether row starts with unclosed comment */
} EditorRow;

typedef struct {
    EditorRow *rows;
    int numrows;
    int cx, cy;
    int rx;
    int rowoff;
    int coloff;
    int screenrows;
    int screencols;
    int dirty;
    char *filename;
    char statusmsg[80];
    time_t statusmsg_time;
    GapBuffer *buffer;
    SyntaxHighlight *syntax;
    struct CommandHistory *history;
} Document;

typedef struct {
    Document *docs;
    int numdocs;
    int curdoc;
    int screenrows;
    int screencols;
} EditorState;

void initEditor(EditorState *E);
void editorOpen(EditorState *E, const char *filename);
void editorSave(EditorState *E);
void editorSetStatusMessage(EditorState *E, const char *fmt, ...);
void editorMoveCursor(EditorState *E, int key);
void editorProcessKeypress(EditorState *E, int c);
void editorScroll(EditorState *E);
typedef struct abuf {
    char *b;
    int len;
} abuf;

void editorDrawRows(EditorState *E, abuf *ab);
void editorDrawStatusBar(EditorState *E, abuf *ab);
void editorDrawMessageBar(EditorState *E, abuf *ab);
void editorRefreshScreen(EditorState *E);
void editorInsertChar(EditorState *E, int c);
void editorInsertNewline(EditorState *E);
void editorDelChar(EditorState *E);
void editorFind(EditorState *E);
void editorNextTab(EditorState *E);
void editorPrevTab(EditorState *E);
void editorNewTab(EditorState *E);
void editorCloseTab(EditorState *E);

#endif

