#ifndef VM_H
#define VM_H

#include "app.h"

Var* find_var(App* app, const char* name);
Var* add_var(App* app, const char* name, VType type);
void reset_exec(App* app);
int step_one(App* app);

#endif