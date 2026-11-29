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
#include "app_init.h"
#include "events.h"

using namespace std;

int main()
{
    InitializeApp();

    string text;
    Redraw(page, MenuToggle, Menu, Buttons, Draggable, Links, false, nullptr);
     while (true)
    {
        if (uiMode == UIMode::Normal && (GetAsyncKeyState(VK_ESCAPE) & 0x8000))
        {
            break;
        }
        ProcessGlobalInput(mousex(), mousey());

        if (ProcessTextInput(text))
            continue;

        ProcessMouseInput(text);
    }
    closegraph();
    return 0;
}
