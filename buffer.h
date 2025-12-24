#ifndef BUFFER_H
#define BUFFER_H

#include <stddef.h>

/* Gap Buffer implementation for efficient text editing */
typedef struct {
    char *data;        /* Buffer data */
    size_t size;       /* Total buffer size */
    size_t gap_start;  /* Start of gap */
    size_t gap_end;    /* End of gap */
    size_t length;     /* Length of actual text (size - gap_size) */
} GapBuffer;

GapBuffer* buffer_new(void);
void buffer_free(GapBuffer *buf);
void buffer_insert(GapBuffer *buf, size_t pos, char c);
void buffer_delete(GapBuffer *buf, size_t pos);
char buffer_get(GapBuffer *buf, size_t pos);
size_t buffer_length(GapBuffer *buf);
void buffer_move_gap(GapBuffer *buf, size_t pos);
char* buffer_get_string(GapBuffer *buf, size_t start, size_t len);
void buffer_clear(GapBuffer *buf);
void buffer_insert_string(GapBuffer *buf, size_t pos, const char *str);

#endif

