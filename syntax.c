#include <string.h>
#include <stdlib.h>
#include <ctype.h>
#include "syntax.h"
#include "editor.h"

static char *C_KEYWORDS[] = {
    "switch", "if", "while", "for", "break", "continue", "return", "else",
    "struct", "union", "typedef", "static", "enum", "class", "case",
    "int", "long", "double", "float", "char", "unsigned", "signed",
    "void", "bool", NULL
};

static char *C_FILETYPES[] = {
    ".c", ".h", NULL
};

static char *PYTHON_KEYWORDS[] = {
    "and", "as", "assert", "break", "class", "continue", "def", "del",
    "elif", "else", "except", "exec", "finally", "for", "from", "global",
    "if", "import", "in", "is", "lambda", "not", "or", "pass", "print",
    "raise", "return", "try", "while", "with", "yield", "None", "True",
    "False", NULL
};

static char *PYTHON_FILETYPES[] = {
    ".py", NULL
};

static SyntaxHighlight HLDB[] = {
    {
        .filematch = C_FILETYPES,
        .keywords = C_KEYWORDS,
        .singleline_comment_start = "//",
        .multiline_comment_start = "/*",
        .multiline_comment_end = "*/",
        .flags = HL_HIGHLIGHT_NUMBERS | HL_HIGHLIGHT_STRINGS,
    },
    {
        .filematch = PYTHON_FILETYPES,
        .keywords = PYTHON_KEYWORDS,
        .singleline_comment_start = "#",
        .multiline_comment_start = NULL,
        .multiline_comment_end = NULL,
        .flags = HL_HIGHLIGHT_NUMBERS | HL_HIGHLIGHT_STRINGS,
    },
};

#define HLDB_ENTRIES (sizeof(HLDB) / sizeof(HLDB[0]))

SyntaxHighlight* syntax_get_highlight(const char *filename) {
    if (!filename) return NULL;
    
    char *ext = strrchr(filename, '.');
    if (!ext) return NULL;
    
    for (size_t i = 0; i < HLDB_ENTRIES; i++) {
        SyntaxHighlight *sh = &HLDB[i];
        for (int j = 0; sh->filematch[j]; j++) {
            if (strcmp(ext, sh->filematch[j]) == 0) {
                return sh;
            }
        }
    }
    
    return NULL;
}

int syntax_to_color(int hl) {
    switch (hl) {
        case HL_NUMBER: return 31; /* Red */
        case HL_MATCH: return 34;  /* Blue */
        case HL_STRING: return 35; /* Magenta */
        case HL_COMMENT: return 36; /* Cyan */
        case HL_KEYWORD1: return 33; /* Yellow */
        case HL_KEYWORD2: return 32; /* Green */
        case HL_TYPE: return 37; /* White */
        default: return 37;
    }
}

int syntax_is_separator(int c) {
    return isspace(c) || c == '\0' || strchr(",.()+-/*=~%[]{};", c) != NULL;
}

void syntax_update_row(Document *doc, int row) {
    /* This will be implemented when we have row-based rendering */
    /* For now, syntax highlighting is handled during rendering */
    (void)doc;
    (void)row;
}

