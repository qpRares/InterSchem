#include "ui.h"
#include "state.h"
#include "routing.h"

#include <graphics.h>
#include <winbgim.h>

#include <algorithm>
#include <string>
#include <vector>

using namespace std;

static vector<string> wrapLine(const string& line, int maxWidth)
{
    vector<string> out;
    string current;

    for (char c : line)
    {
        current += c;
        if (textwidth(winText(current)) > maxWidth)
        {
            current.pop_back();
            out.push_back(current);
            current = c;
        }
    }

    if (!current.empty())
        out.push_back(current);

    return out;
}

void Redraw(int& page,bool MenuToggle,vector<Dreptunghi>& Menu,vector<Dreptunghi>& Buttons, const vector<unique_ptr<Shape>>& Draggable,vector<Link>& Links,bool editingText,const string* overlayText)
{
    setactivepage(page);
    cleardevice();

    line(splitX,0,splitX,height);
    line(splitX,splitY,width,splitY);

    if (MenuToggle)
        for (auto& m : Menu) m.Draw();
    for (auto& b : Buttons) b.Draw();
    for (const auto& ptr : Draggable)
    {
        Shape* s = ptr.get();
        s->Draw(s == editing || s == linkStart || (linkStart && s == hovered) );
    }
    for(auto &l : Links)
    {
        bool highlight = (l.from == editing);
        DrawDijkstraLink(l, Draggable, highlight);
    }

    if (uiMode == UIMode::EditBlockText && overlayText)
    {
        int x = splitX + 5;
        int y = splitY + 10;
        int lineH = textheight("A") + 2;
        int maxW = width - x - 10;

        outtextxy(x, y, (char*)"Edit Text:");
        y += lineH + 4;

        auto w = wrapLine(*overlayText, maxW);
        for (auto& ln : w)
        {
            outtextxy(x, y, (char*)ln.c_str());
            y += lineH;
            if (y > height - lineH) break;
        }
    }
    else if (uiMode == UIMode::EditFileName && overlayText)
    {
        int x = splitX + 5;
        int y = splitY + 10;
        int lineH = textheight("A") + 2;
        int maxW = width - x - 10;

        outtextxy(x, y, (char*)"Enter File Name:");
        y += lineH + 4;

        auto w = wrapLine(*overlayText, maxW);
        for (auto& ln : w)
        {
            outtextxy(x, y, (char*)ln.c_str());
            y += lineH;
            if (y > height - lineH) break;
        }
    }
    else if (uiMode == UIMode::Console)
    {
        int lineH = textheight("A") + 2;

        int bottomReserved = 2 * lineH + 10;
        int maxY = height - bottomReserved;

        vector<string> wrappedConsole;

        int consoleX = splitX + 10;
        int consoleY = splitY + 10;
        int consoleW = width - consoleX - 10;
        int consoleH = height - splitY - 20;

        for (const auto& line : consoleLines)
        {
            auto w = wrapLine(line, consoleW);
            wrappedConsole.insert(wrappedConsole.end(), w.begin(), w.end());
        }

        int maxLines = consoleH / lineH;
        int y = consoleY;
        wrappedConsoleLines = wrappedConsole.size();
        if (wrappedConsoleLines <= 0) wrappedConsoleLines = 0;
        if (consoleScroll > wrappedConsoleLines - 1) consoleScroll = max(0, wrappedConsoleLines - 1);

        for (int i = consoleScroll; i < (int)wrappedConsole.size() && (i - consoleScroll) < maxLines; i++)
        {
            outtextxy(consoleX, y, (char*)wrappedConsole[i].c_str());
            y += lineH;
        }

        int py = height - bottomReserved;
        outtextxy(splitX + 10, py, const_cast<char*>(consolePrompt.c_str()));
        outtextxy(splitX + 10,py + lineH, overlayText ? winText(*overlayText) : (char*)"");
    }

    int codeX = splitX + 10;
    int codeY = 10;
    int codeWidth = width - codeX - 10;
    int codeHeight = splitY - 20;

    int lineH = textheight("A") + 2;

    vector<string> wrapped;
    for (const auto& line : generatedCode)
    {
        auto w = wrapLine(line, codeWidth);
        wrapped.insert(wrapped.end(), w.begin(), w.end());
    }
    wrappedCodeLines = wrapped.size();
    int maxLines = codeHeight / lineH;
    int y = codeY;

    for (int i = codeScroll; i < (int)wrapped.size() && (i - codeScroll) < maxLines; i++)
    {
        outtextxy(codeX, y, (char*)wrapped[i].c_str());
        y += lineH;
    }

    setvisualpage(page);
    page = 1 - page;
}

void Toggle()
{
    MenuToggle = !MenuToggle;
}
void FileFunction()
{
    uiMode = UIMode::EditFileName;
    while (kbhit())
        getch();
}
