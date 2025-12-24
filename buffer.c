#include <stdlib.h>
#include <string.h>
#include "buffer.h"

#define INITIAL_SIZE 1024
#define GAP_GROWTH 256

static void buffer_grow_gap(GapBuffer *buf) {
    size_t old_size = buf->size;
    size_t new_size = old_size + GAP_GROWTH;
    
    char *new_data = realloc(buf->data, new_size);
    if (!new_data) return;
    
    buf->data = new_data;
    
    /* Move data after gap to make room */
    memmove(buf->data + buf->gap_end + GAP_GROWTH,
            buf->data + buf->gap_end,
            old_size - buf->gap_end);
    
    buf->gap_end += GAP_GROWTH;
    buf->size = new_size;
}

GapBuffer* buffer_new(void) {
    GapBuffer *buf = malloc(sizeof(GapBuffer));
    if (!buf) return NULL;
    
    buf->size = INITIAL_SIZE;
    buf->data = malloc(INITIAL_SIZE);
    if (!buf->data) {
        free(buf);
        return NULL;
    }
    
    buf->gap_start = 0;
    buf->gap_end = INITIAL_SIZE;
    buf->length = 0;
    
    return buf;
}

void buffer_free(GapBuffer *buf) {
    if (buf) {
        free(buf->data);
        free(buf);
    }
}

void buffer_move_gap(GapBuffer *buf, size_t pos) {
    if (pos == buf->gap_start) return;
    
    if (pos < buf->gap_start) {
        /* Move gap left - move text from before gap to after gap */
        size_t move_size = buf->gap_start - pos;
        memmove(buf->data + buf->gap_end - move_size,
                buf->data + pos,
                move_size);
        buf->gap_start = pos;
        buf->gap_end -= move_size;
    } else {
        /* Move gap right - move text from after gap to before gap */
        size_t move_size = pos - buf->gap_start;
        memmove(buf->data + buf->gap_start,
                buf->data + buf->gap_end,
                move_size);
        buf->gap_start = pos;
        buf->gap_end += move_size;
    }
}

void buffer_insert(GapBuffer *buf, size_t pos, char c) {
    if (pos > buf->length) pos = buf->length;
    
    buffer_move_gap(buf, pos);
    
    if (buf->gap_start >= buf->gap_end) {
        buffer_grow_gap(buf);
    }
    
    buf->data[buf->gap_start++] = c;
    buf->length++;
}

void buffer_insert_string(GapBuffer *buf, size_t pos, const char *str) {
    size_t len = strlen(str);
    if (len == 0) return;
    
    if (pos > buf->length) pos = buf->length;
    
    buffer_move_gap(buf, pos);
    
    /* Ensure gap is large enough */
    while (buf->gap_end - buf->gap_start < len) {
        buffer_grow_gap(buf);
    }
    
    memcpy(buf->data + buf->gap_start, str, len);
    buf->gap_start += len;
    buf->length += len;
}

void buffer_delete(GapBuffer *buf, size_t pos) {
    if (pos >= buf->length) return;
    
    buffer_move_gap(buf, pos + 1);
    buf->gap_start--;
    buf->length--;
}

char buffer_get(GapBuffer *buf, size_t pos) {
    if (pos >= buf->length) return '\0';
    
    if (pos < buf->gap_start) {
        return buf->data[pos];
    } else {
        return buf->data[pos + (buf->gap_end - buf->gap_start)];
    }
}

size_t buffer_length(GapBuffer *buf) {
    return buf->length;
}

char* buffer_get_string(GapBuffer *buf, size_t start, size_t len) {
    if (start >= buf->length) return NULL;
    if (start + len > buf->length) len = buf->length - start;
    
    char *str = malloc(len + 1);
    if (!str) return NULL;
    
    for (size_t i = 0; i < len; i++) {
        str[i] = buffer_get(buf, start + i);
    }
    str[len] = '\0';
    
    return str;
}

void buffer_clear(GapBuffer *buf) {
    buf->gap_start = 0;
    buf->gap_end = buf->size;
    buf->length = 0;
}

