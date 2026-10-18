/* Temporary Storage in C */

// TODO:
// - possibility to create custom temp allocators, manage them in some datastructure and return ID/pointer that user will then pass to alloc functions

#ifndef INCLUDE_TEMP_H
#define INCLUDE_TEMP_H

#include <string.h>
#include <stdarg.h>

typedef unsigned char Byte;

#ifndef TEMP_BUFFER_SIZE 
#define TEMP_BUFFER_SIZE (4096*256) // 1 MB
#endif

static Byte _temp_buffer[TEMP_BUFFER_SIZE];
static Byte *cursor = _temp_buffer;

static void _temp_reset(void);
void *temp_alloc(size_t size);
char *temp_strndup(char *s, size_t len);
char *temp_strdup(char *s);
char *temp_print(char *fmt, ...);

#endif // INCLUDE_TEMP_H

#ifdef TEMP_IMPLEMENTATION

static void _temp_reset(void)
{
    cursor = _temp_buffer;
}

void *temp_alloc(size_t size)
{
    if (size == 0) return NULL;
    if (size > TEMP_BUFFER_SIZE) return NULL;

    if (cursor - _temp_buffer + size >= TEMP_BUFFER_SIZE) {
        printf("Reset\n");
        _temp_reset();
    }

    void *ptr = cursor;
    
    cursor += size;

    return ptr;
}

char *temp_strndup(char *s, size_t len)
{
    char *copy = temp_alloc(len+1);
    if (!copy) return NULL;
    size_t i;
    for (i = 0; i < len; i++) {
        copy[i] = s[i];
    }
    copy[i] = '\0';
    return copy;
}

char *temp_strdup(char *s) { return temp_strndup(s, strlen(s)); }

char *temp_print(char *fmt, ...)
{
    va_list args1, args2;
    va_start(args1, fmt);
    va_copy(args2, args1);
    
    size_t len = vsnprintf(NULL, 0, fmt, args1);
    va_end(args1);

    char *ptr = temp_alloc(len + 1);
    if (!ptr) {
        va_end(args2);
        return NULL;
    }

    vsnprintf(ptr, len + 1, fmt, args2);
    va_end(args2);

    return ptr;
}

#endif // TEMP_IMPLEMENTATION
