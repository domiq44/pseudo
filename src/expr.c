/**
 * @file expr.c
 * @brief Évaluateur d'expressions du pseudo-code
 * @details Implémente un parseur descendant récursif gérant les priorités
 * d'opérateurs, les littéraux, les variables, les comparaisons et les opérateurs
 * logiques (et/ou/non).
 */
#include "../include/app.h"
#include "../include/log.h"
#include "../include/expr.h"
#include "../include/utils.h"
#include "../include/vm.h"
#include <ctype.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const char* parser_ptr;

/* Short-circuit mode: while parsing the right-hand side of et/ou whose
 * result is already decided, the tokens are still consumed but value
 * errors (division by zero, type errors, overflow, undefined variables)
 * are not recorded. */
static int skipping_expr;

/* Bound on recursive-descent nesting (parentheses, unary chains):
 * beyond this depth the expression is rejected with a counted error
 * instead of overflowing the C stack. */
static int parse_depth;
enum
{
  MAX_PARSE_DEPTH = 128,
};

static Value parse_expr(App* app);
static Value parse_or(App* app);
static Value parse_and(App* app);
static Value parse_cmp(App* app);
static Value parse_add(App* app);
static Value parse_mul(App* app);
static Value parse_unary(App* app);
static Value parse_primary(App* app);

static void skipws(void)
{
  while (*parser_ptr && isspace((unsigned char) *parser_ptr))
  {
    parser_ptr++;
  }
}

static Value make_int(int value)
{
  Value result;
  memset(&result, 0, sizeof result);
  result.type = V_INT;
  result.i = value;
  return result;
}

static Value make_dbl(double value)
{
  Value result;
  memset(&result, 0, sizeof result);
  result.type = V_DOUBLE;
  result.d = value;
  return result;
}

static Value make_str(const char* str)
{
  Value result;
  memset(&result, 0, sizeof result);
  result.type = V_STR;
  strncpy(result.s, str, MAX_STR - 1);
  return result;
}

static Value make_bool(int value)
{
  Value result;
  memset(&result, 0, sizeof result);
  result.type = V_BOOL;
  result.b = value;
  return result;
}

static int is_ident_char(char character)
{
  return isalnum((unsigned char) character) || character == '_';
}

/* Records a type error: no silent conversion to 0 any more. The caller
 * returns a neutral value (0 / Faux) so execution can degrade gracefully,
 * but error_count is incremented so batch mode exits with status 1. */
static void type_error(App* app, const char* message)
{
  if (skipping_expr)
  {
    return;
  }
  log_error("type error: %s", message);
  app->error_count++;
}

static int is_numeric(Value value)
{
  return value.type == V_INT || value.type == V_DOUBLE;
}

static double as_double(Value value)
{
  /* Callers guard with is_numeric(); the fallback avoids reading the
   * inactive union member if that ever changes. */
  if (value.type == V_DOUBLE)
  {
    return value.d;
  }
  if (value.type == V_INT)
  {
    return value.i;
  }
  return 0;
}

/* Builds an int result from a 64-bit intermediate, saturating on overflow
 * and recording the error instead of wrapping silently (signed overflow
 * is undefined behaviour in C). */
static Value checked_int(App* app, long long result, const char* operation)
{
  if (result > INT_MAX)
  {
    if (!skipping_expr)
    {
      log_error("integer overflow in %s", operation);
      app->error_count++;
    }
    return make_int(INT_MAX);
  }
  if (result < INT_MIN)
  {
    if (!skipping_expr)
    {
      log_error("integer overflow in %s", operation);
      app->error_count++;
    }
    return make_int(INT_MIN);
  }
  return make_int((int) result);
}

static Value make_zero(VType type)
{
  if (type == V_DOUBLE)
  {
    return make_dbl(0);
  }
  if (type == V_STR)
  {
    return make_str("");
  }
  if (type == V_BOOL)
  {
    return make_bool(0);
  }
  return make_int(0);
}

/* Truthiness for et/ou operands: booleans and numbers are accepted,
 * anything else is a type error. */
static int logic_truth(App* app, Value value, const char* operation)
{
  if (value.type == V_BOOL)
  {
    return value.b;
  }
  if (value.type == V_INT)
  {
    return value.i != 0;
  }
  if (value.type == V_DOUBLE)
  {
    return value.d != 0;
  }
  type_error(app, operation);
  return 0;
}

/* Consumes a keyword (French or English logical operator) at parser_ptr when
 * it is not immediately followed by an identifier character. Advances
 * parser_ptr past the keyword and returns 1 on match, 0 otherwise. */
static int consume_keyword(const char* keyword)
{
  size_t keyword_len = strlen(keyword);
  if (!strncasecmp(parser_ptr, keyword, keyword_len) && !is_ident_char(parser_ptr[keyword_len]))
  {
    parser_ptr += keyword_len;
    return 1;
  }
  return 0;
}

static Value parse_primary(App* app)
{
  skipws();
  if (*parser_ptr == '(')
  {
    parser_ptr++;
    Value value = parse_expr(app);
    skipws();
    if (*parser_ptr == ')')
    {
      parser_ptr++;
    }
    return value;
  }
  if (*parser_ptr == '"')
  {
    parser_ptr++;
    char buf[MAX_STR];
    int char_idx = 0;
    while (*parser_ptr && *parser_ptr != '"' && char_idx < MAX_STR - 1)
    {
      buf[char_idx++] = *parser_ptr++;
    }
    buf[char_idx] = 0;
    if (*parser_ptr == '"')
    {
      parser_ptr++;
    }
    return make_str(buf);
  }
  if (isdigit((unsigned char) *parser_ptr))
  {
    char buf[128];
    int char_idx = 0;
    while (isdigit((unsigned char) *parser_ptr) || *parser_ptr == '.')
    {
      if (char_idx < (int) sizeof(buf) - 1)
      {
        buf[char_idx++] = *parser_ptr;
      }
      parser_ptr++;
    }
    buf[char_idx] = 0;
    if (strchr(buf, '.'))
    {
      char* endptr = NULL;
      double dval = strtod(buf, &endptr);
      if (endptr != buf + char_idx)
      {
        type_error(app, "invalid real literal");
      }
      return make_dbl(dval);
    }
    long long ival = strtoll(buf, NULL, 10);
    return checked_int(app, ival, "integer literal");
  }
  if (isalpha((unsigned char) *parser_ptr))
  {
    char name[128];
    int char_idx = 0;
    while (is_ident_char(*parser_ptr))
    {
      if (char_idx < (int) sizeof(name) - 1)
      {
        name[char_idx++] = *parser_ptr;
      }
      parser_ptr++;
    }
    name[char_idx] = 0;
    if (!strcasecmp(name, "Vrai") || !strcasecmp(name, "True"))
    {
      return make_bool(1);
    }
    if (!strcasecmp(name, "Faux") || !strcasecmp(name, "False"))
    {
      return make_bool(0);
    }
    Var* var_ptr = find_var(app, name);
    if (var_ptr && var_ptr->defined)
    {
      return var_ptr->val;
    }
    if (app->strict_vars && !skipping_expr)
    {
      log_error("undefined variable: %s", name);
      app->error_count++;
    }
    if (var_ptr)
    {
      return make_zero(var_ptr->type);
    }
    return make_int(0);
  }
  parser_ptr++;
  return make_int(0);
}

static Value parse_unary(App* app)
{
  skipws();
  if (*parser_ptr == '-')
  {
    parser_ptr++;
    if (++parse_depth > MAX_PARSE_DEPTH)
    {
      parse_depth--;
      type_error(app, "expression nesting too deep");
      return make_int(0);
    }
    Value value = parse_unary(app);
    parse_depth--;
    if (value.type == V_DOUBLE)
    {
      return make_dbl(-value.d);
    }
    if (value.type == V_INT)
    {
      return checked_int(app, -(long long) value.i, "unary minus");
    }
    type_error(app, "unary minus on a non-numeric operand");
    return make_int(0);
  }
  if (consume_keyword("non") || consume_keyword("not"))
  {
    if (++parse_depth > MAX_PARSE_DEPTH)
    {
      parse_depth--;
      type_error(app, "expression nesting too deep");
      return make_bool(0);
    }
    Value value = parse_unary(app);
    parse_depth--;
    if (value.type == V_STR)
    {
      type_error(app, "non on a string operand");
      return make_bool(0);
    }
    int truth = 0;
    if (value.type == V_BOOL)
    {
      truth = value.b;
    }
    else if (value.type == V_INT)
    {
      truth = (value.i != 0);
    }
    else
    {
      truth = (value.d != 0);
    }
    return make_bool(!truth);
  }
  return parse_primary(app);
}

static Value parse_mul(App* app)
{
  Value value = parse_unary(app);
  for (;;)
  {
    skipws();
    if (*parser_ptr == '*')
    {
      parser_ptr++;
      Value right = parse_unary(app);
      if (!is_numeric(value) || !is_numeric(right))
      {
        type_error(app, "multiplication on a non-numeric operand");
        return make_int(0);
      }
      if (value.type == V_DOUBLE || right.type == V_DOUBLE)
      {
        value = make_dbl(as_double(value) * as_double(right));
      }
      else
      {
        value = checked_int(app, (long long) value.i * right.i, "multiplication");
      }
    }
    else if (*parser_ptr == '/')
    {
      parser_ptr++;
      Value right = parse_unary(app);
      if (!is_numeric(value) || !is_numeric(right))
      {
        type_error(app, "division on a non-numeric operand");
        return make_dbl(0);
      }
      double right_val = as_double(right);
      if (right_val == 0)
      {
        if (!skipping_expr)
        {
          log_error("division by zero");
          app->error_count++;
        }
        return make_dbl(0);
      }
      value = make_dbl(as_double(value) / right_val);
    }
    else if (*parser_ptr == '%')
    {
      parser_ptr++;
      Value right = parse_unary(app);
      if (value.type != V_INT || right.type != V_INT)
      {
        type_error(app, "modulo requires integer operands");
        return make_int(0);
      }
      if (right.i == 0)
      {
        if (!skipping_expr)
        {
          log_error("modulo by zero");
          app->error_count++;
        }
        return make_int(0);
      }
      if (value.i == INT_MIN && right.i == -1)
      {
        if (!skipping_expr)
        {
          log_error("integer overflow in modulo");
          app->error_count++;
        }
        return make_int(0);
      }
      value = make_int(value.i % right.i);
    }
    else
    {
      break;
    }
  }
  return value;
}

static Value parse_add(App* app)
{
  Value value = parse_mul(app);
  for (;;)
  {
    skipws();
    if (*parser_ptr == '+')
    {
      parser_ptr++;
      Value right = parse_mul(app);
      if (value.type == V_STR || right.type == V_STR)
      {
        char buf[MAX_STR * 2];
        buf[0] = 0;
        char tmp[64];
        if (value.type == V_STR)
        {
          safe_strcat(buf, value.s, sizeof(buf));
        }
        else if (value.type == V_INT)
        {
          snprintf(tmp, sizeof(tmp), "%d", value.i);
          safe_strcat(buf, tmp, sizeof(buf));
        }
        else if (value.type == V_DOUBLE)
        {
          snprintf(tmp, sizeof(tmp), "%g", value.d);
          safe_strcat(buf, tmp, sizeof(buf));
        }
        else
        {
          safe_strcat(buf, value.b ? "Vrai" : "Faux", sizeof(buf));
        }
        if (right.type == V_STR)
        {
          safe_strcat(buf, right.s, sizeof(buf));
        }
        else if (right.type == V_INT)
        {
          snprintf(tmp, sizeof(tmp), "%d", right.i);
          safe_strcat(buf, tmp, sizeof(buf));
        }
        else if (right.type == V_DOUBLE)
        {
          snprintf(tmp, sizeof(tmp), "%g", right.d);
          safe_strcat(buf, tmp, sizeof(buf));
        }
        else
        {
          safe_strcat(buf, right.b ? "Vrai" : "Faux", sizeof(buf));
        }
        value = make_str(buf);
      }
      else if (value.type == V_BOOL || right.type == V_BOOL)
      {
        type_error(app, "addition on a boolean operand");
        return make_int(0);
      }
      else if (value.type == V_DOUBLE || right.type == V_DOUBLE)
      {
        value = make_dbl(as_double(value) + as_double(right));
      }
      else
      {
        value = checked_int(app, (long long) value.i + right.i, "addition");
      }
    }
    else if (*parser_ptr == '-')
    {
      parser_ptr++;
      Value right = parse_mul(app);
      if (!is_numeric(value) || !is_numeric(right))
      {
        type_error(app, "subtraction on a non-numeric operand");
        return make_int(0);
      }
      if (value.type == V_DOUBLE || right.type == V_DOUBLE)
      {
        value = make_dbl(as_double(value) - as_double(right));
      }
      else
      {
        value = checked_int(app, (long long) value.i - right.i, "subtraction");
      }
    }
    else
    {
      break;
    }
  }
  return value;
}

static Value parse_cmp(App* app)
{
  Value value = parse_add(app);
  for (;;)
  {
    skipws();
    int operator = 0;
    if (*parser_ptr == '=')
    {
      operator = 1;
      parser_ptr++;
    }
    else if (*parser_ptr == '<' && parser_ptr[1] == '>')
    {
      operator = 2;
      parser_ptr += 2;
    }
    else if (*parser_ptr == '<' && parser_ptr[1] == '=')
    {
      operator = 3;
      parser_ptr += 2;
    }
    else if (*parser_ptr == '>' && parser_ptr[1] == '=')
    {
      operator = 4;
      parser_ptr += 2;
    }
    else if (*parser_ptr == '<')
    {
      operator = 5;
      parser_ptr++;
    }
    else if (*parser_ptr == '>')
    {
      operator = 6;
      parser_ptr++;
    }
    else
    {
      break;
    }
    Value right = parse_add(app);
    int res = 0;
    int comparable = (is_numeric(value) && is_numeric(right)) ||
                     (value.type == V_BOOL && right.type == V_BOOL) ||
                     (value.type == V_STR && right.type == V_STR);
    if (!comparable)
    {
      type_error(app, "comparison of incompatible types");
    }
    double left_val = 0;
    double right_val = 0;
    if (is_numeric(value) && is_numeric(right))
    {
      left_val = as_double(value);
      right_val = as_double(right);
    }
    else if (value.type == V_BOOL && right.type == V_BOOL)
    {
      left_val = value.b;
      right_val = right.b;
    }
    if (value.type == V_STR && right.type == V_STR)
    {
      int cmp = strcmp(value.s, right.s);
      if (operator == 1)
      {
        res = (cmp == 0);
      }
      else if (operator == 2)
      {
        res = (cmp != 0);
      }
      else if (operator == 5)
      {
        res = (cmp < 0);
      }
      else if (operator == 6)
      {
        res = (cmp > 0);
      }
      else if (operator == 3)
      {
        res = (cmp <= 0);
      }
      else if (operator == 4)
      {
        res = (cmp >= 0);
      }
    }
    else if (comparable)
    {
      if (operator == 1)
      {
        res = (left_val == right_val);
      }
      else if (operator == 2)
      {
        res = (left_val != right_val);
      }
      else if (operator == 3)
      {
        res = (left_val <= right_val);
      }
      else if (operator == 4)
      {
        res = (left_val >= right_val);
      }
      else if (operator == 5)
      {
        res = (left_val < right_val);
      }
      else if (operator == 6)
      {
        res = (left_val > right_val);
      }
    }
    value = make_bool(res);
  }
  return value;
}

static Value parse_and(App* app)
{
  Value value = parse_cmp(app);
  for (;;)
  {
    skipws();
    if (consume_keyword("et") || consume_keyword("and"))
    {
      int left_truth = logic_truth(app, value, "et/and on a string operand");
      if (!left_truth)
      {
        /* Short-circuit: the result is already false, parse (but do not
         * evaluate) the right-hand side. */
        int was_skipping = skipping_expr;
        skipping_expr = 1;
        (void) parse_cmp(app);
        skipping_expr = was_skipping;
        value = make_bool(0);
      }
      else
      {
        Value right = parse_cmp(app);
        value = make_bool(logic_truth(app, right, "et/and on a string operand"));
      }
    }
    else
    {
      break;
    }
  }
  return value;
}

static Value parse_or(App* app)
{
  Value value = parse_and(app);
  for (;;)
  {
    skipws();
    if (consume_keyword("ou") || consume_keyword("or"))
    {
      int left_truth = logic_truth(app, value, "ou/or on a string operand");
      if (left_truth)
      {
        /* Short-circuit: the result is already true, parse (but do not
         * evaluate) the right-hand side. */
        int was_skipping = skipping_expr;
        skipping_expr = 1;
        (void) parse_and(app);
        skipping_expr = was_skipping;
        value = make_bool(1);
      }
      else
      {
        Value right = parse_and(app);
        value = make_bool(logic_truth(app, right, "ou/or on a string operand"));
      }
    }
    else
    {
      break;
    }
  }
  return value;
}

static Value parse_expr(App* app)
{
  if (++parse_depth > MAX_PARSE_DEPTH)
  {
    parse_depth--;
    type_error(app, "expression nesting too deep");
    return make_int(0);
  }
  Value value = parse_or(app);
  parse_depth--;
  return value;
}

Value eval_expr(App* app, const char* expr)
{
  parser_ptr = expr;
  skipping_expr = 0;
  parse_depth = 0;
  return parse_expr(app);
}