#include "parser.h"
#include "interpreter.h"
#include "storage.h"
#include "events.h"
#include "state.h"
#include "ui.h"

#include <graphics.h>
#include <winbgim.h>

#include <algorithm>
#include <ctime>
#include <memory>
#include <cstring>
#include <exception>
#include <string>

using namespace std;

static void UpdateHovered(int mx, int my)
{
    hovered = nullptr;

    for (int i = static_cast<int>(Draggable.size()) - 1; i >= 0; --i)
    {
        if (Draggable[i]->Inside(mx, my))
        {
            hovered = Draggable[i].get();
            break;
        }
    }
}

static void HandleScroll(int mx, int my)
{
    bool overCode = mx >= splitX && mx <= width && my >= 0      && my <= splitY;
    clock_t now = clock();
    bool canScroll = (now - lastScrollTime) * 1000 / CLOCKS_PER_SEC >= SCROLL_DELAY_MS;
    if (canScroll)
    {
        if (GetAsyncKeyState(VK_UP) & 0x8000)
        {
            if (overCode)
            {
                if (codeScroll > 0)
                    codeScroll--;
            }
            else
            {
                if (consoleScroll > 0)
                    consoleScroll--;
            }
            lastScrollTime = now;
            Redraw(page, MenuToggle, Menu, Buttons, Draggable, Links, false, nullptr);
        }

        if (GetAsyncKeyState(VK_DOWN) & 0x8000)
        {
            if (overCode)
            {
                if (codeScroll + 1 < wrappedCodeLines)
                    codeScroll++;
            }
            else
            {
                if (consoleScroll + 1 < wrappedConsoleLines)
                    consoleScroll++;
            }
            lastScrollTime = now;
            Redraw(page, MenuToggle, Menu, Buttons, Draggable, Links, false, nullptr);
        }
    }
}

static void HandleDelete()
{
    bool eDown = (GetAsyncKeyState('E') & 0x8000);

    if (hovered && eDown && !eWasDown && uiMode == UIMode::Normal)
    {
        Shape* victim = hovered;

        auto it = find_if(Draggable.begin(), Draggable.end(), [victim](const unique_ptr<Shape>& ptr)
        {
            return ptr.get() == victim;
        });

        if (it != Draggable.end())
        {
            Links.erase(remove_if(Links.begin(), Links.end(), [victim](const Link& l)
            {
                return l.from == victim || l.to == victim;
            }), Links.end());

            if (editing == victim) editing = nullptr;
            if (linkStart == victim) linkStart = nullptr;

            if (execNode == victim)
            {
                execNode = nullptr;
                isRunning = false;
                waitingInput = false;
                inputVars.clear();
                inputTargetVar.clear();
            }

            dragged = nullptr;
            hovered = nullptr;

            Draggable.erase(it);
        }

        Redraw(page, MenuToggle, Menu, Buttons, Draggable, Links, false, nullptr);
    }

    eWasDown = eDown;
}

void ProcessGlobalInput(int mx, int my)
{
    UpdateHovered(mx, my);
    HandleScroll(mx, my);
    HandleDelete();
}

bool ProcessTextInput(string& text)
{
    if (uiMode == UIMode::Normal)
        return false;

    Redraw(page, MenuToggle, Menu, Buttons, Draggable, Links, true, &text);

    if (kbhit())
    {
        int ch = getch();

        if (ch == 0 || ch == 224)
        {
            char ext = getch();
            if (ext == 72 || ext == 80 || ext == 75 || ext == 77)
                return true;
        }

        if (ch == 13)
        {
            if (uiMode == UIMode::EditBlockText && editing)
            {
                string NewText;

                if (strcmp(editing->Type(), "Trapezoid") == 0)
                    NewText = ParseRead(text);
                else if (strcmp(editing->Type(), "InverseTrapezoid") == 0)
                    NewText = ParseWrite(text);
                else if (strcmp(editing->Type(), "CalcBlock") == 0)
                    NewText = ParseCalcBlock(text);
                else if (strcmp(editing->Type(), "Romb") == 0)
                    NewText = ParseDecisionBlock(text);
                else
                    NewText = text;

                editing->text = NewText;
                editing->FitText();

                uiMode = UIMode::Normal;
                editing = nullptr;
            }
            else if (uiMode == UIMode::EditFileName)
            {
                FileName = text;
                File();

                uiMode = UIMode::Normal;
            }
            else if (uiMode == UIMode::Console)
            {
                if (waitingInput)
                {
                    string input = trim(text);
                    size_t processed = 0;
                    int val = 0;
                    bool valid = false;

                    try
                    {
                        val = stoi(input, &processed);
                        valid = (processed == input.size());
                    }
                    catch (const exception&)
                    {
                        valid = false;
                    }

                    if (!valid)
                    {
                        consoleAddLine("Invalid integer. Please try again.");
                        consoleSetPrompt("Insert value for: " + inputTargetVar);
                    }
                    else
                    {
                        Var[inputTargetVar] = val;

                        consoleAddLine(
                            inputTargetVar + " = " + to_string(val)
                        );

                        waitingInput = false;
                        inputTargetVar.clear();
                        inputIndex++;

                        runUntilPause();
                    }
                }
                else
                {
                    uiMode = UIMode::Normal;
                }
            }

            text.clear();

            bool overlay = (uiMode != UIMode::Normal);
            Redraw(page, MenuToggle, Menu, Buttons, Draggable, Links, overlay, overlay ? &text : nullptr);
        }
        else if (ch == 8 && !text.empty())
        {
            text.pop_back();
        }
        else if (ch >= 32 && text.size() < 4096)
        {
            text.push_back(ch);
        }
    }

    return true;
}

static bool HandleMiddleClick()
{
    if (!ismouseclick(WM_MBUTTONDOWN))
        return false;

    int mx, my;
    getmouseclick(WM_MBUTTONDOWN, mx, my);

    Shape* clicked = nullptr;

    for (int i = (int)Draggable.size() - 1; i >= 0; --i)
    {
        if (Draggable[i]->Inside(mx, my) && strcmp(Draggable[i]->Type(),"Romb") != 0)
        {
            clicked = Draggable[i].get();
            port = 0;
            break;
        }
        else if(strcmp(Draggable[i]->Type(),"Romb") == 0)
        {
            if(Draggable[i]->LeftHit(mx,my))
            {
                clicked = Draggable[i].get();
                port = 1;
                break;
            }
            if(Draggable[i]->RightHit(mx,my))
            {
                clicked = Draggable[i].get();
                port = 0;
                break;
            }
        }

    }

    if (!clicked)
        return true;

    if (!linkStart)
    {
        linkStart = clicked;
        linkStartPort = port;
    }
    else
    {
        bool allowSelfLink = clicked == linkStart && strcmp(linkStart->Type(), "Romb") == 0;

        if (clicked != linkStart || allowSelfLink)
        {
            if (strcmp(clicked->Type(), "StartBlock") != 0 && strcmp(linkStart->Type(), "StopBlock") != 0)
            {
                for (auto it = Links.begin(); it != Links.end(); it++)
                {
                    if (it->from == linkStart && it->Port == linkStartPort)
                    {
                        Links.erase(it);
                        break;
                    }
                }

                Links.push_back({ linkStart, clicked, linkStartPort });
            }
        }

        linkStart = nullptr;
    }

    Redraw(page, MenuToggle, Menu, Buttons, Draggable, Links, false, nullptr);

    return false;
}
static void HandleLeftClick()
{
    if (ismouseclick(WM_LBUTTONDOWN))
    {
        int mx, my;
        getmouseclick(WM_LBUTTONDOWN, mx, my);

        dragged = nullptr;
        for (int i = (int)Draggable.size() - 1; i >= 0; --i)
        {
            if (Draggable[i]->Inside(mx, my))
            {
                dragged = Draggable[i].get();
                lastx = mx;
                lasty = my;
                break;
            }
        }
        if (!dragged)
        {
            for (auto& m : Menu)
                if (m.Inside(mx, my) && m.onclick && MenuToggle)
                    m.onclick();

            for (auto& b : Buttons)
                if (b.Inside(mx, my) && b.onclick)
                    b.onclick();
        }

        Redraw(page, MenuToggle, Menu, Buttons, Draggable, Links, false, nullptr);
    }
}

static void HandleDrag()
{
    if (dragged && (GetAsyncKeyState(VK_LBUTTON) & 0x8000))
    {
        int mx = mousex();
        int my = mousey();

        int dx = mx - lastx;
        int dy = my - lasty;

        dragged->MoveBy(dx, dy);

        lastx = mx;
        lasty = my;

        Redraw(page, MenuToggle, Menu, Buttons, Draggable, Links, false, nullptr);
    }
    if (dragged && !(GetAsyncKeyState(VK_LBUTTON) & 0x8000))
    {
        dragged = nullptr;
    }
}
static void HandleRightClick(string& text)
{
    if (ismouseclick(WM_RBUTTONDOWN))
    {
        int mx, my;
        getmouseclick(WM_RBUTTONDOWN, mx, my);

        editing = nullptr;

        for (int i = (int)Draggable.size() - 1; i >= 0; --i)
        {
            if (Draggable[i]->Inside(mx, my) && Draggable[i]->iseditable)
            {
                editing = Draggable[i].get();
                break;
            }
        }

        if (editing)
        {
            uiMode = UIMode::EditBlockText;

            while (kbhit())
                getch();

            text = editing->text;
        }
    }
}

void ProcessMouseInput(string& text)
{
    if (HandleMiddleClick())
        return;

    HandleLeftClick();
    HandleDrag();
    HandleRightClick(text);
}
