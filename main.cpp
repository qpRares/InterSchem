#include<stdio.h>
#include<math.h>
#include<bits/stdc++.h>
#include<graphics.h>
#include <winbgim.h>

#include "state.h"
#include "routing.h"
#include "parser.h"
#include "interpreter.h"
#include "codegen.h"
#include "storage.h"
#include "ui.h"
#include "block_creation.h"

using namespace std;

int main()
{
    width = getmaxwidth();
    height = getmaxheight();
    splitX = width*2/3;
    splitY = height*2/3;
    initwindow(width, height, "InterSchem");
    setactivepage(0);
    setvisualpage(0);
    //Creeaza meniuri
    Dreptunghi filler;
    for(int i = 0; i<6; i++)
        Menu.push_back(filler);
    for(int i=0; i<6; i++)
        Buttons.push_back(filler);

    Buttons[0] = Dreptunghi(10,10,100,30,"Menu");
    Buttons[1] = Dreptunghi("Run");
    Buttons[2] = Dreptunghi("Build");
    Buttons[3] = Dreptunghi("File");
    Buttons[4] = Dreptunghi ("Save");
    Buttons[5] = Dreptunghi("Load");
    Menu[0] = Dreptunghi(Buttons[0].x1,Buttons[0].y2+10,Buttons[0].x2,Buttons[0].y2+10+20,"start");
    Menu[1] = Dreptunghi("read");
    Menu[2] = Dreptunghi("expression");
    Menu[3] = Dreptunghi("if_statement");
    Menu[4] = Dreptunghi("write");
    Menu[5] = Dreptunghi("stop");
    int MaxX;
    MaxX=0;
    for(int i=1; i<Menu.size(); i++)
    {
        Menu[i].x1 = Menu[i-1].x1;
        Menu[i].x2 = Menu[i-1].x2;
        Menu[i].y1 = Menu[i-1].y2 + PAD_Y;
        Menu[i].y2 = Menu[i-1].y2 + PAD_Y + 25;
        Menu[i].FitTextX1();
        MaxX = max(MaxX,Menu[i].x2);
    }
    Buttons[0].x2 = MaxX;
    for(int i=1; i<Buttons.size(); i++)
    {
        Buttons[i].x1 = Buttons[i-1].x2 + PAD_X;
        Buttons[i].x2 = Buttons[i-1].x2 + PAD_X + MaxX;
        Buttons[i].y1 = Buttons[i-1].y1;
        Buttons[i].y2 = Buttons[i-1].y2;
    }

    for(int i =0; i<Menu.size(); i++)
    {
        Menu[i].x2 = MaxX;
        Menu[i].isbutton = 1;
    }
    for(int i=0; i<Buttons.size(); i++)
    {
        Buttons[i].isbutton = 1;
        Buttons[i].Draw();
    }

    Menu[0].onclick = StartBlockFunction;
    Menu[1].onclick = ReadBlockFunction;
    Menu[2].onclick = CalcBlockFunction;
    Menu[3].onclick = IfBlockFunction;
    Menu[4].onclick = WriteBlockFunction;
    Menu[5].onclick = StopBlockFunction;
    Buttons[0].onclick = Toggle;
    Buttons[0].x2 = MaxX;
    Buttons[1].onclick = Run;
    Buttons[2].onclick = BuildBlockFunction;
    Buttons[3].onclick = FileFunction;
    Buttons[4].onclick = Save;
    Buttons[5].onclick = Load;

    for(int i=0; i<Buttons.size(); i++)
        Buttons[i].Draw();
    string text;
    Redraw(page, MenuToggle, Menu, Buttons, Draggable, Links, false, nullptr);
    while (true)
    {
        hovered = nullptr;
        int mx = mousex();
        int my = mousey();

        for (int i = Draggable.size() - 1; i >= 0; --i)
        {
            if (Draggable[i]->Inside(mx, my))
            {
                hovered = Draggable[i].get();
                break;
            }
        }

        bool eDown = (GetAsyncKeyState('E') & 0x8000);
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
        if (hovered && eDown && !eWasDown && uiMode != UIMode::EditBlockText)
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
        if (uiMode != UIMode::Normal)
        {
            Redraw(page, MenuToggle, Menu, Buttons, Draggable, Links, true, &text);

            if (kbhit())
            {
                char ch = getch();

                if (ch == 0 || ch == 224)
                {
                    char ext = getch();
                    if (ext == 72 || ext == 80 || ext == 75 || ext == 77)
                        continue;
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

            continue;
        }
        if (ismouseclick(WM_MBUTTONDOWN))
        {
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
                continue;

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
        }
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
    getch();
    closegraph();
    return 0;
}
