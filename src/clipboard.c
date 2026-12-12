/**
 * @file clipboard.c
 * @brief Gestion du presse-papier système (xclip/pbcopy)
 * @details Copie du code, variables, résultats ou sélection courante.
 */
#include "../include/clipboard.h"
#include "../include/app.h"
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static void clip_copy_selection(FocusPanel focus, App* app, int sel_start, int sel_end)
{
  FILE* clip = NULL;
  if (access("/usr/bin/xclip", X_OK) == 0)
  {
    /* popen is used for clipboard integration; these are trusted commands */
    /* NOLINTNEXTLINE(bugprone-command-processor) */
    clip = popen("xclip -selection clipboard", "w");
  }
  else if (access("/usr/bin/pbcopy", X_OK) == 0)
  {
    /* NOLINTNEXTLINE(bugprone-command-processor) */
    clip = popen("pbcopy", "w");
  }
  if (!clip)
  {
    return;
  }
  if (sel_start < 0 || sel_end < 0)
  {
    pclose(clip);
    return;
  }
  int start = sel_start < sel_end ? sel_start : sel_end;
  int end = sel_start < sel_end ? sel_end : sel_start;
  if (focus == FOCUS_CODE) /* Code */
  {
    for (int i = start; i <= end && i < app->nstmts; i++)
    {
      fprintf(clip, "%s\n", app->stmts[i].raw);
    }
  }
  else if (focus == FOCUS_VARS) /* Variables */
  {
    for (int i = start; i <= end && i < app->nvars; i++)
    {
      Var* var_ptr = &app->vars[i];
      if (var_ptr->val.type == V_INT)
      {
        fprintf(clip, "%s=%d\n", var_ptr->name, var_ptr->val.i);
      }
      else if (var_ptr->val.type == V_DOUBLE)
      {
        fprintf(clip, "%s=%g\n", var_ptr->name, var_ptr->val.d);
      }
      else if (var_ptr->val.type == V_STR)
      {
        fprintf(clip, "%s=%s\n", var_ptr->name, var_ptr->val.s);
      }
      else
      {
        fprintf(clip, "%s=%s\n", var_ptr->name, var_ptr->val.b ? "Vrai" : "Faux");
      }
    }
  }
  else if (focus == FOCUS_RESULTS) /* Results */
  {
    char copy[4096];
    snprintf(copy, sizeof(copy), "%s", app->results);
    char* lines[256];
    int num_lines = 0;
    char* save = NULL;
    char* token = strtok_r(copy, "\n", &save);
    while (token && num_lines < 256)
    {
      lines[num_lines++] = token;
      token = strtok_r(NULL, "\n", &save);
    }
    for (int i = start; i <= end && i < num_lines; i++)
    {
      fprintf(clip, "%s\n", lines[i]);
    }
  }
  pclose(clip);
}

static void clip_copy_all(App* app, int key)
{
  FILE* clip = NULL;
  if (access("/usr/bin/xclip", X_OK) == 0)
  {
    /* popen is used for clipboard integration; these are trusted commands */
    /* NOLINTNEXTLINE(bugprone-command-processor) */
    clip = popen("xclip -selection clipboard", "w");
  }
  else if (access("/usr/bin/pbcopy", X_OK) == 0)
  {
    /* NOLINTNEXTLINE(bugprone-command-processor) */
    clip = popen("pbcopy", "w");
  }
  if (clip)
  {
    if (key == '1')
    {
      for (int stmt_idx = 0; stmt_idx < app->nstmts; stmt_idx++)
      {
        fprintf(clip, "%s\n", app->stmts[stmt_idx].raw);
      }
    }
    else if (key == '2')
    {
      for (int var_idx = 0; var_idx < app->nvars; var_idx++)
      {
        Var* var_ptr = &app->vars[var_idx];
        if (var_ptr->val.type == V_INT)
        {
          fprintf(clip, "%s=%d\n", var_ptr->name, var_ptr->val.i);
        }
        else if (var_ptr->val.type == V_DOUBLE)
        {
          fprintf(clip, "%s=%g\n", var_ptr->name, var_ptr->val.d);
        }
        else if (var_ptr->val.type == V_STR)
        {
          fprintf(clip, "%s=%s\n", var_ptr->name, var_ptr->val.s);
        }
        else
        {
          fprintf(clip, "%s=%s\n", var_ptr->name, var_ptr->val.b ? "Vrai" : "Faux");
        }
      }
    }
    else
    {
      fprintf(clip, "%s\n", app->results);
    }
    pclose(clip);
  }
}

/* Public API */
void copy_selection_to_clipboard(FocusPanel focus, App* app, int sel_start, int sel_end)
{
  clip_copy_selection(focus, app, sel_start, sel_end);
}

void handle_clipboard(App* app, int key)
{
  clip_copy_all(app, key);
}