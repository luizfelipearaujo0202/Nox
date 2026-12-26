#include "mem_logger.h"
#include <limits.h>
#include <stdio.h>

// file_ctrl.h

static inline FILE* NoxFile_open(const char* path, const char* modes) {
    FILE* file = fopen(path, modes);

    if (file == NULL) {
        printf("nox: cannot open file \"%s\": no such file or directory\n", path);
        return NULL;
    }

    return file;
}

static inline void NoxFile_close(FILE* file) {
    if (file == NULL) {
        printf("nox: invalid file \n");
        return;
    }

    fclose(file);
}

static inline long NoxFile_get_size(FILE* file) {
    int r = fseek(file, 0, SEEK_END);
    if (r != 0) {
        printf("nox: failed to move cursor");
        return -1;
    }

    long size = ftell(file);
    if (size == -1L) {
        printf("nox: failed to get cursor position");
        return -1;
    }

    r = fseek(file, 0, SEEK_SET);
    if (r != 0) {
        printf("nox: failed to move cursor to start");
        return -1;
    }

    return size;
}

static inline char* NoxFile_read(const char* file) {
    FILE* f = NoxFile_open(file, "r");
    if (f == NULL) {
        return NULL;
    }

    long size = NoxFile_get_size(f);
    if (size < 0) {
        printf("nox: invalid file size; size = %li\n", size);
        NoxFile_close(f);
        return NULL;
    }

    /* Guard against oversized files: NOX_MEM_ALLOC takes int and we need +1 for '\0'. */
    if (size > (long)(INT_MAX - 1)) {
        printf("nox: file is too large to allocate buffer\n");
        NoxFile_close(f);
        return NULL;
    }

    void* addr = NOX_MEM_ALLOC((int)(size + 1));
    if (addr == NULL) {
        printf("nox: failed to alloc\n");
        NoxFile_close(f);
        return NULL;
    }

    long read = fread(addr, sizeof(char), size, f);
    if (read < size || ferror(f)) {
        printf("nox: failed to read file\n");
        NOX_MEM_FREE(addr);
        NoxFile_close(f);
        return NULL;
    }

    char* txt = (char*)addr;
    txt[read] = '\0';

    NoxFile_close(f);

    return txt;
}

static inline void NoxFile_free(char* txt) {
    if (txt == NULL) {
        printf("nox: invalid file\n");
        return;
    }

    NOX_MEM_FREE(txt);
}