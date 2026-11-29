#include "state.h"

// Files
std::ofstream fout("D:\\InterSchemSaves\\interschem.txt");
std::ifstream fin("D:\\InterSchemSaves\\interschem.txt");

const std::string File_Path = "D:\\InterSchemSaves";
std::string FileName = "interschem";

// UI flags
bool ok = 1;
bool MenuToggle = false;
bool toggle = false;
bool editingText = false;
bool eWasDown = false;

// Window and application state
int page = 0;
int currentID = 0;
int lastx = 0, lasty = 0;
int port = 0;
int linkStartPort = 0;
int width = 0;
int height = 0;
int splitX = 0;
int splitY = 0;
int wrappedCodeLines = 0;
int wrappedConsoleLines = 0;

// Execution limits
std::clock_t lastScrollTime = 0;
const int SCROLL_DELAY_MS = 300;
const int MAX_EXEC_STEPS = 100000;
int execSteps = 0;

// Variables and generated code
std::unordered_map<std::string, int> Var;
std::vector<std::string> generatedCode;

// UI mode
UIMode uiMode = UIMode::Normal;

// Diagram and buttons
std::vector<std::unique_ptr<Shape>> Draggable;
std::vector<Dreptunghi> Menu;
std::vector<Dreptunghi> Buttons;
std::vector<Link> Links;

// Selected blocks
Shape* dragged = nullptr;
Shape* editing = nullptr;
Shape* hovered = nullptr;
Shape* linkStart = nullptr;

// Console
std::vector<std::string> consoleLines;
int consoleScroll = 0;
int codeScroll = 0;

std::string consolePrompt;
bool waitingInput = false;
std::string inputTargetVar;
std::vector<std::string> inputVars;
int inputIndex = 0;

// Interpreter
Shape* execNode = nullptr;
int execPort = 0;
bool isRunning = false;
