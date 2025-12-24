#ifndef SYNTAX_H
#define SYNTAX_H

#include <stddef.h>

#define HL_NORMAL 0
#define HL_NUMBER 1
#define HL_MATCH 2
#define HL_STRING 3
#define HL_COMMENT 4
#define HL_KEYWORD1 5
#define HL_KEYWORD2 6
#define HL_TYPE 7

#define HL_HIGHLIGHT_NUMBERS (1<<0)
#define HL_HIGHLIGHT_STRINGS (1<<1)

typedef struct {
    char **filematch;
    char **keywords;
    char *singleline_comment_start;
    char *multiline_comment_start;
    char *multiline_comment_end;
    int flags;
} SyntaxHighlight;

SyntaxHighlight* syntax_get_highlight(const char *filename);
int syntax_to_color(int hl);
int syntax_is_separator(int c);

#endif

