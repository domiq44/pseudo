#ifndef PARSER_H
#define PARSER_H

#include "app.h"

void parse_program(App* app, const char* src);
int classify(const char* line);

#endif