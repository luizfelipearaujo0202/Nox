#include "mem_logger.h"
#include <limits.h>
#include <stdio.h>

// file_ctrl.h

static inline FILE* NoxFile_open(const char* path, const char* modes) {
    FILE* file = fopen(path, modes);

    if (file == NULL) {
        printf("NoxFile_open(): não foi possível abrir '%s'\n", path);
        return NULL;
    }

    return file;
}

static inline void NoxFile_close(FILE* file) {
    if (file == NULL) {
        printf("NoxFile_close(): arquivo inválido\n");
        return;
    }

    fclose(file);
}

static inline void NoxFile_read_show(FILE* file) {
    int c;
    c = fgetc(file);
    while(c != EOF) {
        putchar(c);
        c = fgetc(file);
    }

    printf("\n");
}

static inline long NoxFile_get_size(FILE* file) {
    int r = fseek(file, 0, SEEK_END);
    if (r != 0) {
        printf("NoxFile_get_size(): falha ao mover cursor");
        return -1;
    }

    long size = ftell(file);
    if (size == -1L) {
        printf("NoxFile_get_size(): falha ao obter posição do cursor");
        return -1;
    }

    r = fseek(file, 0, SEEK_SET);
    if (r != 0) {
        printf("NoxFile_get_size(): falha ao retornar cursor para início");
        return -1;
    }

    return size;
}

static inline char* NoxFile_read(const char* file) {
    FILE* f = NoxFile_open(file, "r");
    if (f == NULL) {
        printf("NoxFile_read(): falha na abertura do arquivo\n");
        return NULL;
    }

    long size = NoxFile_get_size(f);
    if (size < 0) {
        printf("NoxFile_read(): tamanho do arquivo menor que 0\n");
        NoxFile_close(f);
        return NULL;
    }

    /* Guard against oversized files: NOX_MEM_ALLOC takes int and we need +1 for '\0'. */
    if (size > (long)(INT_MAX - 1)) {
        printf("NoxFile_read(): file is too large to allocate buffer\n");
        NoxFile_close(f);
        return NULL;
    }

    void* addr = NOX_MEM_ALLOC((int)(size + 1));
    if (addr == NULL) {
        printf("NoxFile_read(): falha na alocação\n");
        NoxFile_close(f);
        return NULL;
    }

    long lidos = fread(addr, sizeof(char), size, f);
    if (lidos < size || ferror(f)) {
        printf("NoxFile_read(): erro de leitura\n");
        NOX_MEM_FREE(addr);
        NoxFile_close(f);
        return NULL;
    }

    char* txt = (char*)addr;
    txt[lidos] = '\0';

    NoxFile_close(f);

    return txt;
}

static inline void NoxFile_free(char* txt) {
    if (txt == NULL) {
        printf("NoxFile_free(): parâmetro nulo\n");
        return;
    }

    NOX_MEM_FREE(txt);
}