/**
 * @file vm.c
 * @brief Machine virtuelle d'exécution du pseudo-code
 * @details Implémente step_one() pour exécuter pas à pas les statements,
 * gère les variables, les boucles, les conditions et les entrées/sorties.
 */
#include "../include/app.h"
#include "../include/expr.h"
#include "../include/log.h"
#include "../include/utils.h"
#include "../include/vm.h"
#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

Var* find_var(App* app, const char* name)
{
  for (int var_idx = 0; var_idx < app->nvars; var_idx++)
  {
    if (!strcmp(app->vars[var_idx].name, name))
    {
      return &app->vars[var_idx];
    }
  }
  return NULL;
}

Var* add_var(App* app, const char* name, VType type)
{
  Var* var_ptr = find_var(app, name);
  if (var_ptr)
  {
    var_ptr->type = type;
    if (type == V_INT)
    {
      var_ptr->val.type = V_INT;
    }
    else if (type == V_DOUBLE)
    {
      var_ptr->val.type = V_DOUBLE;
    }
    else if (type == V_STR)
    {
      var_ptr->val.type = V_STR;
    }
    else
    {
      var_ptr->val.type = V_BOOL;
    }
    return var_ptr;
  }
  if (app->nvars >= MAX_VARS)
  {
    return NULL;
  }
  var_ptr = &app->vars[app->nvars++];
  safe_strcpy(var_ptr->name, name, sizeof(var_ptr->name));
  var_ptr->type = type;
  var_ptr->defined = 0;
  memset(&var_ptr->val, 0, sizeof var_ptr->val);
  if (type == V_INT)
  {
    var_ptr->val.type = V_INT;
  }
  else if (type == V_DOUBLE)
  {
    var_ptr->val.type = V_DOUBLE;
  }
  else if (type == V_STR)
  {
    var_ptr->val.type = V_STR;
  }
  else
  {
    var_ptr->val.type = V_BOOL;
  }
  return var_ptr;
}

static VType type_from_str(const char* type_str)
{
  char lower_type[64];
  safe_strcpy(lower_type, type_str, sizeof(lower_type));
  for (int char_idx = 0; lower_type[char_idx]; char_idx++)
  {
    lower_type[char_idx] = (char) tolower((unsigned char) lower_type[char_idx]);
  }
  if (strstr(lower_type, "entier") || strstr(lower_type, "integer"))
  {
    return V_INT;
  }
  /* Both accented and unaccented spellings are accepted (UTF-8 literals):
   * francophone users naturally write réel/chaîne/booléen. */
  if (strstr(lower_type, "reel") || strstr(lower_type, "réel") || strstr(lower_type, "real") ||
      strstr(lower_type, "double"))
  {
    return V_DOUBLE;
  }
  if (strstr(lower_type, "chaine") || strstr(lower_type, "chaîne") ||
      strstr(lower_type, "string") || strstr(lower_type, "caractere") ||
      strstr(lower_type, "caractère"))
  {
    return V_STR;
  }
  if (strstr(lower_type, "booleen") || strstr(lower_type, "booléen") ||
      strstr(lower_type, "boolean"))
  {
    return V_BOOL;
  }
  return V_INT;
}

static void append_result(App* app, const char* str)
{
  /* Count a truncation only once: after the buffer is full, further
   * appends are dropped silently instead of flooding error_count. */
  if (app->results_truncated)
  {
    return;
  }
  int truncated = safe_strcat(app->results, str, sizeof(app->results)) != 0;
  if (safe_strcat(app->results, "\n", sizeof(app->results)) != 0)
  {
    truncated = 1;
  }
  if (truncated)
  {
    app->results_truncated = 1;
    log_error("Result buffer truncated");
    app->error_count++;
  }
}

/* Truthiness of a condition value. Booleans, integers and reals are
 * accepted (0 is false); a string condition is a type error. */
static int value_truth(App* app, Value cond_val)
{
  if (cond_val.type == V_BOOL)
  {
    return cond_val.b;
  }
  if (cond_val.type == V_INT)
  {
    return cond_val.i != 0;
  }
  if (cond_val.type == V_DOUBLE)
  {
    return cond_val.d != 0;
  }
  log_error("type error: string used as a condition");
  app->error_count++;
  return 0;
}

static const char* type_name(VType type)
{
  if (type == V_INT)
  {
    return "entier/integer";
  }
  if (type == V_DOUBLE)
  {
    return "reel/real";
  }
  if (type == V_STR)
  {
    return "chaine/string";
  }
  return "booleen/boolean";
}

/* Assigns val to a declared variable, applying only lossless conversions:
 * integer -> real promotion, and a real with an integral value in int
 * range -> integer. Any other type combination is a type error: the
 * variable keeps its previous value and error_count is incremented.
 * Returns 1 when the assignment happened. */
static int assign_value(App* app, Var* var_ptr, Value val)
{
  VType declared = var_ptr->type;
  int accepted = 0;
  Value converted = val;
  if (declared == val.type)
  {
    accepted = 1;
  }
  else if (declared == V_INT && val.type == V_DOUBLE && val.d >= INT_MIN && val.d <= INT_MAX &&
           val.d == (double) (int) val.d)
  {
    memset(&converted, 0, sizeof converted);
    converted.type = V_INT;
    converted.i = (int) val.d;
    accepted = 1;
  }
  else if (declared == V_DOUBLE && val.type == V_INT)
  {
    memset(&converted, 0, sizeof converted);
    converted.type = V_DOUBLE;
    converted.d = val.i;
    accepted = 1;
  }
  if (!accepted)
  {
    log_error("type error: cannot assign %s to variable %s of type %s", type_name(val.type),
              var_ptr->name, type_name(declared));
    app->error_count++;
    return 0;
  }
  var_ptr->val = converted;
  var_ptr->defined = 1;
  return 1;
}

static void zero_var_value(Var* var_ptr)
{
  memset(&var_ptr->val, 0, sizeof var_ptr->val);
  var_ptr->val.type = var_ptr->type;
}

void reset_exec(App* app)
{
  app->nvars = 0;
  app->pc = 0;
  app->running = 1;
  app->paused = 0;
  app->steps = 0;
  app->results_truncated = 0;
  app->results[0] = 0;
  for (int stmt_idx = 0; stmt_idx < app->nstmts; stmt_idx++)
  {
    app->stmts[stmt_idx].initialized = 0;
  }
}

static void step_input(App* app, Stmt* stmt)
{
  Var* var_ptr = find_var(app, stmt->var);
  if (!var_ptr)
  {
    var_ptr = add_var(app, stmt->var, V_INT);
  }
  if (!var_ptr)
  {
    log_error("too many variables: %s", stmt->var);
    app->error_count++;
    app->pc++;
    return;
  }
  char buf[MAX_STR];
  buf[0] = 0;
  int have_input = 1;
  if (app->batch)
  {
    if (!fgets(buf, MAX_STR - 1, stdin))
    {
      have_input = 0;
    }
    size_t blen = strlen(buf);
    while (blen > 0 && (buf[blen - 1] == '\n' || buf[blen - 1] == '\r'))
    {
      buf[--blen] = 0;
    }
  }
  else
  {
    echo();
    curs_set(1);
    mvprintw(getmaxy(stdscr) - 1, 0, "Input %s: ", stmt->var);
    clrtoeol();
    getnstr(buf, MAX_STR - 1);
    noecho();
    curs_set(0);
  }
  if (!have_input)
  {
    /* EOF is fatal: continuing would re-read EOF forever (assigning the
     * zero value each time) until the step budget finally stops the
     * program with a flood of repeated errors. */
    log_error("Lire: premature end of input");
    app->error_count++;
    zero_var_value(var_ptr);
    var_ptr->defined = 1;
    app->pc++;
    app->running = 0;
    return;
  }
  if (var_ptr->type == V_STR)
  {
    var_ptr->val.type = V_STR;
    safe_strcpy(var_ptr->val.s, buf, sizeof(var_ptr->val.s));
  }
  else if (var_ptr->type == V_DOUBLE)
  {
    /* French decimal comma is accepted: 3,14 reads as 3.14. */
    for (int char_idx = 0; buf[char_idx]; char_idx++)
    {
      if (buf[char_idx] == ',')
      {
        buf[char_idx] = '.';
      }
    }
    char* endptr = NULL;
    errno = 0;
    double dval = strtod(buf, &endptr);
    while (endptr && *endptr && isspace((unsigned char) *endptr))
    {
      endptr++;
    }
    if (endptr == buf || (endptr && *endptr != '\0') || errno == ERANGE)
    {
      log_error("Lire: invalid real input: %s", buf);
      app->error_count++;
      dval = 0;
    }
    var_ptr->val.type = V_DOUBLE;
    var_ptr->val.d = dval;
  }
  else if (var_ptr->type == V_BOOL)
  {
    char lowered[MAX_STR];
    safe_strcpy(lowered, buf, sizeof(lowered));
    for (int char_idx = 0; lowered[char_idx]; char_idx++)
    {
      lowered[char_idx] = (char) tolower((unsigned char) lowered[char_idx]);
    }
    int bool_val;
    if (!strcmp(lowered, "vrai") || !strcmp(lowered, "true"))
    {
      bool_val = 1;
    }
    else if (!strcmp(lowered, "faux") || !strcmp(lowered, "false"))
    {
      bool_val = 0;
    }
    else
    {
      char* endptr = NULL;
      errno = 0;
      long int_val = strtoll(buf, &endptr, 10);
      while (endptr && endptr < buf + sizeof(buf) && *endptr && isspace((unsigned char) *endptr))
      {
        endptr++;
      }
      if (endptr == buf || (endptr && *endptr != '\0') || errno == ERANGE)
      {
        log_error("Lire: invalid boolean input: %s", buf);
        app->error_count++;
        int_val = 0;
      }
      bool_val = (int_val != 0);
    }
    var_ptr->val.type = V_BOOL;
    var_ptr->val.b = bool_val;
  }
  else
  {
    char* endptr = NULL;
    errno = 0;
    long long int_val = strtoll(buf, &endptr, 10);
    while (endptr && *endptr && isspace((unsigned char) *endptr))
    {
      endptr++;
    }
    if (endptr == buf || (endptr && *endptr != '\0') || errno == ERANGE)
    {
      log_error("Lire: invalid integer input: %s", buf);
      app->error_count++;
      int_val = 0;
    }
    else if (int_val > INT_MAX || int_val < INT_MIN)
    {
      log_error("Lire: integer overflow: %s", buf);
      app->error_count++;
      int_val = int_val > INT_MAX ? INT_MAX : INT_MIN;
    }
    var_ptr->val.type = V_INT;
    var_ptr->val.i = (int) int_val;
  }
  var_ptr->defined = 1;
  app->pc++;
}

int step_one(App* app)
{
  if (app->pc < 0 || app->pc >= app->nstmts)
  {
    app->running = 0;
    return 0;
  }
  if (!app->running)
  {
    return 0;
  }
  if (app->max_steps > 0)
  {
    if (app->steps >= app->max_steps)
    {
      log_error("step limit exceeded (%ld steps)", app->max_steps);
      app->error_count++;
      app->running = 0;
      return 0;
    }
    app->steps++;
  }
  Stmt* stmt = &app->stmts[app->pc];
  switch (stmt->type)
  {
  case ST_DECL:
  {
    char tmp[512];
    safe_strcpy(tmp, stmt->raw, sizeof(tmp));
    char* colon = strchr(tmp, ':');
    if (colon)
    {
      *colon = 0;
      char* names = tmp;
      char* type_ptr = colon + 1;
      while (*type_ptr && isspace((unsigned char) *type_ptr))
      {
        type_ptr++;
      }
      char* name_ptr = names;
      while (*name_ptr && !isspace((unsigned char) *name_ptr))
      {
        name_ptr++;
      }
      while (*name_ptr && isspace((unsigned char) *name_ptr))
      {
        name_ptr++;
      }
      char* save_decl_ptr = NULL;
      char* token = strtok_r(name_ptr, ",", &save_decl_ptr);
      while (token)
      {
        while (*token && isspace((unsigned char) *token))
        {
          token++;
        }
        char* end_ptr = token + strlen(token) - 1;
        while (end_ptr > token && isspace((unsigned char) *end_ptr))
        {
          *end_ptr-- = 0;
        }
        if (strlen(token) > 0 && !add_var(app, token, type_from_str(type_ptr)))
        {
          log_error("too many variables: %s", token);
          app->error_count++;
        }
        token = strtok_r(NULL, ",", &save_decl_ptr);
      }
    }
    app->pc++;
    break;
  }
  case ST_ASSIGN:
  {
    Var* var_ptr = find_var(app, stmt->var);
    if (!var_ptr && app->strict_vars)
    {
      log_error("Assignment to undeclared variable: %s", stmt->var);
      app->error_count++;
      app->pc++;
      break;
    }
    Value val = eval_expr(app, stmt->expr);
    if (!var_ptr)
    {
      /* Implicit declaration (non-strict mode): adopt the value's type. */
      var_ptr = add_var(app, stmt->var, val.type);
      if (!var_ptr)
      {
        log_error("too many variables: %s", stmt->var);
        app->error_count++;
        app->pc++;
        break;
      }
      var_ptr->val = val;
      var_ptr->defined = 1;
      break;
    }
    assign_value(app, var_ptr, val);
    app->pc++;
    break;
  }
  case ST_IF:
  {
    Value cond_val = eval_expr(app, stmt->cond);
    int truth = value_truth(app, cond_val);
    if (!truth)
    {
      /* jump_false is -1 for an unclosed block (reported at parse time):
       * fall through instead of jumping to stmts[-1]. */
      app->pc = stmt->jump_false >= 0 ? stmt->jump_false : app->pc + 1;
    }
    else
    {
      app->pc++;
    }
    break;
  }
  case ST_ELSE:
  {
    /* jump stays -1 for an orphan Sinon (reported at parse time). */
    app->pc = stmt->jump >= 0 ? stmt->jump : app->pc + 1;
    break;
  }
  case ST_ENDIF:
    app->pc++;
    break;
  case ST_WHILE:
  {
    Value cond_val = eval_expr(app, stmt->cond);
    int truth = value_truth(app, cond_val);
    if (!truth)
    {
      /* jump_false is -1 for an unclosed block (reported at parse time):
       * fall through instead of jumping to stmts[-1]. */
      app->pc = stmt->jump_false >= 0 ? stmt->jump_false : app->pc + 1;
    }
    else
    {
      app->pc++;
    }
    break;
  }
  case ST_ENDWHILE:
  {
    /* jump stays -1 for an orphan FinTantQue (reported at parse time). */
    int while_idx = stmt->jump;
    if (while_idx >= 0)
    {
      /* Reset FOR initialized flags in the loop body so nested FOR loops
       * re-initialize when the outer WHILE restarts. */
      for (int k = while_idx + 1; k < app->pc; k++)
      {
        if (app->stmts[k].type == ST_FOR)
        {
          app->stmts[k].initialized = 0;
        }
      }
    }
    app->pc = while_idx >= 0 ? while_idx : app->pc + 1;
    break;
  }
  case ST_FOR:
  {
    Var* var_ptr = find_var(app, stmt->var);
    if (!var_ptr)
    {
      if (app->strict_vars)
      {
        log_error("FOR loop variable undeclared: %s", stmt->var);
        app->error_count++;
        app->pc = stmt->jump_false;
        break;
      }
      var_ptr = add_var(app, stmt->var, V_INT);
    }
    if (!stmt->initialized)
    {
      Value start_val = eval_expr(app, stmt->start);
      if (!assign_value(app, var_ptr, start_val))
      {
        app->pc = (stmt->jump_false >= 0) ? stmt->jump_false : app->pc + 1;
        break;
      }
      stmt->initialized = 1;
    }
    Value end_val = eval_expr(app, stmt->end);
    int end_int;
    if (end_val.type == V_INT)
    {
      end_int = end_val.i;
    }
    else if (end_val.type == V_DOUBLE && end_val.d >= INT_MIN && end_val.d <= INT_MAX &&
             end_val.d == (double) (int) end_val.d)
    {
      end_int = (int) end_val.d;
    }
    else
    {
      log_error("type error: FOR end bound is not an integer");
      app->error_count++;
      app->pc = (stmt->jump_false >= 0) ? stmt->jump_false : app->pc + 1;
      break;
    }
    int var_int;
    if (var_ptr->val.type == V_INT)
    {
      var_int = var_ptr->val.i;
    }
    else if (var_ptr->val.type == V_DOUBLE)
    {
      var_int = (int) var_ptr->val.d;
    }
    else
    {
      /* Reading .i/.d here would reinterpret inactive union bytes. */
      log_error("type error: FOR loop variable %s is not numeric", var_ptr->name);
      app->error_count++;
      app->pc = (stmt->jump_false >= 0) ? stmt->jump_false : app->pc + 1;
      break;
    }
    int step = stmt->step;
    int done = (step >= 0) ? (var_int > end_int) : (var_int < end_int);
    if (done)
    {
      if (stmt->jump_false >= 0)
      {
        app->pc = stmt->jump_false;
      }
      else
      {
        app->pc++;
      }
    }
    else
    {
      app->pc++;
    }
    break;
  }
  case ST_ENDFOR:
  {
    int for_idx = stmt->jump;
    if (for_idx >= 0 && for_idx < app->nstmts)
    {
      Var* loop_var = find_var(app, app->stmts[for_idx].var);
      int abort_loop = 0;
      if (loop_var)
      {
        if (loop_var->val.type == V_INT)
        {
          long long next_val = (long long) loop_var->val.i + app->stmts[for_idx].step;
          if (next_val > INT_MAX || next_val < INT_MIN)
          {
            log_error("integer overflow in FOR loop variable %s", loop_var->name);
            app->error_count++;
            abort_loop = 1;
          }
          else
          {
            loop_var->val.i = (int) next_val;
          }
        }
        else if (loop_var->val.type == V_DOUBLE)
        {
          loop_var->val.d += app->stmts[for_idx].step;
        }
        else
        {
          log_error("type error: FOR loop variable %s is not numeric", loop_var->name);
          app->error_count++;
          abort_loop = 1;
        }
      }
      if (abort_loop)
      {
        app->pc++;
        break;
      }
      for (int k = for_idx + 1; k <= app->pc; k++)
      {
        if (app->stmts[k].type == ST_FOR)
        {
          app->stmts[k].initialized = 0;
        }
      }
      app->pc = for_idx;
    }
    else
    {
      app->pc++;
    }
    break;
  }
  case ST_REPEAT:
    app->pc++;
    break;
  case ST_UNTIL:
  {
    Value cond_val = eval_expr(app, stmt->cond);
    int truth = value_truth(app, cond_val);
    if (!truth)
    {
      /* repeat_idx stays -1 for an orphan Jusqu'a (reported at parse time). */
      int repeat_idx = stmt->repeat_idx;
      if (repeat_idx >= 0 && repeat_idx < app->nstmts)
      {
        /* Reset FOR initialized flags in the loop body so nested FOR loops
         * re-initialize when the outer REPEAT restarts. */
        for (int k = repeat_idx + 1; k < app->pc; k++)
        {
          if (app->stmts[k].type == ST_FOR)
          {
            app->stmts[k].initialized = 0;
          }
        }
      }
      app->pc = (repeat_idx >= 0 && repeat_idx < app->nstmts) ? repeat_idx : app->pc + 1;
    }
    else
    {
      app->pc++;
    }
    break;
  }
  case ST_PRINT:
  {
    char expr[512];
    safe_strcpy(expr, stmt->expr, sizeof(expr));
    char line[1024];
    line[0] = 0;
    /* Split arguments on commas that are neither inside a string literal nor
     * inside parentheses, so Afficher "a,b", ("x,y") stays two arguments.
     * (Splitting on every comma used to cut strings: "a,b" printed "a 0".) */
    int in_string = 0;
    int parenthesis_depth = 0;
    int token_count = 0;
    char* token_start = expr;
    for (int expr_idx = 0;; expr_idx++)
    {
      char current_char = expr[expr_idx];
      if (current_char == '"')
      {
        in_string = !in_string;
      }
      else if (!in_string && current_char == '(')
      {
        parenthesis_depth++;
      }
      else if (!in_string && current_char == ')' && parenthesis_depth > 0)
      {
        parenthesis_depth--;
      }
      int is_separator = current_char == ',' && !in_string && parenthesis_depth == 0;
      int is_end = current_char == '\0';
      if (!is_separator && !is_end)
      {
        continue;
      }
      if (is_separator)
      {
        expr[expr_idx] = '\0';
      }
      char* token = token_start;
      while (*token && isspace((unsigned char) *token))
      {
        token++;
      }
      if (*token)
      {
        if (token_count > 0)
        {
          safe_strcat(line, " ", sizeof(line));
        }
        Value val = eval_expr(app, token);
        char buf[256];
        if (val.type == V_INT)
        {
          snprintf(buf, sizeof(buf), "%d", val.i);
        }
        else if (val.type == V_DOUBLE)
        {
          snprintf(buf, sizeof(buf), "%g", val.d);
        }
        else if (val.type == V_STR)
        {
          safe_strcpy(buf, val.s, sizeof(buf));
        }
        else
        {
          safe_strcpy(buf, val.b ? "Vrai" : "Faux", sizeof(buf));
        }
        safe_strcat(line, buf, sizeof(line));
        token_count++;
      }
      if (is_end)
      {
        break;
      }
      token_start = expr + expr_idx + 1;
    }
    append_result(app, line);
    app->pc++;
    break;
  }
  case ST_INPUT:
  {
    step_input(app, stmt);
    break;
  }
  default:
    app->pc++;
    break;
  }
  log_trace("pc=%d stmt=%s", app->pc, (app->pc < app->nstmts ? app->stmts[app->pc].raw : "<end>"));
  if (app->pc >= app->nstmts)
  {
    app->running = 0;
  }
  return 1;
}