#include "app_init.h"

#include "state.h"
#include "block_creation.h"
#include "interpreter.h"
#include "codegen.h"
#include "storage.h"
#include "ui.h"

#include <graphics.h>
#include <winbgim.h>
#include <algorithm>

using namespace std;

void InitializeApp()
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
}
