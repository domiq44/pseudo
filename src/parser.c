/**
 * @file parser.c
 * @brief Analyseur syntaxique du pseudo-code
 * @details Classifie les lignes, normalise les mots-clés anglais vers français,
 * parse les statements (assignation, condition, boucle, E/S) et résout les
 * blocs (IF/ELSE/ENDIF, WHILE/ENDWHILE, FOR/ENDFOR, REPEAT/UNTIL).
 */
#include "../include/app.h"
#include "../include/log.h"
#include "../include/parser.h"
#include "../include/utils.h"
#include <ctype.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void trim(char* str)
{
  char* start = str;
  while (*start && isspace((unsigned char) *start))
  {
    start++;
  }
  if (start != str)
  {
    memmove(str, start, strlen(start) + 1);
  }
  size_t len = strlen(str);
  while (len > 0 && isspace((unsigned char) str[len - 1]))
  {
    str[--len] = 0;
  }
}

static int contains_arrow_outside_string(const char* text)
{
  int in_string = 0;
  for (int idx = 0; text[idx]; idx++)
  {
    if (text[idx] == '"')
    {
      in_string = !in_string;
    }
    else if (!in_string && text[idx] == '<' && text[idx + 1] == '-')
    {
      return 1;
    }
  }
  return 0;
}

static int has_assignment_equals(const char* text)
{
  int in_string = 0;
  for (int idx = 0; text[idx]; idx++)
  {
    if (text[idx] == '"')
    {
      in_string = !in_string;
      continue;
    }
    if (in_string || text[idx] != '=')
    {
      continue;
    }
    int is_comparison = 0;
    if (idx > 0 && (text[idx - 1] == '<' || text[idx - 1] == '>' || text[idx - 1] == '=' ||
                    text[idx - 1] == '!'))
    {
      is_comparison = 1;
    }
    if (text[idx + 1] == '=')
    {
      is_comparison = 1;
    }
    if (!is_comparison)
    {
      return 1;
    }
  }
  return 0;
}

int classify(const char* line)
{
  char line_buf[512];
  safe_strcpy(line_buf, line, sizeof(line_buf));
  for (int i = 0; line_buf[i]; i++)
  {
    line_buf[i] = (char) tolower((unsigned char) line_buf[i]);
  }
  if (!strncmp(line_buf, "variable", 8) || !strncmp(line_buf, "variables", 9) ||
      !strncmp(line_buf, "declare", 7))
  {
    return ST_DECL;
  }
  if (!strncmp(line_buf, "pour", 4) || !strncmp(line_buf, "for", 3))
  {
    return ST_FOR;
  }
  /* Structural keywords are tested before assignment detection so that a
   * comparison using '=' inside a condition (e.g. "Si x = 1 Alors") is not
   * misclassified as an assignment. */
  if (!strncmp(line_buf, "si ", 3))
  {
    return ST_IF;
  }
  if (!strcmp(line_buf, "sinon"))
  {
    return ST_ELSE;
  }
  if (!strncmp(line_buf, "finsi", 5))
  {
    return ST_ENDIF;
  }
  if (!strncmp(line_buf, "tantque", 7))
  {
    return ST_WHILE;
  }
  if (!strncmp(line_buf, "fintantque", 10))
  {
    return ST_ENDWHILE;
  }
  if (!strncmp(line_buf, "finpour", 7) || !strncmp(line_buf, "next", 4))
  {
    return ST_ENDFOR;
  }
  if (!strncmp(line_buf, "repeter", 7) || !strncmp(line_buf, "repeat", 6))
  {
    return ST_REPEAT;
  }
  if (!strncmp(line_buf, "jusqu", 5) || !strncmp(line_buf, "until", 5))
  {
    return ST_UNTIL;
  }
  if (!strncmp(line_buf, "afficher", 8) || !strncmp(line_buf, "ecrire", 6) ||
      !strncmp(line_buf, "écrire", 6) || !strncmp(line_buf, "output", 6))
  {
    return ST_PRINT;
  }
  if (!strncmp(line_buf, "lire", 4) || !strncmp(line_buf, "read", 4))
  {
    return ST_INPUT;
  }
  if (contains_arrow_outside_string(line_buf))
  {
    return ST_ASSIGN;
  }
  if (has_assignment_equals(line_buf))
  {
    return ST_ASSIGN;
  }
  if (!strcmp(line_buf, "debut") || !strcmp(line_buf, "fin") ||
      !strncmp(line_buf, "algorithme", 10))
  {
    return ST_NOP;
  }
  return ST_NOP;
}

/* Rewrites English keywords to their French equivalents outside string
 * literals, into dst (always NUL-terminated, at most dst_size bytes). */
static void normalize_keywords(const char* src, char* dst, size_t dst_size)
{
  static const char* keys[][2] = {
      {"algorithm", "algorithme"},
      {"declare", "variable"},
      {"output", "afficher"},
      {"for", "pour"},
      {"from", "de"},
      {"to", "a"},
      {"next", "finpour"},
      {"begin", "debut"},
      {"end", "fin"},
      {"while", "tantque"},
      {"do", "faire"},
      {"if", "si"},
      {"then", "alors"},
      {"else", "sinon"},
      {"endif", "finsi"},
      {"endwhile", "fintantque"},
      {"endfor", "finpour"},
      {"repeat", "repeter"},
      {"until", "jusqu'a"},
      {"read", "lire"},
      {"step", "pas"},
      {NULL, NULL},
  };
  size_t norm_idx = 0;
  size_t char_idx = 0;
  int in_str = 0;
  size_t limit = dst_size > 100 ? dst_size - 100 : dst_size;
  while (src[char_idx] && norm_idx < limit)
  {
    if (src[char_idx] == '"')
    {
      in_str = !in_str;
      dst[norm_idx++] = src[char_idx++];
      continue;
    }
    if (in_str)
    {
      dst[norm_idx++] = src[char_idx++];
      continue;
    }
    int matched = 0;
    for (int k = 0; keys[k][0]; k++)
    {
      size_t key_len = strlen(keys[k][0]);
      if (!strncasecmp(src + char_idx, keys[k][0], key_len) &&
          !isalnum((unsigned char) src[char_idx + key_len]) && src[char_idx + key_len] != '_')
      {
        for (int j = 0; keys[k][1][j]; j++)
        {
          dst[norm_idx++] = keys[k][1][j];
        }
        char_idx += (int) key_len;
        matched = 1;
        break;
      }
    }
    if (!matched)
    {
      dst[norm_idx++] = src[char_idx++];
    }
  }
  dst[norm_idx] = 0;
}

void parse_program(App* app, const char* src)
{
  app->nstmts = 0;
  app->ncode = 0;
  app->nvars = 0;
  app->error_count = 0;
  /* split lines */
  /* original lines for display */
  static char orig_lines[MAX_LINES][512];
  int norig = 0;
  static char tmpo[MAX_FILE_SIZE];
  safe_strcpy(tmpo, src, sizeof(tmpo));
  char* save1 = NULL;
  char* orig_line = strtok_r(tmpo, "\n", &save1);
  while (orig_line && norig < MAX_LINES)
  {
    char token[512];
    strncpy(token, orig_line, 511);
    token[511] = 0;
    size_t len = strlen(token);
    while (len > 0 && (token[len - 1] == '\n' || token[len - 1] == '\r' ||
                       isspace((unsigned char) token[len - 1])))
    {
      token[--len] = 0;
    }
    safe_strcpy(orig_lines[norig++], token, sizeof(orig_lines[0]));
    orig_line = strtok_r(NULL, "\n", &save1);
  }
  /* normalize English pseudo-code keywords to French */
  static char norm[MAX_FILE_SIZE];
  normalize_keywords(src, norm, sizeof(norm));
  static char buf[MAX_FILE_SIZE];
  safe_strcpy(buf, norm, sizeof(buf));
  char* save2 = NULL;
  char* line = strtok_r(buf, "\n", &save2);
  while (line && app->nstmts < MAX_STMTS)
  {
    char tmp[512];
    strncpy(tmp, line, 511);
    tmp[511] = 0;
    char disp[512];
    if (app->ncode < norig && app->ncode >= 0 && app->ncode < MAX_LINES)
    {
      safe_strcpy(disp, orig_lines[app->ncode], sizeof(disp));
    }
    else
    {
      safe_strcpy(disp, tmp, sizeof(disp));
    }
    size_t disp_len = strlen(disp);
    while (disp_len > 0 && isspace((unsigned char) disp[disp_len - 1]))
    {
      disp[--disp_len] = 0;
    }
    trim(tmp);
    if (strlen(tmp) > 0)
    {
      int code_idx = app->ncode;
      if (code_idx >= 0 && code_idx < MAX_LINES)
      {
        safe_strcpy(app->code_lines[code_idx], disp, sizeof(app->code_lines[0]));
        app->ncode = code_idx + 1;
      }
      app->stmts[app->nstmts].type = classify(tmp);
      safe_strcpy(app->stmts[app->nstmts].raw, disp, sizeof(app->stmts[app->nstmts].raw));
      app->stmts[app->nstmts].jump = -1;
      app->stmts[app->nstmts].jump_false = -1;
      app->stmts[app->nstmts].repeat_idx = -1;
      app->stmts[app->nstmts].initialized = 0;
      memset(app->stmts[app->nstmts].var, 0, sizeof app->stmts[app->nstmts].var);
      memset(app->stmts[app->nstmts].expr, 0, sizeof app->stmts[app->nstmts].expr);
      memset(app->stmts[app->nstmts].cond, 0, sizeof app->stmts[app->nstmts].cond);
      memset(app->stmts[app->nstmts].start, 0, sizeof app->stmts[app->nstmts].start);
      memset(app->stmts[app->nstmts].end, 0, sizeof app->stmts[app->nstmts].end);
      memset(app->stmts[app->nstmts].vtype, 0, sizeof app->stmts[app->nstmts].vtype);
      app->stmts[app->nstmts].step = 1;
      char line_buf[512];
      safe_strcpy(line_buf, tmp, sizeof(line_buf));
      char low[512];
      safe_strcpy(low, tmp, sizeof(low));
      for (int lower_i = 0; low[lower_i]; lower_i++)
      {
        low[lower_i] = (char) tolower((unsigned char) low[lower_i]);
      }
      if (app->stmts[app->nstmts].type == ST_DECL)
      {
        safe_strcpy(app->stmts[app->nstmts].expr, tmp, sizeof(app->stmts[app->nstmts].expr));
      }
      else if (app->stmts[app->nstmts].type == ST_ASSIGN)
      {
        char* arrow = strstr(tmp, "<-");
        if (arrow)
        {
          *arrow = 0;
          char var[64];
          safe_strcpy(var, tmp, sizeof(var));
          trim(var);
          safe_strcpy(app->stmts[app->nstmts].var, var, sizeof(app->stmts[app->nstmts].var));
          char* expr_ptr = arrow + 2;
          trim(expr_ptr);
          safe_strcpy(app->stmts[app->nstmts].expr, expr_ptr, sizeof(app->stmts[app->nstmts].expr));
        }
        else
        {
          char* eq_pos = strchr(tmp, '=');
          if (eq_pos)
          {
            *eq_pos = 0;
            char var[64];
            safe_strcpy(var, tmp, sizeof(var));
            trim(var);
            safe_strcpy(app->stmts[app->nstmts].var, var, sizeof(app->stmts[app->nstmts].var));
            char* expr_ptr = eq_pos + 1;
            trim(expr_ptr);
            safe_strcpy(app->stmts[app->nstmts].expr, expr_ptr,
                        sizeof(app->stmts[app->nstmts].expr));
          }
        }
      }
      else if (app->stmts[app->nstmts].type == ST_IF)
      {
        char token[512];
        safe_strcpy(token, tmp, sizeof(token));
        char* parse_ptr = token;
        while (*parse_ptr && !isspace((unsigned char) *parse_ptr))
        {
          parse_ptr++;
        }
        while (*parse_ptr && isspace((unsigned char) *parse_ptr))
        {
          parse_ptr++;
        }
        char* alors_ptr = strstr(low, "alors");
        ptrdiff_t off = alors_ptr ? (alors_ptr - low) : (ptrdiff_t) strlen(low);
        ptrdiff_t startidx = parse_ptr - token;
        int condlen = (int) (off - startidx);
        if (condlen < 0)
        {
          condlen = 0;
        }
        char cond[512];
        strncpy(cond, token + startidx, condlen);
        cond[condlen] = 0;
        trim(cond);
        safe_strcpy(app->stmts[app->nstmts].cond, cond, sizeof(app->stmts[app->nstmts].cond));
      }
      else if (app->stmts[app->nstmts].type == ST_WHILE)
      {
        char low2[512];
        safe_strcpy(low2, low, sizeof(low2));
        char* faire_ptr = strstr(low2, "faire");
        ptrdiff_t off = faire_ptr ? (faire_ptr - low2) : (ptrdiff_t) strlen(low2);
        char* parse_ptr = tmp;
        while (*parse_ptr && !isspace((unsigned char) *parse_ptr))
        {
          parse_ptr++;
        }
        while (*parse_ptr && isspace((unsigned char) *parse_ptr))
        {
          parse_ptr++;
        }
        ptrdiff_t startidx = parse_ptr - tmp;
        int condlen = (int) (off - startidx);
        if (condlen < 0)
        {
          condlen = 0;
        }
        char cond[512];
        strncpy(cond, tmp + startidx, condlen);
        cond[condlen] = 0;
        trim(cond);
        safe_strcpy(app->stmts[app->nstmts].cond, cond, sizeof(app->stmts[app->nstmts].cond));
      }
      else if (app->stmts[app->nstmts].type == ST_FOR)
      {
        char token[512];
        safe_strcpy(token, tmp, sizeof(token));
        char* parse_ptr = token;
        while (*parse_ptr && !isspace((unsigned char) *parse_ptr))
        {
          parse_ptr++;
        }
        while (*parse_ptr && isspace((unsigned char) *parse_ptr))
        {
          parse_ptr++;
        }
        char var[64];
        int var_idx = 0;
        while (*parse_ptr && !isspace((unsigned char) *parse_ptr))
        {
          if (var_idx < (int) sizeof(var) - 1)
          {
            var[var_idx++] = *parse_ptr;
          }
          parse_ptr++;
        }
        var[var_idx] = 0;
        safe_strcpy(app->stmts[app->nstmts].var, var, sizeof(app->stmts[app->nstmts].var));
        while (*parse_ptr && isspace((unsigned char) *parse_ptr))
        {
          parse_ptr++;
        }
        if (*parse_ptr == '<')
        {
          parse_ptr++;
          if (*parse_ptr == '-')
          {
            parse_ptr++;
          }
        }
        while (*parse_ptr && isspace((unsigned char) *parse_ptr))
        {
          parse_ptr++;
        }
        if (!strncasecmp(parse_ptr, "de", 2))
        {
          parse_ptr += 2;
          while (*parse_ptr && isspace((unsigned char) *parse_ptr))
          {
            parse_ptr++;
          }
        }
        char start[128];
        var_idx = 0;
        while (*parse_ptr)
        {
          if ((*parse_ptr == ' ' || *parse_ptr == '\t') &&
              (parse_ptr[1] == 't' || parse_ptr[1] == 'T') &&
              (parse_ptr[2] == 'o' || parse_ptr[2] == 'O') &&
              (parse_ptr[3] == ' ' || parse_ptr[3] == '\t' || parse_ptr[3] == 0))
          {
            break;
          }
          if ((*parse_ptr == ' ' || *parse_ptr == '\t') &&
              (parse_ptr[1] == 'a' || parse_ptr[1] == 'A') &&
              (parse_ptr[2] == ' ' || parse_ptr[2] == '\t' || parse_ptr[2] == 0))
          {
            break;
          }
          if ((*parse_ptr == ' ' || *parse_ptr == '\t') &&
              (parse_ptr[1] == 'p' || parse_ptr[1] == 'P') &&
              (parse_ptr[2] == 'a' || parse_ptr[2] == 'A') &&
              (parse_ptr[3] == 's' || parse_ptr[3] == 'S') &&
              (parse_ptr[4] == ' ' || parse_ptr[4] == '\t' || parse_ptr[4] == 0))
          {
            break;
          }
          if (var_idx < (int) sizeof(start) - 1)
          {
            start[var_idx++] = *parse_ptr;
          }
          parse_ptr++;
        }
        start[var_idx] = 0;
        trim(start);
        safe_strcpy(app->stmts[app->nstmts].start, start, sizeof(app->stmts[app->nstmts].start));
        while (*parse_ptr && isspace((unsigned char) *parse_ptr))
        {
          parse_ptr++;
        }
        if (!strncasecmp(parse_ptr, "to", 2))
        {
          parse_ptr += 2;
        }
        else if (*parse_ptr == 'a' || *parse_ptr == 'A')
        {
          parse_ptr++;
        }
        while (*parse_ptr && isspace((unsigned char) *parse_ptr))
        {
          parse_ptr++;
        }
        char end[128];
        var_idx = 0;
        while (*parse_ptr)
        {
          if ((*parse_ptr == ' ' || *parse_ptr == '\t') &&
              (parse_ptr[1] == 'p' || parse_ptr[1] == 'P') &&
              (parse_ptr[2] == 'a' || parse_ptr[2] == 'A') &&
              (parse_ptr[3] == 's' || parse_ptr[3] == 'S') &&
              (parse_ptr[4] == ' ' || parse_ptr[4] == '\t' || parse_ptr[4] == 0))
          {
            break;
          }
          if (var_idx < (int) sizeof(end) - 1)
          {
            end[var_idx++] = *parse_ptr;
          }
          parse_ptr++;
        }
        end[var_idx] = 0;
        trim(end);
        safe_strcpy(app->stmts[app->nstmts].end, end, sizeof(app->stmts[app->nstmts].end));
        while (*parse_ptr && isspace((unsigned char) *parse_ptr))
        {
          parse_ptr++;
        }
        if ((*parse_ptr == 'p' || *parse_ptr == 'P') &&
            (parse_ptr[1] == 'a' || parse_ptr[1] == 'A') &&
            (parse_ptr[2] == 's' || parse_ptr[2] == 'S'))
        {
          parse_ptr += 3;
          while (*parse_ptr && isspace((unsigned char) *parse_ptr))
          {
            parse_ptr++;
          }
          char step_str[32];
          var_idx = 0;
          while (*parse_ptr && !isspace((unsigned char) *parse_ptr) && var_idx < 31)
          {
            step_str[var_idx++] = *parse_ptr++;
          }
          step_str[var_idx] = 0;
          trim(step_str);
          char* step_end = NULL;
          long step_val = strtol(step_str, &step_end, 10);
          if (step_end == step_str || (step_end && *step_end != '\0'))
          {
            log_error("invalid FOR step: %s", step_str);
            app->error_count++;
            step_val = 1;
          }
          else if (step_val > INT_MAX || step_val < INT_MIN)
          {
            log_error("FOR step out of range: %s", step_str);
            app->error_count++;
            step_val = step_val > INT_MAX ? INT_MAX : INT_MIN;
          }
          app->stmts[app->nstmts].step = (int) step_val;
          if (app->stmts[app->nstmts].step == 0)
          {
            /* A zero step would never progress: count an error and fall
             * back to 1 so execution still terminates. */
            log_error("FOR step cannot be zero");
            app->error_count++;
            app->stmts[app->nstmts].step = 1;
          }
        }
        char* faire_ptr = strstr(low, "faire");
        if (faire_ptr)
        {
        }
        char end_expr[128];
        safe_strcpy(end_expr, app->stmts[app->nstmts].end, sizeof(end_expr));
        char end_lower[128];
        safe_strcpy(end_lower, end_expr, sizeof(end_lower));
        for (int k = 0; end_lower[k]; k++)
        {
          end_lower[k] = (char) tolower((unsigned char) end_lower[k]);
        }
        char* faire_idx = strstr(end_lower, "faire");
        if (faire_idx)
        {
          end_expr[faire_idx - end_lower] = 0;
          trim(end_expr);
          safe_strcpy(app->stmts[app->nstmts].end, end_expr, sizeof(app->stmts[app->nstmts].end));
        }
      }
      else if (app->stmts[app->nstmts].type == ST_PRINT)
      {
        char* parse_ptr = tmp;
        while (*parse_ptr && !isspace((unsigned char) *parse_ptr))
        {
          parse_ptr++;
        }
        while (*parse_ptr && isspace((unsigned char) *parse_ptr))
        {
          parse_ptr++;
        }
        safe_strcpy(app->stmts[app->nstmts].expr, parse_ptr, sizeof(app->stmts[app->nstmts].expr));
      }
      else if (app->stmts[app->nstmts].type == ST_INPUT)
      {
        char* parse_ptr = tmp;
        while (*parse_ptr && !isspace((unsigned char) *parse_ptr))
        {
          parse_ptr++;
        }
        while (*parse_ptr && isspace((unsigned char) *parse_ptr))
        {
          parse_ptr++;
        }
        safe_strcpy(app->stmts[app->nstmts].var, parse_ptr, sizeof(app->stmts[app->nstmts].var));
      }
      else if (app->stmts[app->nstmts].type == ST_UNTIL)
      {
        char* parse_ptr = tmp;
        while (*parse_ptr && !isspace((unsigned char) *parse_ptr))
        {
          parse_ptr++;
        }
        while (*parse_ptr && isspace((unsigned char) *parse_ptr))
        {
          parse_ptr++;
        }
        if (!strncasecmp(parse_ptr, "a", 1))
        {
          parse_ptr++;
        }
        while (*parse_ptr && isspace((unsigned char) *parse_ptr))
        {
          parse_ptr++;
        }
        safe_strcpy(app->stmts[app->nstmts].cond, parse_ptr, sizeof(app->stmts[app->nstmts].cond));
      }
      app->nstmts++;
    }
    line = strtok_r(NULL, "\n", &save2);
  }
  if (line)
  {
    log_error("too many statements (MAX_STMTS exceeded)");
    app->error_count++;
  }

  /* Block matching with validation: a typed stack ensures each closer matches
   * the innermost opener. Orphan, crossed or unclosed blocks are reported via
   * error_count/log_error and leave jump fields at -1; the VM guards against
   * those values so execution terminates instead of jumping to stmts[-1]. */
  enum
  {
    MAX_BLOCK_STACK = 1024,
  };
  int block_stack[MAX_BLOCK_STACK];
  StmtType block_stack_types[MAX_BLOCK_STACK];
  int block_stack_ptr = 0;
  for (int stmt_idx = 0; stmt_idx < app->nstmts; stmt_idx++)
  {
    StmtType stmt_type = app->stmts[stmt_idx].type;
    if (stmt_type == ST_IF || stmt_type == ST_WHILE || stmt_type == ST_FOR ||
        stmt_type == ST_REPEAT)
    {
      if (block_stack_ptr >= MAX_BLOCK_STACK)
      {
        log_error("line %d: too many nested blocks", stmt_idx + 1);
        app->error_count++;
      }
      else
      {
        block_stack[block_stack_ptr] = stmt_idx;
        block_stack_types[block_stack_ptr] = stmt_type;
        block_stack_ptr++;
      }
    }
    else if (stmt_type == ST_ELSE)
    {
      if (block_stack_ptr == 0 || block_stack_types[block_stack_ptr - 1] != ST_IF ||
          app->stmts[block_stack[block_stack_ptr - 1]].jump >= 0)
      {
        log_error("line %d: Sinon without matching Si", stmt_idx + 1);
        app->error_count++;
      }
      else
      {
        app->stmts[block_stack[block_stack_ptr - 1]].jump = stmt_idx;
      }
    }
    else if (stmt_type == ST_ENDIF)
    {
      if (block_stack_ptr == 0 || block_stack_types[block_stack_ptr - 1] != ST_IF)
      {
        log_error("line %d: FinSi without matching Si", stmt_idx + 1);
        app->error_count++;
      }
      else
      {
        int if_idx = block_stack[--block_stack_ptr];
        int else_idx = app->stmts[if_idx].jump;
        if (else_idx >= 0 && app->stmts[else_idx].type == ST_ELSE)
        {
          app->stmts[if_idx].jump_false = else_idx + 1;
          app->stmts[else_idx].jump = stmt_idx + 1;
        }
        else
        {
          app->stmts[if_idx].jump_false = stmt_idx + 1;
        }
      }
    }
    else if (stmt_type == ST_ENDWHILE)
    {
      if (block_stack_ptr == 0 || block_stack_types[block_stack_ptr - 1] != ST_WHILE)
      {
        log_error("line %d: FinTantQue without matching TantQue", stmt_idx + 1);
        app->error_count++;
      }
      else
      {
        int while_idx = block_stack[--block_stack_ptr];
        app->stmts[while_idx].jump_false = stmt_idx + 1;
        app->stmts[stmt_idx].jump = while_idx;
      }
    }
    else if (stmt_type == ST_ENDFOR)
    {
      if (block_stack_ptr == 0 || block_stack_types[block_stack_ptr - 1] != ST_FOR)
      {
        log_error("line %d: FinPour without matching Pour", stmt_idx + 1);
        app->error_count++;
      }
      else
      {
        int for_idx = block_stack[--block_stack_ptr];
        app->stmts[for_idx].initialized = 0;
        app->stmts[for_idx].jump_false = stmt_idx + 1;
        app->stmts[stmt_idx].jump = for_idx;
      }
    }
    else if (stmt_type == ST_UNTIL)
    {
      if (block_stack_ptr == 0 || block_stack_types[block_stack_ptr - 1] != ST_REPEAT)
      {
        log_error("line %d: Jusqu'a without matching Repeter", stmt_idx + 1);
        app->error_count++;
      }
      else
      {
        int repeat_idx = block_stack[--block_stack_ptr];
        app->stmts[stmt_idx].jump = repeat_idx + 1;
        app->stmts[stmt_idx].repeat_idx = repeat_idx;
      }
    }
  }
  while (block_stack_ptr > 0)
  {
    int open_idx = block_stack[--block_stack_ptr];
    log_error("line %d: unclosed block: %s", open_idx + 1, app->stmts[open_idx].raw);
    app->error_count++;
  }
  /* The last statement must close the program (Fin/End). Without it, a
   * block-exit jump targets one past the last statement, and a finished
   * FOR loop would fall back into its body until the step budget stops
   * it instead of terminating. */
  int has_final_fin = 0;
  if (app->nstmts > 0)
  {
    Stmt* last = &app->stmts[app->nstmts - 1];
    if (last->type == ST_NOP)
    {
      char lowered[512];
      safe_strcpy(lowered, last->raw, sizeof(lowered));
      trim(lowered);
      for (int lower_idx = 0; lowered[lower_idx]; lower_idx++)
      {
        lowered[lower_idx] = (char) tolower((unsigned char) lowered[lower_idx]);
      }
      has_final_fin = !strcmp(lowered, "fin") || !strcmp(lowered, "end");
    }
  }
  if (!has_final_fin)
  {
    log_error("missing final Fin/End");
    app->error_count++;
  }
}