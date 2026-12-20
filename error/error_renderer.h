#pragma once

// error/error_renderer.h

#include <ctype.h>
#include <stdio.h>

#include "../aux_files/globals.h"
#include "../aux_files/mem_logger.h"

#include "../structures/structures.h"

#include "error_aux.h"
#include "error_structures.h"


static inline Nox_BooleanType
  NoxError_render_line(NoxObject_error* e, const char* src)
  {
    NOX_DEBUG_LOG(NOX_DEBUG_INFO,
      "RENDERER",
      "render_line",
      "criando source\n"
    );
    NoxObject_error_source* s =
      NoxError_create_source(src, e->line);

    if (s == NULL) {
      NOX_DEBUG_LOG(
        NOX_DEBUG_ERROR,
        "RENDERER",
        "render_line",
        "source nulo\n"
      );
      return NOX_BOOL_FALSE;
    }

    NOX_DEBUG_LOG(NOX_DEBUG_INFO,
      "RENDERER",
      "render_line",
      "VALID: %d\n",
        NoxError_is_valid(e, NOX_BOOL_TRUE)
    );

    NOX_DEBUG_LOG(NOX_DEBUG_INFO,
      "RENDERER",
      "render_line",
      "SOURCE: %d\n",
        NoxError_is_source_valid(s)
    );

    NOX_DEBUG_LOG(NOX_DEBUG_INFO,
      "RENDERER",
      "render_line",
      "POSITION: %d\n",
      (NoxError_is_source_valid(s)
        ? NoxError_is_pos_valid(e, s->line->length)
        : 0)
    );
    
    if (!NoxError_is_valid(e, NOX_BOOL_TRUE) ||
        !NoxError_is_source_valid(s) ||
        !NoxError_is_pos_valid(e, s->line->length))
      { return NOX_BOOL_FALSE; }

    char* line_src = (char*)NOX_MEM_ALLOC(s->line->length + 1);
    if (line_src == NULL)
      { NoxError_free_source(s);
        return NOX_BOOL_FALSE; }

    char prefix[32];
    int prefix_len = snprintf(prefix, sizeof(prefix), "%d | ", e->line);
    if (prefix_len < 0)
      { NOX_MEM_FREE(line_src);
        NoxError_free_source(s);
        return NOX_BOOL_FALSE; }

    // line_src
    size_t j = 0;
    for ( size_t i = s->line->start; 
          i < s->line->length + s->line->start; 
          i++) {
      line_src[j] = s->src[i];
      j++;
    }
    line_src[j] = '\0';

    // column_msg
    char column_msg[64];

    int start = (e->column_start == 1)
      ? 0 : e->column_start;
    int end = (e->column_end == 0)
    ? (int) s->line->length + 1 : e->column_end;

    if (e->column_start == 1) {
      NOX_DEBUG_LOG(NOX_DEBUG_INFO,
        "RENDERER",
        "render_line",
        "column_start == 1\n"
      );

      // Ignore initial indentation
      while (
        line_src[start] == ' ' ||
        line_src[start] == '\t'
      ) { start++; }

      start += 1;
    }

    if (e->column_end == 0) {
      NOX_DEBUG_LOG(NOX_DEBUG_INFO,
        "RENDERER",
        "render_line",
        "column_end == 0\n"
      );

      // Reorganize end
      end = start + 1;
      while (
        line_src[end - 1] != ';' &&
        line_src[end - 1] != '\n' &&
        line_src[end - 1] != '\0'
      ) { end++; }
    }

    NOX_DEBUG_LOG(NOX_DEBUG_INFO,
      "RENDERER",
      "render_line",
      "start=%d | end=%d\n",
      start, end
    );

    if (start >= end) {
      NOX_DEBUG_LOG(NOX_DEBUG_INFO,
        "RENDERER",
        "render_line",
        "start >= end\n"
      );
      snprintf(
        column_msg, sizeof(column_msg),
        "%d", start
      );
    }
    else {
      NOX_DEBUG_LOG(NOX_DEBUG_INFO,
        "RENDERER",
        "render_line",
        "start < end\n"
      );
      snprintf(
        column_msg, sizeof(column_msg),
        "%d-%d", start, end
      );
    }

    if (e->severity == NOX_ERROR) {
      printf(
        "In file " \
        NOX_COLOR_FILE "'%s'" NOX_COLOR_RESET
        ", "
        NOX_COLOR_DIGITS "line %d, column %s:\n" NOX_COLOR_RESET
        NOX_COLOR_ERROR "%s:" NOX_COLOR_RESET
        " %s\n",
        e->filename,
        e->line,
        column_msg,
        NoxError_get_type(e),
        e->msg
      );
    }
    else {
      printf(
        "In file " \
        NOX_COLOR_FILE "'%s'" NOX_COLOR_RESET
        ", "
        NOX_COLOR_DIGITS "line %d, column %s:\n" NOX_COLOR_RESET
        NOX_COLOR_WARNING "%s:" NOX_COLOR_RESET
        " %s\n",
        e->filename,
        e->line,
        column_msg,
        NoxError_get_type(e),
        e->msg
      );
    }
    printf("%s%s\n", prefix, line_src);

    /*
    Colunas além do fim da linha (Nox_NEW_LINE/EOF) são
    limitadas ao tamanho real da linha. column_end == 0
    significa "até o fim da linha".
    */
    int line_len = (int)s->line->length;

    const char* line_color = (e->severity == NOX_ERROR)
      ? NOX_COLOR_ERROR
      : NOX_COLOR_WARNING;

    for (int i = 0; i < prefix_len; i++)
      { printf(" "); }

    int indent_end = 0;
    while (
      indent_end < line_len &&
      (line_src[indent_end] == ' ' ||
       line_src[indent_end] == '\t')
    ) { indent_end++; }

    int debug_indent = 0;
    int debug_highlight = 0;
    int debug_normal = 0;
    for (int col = 1; col <= line_len; col++) {
      if (col - 1 < indent_end) {
        debug_indent++;
        // Indentação não é marcada: repete o branco original.
        putchar(line_src[col]);
        continue;
      }

      if (col >= start && col < end) {
        debug_highlight++;
        printf("%s^", line_color);
        continue;
      }

      debug_normal++;
      printf("%s~", line_color);
    }

    // Erro em EOF/nova linha: marca a posição após o último caractere.
    if (start > line_len)
      { printf("%s^", line_color); }

    printf(NOX_COLOR_RESET "\n");
    NOX_MEM_FREE(line_src);

    NOX_DEBUG_LOG(NOX_DEBUG_INFO,
      "RENDERER",
      "render_line",
      "indent=%d | highlight=%d | normal=%d\n",
      debug_indent, debug_highlight, debug_normal
    );

    // Note rendering
    NOX_DEBUG_LOG(NOX_DEBUG_INFO,
      "RENDERER",
      "render_line",
      "verificando se existem notas"
    );
    if (e->notes != NULL &&
        e->notes->data != NULL &&
        e->notes->data->count > 0)
    {
      NOX_DEBUG_LOG(NOX_DEBUG_INFO,
        "", "",
        ": EXISTEM\n"
      );

      for (size_t k = 0; k < e->notes->data->count; k++) {
        NOX_DEBUG_LOG(NOX_DEBUG_INFO,
          "RENDERER",
          "render_line",
          "índice atual: %zu\n",
          k
        );
        NoxObject_error_note* note = *(NoxObject_error_note**)
          NoxDynaArr_get(e->notes->data, k);
        
        NOX_DEBUG_LOG(NOX_DEBUG_VERIFY,
          "RENDERER",
          "render_line",
          "nota: %p\n",
          (void*)note
        );

        if (note == NULL ||
            !NoxError_note_is_valid(note))
          { continue; }

        printf("  " \
        NOX_COLOR_NOTE "note:" NOX_COLOR_RESET \
        " %s\n", note->msg);

        if (note->line > 0) {
          NOX_DEBUG_LOG(NOX_DEBUG_INFO,
            "RENDERER",
            "render_line",
            "coletando source_line\n"
          );

          NoxObject_error_source_line* note_sl = 
            NoxError_get_source_line(src, note->line); 

          if (note_sl != NULL) {
            char note_prefix[32];
            int note_prefix_len = snprintf(
              note_prefix, sizeof(note_prefix),
              "  %d | ", note->line
            );
            if (note_prefix_len < 0)
              { note_prefix_len = 0; }

            char* note_src = (char*)
              NOX_MEM_ALLOC(note_sl->length + 1);
            if (note_src != NULL) {
              memcpy(
                note_src, 
                s->src + note_sl->start, 
                note_sl->length
              );
              note_src[note_sl->length] = '\0';

              printf("  "\
                NOX_COLOR_DIGITS "%d |" NOX_COLOR_RESET \
                " %s\n", note->line, note_src);
                NOX_MEM_FREE(note_src); 
            }

            if (note->column_start != -1) {
              int note_line_len = (int)note_sl->length;
              int note_col_start = note->column_start;
              int note_col_end = note->column_end;
              int note_span_end = (note_col_end > 0)
                ? note_col_end
                : note_line_len + 1;

              if (note_col_start > note_line_len + 1)
                { note_col_start = note_line_len + 1; }
              if (note_span_end > note_line_len + 1)
                { note_span_end = note_line_len + 1; }
              if (note_span_end <= note_col_start)
                { note_span_end = note_col_start + 1; }

              for (int i = 0; i < note_prefix_len; i++)
                { printf(" "); }

              int note_indent_end = 0;
              while (
                note_indent_end < note_line_len &&
                (s->src[note_sl->start + note_indent_end] == ' ' ||
                 s->src[note_sl->start + note_indent_end] == '\t')
              ) { note_indent_end++; }

              for (int col = 1; col <= note_line_len; col++) {
                if (
                  col >= note_col_start &&
                  col < note_span_end
                ) {
                  printf(NOX_COLOR_NOTE "^");
                }
                else if (col - 1 < note_indent_end) {
                  // Indentação não é marcada: repete o branco original.
                  putchar(s->src[note_sl->start + col - 1]);
                }
                else {
                  printf(NOX_COLOR_NOTE "-");
                }
              }

              if (note_col_start > note_line_len)
                { printf(NOX_COLOR_NOTE "^"); }

              printf(NOX_COLOR_RESET "\n");
            }
            NOX_MEM_FREE(note_sl);
          }
        }
      }
    }
    else {
      NOX_DEBUG_LOG(NOX_DEBUG_VERIFY,
        "","",
        ": NÃO EXISTEM\n"
      );
    }
    NOX_DEBUG_LOG(NOX_DEBUG_INFO,
      "", "","\n"
    );

    NoxError_free_source(s);
    return NOX_BOOL_TRUE;
  }