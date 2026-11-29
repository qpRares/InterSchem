#pragma once

#include "shapes.h"
#include <string>

bool Validate();

void consoleAddLine(const std::string& msg);
void consoleSetPrompt(const std::string& p);

Shape* findStartNode();

void runUntilPause();
void Run();
