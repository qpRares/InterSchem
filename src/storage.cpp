#include "storage.h"
#include "state.h"

#include <algorithm>
#include <iostream>
#include <memory>
#include <sstream>
#include <utility>
#include <unordered_map>
#include <vector>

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
    fout.clear();
    fout.open(NewFile, ios::out | ios::trunc);

    if (!fout.is_open())
    {
        cerr << "Save error: cannot open file.\n";
        return;
    }

    for (const auto& ptr : Draggable)
        fout << *ptr;

    fout << "---\n";

    for (const auto& l : Links)
        fout << l;

    fout.close();

    if (!fout)
    {
        cerr << "Save error: failed to write file.\n";
        return;
    }

    fin.close();
    fin.clear();
    fin.open(NewFile);

    if (!fin)
        cerr << "Save warning: cannot reopen file for loading.\n";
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
        A->iseditable = false;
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
        A->iseditable = false;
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

static bool IsValidDiagramFile(istream& input)
{
    unordered_map<int, string> ids;
    vector<string> linkLines;

    bool separatorFound = false;
    string s;

    while (getline(input, s))
    {
        if (s.empty())
            continue;

        if (s == "---")
        {
            if (separatorFound)
                return false;

            separatorFound = true;
            continue;
        }

        istringstream in(s);

        if (!separatorFound)
        {
            string type;
            int id, x1, y1, x2, y2;

            if (!(in >> type >> id >> x1 >> y1 >> x2 >> y2))
                return false;

            bool knownType = type == "StartBlock" || type == "StopBlock" || type == "Trapezoid" || type == "InverseTrapezoid" || type == "CalcBlock" || type == "Romb";

            if (!knownType || id <= 0 || ids.count(id))
                return false;

            ids[id] = type;
        }
        else
        {
            linkLines.push_back(s);
        }
    }

    if (input.bad() || !separatorFound || ids.empty())
        return false;

    for (const auto& line : linkLines)
    {
        istringstream in(line);

        string fromType, toType, extra;
        int fromId, toId, port;
        char separator;

        if (!(in >> fromType >> fromId >> separator >> toType >> toId >> port))
            return false;

        if (separator != '|' || !ids.count(fromId) || !ids.count(toId))
            return false;

        if (ids.at(fromId) != fromType ||
            ids.at(toId) != toType)
            return false;

        if (port != 0 && !(fromType == "Romb" && port == 1))
            return false;

        if (in >> extra)
            return false;
    }

    return true;
}

void Load()
{
    if (!fin.is_open())
    {
        cerr << "Error: cannot open diagram file.\n";
        return;
    }
    fin.clear();
    fin.seekg(0, ios::beg);

    if (!IsValidDiagramFile(fin))
    {
        cerr << "Load error: empty or invalid diagram file.\n";

        fin.clear();
        fin.seekg(0, ios::beg);
        return;
    }

    fin.clear();
    fin.seekg(0, ios::beg);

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
