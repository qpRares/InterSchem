#pragma once

#include "shapes.h"

#include <ctime>
#include <fstream>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

// Files
extern std::ofstream fout;
extern std::ifstream fin;

extern const std::string File_Path;
extern std::string FileName;

// UI flags
extern bool ok;
extern bool MenuToggle;
extern bool toggle;
extern bool editingText;
extern bool eWasDown;

// Window and application state
extern int page;
extern int currentID;
extern int lastx, lasty;
extern int port;
extern int linkStartPort;
extern int width;
extern int height;
extern int splitX;
extern int splitY;
extern int wrappedCodeLines;
extern int wrappedConsoleLines;

// Execution limits
extern std::clock_t lastScrollTime;
extern const int SCROLL_DELAY_MS;
extern const int MAX_EXEC_STEPS;
extern int execSteps;

// Variables and generated code
extern std::unordered_map<std::string, int> Var;
extern std::vector<std::string> generatedCode;

// UI mode
enum class UIMode
{
    Normal,
    EditBlockText,
    EditFileName,
    Console
};

extern UIMode uiMode;

// Diagram and buttons
extern std::vector<std::unique_ptr<Shape>> Draggable;
extern std::vector<Dreptunghi> Menu;
extern std::vector<Dreptunghi> Buttons;
extern std::vector<Link> Links;

// Selected blocks
extern Shape* dragged;
extern Shape* editing;
extern Shape* hovered;
extern Shape* linkStart;

// Console
extern std::vector<std::string> consoleLines;
extern int consoleScroll;
extern int codeScroll;

extern std::string consolePrompt;
extern bool waitingInput;
extern std::string inputTargetVar;
extern std::vector<std::string> inputVars;
extern int inputIndex;

// Interpreter
extern Shape* execNode;
extern int execPort;
extern bool isRunning;
