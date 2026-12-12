#ifndef APP_H
#define APP_H
#include <ctype.h>
#include <ncurses.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Constants as enum per modernize-macro-to-enum */
enum
{
  MAX_LINES = 2000,
  MAX_VARS = 256,
  MAX_STMTS = 2000,
  MAX_STR = 512,
  MAX_FILE_SIZE = 1048576,
  /* Default execution-step budget (fuel): bounds runaway loops in batch
   * and auto-run modes. --max-steps 0 disables the budget. */
  DEFAULT_MAX_STEPS = 1000000,
};

typedef enum
{
  V_INT,
  V_DOUBLE,
  V_STR,
  V_BOOL,
} VType;

typedef struct
{
  VType type;
  /* Active member matches `type`; other members must not be read. */
  union
  {
    int i;
    double d;
    char s[MAX_STR];
    int b;
  };
} Value;

typedef struct
{
  char name[64];
  VType type;
  Value val;
  int defined;
} Var;

typedef enum
{
  ST_ASSIGN,
  ST_IF,
  ST_ELSE,
  ST_ENDIF,
  ST_WHILE,
  ST_ENDWHILE,
  ST_FOR,
  ST_ENDFOR,
  ST_REPEAT,
  ST_UNTIL,
  ST_PRINT,
  ST_INPUT,
  ST_DECL,
  ST_NOP,
} StmtType;

typedef struct
{
  StmtType type;
  char raw[512];
  int jump;
  int jump_false;
  int initialized;
  char var[64];
  char expr[512];
  char cond[512];
  char start[128], end[128];
  int step;
  int repeat_idx;
  char vtype[32];
} Stmt;

typedef struct
{
  Stmt stmts[MAX_STMTS];
  int nstmts;
  Var vars[MAX_VARS];
  int nvars;
  char results[4096];
  int results_truncated;
  int pc;
  int running;
  int paused;
  int speed_ms;
  FILE* logfp;
  char code_lines[MAX_LINES][512];
  int ncode;
  int error_count;
  long steps;
  long max_steps;
  int strict_vars;
  int batch;
} App;

typedef enum
{
  FOCUS_CODE = 0,
  FOCUS_VARS = 1,
  FOCUS_RESULTS = 2,
} FocusPanel;

#endif