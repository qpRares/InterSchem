#include "storage.h"
#include "state.h"

#include <algorithm>
#include <iostream>
#include <memory>
#include <sstream>
#include <utility>

using namespace std;

void File()
{
    string NewFile = File_Path + "\\" + FileName + ".txt";

    fout.close();
    fin.close();

    fout.open(NewFile.c_str(), ios::app);
    fin.clear();
    fin.open(NewFile);
}
void Save()
{
    string NewFile = File_Path + "\\" + FileName + ".txt";

    fout.close();
    fout.open(NewFile.c_str(), ios::trunc);

    for (const auto& ptr : Draggable)
    {
        Shape* s = ptr.get();
        fout<<*s;
    }
    fout<<"---\n";
    for(auto &l : Links) fout<<l;
    fout.close();
    fin.close();
    fin.clear();
    fin.open(NewFile.c_str());
}

static void Create(const string& s)
{
    istringstream in(s);

    string type, text;
    int id, x1, y1, x2, y2;

    if (!(in >> type >> id >> x1 >> y1 >> x2 >> y2))
        return;

    getline(in >> ws, text);

    if(type == "StartBlock")
    {
        auto A = make_unique<StartBlock>(x1,y1,x2,y2,text);
        A->iseditable = true;
        A->SetID(id);
        Draggable.push_back(std::move(A));
    }
    else if(type == "Trapezoid")
    {
        auto A = make_unique<Trapezoid>(x1,y1,x2,y2,text);
        A->iseditable = true;
        A->SetID(id);
        Draggable.push_back(std::move(A));
    }
    else if(type == "InverseTrapezoid")
    {
        auto A = make_unique<InverseTrapezoid>(x1,y1,x2,y2,text);
        A->iseditable = true;
        A->SetID(id);
        Draggable.push_back(std::move(A));
    }
    else if(type == "Romb")
    {
        auto A = make_unique<Romb>(x1,y1,x2,y2,text);
        A->iseditable = true;
        A->SetID(id);
        Draggable.push_back(std::move(A));
    }
    else if(type == "CalcBlock")
    {
        auto A = make_unique<CalcBlock>(x1,y1,x2,y2,text);
        A->iseditable = true;
        A->SetID(id);
        Draggable.push_back(std::move(A));
    }
    else if(type == "StopBlock")
    {
        auto A = make_unique<StopBlock>(x1,y1,x2,y2,text);
        A->iseditable = true;
        A->SetID(id);
        Draggable.push_back(std::move(A));
    }
    currentID = max(currentID, id);
}

static void CreateLink(const string& s)
{
    istringstream in(s);

    string fromType, toType;
    int fromId, toId, port;
    char separator;

    if (!(in >> fromType >> fromId >> separator >> toType >> toId >> port) || separator != '|')
        return;

    Shape *From = nullptr;
    Shape *To = nullptr;

    for (const auto& ptr : Draggable)
    {
        Shape* sh = ptr.get();
        if (sh->id == fromId) From = sh;
        if (sh->id == toId)   To   = sh;
    }

    if (!From || !To)
    {
        return;
    }

    Links.push_back({ From, To, port });
}
void Load()
{
    if (!fin.is_open())
    {
        cerr << "Error: cannot open diagram file.\n";
        return;
    }
    Links.clear();

    dragged = nullptr;
    editing = nullptr;
    hovered = nullptr;
    linkStart = nullptr;
    execNode = nullptr;

    isRunning = false;
    waitingInput = false;
    inputVars.clear();
    inputTargetVar.clear();

    currentID = 0;
    Draggable.clear();
    fin.clear();
    fin.seekg(0, ios::beg);
    string s;
    while(getline(fin,s))
    {
        if(s.empty()) continue;
        cout<<s<<'\n';
        if(s == "---")
            break;
        Create(s);
    }
    while(getline(fin,s))
    {
        if(s.empty()) continue;
        cout<<s<<'\n';
        CreateLink(s);
    }

    string NewFile = File_Path + "\\" + FileName + ".txt";
    fin.close();
    fin.clear();
    fin.open(NewFile.c_str());
}
