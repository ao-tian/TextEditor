#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#include <time.h>
#include <stdarg.h>
#include <ctype.h>
#include <errno.h>
#include "editor.h"
#include "terminal.h"
#include "syntax.h"
#include "command.h"

/* Include command.h after editor.h to get CommandHistory definition */

#define KILO_VERSION "0.0.1"
#define KILO_TAB_STOP 4

EditorState E;

#define ABUF_INIT {NULL, 0}

void abAppend(abuf *ab, const char *s, int len) {
    char *new = realloc(ab->b, ab->len + len);
    if (new == NULL) return;
    memcpy(&new[ab->len], s, len);
    ab->b = new;
    ab->len += len;
}

void abFree(abuf *ab) {
    free(ab->b);
}

void editorUpdateRow(EditorRow *row);
int editorRowCxToRx(EditorRow *row, int cx);
int editorRowRxToCx(EditorRow *row, int rx);
void editorInsertRow(EditorState *E, int at, char *s, size_t len);
void editorRowInsertChar(EditorRow *row, int at, int c);
void editorRowAppendString(EditorRow *row, char *s, size_t len);
void editorRowDelChar(EditorRow *row, int at);
void editorFreeRow(EditorRow *row);
void editorDelRow(int at);
char *editorRowsToString(EditorState *E, int *buflen);
void editorUpdateSyntax(Document *doc, int at);

void editorUpdateRow(EditorRow *row) {
    int tabs = 0;
    int j;
    for (j = 0; j < row->size; j++)
        if (row->chars[j] == '\t') tabs++;

    free(row->render);
    row->render = malloc(row->size + tabs*(KILO_TAB_STOP - 1) + 1);
    if (!row->render) return;

    int idx = 0;
    for (j = 0; j < row->size; j++) {
        if (row->chars[j] == '\t') {
            row->render[idx++] = ' ';
            while (idx % KILO_TAB_STOP != 0) row->render[idx++] = ' ';
        } else {
            row->render[idx++] = row->chars[j];
        }
    }
    row->render[idx] = '\0';
    row->rsize = idx;

    /* Allocate hl array */
    free(row->hl);
    row->hl = malloc(row->rsize);
    memset(row->hl, HL_NORMAL, row->rsize);

    /* Find which document this row belongs to and update syntax */
    for (int d = 0; d < E.numdocs; d++) {
        Document *doc = &E.docs[d];
        for (int i = 0; i < doc->numrows; i++) {
            if (&doc->rows[i] == row) {
                editorUpdateSyntax(doc, i);
                return;
            }
        }
    }
}

int editorRowCxToRx(EditorRow *row, int cx) {
    int rx = 0;
    int j;
    for (j = 0; j < cx; j++) {
        if (row->chars[j] == '\t')
            rx += (KILO_TAB_STOP - 1) - (rx % KILO_TAB_STOP);
        rx++;
    }
    return rx;
}

int editorRowRxToCx(EditorRow *row, int rx) {
    int cur_rx = 0;
    int cx;
    for (cx = 0; cx < row->size; cx++) {
        if (row->chars[cx] == '\t')
            cur_rx += (KILO_TAB_STOP - 1) - (cur_rx % KILO_TAB_STOP);
        cur_rx++;

        if (cur_rx > rx) return cx;
    }
    return cx;
}

void editorInsertRow(EditorState *E, int at, char *s, size_t len) {
    Document *doc = &E->docs[E->curdoc];
    if (at < 0 || at > doc->numrows) return;
    
    if (!s) {
        s = "";
        len = 0;
    } else if (len == 0) {
        len = strlen(s);
    }

    doc->rows = realloc(doc->rows, sizeof(EditorRow) * (doc->numrows + 1));
    memmove(&doc->rows[at + 1], &doc->rows[at], sizeof(EditorRow) * (doc->numrows - at));

    doc->rows[at].size = len;
    doc->rows[at].chars = malloc(len + 1);
    memcpy(doc->rows[at].chars, s, len);
    doc->rows[at].chars[len] = '\0';

    doc->rows[at].rsize = 0;
    doc->rows[at].render = NULL;
    doc->rows[at].hl = NULL;
    doc->rows[at].hl_open_comment = 0;
    editorUpdateRow(&doc->rows[at]);

    doc->numrows++;
    doc->dirty++;
}

void editorRowInsertChar(EditorRow *row, int at, int c) {
    if (at < 0 || at > row->size) at = row->size;
    row->chars = realloc(row->chars, row->size + 2);
    memmove(&row->chars[at + 1], &row->chars[at], row->size - at + 1);
    row->size++;
    row->chars[at] = c;
    editorUpdateRow(row);
    E.docs[E.curdoc].dirty++;
}

void editorRowAppendString(EditorRow *row, char *s, size_t len) {
    row->chars = realloc(row->chars, row->size + len + 1);
    memcpy(&row->chars[row->size], s, len);
    row->size += len;
    row->chars[row->size] = '\0';
    editorUpdateRow(row);
    E.docs[E.curdoc].dirty++;
}

void editorRowDelChar(EditorRow *row, int at) {
    if (at < 0 || at >= row->size) return;
    memmove(&row->chars[at], &row->chars[at + 1], row->size - at);
    row->size--;
    editorUpdateRow(row);
    E.docs[E.curdoc].dirty++;
}

void editorFreeRow(EditorRow *row) {
    free(row->render);
    free(row->chars);
    free(row->hl);
}

void editorDelRow(int at) {
    Document *doc = &E.docs[E.curdoc];
    if (at < 0 || at >= doc->numrows) return;
    editorFreeRow(&doc->rows[at]);
    memmove(&doc->rows[at], &doc->rows[at + 1], sizeof(EditorRow) * (doc->numrows - at - 1));
    doc->numrows--;
    doc->dirty++;
}

char *editorRowsToString(EditorState *E, int *buflen) {
    Document *doc = &E->docs[E->curdoc];
    int totlen = 0;
    int j;
    for (j = 0; j < doc->numrows; j++)
        totlen += doc->rows[j].size + 1;
    *buflen = totlen;

    char *buf = malloc(totlen);
    char *p = buf;
    for (j = 0; j < doc->numrows; j++) {
        memcpy(p, doc->rows[j].chars, doc->rows[j].size);
        p += doc->rows[j].size;
        *p = '\n';
        p++;
    }

    return buf;
}

void editorUpdateSyntax(Document *doc, int at) {
    EditorRow *row = (at >= 0) ? &doc->rows[at] : NULL;
    if (!row) return;

    row->hl = realloc(row->hl, row->rsize);
    memset(row->hl, HL_NORMAL, row->rsize);

    if (doc->syntax == NULL) return;

    int i = 0, prev_sep = 1, in_string = 0, in_comment = (at > 0 && doc->rows[at-1].hl_open_comment);
    char *p = row->render;

    while (i < row->rsize) {
        char c = p[i];
        unsigned char prev_hl = (i > 0) ? row->hl[i-1] : HL_NORMAL;

        if (doc->syntax->flags & HL_HIGHLIGHT_STRINGS) {
            if (in_string) {
                row->hl[i] = HL_STRING;
                if (c == '\\' && i + 1 < row->rsize) {
                    row->hl[i+1] = HL_STRING;
                    i += 2;
                    continue;
                }
                if (c == in_string) in_string = 0;
                i++;
                prev_sep = 1;
                continue;
            } else {
                if (c == '"' || c == '\'') {
                    in_string = c;
                    row->hl[i] = HL_STRING;
                    i++;
                    continue;
                }
            }
        }

        if (doc->syntax->flags & HL_HIGHLIGHT_NUMBERS) {
            if ((isdigit(c) && (prev_sep || prev_hl == HL_NUMBER)) ||
                (c == '.' && prev_hl == HL_NUMBER)) {
                row->hl[i] = HL_NUMBER;
                i++;
                prev_sep = 0;
                continue;
            }
        }

        if (doc->syntax->singleline_comment_start) {
            if (!in_string && !in_comment) {
                if (strncmp(&p[i], doc->syntax->singleline_comment_start,
                           strlen(doc->syntax->singleline_comment_start)) == 0) {
                    for (int j = i; j < row->rsize; j++) row->hl[j] = HL_COMMENT;
                    break;
                }
            }
        }

        prev_sep = syntax_is_separator(c);
        i++;
    }

    int changed = (row->hl_open_comment != in_comment);
    row->hl_open_comment = in_comment;
    if (changed && at + 1 < doc->numrows)
        editorUpdateSyntax(doc, at + 1);
}

void initEditor(EditorState *E) {
    if (getWindowSize(&E->screenrows, &E->screencols) == -1) die("getWindowSize");
    E->screenrows -= 2;

    E->numdocs = 1;
    E->curdoc = 0;
    E->docs = malloc(sizeof(Document));
    
    Document *doc = &E->docs[0];
    doc->cx = 0;
    doc->cy = 0;
    doc->rx = 0;
    doc->rowoff = 0;
    doc->coloff = 0;
    doc->numrows = 0;
    doc->rows = NULL;
    doc->dirty = 0;
    doc->filename = NULL;
    doc->statusmsg[0] = '\0';
    doc->statusmsg_time = 0;
    doc->syntax = NULL;
    doc->buffer = buffer_new();
    doc->history = history_new();
    doc->screenrows = E->screenrows;
    doc->screencols = E->screencols;
}

void editorOpen(EditorState *E, const char *filename) {
    Document *doc = &E->docs[E->curdoc];
    free(doc->filename);
    doc->filename = strdup(filename);

    FILE *fp = fopen(filename, "r");
    if (!fp) {
        doc->dirty = 0;
        return;
    }

    char *line = NULL;
    size_t linecap = 0;
    ssize_t linelen;
    while ((linelen = getline(&line, &linecap, fp)) != -1) {
        while (linelen > 0 && (line[linelen-1] == '\n' ||
                              line[linelen-1] == '\r'))
            linelen--;
        editorInsertRow(E, doc->numrows, line, linelen);
    }
    free(line);
    fclose(fp);
    doc->dirty = 0;
    doc->syntax = syntax_get_highlight(filename);
}

void editorSave(EditorState *E) {
    Document *doc = &E->docs[E->curdoc];
    if (doc->filename == NULL) return;

    int len;
    char *buf = editorRowsToString(E, &len);

    int fd = open(doc->filename, O_RDWR | O_CREAT, 0644);
    if (fd != -1) {
        if (ftruncate(fd, len) != -1) {
            if (write(fd, buf, len) == len) {
                close(fd);
                free(buf);
                doc->dirty = 0;
                editorSetStatusMessage(E, "%d bytes written to disk", len);
                return;
            }
        }
        close(fd);
    }

    free(buf);
    editorSetStatusMessage(E, "Can't save! I/O error: %s", strerror(errno));
}

void editorSetStatusMessage(EditorState *E, const char *fmt, ...) {
    Document *doc = &E->docs[E->curdoc];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(doc->statusmsg, sizeof(doc->statusmsg), fmt, ap);
    va_end(ap);
    doc->statusmsg_time = time(NULL);
}

void editorMoveCursor(EditorState *E, int key) {
    Document *doc = &E->docs[E->curdoc];
    EditorRow *row = (doc->cy >= doc->numrows) ? NULL : &doc->rows[doc->cy];

    switch (key) {
        case ARROW_LEFT:
            if (doc->cx != 0) {
                doc->cx--;
            } else if (doc->cy > 0) {
                doc->cy--;
                doc->cx = doc->rows[doc->cy].size;
            }
            break;
        case ARROW_RIGHT:
            if (row && doc->cx < row->size) {
                doc->cx++;
            } else if (row && doc->cx == row->size) {
                doc->cy++;
                doc->cx = 0;
            }
            break;
        case ARROW_UP:
            if (doc->cy != 0) {
                doc->cy--;
            }
            break;
        case ARROW_DOWN:
            if (doc->cy < doc->numrows) {
                doc->cy++;
            }
            break;
    }

    row = (doc->cy >= doc->numrows) ? NULL : &doc->rows[doc->cy];
    int rowlen = row ? row->size : 0;
    if (doc->cx > rowlen) {
        doc->cx = rowlen;
    }
}

void editorProcessKeypress(EditorState *E, int c) {
    Document *doc = &E->docs[E->curdoc];
    static int quit_times = QUIT_TIMES;

    switch (c) {
        case '\r':
            editorInsertNewline(E);
            break;

        case CTRL_KEY('q'):
            if (doc->dirty && quit_times > 0) {
                editorSetStatusMessage(E, "WARNING!!! File has unsaved changes. "
                    "Press Ctrl-Q %d more times to quit.", quit_times);
                quit_times--;
                return;
            }
            write(STDOUT_FILENO, "\x1b[2J", 4);
            write(STDOUT_FILENO, "\x1b[H", 3);
            exit(0);
            break;

        case CTRL_KEY('s'):
            editorSave(E);
            break;

        case HOME_KEY:
            doc->cx = 0;
            break;

        case END_KEY:
            if (doc->cy < doc->numrows)
                doc->cx = doc->rows[doc->cy].size;
            break;

        case CTRL_KEY('f'):
            editorFind(E);
            break;

        case BACKSPACE:
        case CTRL_KEY('h'):
        case DEL_KEY:
            if (c == DEL_KEY) editorMoveCursor(E, ARROW_RIGHT);
            editorDelChar(E);
            break;

        case PAGE_UP:
        case PAGE_DOWN:
            {
                if (c == PAGE_UP) {
                    doc->cy = doc->rowoff;
                } else if (c == PAGE_DOWN) {
                    doc->cy = doc->rowoff + doc->screenrows - 1;
                    if (doc->cy > doc->numrows) doc->cy = doc->numrows;
                }

                int times = doc->screenrows;
                while (times--)
                    editorMoveCursor(E, c == PAGE_UP ? ARROW_UP : ARROW_DOWN);
            }
            break;

        case ARROW_UP:
        case ARROW_DOWN:
        case ARROW_LEFT:
        case ARROW_RIGHT:
            editorMoveCursor(E, c);
            break;

        case CTRL_KEY('l'):
        case '\x1b':
            break;

        case CTRL_KEY('z'):
            {
                Command *cmd = history_pop_undo(doc->history);
                if (cmd) {
                    command_undo(E, cmd);
                    history_push_redo(doc->history, cmd);
                }
            }
            break;

        case CTRL_KEY('y'):
            {
                Command *cmd = history_pop_redo(doc->history);
                if (cmd) {
                    command_execute(E, cmd);
                    history_push_undo(doc->history, cmd);
                }
            }
            break;

        case CTRL_KEY('t'):
            editorNextTab(E);
            break;

        case CTRL_KEY('p'):
            editorPrevTab(E);
            break;

        case CTRL_KEY('n'):
            editorNewTab(E);
            break;

        case CTRL_KEY('w'):
            editorCloseTab(E);
            break;

        default:
            editorInsertChar(E, c);
            break;
    }

    quit_times = QUIT_TIMES;
}

void editorScroll(EditorState *E) {
    Document *doc = &E->docs[E->curdoc];
    doc->rx = 0;
    if (doc->cy < doc->numrows) {
        doc->rx = editorRowCxToRx(&doc->rows[doc->cy], doc->cx);
    }

    if (doc->cy < doc->rowoff) {
        doc->rowoff = doc->cy;
    }
    if (doc->cy >= doc->rowoff + doc->screenrows) {
        doc->rowoff = doc->cy - doc->screenrows + 1;
    }
    if (doc->rx < doc->coloff) {
        doc->coloff = doc->rx;
    }
    if (doc->rx >= doc->coloff + doc->screencols) {
        doc->coloff = doc->rx - doc->screencols + 1;
    }
}

void editorDrawRows(EditorState *E, abuf *ab) {
    Document *doc = &E->docs[E->curdoc];
    int y;
    for (y = 0; y < doc->screenrows; y++) {
        int filerow = y + doc->rowoff;
        if (filerow >= doc->numrows) {
            if (doc->numrows == 0 && y == doc->screenrows / 3) {
                char welcome[80];
                int welcomelen = snprintf(welcome, sizeof(welcome),
                    "Kilo editor -- version %s", KILO_VERSION);
                if (welcomelen > doc->screencols) welcomelen = doc->screencols;
                int padding = (doc->screencols - welcomelen) / 2;
                if (padding) {
                    abAppend(ab, "~", 1);
                    padding--;
                }
                while (padding--) abAppend(ab, " ", 1);
                abAppend(ab, welcome, welcomelen);
            } else {
                abAppend(ab, "~", 1);
            }
        } else {
            int len = doc->rows[filerow].rsize - doc->coloff;
            if (len < 0) len = 0;
            if (len > doc->screencols) len = doc->screencols;
            char *c = &doc->rows[filerow].render[doc->coloff];
            unsigned char *hl = &doc->rows[filerow].hl[doc->coloff];
            int current_color = -1;
            int j;
            for (j = 0; j < len; j++) {
                if (hl[j] == HL_NORMAL) {
                    if (current_color != -1) {
                        abAppend(ab, "\x1b[39m", 5);
                        current_color = -1;
                    }
                    abAppend(ab, &c[j], 1);
                } else {
                    int color = syntax_to_color(hl[j]);
                    if (color != current_color) {
                        current_color = color;
                        char buf[16];
                        int clen = snprintf(buf, sizeof(buf), "\x1b[%dm", color);
                        abAppend(ab, buf, clen);
                    }
                    abAppend(ab, &c[j], 1);
                }
            }
            abAppend(ab, "\x1b[39m", 5);
        }

        abAppend(ab, "\x1b[K", 3);
        abAppend(ab, "\r\n", 2);
    }
}

void editorDrawStatusBar(EditorState *E, abuf *ab) {
    Document *doc = &E->docs[E->curdoc];
    abAppend(ab, "\x1b[7m", 4);
    char status[80], rstatus[80];
    int len = snprintf(status, sizeof(status), "%.20s - %d lines %s",
        doc->filename ? doc->filename : "[No Name]", doc->numrows,
        doc->dirty ? "(modified)" : "");
    int rlen = snprintf(rstatus, sizeof(rstatus), "%d/%d",
        doc->cy + 1, doc->numrows);
    if (len > doc->screencols) len = doc->screencols;
    abAppend(ab, status, len);
    while (len < doc->screencols) {
        if (doc->screencols - len == rlen) {
            abAppend(ab, rstatus, rlen);
            break;
        } else {
            abAppend(ab, " ", 1);
            len++;
        }
    }
    abAppend(ab, "\x1b[m", 3);
    abAppend(ab, "\r\n", 2);
}

void editorDrawMessageBar(EditorState *E, abuf *ab) {
    Document *doc = &E->docs[E->curdoc];
    abAppend(ab, "\x1b[K", 3);
    int msglen = strlen(doc->statusmsg);
    if (msglen > doc->screencols) msglen = doc->screencols;
    if (msglen && time(NULL) - doc->statusmsg_time < 5) {
        abAppend(ab, doc->statusmsg, msglen);
    } else {
        /* Show help menu when no status message */
        const char *help = "Ctrl-S:Save | Ctrl-Q:Quit | Ctrl-F:Search | Ctrl-Z:Undo | Ctrl-Y:Redo | Ctrl-T:NextTab | Ctrl-P:PrevTab | Ctrl-N:NewTab | Ctrl-W:CloseTab";
        int helplen = strlen(help);
        if (helplen > doc->screencols) helplen = doc->screencols;
        abAppend(ab, help, helplen);
    }
}

void editorRefreshScreen(EditorState *E) {
    editorScroll(E);

    abuf ab = ABUF_INIT;

    abAppend(&ab, "\x1b[?25l", 6);
    abAppend(&ab, "\x1b[H", 3);

    editorDrawRows(E, &ab);
    editorDrawStatusBar(E, &ab);
    editorDrawMessageBar(E, &ab);

    Document *doc = &E->docs[E->curdoc];
    char buf[32];
    snprintf(buf, sizeof(buf), "\x1b[%d;%dH", (doc->cy - doc->rowoff) + 1,
                                            (doc->rx - doc->coloff) + 1);
    abAppend(&ab, buf, strlen(buf));

    abAppend(&ab, "\x1b[?25h", 6);

    write(STDOUT_FILENO, ab.b, ab.len);
    abFree(&ab);
}

void editorInsertChar(EditorState *E, int c) {
    Document *doc = &E->docs[E->curdoc];
    if (doc->cy == doc->numrows) {
        editorInsertRow(E, doc->numrows, "", 0);
    }
    
    /* Create command for undo/redo */
    Command *cmd = command_new(CMD_INSERT_CHAR, doc->cx, doc->cy);
    if (cmd) {
        cmd->data = c;
        history_clear_redo(doc->history);
        history_push_undo(doc->history, cmd);
    }
    
    editorRowInsertChar(&doc->rows[doc->cy], doc->cx, c);
    doc->cx++;
}

void editorInsertNewline(EditorState *E) {
    Document *doc = &E->docs[E->curdoc];
    if (doc->cx == 0) {
        editorInsertRow(E, doc->cy, "", 0);
    } else {
        EditorRow *row = &doc->rows[doc->cy];
        editorInsertRow(E, doc->cy + 1, &row->chars[doc->cx], row->size - doc->cx);
        row = &doc->rows[doc->cy];
        row->size = doc->cx;
        row->chars[row->size] = '\0';
        editorUpdateRow(row);
    }
    doc->cy++;
    doc->cx = 0;
}

void editorDelChar(EditorState *E) {
    Document *doc = &E->docs[E->curdoc];
    if (doc->cy == doc->numrows) return;
    if (doc->cx == 0 && doc->cy == 0) return;

    /* Save character for undo before deleting */
    char deleted_char = 0;
    EditorRow *row = &doc->rows[doc->cy];
    if (doc->cx > 0) {
        deleted_char = row->chars[doc->cx - 1];
    } else if (doc->cy > 0) {
        deleted_char = '\n';  /* Deleting newline */
    }
    
    /* Create command for undo/redo */
    Command *cmd = command_new(CMD_DELETE_CHAR, doc->cx, doc->cy);
    if (cmd) {
        cmd->data = deleted_char;
        history_clear_redo(doc->history);
        history_push_undo(doc->history, cmd);
    }

    if (doc->cx > 0) {
        editorRowDelChar(row, doc->cx - 1);
        doc->cx--;
    } else {
        doc->cx = doc->rows[doc->cy - 1].size;
        editorRowAppendString(&doc->rows[doc->cy - 1], row->chars, row->size);
        editorDelRow(doc->cy);
        doc->cy--;
    }
}

void editorFind(EditorState *E) {
    Document *doc = &E->docs[E->curdoc];
    char *query = malloc(256);
    if (!query) return;
    query[0] = '\0';

    editorSetStatusMessage(E, "Search: %s (ESC to cancel, Enter to find)", query);

    while (1) {
        editorRefreshScreen(E);
        int c = editorReadKey();
        if (c == '\r' || c == '\x1b') {
            if (c == '\r' && strlen(query) > 0) {
                /* Search forward from current position */
                int found = 0;
                int start_row = doc->cy;
                int start_col = doc->cx;
                
                /* Search from current position to end */
                for (int i = start_row; i < doc->numrows; i++) {
                    EditorRow *row = &doc->rows[i];
                    int start_pos = (i == start_row) ? start_col : 0;
                    char *search_start = row->render + start_pos;
                    char *match = strstr(search_start, query);
                    if (match) {
                        doc->cy = i;
                        doc->cx = editorRowRxToCx(row, match - row->render);
                        doc->rowoff = doc->numrows;
                        found = 1;
                        editorSetStatusMessage(E, "Found: %s", query);
                        break;
                    }
                }
                
                /* If not found, search from beginning */
                if (!found) {
                    for (int i = 0; i <= start_row; i++) {
                        EditorRow *row = &doc->rows[i];
                        int end_pos = (i == start_row) ? start_col : row->rsize;
                        char search_buf[256];
                        if (end_pos > 0 && end_pos <= row->rsize) {
                            memcpy(search_buf, row->render, end_pos);
                            search_buf[end_pos] = '\0';
                            char *match = strstr(search_buf, query);
                            if (match) {
                                doc->cy = i;
                                doc->cx = editorRowRxToCx(row, match - row->render);
                                doc->rowoff = doc->numrows;
                                found = 1;
                                editorSetStatusMessage(E, "Found: %s", query);
                                break;
                            }
                        }
                    }
                }
                
                if (!found) {
                    editorSetStatusMessage(E, "Not found: %s", query);
                }
            }
            break;
        } else if (c == DEL_KEY || c == CTRL_KEY('h') || c == BACKSPACE) {
            if (strlen(query) != 0) query[strlen(query)-1] = '\0';
        } else if (!iscntrl(c) && c < 128) {
            int len = strlen(query);
            if (len < 255) {
                query[len] = c;
                query[len+1] = '\0';
            }
        }
        editorSetStatusMessage(E, "Search: %s (ESC to cancel, Enter to find)", query);
    }

    free(query);
}

void editorNextTab(EditorState *E) {
    if (E->numdocs > 1) {
        E->curdoc = (E->curdoc + 1) % E->numdocs;
    }
}

void editorPrevTab(EditorState *E) {
    if (E->numdocs > 1) {
        E->curdoc = (E->curdoc - 1 + E->numdocs) % E->numdocs;
    }
}

void editorNewTab(EditorState *E) {
    E->docs = realloc(E->docs, sizeof(Document) * (E->numdocs + 1));
    Document *doc = &E->docs[E->numdocs];
    doc->cx = 0;
    doc->cy = 0;
    doc->rx = 0;
    doc->rowoff = 0;
    doc->coloff = 0;
    doc->numrows = 0;
    doc->rows = NULL;
    doc->dirty = 0;
    doc->filename = NULL;
    doc->statusmsg[0] = '\0';
    doc->statusmsg_time = 0;
    doc->syntax = NULL;
    doc->buffer = buffer_new();
    doc->history = history_new();
    doc->screenrows = E->screenrows;
    doc->screencols = E->screencols;
    E->numdocs++;
    E->curdoc = E->numdocs - 1;
}

void editorCloseTab(EditorState *E) {
    if (E->numdocs <= 1) return;
    /* Free current document */
    Document *doc = &E->docs[E->curdoc];
    for (int i = 0; i < doc->numrows; i++) {
        editorFreeRow(&doc->rows[i]);
    }
    free(doc->rows);
    free(doc->filename);
    history_free(doc->history);
    buffer_free(doc->buffer);

    memmove(&E->docs[E->curdoc], &E->docs[E->curdoc + 1],
            sizeof(Document) * (E->numdocs - E->curdoc - 1));
    E->numdocs--;
    if (E->curdoc >= E->numdocs) E->curdoc = E->numdocs - 1;
}

