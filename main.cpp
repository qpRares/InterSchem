#include<stdio.h>
#include<math.h>
#include<bits/stdc++.h>
#include<graphics.h>
#include <winbgim.h>
#define PAD_X 10
#define PAD_Y 6
using namespace std;

ofstream fout("D:\\InterSchemSaves\\interschem.txt");
ifstream fin("D:\\InterSchemSaves\\interschem.txt");

const char File_Path[] = "D:\\InterSchemSaves";
char FileName[300] = "interschem";
char ConsoleText[300];
char Custom[300];

bool ok = 1;
bool MenuToggle = false;
bool toggle = false;
bool editingText = false;
bool eWasDown = false;

int page = 0;
int currentID = 0;
int lastx=0, lasty=0;
int port = 0;
int linkStartPort = 0;
int width = 0;
int height = 0;
int splitX = 0;
int splitY = 0;
int wrappedCodeLines = 0;
int wrappedConsoleLines = 0;

clock_t lastScrollTime = 0;
const int SCROLL_DELAY_MS = 300;
const int MAX_EXEC_STEPS = 100000;
int execSteps = 0;

unordered_map<string,int> Var;
vector<string> generatedCode;

struct Point
{
    int x,y;
};

enum class UIMode
{
    Normal,
    EditBlockText,
    EditFileName,
    Console
};

UIMode uiMode = UIMode::Normal;


class Shape
{
public:
    int x1,y1,x2,y2;
    int id;
    int midx,midy;
    char text[300];
    bool isbutton = false;
    bool iseditable = false;
    std::function<void()> onclick;
    void Normalize()
    {
        if(x1>x2) swap(x1,x2);
        if(y1>y2) swap(y1,y2);
    }
    Shape()
    {
        x1=y1=x2=y2=midx=midy=0;
        text[0] = '\0';
    }
    Shape(int x1,int y1,int x2,int y2,const char* t = "")
    {
        this->x1 = x1;
        this->x2 = x2;
        this->y1 = y1;
        this->y2 = y2;
        strcpy(text,t);
        Normalize();
        midx = (x1+x2)/2;
        midy = (y1+y2)/2;
    }
    Shape(const char* t)
    {
        x1=x2=y1=y2=midx=midy=0;
        strcpy(text,t);
    }
    virtual ~Shape() = default;
    void SetID(int id)
    {
        this->id = id;
    }
    void DrawText()
    {
        if(text[0]=='\0') return;

        int tw = textwidth(text);
        int th = textheight(text);
        outtextxy(midx - tw/2, midy - th/2, text);
    }
    void MoveBy(int dx, int dy)
    {
        x1 +=dx;
        x2 +=dx;
        y1  +=dy;
        y2 += dy;
        midx += dx;
        midy += dy;
    }
    void FitTextX1()
    {
        if(text[0]=='\0') return;
        int tw = textwidth(text);
        int th = textheight(text);

        midy = (y1+y2) / 2;

        x2 = x1 + tw + 2*PAD_X;

        y1 = midy - th/2 - PAD_Y;
        y2 = midy + th/2 + PAD_Y;
    }

    virtual void FitText()
    {
        if(text[0]=='\0') return;

        int tw = textwidth(text);
        int th = textheight(text);

        midx = (x1 + x2) / 2;
        midy = (y1 + y2) / 2;

        x1 = midx - tw/2 - PAD_X;
        x2 = midx + tw/2 + PAD_X;
        y1 = midy - th/2 - PAD_Y;
        y2 = midy + th/2 + PAD_Y;

        Normalize();
    }
    virtual Point EntryPoint()
    {
        return { midx, y1 };
    }

    virtual Point ExitPoint(int port = 0)
    {
        return { midx, y2 };
    }

    virtual void Draw(bool highlighted = false) = 0;
    virtual bool Inside(int mx,int my) = 0;
    virtual const char* Type() const = 0;
    virtual bool LeftHit(int mx,int my)
    {
        return mx >= x1 && mx < midx && my >= y1 && my <= y2;
    }
    virtual bool RightHit(int mx,int my)
    {
        return mx > midx && mx <=x2 && my >= y1 && my <= y2;
    }
    friend ostream & operator << (ostream & out, const Shape & a)
    {
        out << a.Type() << ' ' << a.id << ' ' << a.x1 <<' '<< a.y1 <<' '<< a.x2 <<' '<< a.y2 << ' ' << a.text << '\n' ;
        return out;
    }
};

class Dreptunghi:public Shape
{
public:
    Dreptunghi() : Shape() {}
    Dreptunghi(int x1,int y1,int x2,int y2,const char *t) : Shape(x1,y1,x2,y2,t) {}
    Dreptunghi(const char *t) : Shape(t) {}
    void Draw(bool highlighted = false) override
    {
        setcolor(highlighted ? YELLOW : WHITE);

        line(x1,y1,x2,y1);
        line(x1,y1,x1,y2);
        line(x1,y2,x2,y2);
        line(x2,y1,x2,y2);
        midx = (x1+x2)/2;
        midy = (y1+y2)/2;
        DrawText();

        setcolor(WHITE);
    }
    const char* Type() const override
    {
        return "Dreptunghi";
    }
    bool Inside(int mx,int my)
    {
        return mx>=x1 && mx<=x2 && my>=y1 &&my<=y2;
    }
};

class Romb:public Shape
{
public:
    Romb() : Shape() {}
    Romb(int x1,int y1,int x2,int y2,const char *t) : Shape(x1,y1,x2,y2,t) {}
    Romb(const char *t) : Shape(t) {}
    void Draw(bool highlighted = false) override
    {
        setcolor(highlighted ? YELLOW : WHITE);

        int LABEL_Y_OFFSET = 20;
        int LABEL_X_OFFSET = 6;
        outtextxy(x1 - textwidth("YES") - LABEL_X_OFFSET,midy - LABEL_Y_OFFSET,"YES");
        outtextxy(x2 + LABEL_X_OFFSET,midy - LABEL_Y_OFFSET,"NO");
        line(midx,y1,x2,midy);
        line(x1,midy,midx,y1);
        line(midx,y2,x2,midy);
        line(x1,midy,midx,y2);
        DrawText();

        setcolor(WHITE);
    }
    void FitText() override
    {
        if (text[0] == '\0') return;

        int tw = textwidth(text);
        int th = textheight(text);

        midx = (x1 + x2) / 2;
        midy = (y1 + y2) / 2;

        int halfW = tw + PAD_X;
        int halfH = th + PAD_Y;

        x1 = midx - halfW;
        x2 = midx + halfW;
        y1 = midy - halfH;
        y2 = midy + halfH;

        Normalize();
    }
    const char* Type() const override
    {
        return "Romb";
    }
    bool Inside(int mx,int my)
    {
        return mx>=x1 && mx<=x2 && my>=y1 &&my<=y2;
    }
    bool LeftHit(int mx,int my) override
    {
        return mx>=x1 && mx < midx && my>=y1 && my<=y2;
    }
    bool RightHit(int mx,int my) override
    {
        return mx>midx && mx <=x2 && my>=y1 && my<=y2;
    }
    Point ExitPoint(int port) override
    {
        if (port == 1)
            return { x1, midy};
        else
            return { x2, midy};
    }
};

class Trapezoid:public Shape
{
public:
    Trapezoid() : Shape() {}
    Trapezoid(int x1,int y1,int x2,int y2,const char *t) : Shape(x1,y1,x2,y2,t) {}
    Trapezoid(const char *t) : Shape(t) {}
    void FitText() override
    {
        if (text[0] == '\0') return;

        int tw = textwidth(text);
        int th = textheight(text);

        int dx = max(10, tw / 6);

        midx = (x1 + x2) / 2;
        midy = (y1 + y2) / 2;

        x1 = midx - tw/2 - PAD_X - dx;
        x2 = midx + tw/2 + PAD_X + dx;
        y1 = midy - th/2 - PAD_Y;
        y2 = midy + th/2 + PAD_Y;

        Normalize();
    }
    void Draw(bool highlighted = false) override
    {
        setcolor(highlighted ? YELLOW : WHITE);
        int dx = (x2 - x1) / 6;
        line(x1 + dx, y1, x2 - dx, y1);
        line(x2 - dx, y1, x2, y2);
        line(x2, y2, x1, y2);
        line(x1, y2, x1 + dx, y1);
        DrawText();
        setcolor(WHITE);
    }
    const char* Type() const override
    {
        return "Trapezoid";
    }
    bool Inside(int mx,int my)
    {
        return mx>=x1 && mx<=x2 && my>=y1 &&my<=y2;
    }
};

class InverseTrapezoid:public Shape
{
public:
    InverseTrapezoid() : Shape() {}
    InverseTrapezoid(int x1,int y1,int x2,int y2,const char *t) : Shape(x1,y1,x2,y2,t) {}
    InverseTrapezoid(const char *t) : Shape(t) {}
    void FitText() override
    {
        if (text[0] == '\0') return;

        int tw = textwidth(text);
        int th = textheight(text);

        int dx = max(10, tw / 6);

        midx = (x1 + x2) / 2;
        midy = (y1 + y2) / 2;

        x1 = midx - tw/2 - PAD_X - dx;
        x2 = midx + tw/2 + PAD_X + dx;
        y1 = midy - th/2 - PAD_Y;
        y2 = midy + th/2 + PAD_Y;

        Normalize();
    }
    void Draw(bool highlighted = false) override
    {
        setcolor(highlighted ? YELLOW : WHITE);
        int dx = (x2 - x1) / 6;
        line(x1, y1, x2, y1);
        line(x2, y1, x2 - dx, y2);
        line(x2 - dx, y2, x1 + dx, y2);
        line(x1 + dx, y2, x1, y1);
        DrawText();
        setcolor(WHITE);
    }
    const char* Type() const override
    {
        return "InverseTrapezoid";
    }
    bool Inside(int mx,int my)
    {
        return mx>=x1 && mx<=x2 && my>=y1 &&my<=y2;
    }
};

class CalcBlock: public Shape
{
public:
    CalcBlock() : Shape() {}
    CalcBlock(int x1,int y1,int x2,int y2,const char *t) : Shape(x1,y1,x2,y2,t) {}
    CalcBlock(const char *t) : Shape(t) {}
    void Draw(bool highlighted = false) override
    {
        setcolor(highlighted ? YELLOW : WHITE);
        line(x1,y1,x2,y1);
        line(x1,y1,x1,y2);
        line(x1,y2,x2,y2);
        line(x2,y1,x2,y2);
        midx = (x1+x2)/2;
        midy = (y1+y2)/2;
        DrawText();
        setcolor(WHITE);
    }
    const char* Type() const override
    {
        return "CalcBlock";
    }
    bool Inside(int mx,int my)
    {
        return mx>=x1 && mx<=x2 && my>=y1 &&my<=y2;
    }
};

class StartBlock : public Shape
{
public:
    StartBlock() : Shape() {}
    StartBlock(int x1,int y1,int x2,int y2,const char *t) : Shape(x1,y1,x2,y2,t) {}
    StartBlock(const char *t) : Shape(t) {}
    void Draw(bool highlighted = false) override
    {
        setcolor(highlighted ? YELLOW : WHITE);

        line(x1,y1,x2,y1);
        line(x1,y1,x1,y2);
        line(x1,y2,x2,y2);
        line(x2,y1,x2,y2);
        midx = (x1+x2)/2;
        midy = (y1+y2)/2;
        DrawText();

        setcolor(WHITE);
    }
    const char* Type() const override
    {
        return "StartBlock";
    }
    bool Inside(int mx,int my)
    {
        return mx>=x1 && mx<=x2 && my>=y1 &&my<=y2;
    }
};

class StopBlock : public Shape
{
public:
    StopBlock() : Shape() {}
    StopBlock(int x1,int y1,int x2,int y2,const char *t) : Shape(x1,y1,x2,y2,t) {}
    StopBlock(const char *t) : Shape(t) {}
    void Draw(bool highlighted = false) override
    {
        setcolor(highlighted ? YELLOW : WHITE);

        line(x1,y1,x2,y1);
        line(x1,y1,x1,y2);
        line(x1,y2,x2,y2);
        line(x2,y1,x2,y2);
        midx = (x1+x2)/2;
        midy = (y1+y2)/2;
        DrawText();

        setcolor(WHITE);
    }
    const char* Type() const override
    {
        return "StopBlock";
    }
    bool Inside(int mx,int my)
    {
        return mx>=x1 && mx<=x2 && my>=y1 &&my<=y2;
    }
};

class Link
{
public:
    Shape *from;
    Shape *to;
    int Port;
    friend ostream & operator << (ostream & out, const Link & a)
    {
        out << a.from->Type() << ' ' << a.from->id << ' '<< '|' << ' ' << a.to->Type() << ' ' << a.to->id << ' ' << a.Port <<'\n' ;
        return out;
    }
};

vector<unique_ptr<Shape>> Draggable;
vector<Dreptunghi> Menu;
vector<Dreptunghi> Buttons;
vector<Link> Links;

Shape* dragged = nullptr;
Shape* editing = nullptr;
Shape* hovered = nullptr;
Shape* linkStart = nullptr;

vector<string> consoleLines;
int consoleScroll = 0;
int codeScroll = 0;

string consolePrompt;
bool waitingInput = false;
string inputTargetVar;
vector<string> inputVars;
int inputIndex = 0;

Shape* execNode = nullptr;
int execPort = 0;
bool isRunning = false;


bool SegmentIntersectsRect(int x1, int y1, int x2, int y2, Shape* s)
{
    int rx1 = s->x1 - 5;
    int ry1 = s->y1 - 5;
    int rx2 = s->x2 + 5;
    int ry2 = s->y2 + 5;

    if (x1 == x2)
        return x1 >= rx1 && x1 <= rx2 &&
               !(max(y1, y2) < ry1 || min(y1, y2) > ry2);

    if (y1 == y2)
        return y1 >= ry1 && y1 <= ry2 &&
               !(max(x1, x2) < rx1 || min(x1, x2) > rx2);

    return false;
}

bool SegmentClear(int x1, int y1, int x2, int y2, const vector<unique_ptr<Shape>>& shapes,Shape* ignoreA, Shape* ignoreB)
{
    for (const auto& ptr : shapes)
    {
        Shape* s = ptr.get();

        if (s == ignoreA || s == ignoreB) continue;

        if (SegmentIntersectsRect(x1, y1, x2, y2, s))
            return false;
    }
    return true;
}

vector<Point> RouteManhattan(Point A, Point B, const vector<unique_ptr<Shape>>& shapes,Shape* from, Shape* to)
{
    vector<Point> path;
    path.push_back(A);

    int offset = 30;
    int midY = A.y + offset;

    Point p1 = { A.x, midY };
    Point p2 = { B.x, midY };

    if (SegmentClear(A.x, A.y, p1.x, p1.y, shapes, from, to) &&
            SegmentClear(p1.x, p1.y, p2.x, p2.y, shapes, from, to) &&
            SegmentClear(p2.x, p2.y, B.x, B.y, shapes, from, to))
    {
        path.push_back(p1);
        path.push_back(p2);
        path.push_back(B);
        return path;
    }
    int dx = 40;
    Point p3 = { A.x + dx, A.y };
    Point p4 = { A.x + dx, B.y };

    if (SegmentClear(A.x, A.y, p3.x, p3.y, shapes, from, to) &&
            SegmentClear(p3.x, p3.y, p4.x, p4.y, shapes, from, to) &&
            SegmentClear(p4.x, p4.y, B.x, B.y, shapes, from, to))
    {
        path.push_back(p3);
        path.push_back(p4);
        path.push_back(B);
        return path;
    }

    path.push_back({ A.x, B.y });
    path.push_back(B);
    return path;
}

void DrawManhattanLink(Link& l, const vector<unique_ptr<Shape>>& shapes,bool highlighted)
{
    setcolor(highlighted ? YELLOW : WHITE);
    Point A = l.from->ExitPoint(l.Port);
    Point B = l.to->EntryPoint();

    auto path = RouteManhattan(A, B, shapes, l.from, l.to);

    for (int i = 0; i + 1 < (int)path.size(); i++)
        line(path[i].x, path[i].y, path[i+1].x, path[i+1].y);

    Point last = path[path.size() - 2];
    Point dest = path.back();

    int dx = dest.x - last.x;
    int dy = dest.y - last.y;

    int arrow = 6;

    if (dx != 0)
    {
        line(dest.x, dest.y, dest.x - arrow, dest.y - arrow);
        line(dest.x, dest.y, dest.x - arrow, dest.y + arrow);
    }
    else
    {
        line(dest.x, dest.y, dest.x - arrow, dest.y - arrow);
        line(dest.x, dest.y, dest.x + arrow, dest.y - arrow);
    }
    setcolor(WHITE);
}

void StartBlockFunction()
{
    auto Q = make_unique<StartBlock>(250,250,350,350,"Start");
    Q->iseditable = false;
    Q->id = ++currentID;
    Q->FitText();
    Draggable.push_back(std::move(Q));

}
void StopBlockFunction()
{
    auto Q = make_unique<StopBlock>(250,250,350,350,"Stop");
    Q->iseditable = false;
    Q->id = ++currentID;
    Q->FitText();
    Draggable.push_back(std::move(Q));
}
void ReadBlockFunction()
{
    auto Q = make_unique<Trapezoid>(250,250,300,300,"");
    Q->iseditable = true;
    Q->id = ++currentID;
    Q->FitText();
    Draggable.push_back(std::move(Q));
}
void WriteBlockFunction()
{
    auto Q = make_unique<InverseTrapezoid>(250,250,300,300,"");
    Q->iseditable = true;
    Q->id = ++currentID;
    Q->FitText();
    Draggable.push_back(std::move(Q));
}
void IfBlockFunction()
{
    auto Q = make_unique<Romb>(250,250,300,300,"");
    Q->iseditable = true;
    Q->id = ++currentID;
    Q->FitText();
    Draggable.push_back(std::move(Q));
}
void CalcBlockFunction()
{
    auto Q = make_unique<CalcBlock>(250,250,350,300,"");
    Q->iseditable = true;
    Q->id = ++currentID;
    Q->FitText();
    Draggable.push_back(std::move(Q));
}
void File()
{
    char NewFile[1000];
    strcpy(NewFile,File_Path);
    strcat(NewFile,"\\");
    strcat(NewFile,FileName);
    strcat(NewFile,".txt");
    fout.close();
    fin.close();
    fout.open(NewFile, ios::app);
    fin.open(NewFile);
}
void Save()
{
    char NewFile[1000];
    strcpy(NewFile,File_Path);
    strcat(NewFile,"\\");
    strcat(NewFile,FileName);
    strcat(NewFile,".txt");
    fout.close();
    fout.open(NewFile);
    for (const auto& ptr : Draggable)
    {
        Shape* s = ptr.get();
        fout<<*s;
    }
    fout<<"---\n";
    for(auto &l : Links) fout<<l;
    fout.close();
}

int ToNumber(char *s)
{
    int nr = 0;
    for(int i=0; i<strlen(s); i++)
        nr = nr * 10 + s[i] - '0';
    return nr;
}
void Create(char *s)
{
    char *p = strtok(s," ");
    int id,x1,y1,x2,y2;
    char text[300];
    char type[100];
    int k = 0;
    while(p)
    {
        if(k==0)
            strcpy(type,p), k=1;
        else if(k==1)
            id = ToNumber(p), k = 2;
        else if(k==2)
            x1 = ToNumber(p), k = 3;
        else if(k==3)
            y1 = ToNumber(p), k = 4;
        else if(k==4)
            x2 = ToNumber(p), k = 5;
        else if(k==5)
            y2 = ToNumber(p), k = 6;
        else if(k==6)
            strcpy(text,p), k = 7;
        else if(k>=7)
            strcat(text," "), strcat(text, p);

        p=strtok(NULL," ");
    }

    if(!strcmp(type,"StartBlock"))
    {
        auto A = make_unique<StartBlock>(x1,y1,x2,y2,text);
        A->iseditable = true;
        A->SetID(id);
        Draggable.push_back(std::move(A));
    }
    else if(!strcmp(type,"Trapezoid"))
    {
        auto A = make_unique<Trapezoid>(x1,y1,x2,y2,text);
        A->iseditable = true;
        A->SetID(id);
        Draggable.push_back(std::move(A));
    }
    else if(!strcmp(type,"InverseTrapezoid"))
    {
        auto A = make_unique<InverseTrapezoid>(x1,y1,x2,y2,text);
        A->iseditable = true;
        A->SetID(id);
        Draggable.push_back(std::move(A));
    }
    else if(!strcmp(type,"Romb"))
    {
        auto A = make_unique<Romb>(x1,y1,x2,y2,text);
        A->iseditable = true;
        A->SetID(id);
        Draggable.push_back(std::move(A));
    }
    else if(!strcmp(type,"CalcBlock"))
    {
        auto A = make_unique<CalcBlock>(x1,y1,x2,y2,text);
        A->iseditable = true;
        A->SetID(id);
        Draggable.push_back(std::move(A));
    }
    else if(!strcmp(type,"StopBlock"))
    {
        auto A = make_unique<StopBlock>(x1,y1,x2,y2,text);
        A->iseditable = true;
        A->SetID(id);
        Draggable.push_back(std::move(A));
    }
    if(id>=currentID)
        currentID = id + 1;
}

void CreateLink(char *s)
{
    char fromType[50], toType[50];
    int fromId, toId, port;

    int cnt = sscanf(s,"%s %d | %s %d %d",fromType, &fromId,toType, &toId,&port);

    if (cnt != 5)
    {
        return;
    }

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

    Draggable.clear();
    string s;
    while(getline(fin,s))
    {
        if(s.empty()) continue;
        cout<<s<<'\n';
        if(s[0]=='-')
            break;
        Create(&s[0]);
    }
    while(getline(fin,s))
    {
        if(s.empty()) continue;
        cout<<s<<'\n';
        CreateLink(&s[0]);
    }

    char NewFile[1000];
    strcpy(NewFile,File_Path);
    strcat(NewFile,"\\");
    strcat(NewFile,FileName);
    strcat(NewFile,".txt");
    fin.close();
    fin.open(NewFile);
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
void ParseRead(char *s, char *out)
{
    out[0]='\0';
    bool space = false;
    int i = 0, j = 0;
    while (s[i])
    {
        if (s[i] == ',')
        {
            if (j > 0 && s[j-1] == ' ')
                j--;

            s[j++] = ',';
            s[j++] = ' ';

            i++;
            while (s[i] == ' ')
                i++;

            space = true;
            continue;
        }
        if (s[i] == ' ')
        {
            if (!space)
                s[j++] = ' ';
            space = true;
        }
        else
        {
            s[j++] = s[i];
            space = false;
        }

        i++;
    }
    if (j > 0 && s[j-1] == ' ')
        j--;

    s[j] = '\0';
    char *p = strtok(s,",;");
    while(p)
    {
        if(*p)
        {
            strcat(out,p);
            strcat(out,", ");
        }
        p=strtok(NULL,",;");
    }
    out[strlen(out)-2]='\0';
}
void ParseWrite(char *s, char *out)
{
    if(s[0]=='"')
    {
        out[0]='\0';
        strcat(out,"\\");
        strcpy(out,s);
        out[strlen(out)-1]='\0';
        strcat(out,"\"");
        return;
    }
    out[0]='\0';
    bool space = false;
    int i = 0, j = 0;
    while (s[i])
    {
        if (s[i] == ',')
        {
            if (j > 0 && s[j-1] == ' ')
                j--;

            s[j++] = ',';
            s[j++] = ' ';

            i++;
            while (s[i] == ' ')
                i++;

            space = true;
            continue;
        }
        if (s[i] == ' ')
        {
            if (!space)
                s[j++] = ' ';
            space = true;
        }
        else
        {
            s[j++] = s[i];
            space = false;
        }

        i++;
    }
    if (j > 0 && s[j-1] == ' ')
        j--;

    s[j] = '\0';
    char *p = strtok(s,",;");
    while(p)
    {
        if(*p)
        {
            strcat(out,p);
            strcat(out,", ");
        }
        p=strtok(NULL,",;");
    }
    out[strlen(out)-2]='\0';
}
void ParseCalcBlock(char *s, char *out)
{
    int i = 0, j = 0;
    bool space = false;

    while (s[i])
    {
        if (s[i] == '=')
        {
            if (j > 0 && out[j-1] == ' ')
                j--;

            out[j++] = ' ';
            out[j++] = '=';
            out[j++] = ' ';

            space = true;

            i++;
            while (s[i] == ' ')
                i++;
            continue;
        }

        if (s[i] == ' ')
        {
            if (!space)
                out[j++] = ' ';
            space = true;
        }
        else
        {
            out[j++] = s[i];
            space = false;
        }

        i++;
    }

    if (j > 0 && out[j-1] == ' ')
        j--;

    out[j] = '\0';
}
void ParseDecisionBlock(char *s, char *out)
{
    int i = 0, j = 0;
    bool space = false;

    while (s[i])
    {
        if ((s[i] == '=' && s[i+1] == '=') ||
                (s[i] == '!' && s[i+1] == '=') ||
                (s[i] == '<' && s[i+1] == '=') ||
                (s[i] == '>' && s[i+1] == '='))
        {
            if (j > 0 && out[j-1] == ' ')
                j--;

            out[j++] = ' ';
            out[j++] = s[i];
            out[j++] = s[i+1];
            out[j++] = ' ';

            space = true;
            i += 2;

            while (s[i] == ' ')
                i++;

            continue;
        }

        if (s[i] == '<' || s[i] == '>')
        {
            if (j > 0 && out[j-1] == ' ')
                j--;

            out[j++] = ' ';
            out[j++] = s[i];
            out[j++] = ' ';

            space = true;
            i++;

            while (s[i] == ' ')
                i++;

            continue;
        }

        if (s[i] == ' ')
        {
            if (!space)
                out[j++] = ' ';
            space = true;
        }
        else
        {
            out[j++] = s[i];
            space = false;
        }

        i++;
    }

    if (j > 0 && out[j-1] == ' ')
        j--;

    out[j] = '\0';
}
bool Validate()
{
    int StopNr=0,StartNr=0;
    unordered_map<Shape*,bool> Vis;
    for(auto it = Draggable.begin(); it!=Draggable.end(); it++)
    {
        //Blocurile trebuie sa aiba text
        if(strlen((*it)->text)==0)
            return 0;

        Vis[it->get()] = 0;
        if(strcmp((*it)->Type(),"StartBlock")==0)
        {
            StartNr++;
            Vis[it->get()] = 1;
        }
        else if(strcmp((*it)->Type(),"StopBlock")==0)
            StopNr++;
    }
    for(auto it = Links.begin(); it!=Links.end(); it++)
        Vis[it->to] = 1;
    //In toate blocurile intra ceva mai putin in start
    for(auto it : Vis)
        if(it.second==0)
            return 0;
    //Nu am bloc de start sau stop
    if(StopNr==0 || StartNr ==0)
        return 0;
    //Am mai multe start stop blocuri
    if(StopNr>1 || StartNr >1)
        return 0;
    return 1;
}

vector<string> tokenize(const string& s)
{
    vector<string> tokens;
    string cur;

    for (char c : s)
    {
        if (isspace(c))
            continue;

        if (isdigit(c))
        {
            cur.clear();
            cur += c;
            tokens.push_back(cur);
        }
        else if (isalpha(c))
        {
            cur.clear();
            cur += c;
            tokens.push_back(cur);
        }
        else
        {
            string op(1, c);
            tokens.push_back(op);
        }
    }
    return tokens;
}
int ToInt(const string& tok)
{
    int nr=0;
    for(int i=0; i<tok.size(); i++)
        nr=nr*10 + (tok[i] - '0');
    return nr;
}
int getValue(const string& tok, unordered_map<string,int>& Var)
{
    if (isdigit(tok[0]))
        return ToInt(tok);

    return Var[tok];
}

void evalMulDiv(vector<string>& t, unordered_map<string,int>& Var)
{
    for (int i = 0; i < (int)t.size(); i++)
    {
        if (t[i] == "*" || t[i] == "/" || t[i] == "%")
        {
            int a = getValue(t[i-1], Var);
            int b = getValue(t[i+1], Var);

            int res;
            if (t[i] == "*") res = a * b;
            else if (t[i] == "/") res = a / b;
            else                  res = a % b;

            t[i-1] = std::to_string(res);
            t.erase(t.begin() + i, t.begin() + i + 2);
            i--;
        }
    }
}
int evalAddSub(vector<string>& t, unordered_map<string,int>& Var)
{
    int res = getValue(t[0], Var);

    for (int i = 1; i < (int)t.size(); i += 2)
    {
        int val = getValue(t[i+1], Var);

        if (t[i] == "+") res += val;
        else res -= val;
    }
    return res;
}


int evalExpression(const string& expr, unordered_map<string,int>& Var)
{
    vector<string> tokens;
    string cur;

    for (int i = 0; i < (int)expr.size(); i++)
    {
        char c = expr[i];

        if (isspace(c))
            continue;

        if (isdigit(c) || isalpha(c))
        {
            cur.clear();
            while (i < (int)expr.size() && (isdigit(expr[i]) || isalpha(expr[i])))
                cur += expr[i++];
            i--;
            tokens.push_back(cur);
        }
        else
        {
            tokens.push_back(string(1, c));
        }
    }

    evalMulDiv(tokens, Var);
    return evalAddSub(tokens, Var);
}

void consoleAddLine(const string& msg)
{
    consoleLines.push_back(msg);
    if ((int)consoleLines.size() > 300)
        consoleLines.erase(consoleLines.begin());
}

void consoleSetPrompt(const string& p)
{
    consolePrompt = p;
}

vector<string> splitVars(const char* txt)
{
    vector<string> vars;
    char buf[300];
    strncpy(buf, txt ? txt : "", sizeof(buf));
    buf[sizeof(buf)-1] = '\0';

    char* p = strtok(buf, " ,");
    while (p)
    {
        if (*p) vars.push_back(p);
        p = strtok(NULL, " ,");
    }
    return vars;
}

Shape* findStartNode()
{
    for (const auto& ptr : Draggable)
    {
        Shape* s = ptr.get();

        if (strcmp(s->Type(), "StartBlock") == 0)
            return s;
    }
    return nullptr;
}

Shape* nextNodeFrom(Shape* node, int port)
{
    for (auto& l : Links)
        if (l.from == node && l.Port == port)
            return l.to;
    return nullptr;
}

void runUntilPause()
{
    while (isRunning && execNode && strcmp(execNode->Type(), "StopBlock") != 0 && execSteps < MAX_EXEC_STEPS)
    {
        execSteps++;
        if (strcmp(execNode->Type(), "Trapezoid") == 0)
        {
            if (inputVars.empty())
            {
                inputVars = splitVars(execNode->text);
                inputIndex = 0;
            }

            if (inputIndex < (int)inputVars.size())
            {
                waitingInput = true;
                inputTargetVar = inputVars[inputIndex];
                consoleSetPrompt("Insert value for: " + inputTargetVar);
                uiMode = UIMode::Console;
                return;
            }

            inputVars.clear();
        }
        else if (strcmp(execNode->Type(), "InverseTrapezoid") == 0)
        {
            char s[300];
            strncpy(s, execNode->text, sizeof(s));
            s[sizeof(s)-1] = '\0';

            if (s[0] == '"')
            {
                size_t n = strlen(s);
                if (n >= 2 && s[n-1] == '"')
                {
                    s[n-1] = '\0';
                    consoleAddLine(string(s + 1));
                }
                else
                {
                    consoleAddLine(string(s));
                }
            }
            else
            {
                auto vars = splitVars(s);
                for (auto& v : vars)
                    consoleAddLine(v + " = " + std::to_string(Var[v]));
            }
        }

        else if (strcmp(execNode->Type(), "CalcBlock") == 0)
        {
            char s[300];
            strcpy(s, execNode->text);

            char* eq = strchr(s, '=');

            *eq = '\0';
            char* left = s;
            char* right = eq + 1;

            while (*left == ' ') left++;
            while (*right == ' ') right++;

            for (int i = (int)strlen(left) - 1; i >= 0 && left[i] == ' '; --i)
                left[i] = '\0';

            string VarName(left);
            string Expression(right);

            Var[VarName] = evalExpression(Expression, Var);
        }

        else if (strcmp(execNode->Type(), "Romb") == 0)
        {
            char s[300];
            strcpy(s, execNode->text);

            char* op = nullptr;
            const char* ops[] = {"==", "!=", "<=", ">=", "<", ">"};

            for (auto o : ops)
            {
                op = strstr(s, o);
                if (op) break;
            }

            string oper;
            if (op[0] && op[1] && (op[1] == '=')) oper = string(op, 2);
            else oper = string(op, 1);

            *op = '\0';
            char* right = op + oper.size();

            string leftExpr = string(s);
            string rightExpr = string(right ? right : "");

            int L = evalExpression(leftExpr, Var);
            int R = evalExpression(rightExpr, Var);

            bool result = false;
            if (oper == "==") result = (L == R);
            else if (oper == "!=") result = (L != R);
            else if (oper == "<")  result = (L < R);
            else if (oper == "<=") result = (L <= R);
            else if (oper == ">")  result = (L > R);
            else if (oper == ">=") result = (L >= R);

            execPort = result ? 1 : 0;
        }
        Shape* nxt = nextNodeFrom(execNode, execPort);

        execNode = nxt;
        execPort = 0;
    }
    if (isRunning)
    {
        isRunning = false;
        waitingInput = false;
        inputVars.clear();
        inputTargetVar.clear();

        if (execSteps >= MAX_EXEC_STEPS)
        {
            consoleAddLine("Error: possible infinite loop detected.");
            consoleSetPrompt("Execution stopped. Press Enter to exit.");
        }
        else
        {
            consoleSetPrompt("Finished. Press Enter to exit console.");
        }

        uiMode = UIMode::Console;
    }
}
void Run()
{
    if (Validate() != 1)
    {
        consoleLines.clear();
        consoleScroll = 0;
        consoleAddLine("Validate failed.");
        consoleSetPrompt("Press Enter to exit.");
        uiMode = UIMode::Console;
        isRunning = false;
        return;
    }
    Var.clear();
    consoleLines.clear();
    consoleScroll = 0;
    execSteps = 0;

    execNode = findStartNode();
    execPort = 0;
    isRunning = true;

    consoleAddLine("Running...");
    uiMode = UIMode::Console;

    runUntilPause();
}

string makeIndent(int indent)
{
    return string(indent * 4, ' ');
}
void emit(int indent, const string& line)
{
    generatedCode.push_back(makeIndent(indent) + line);
}


Shape* nextBuildNode(Shape* from, int port)
{
    for (auto& l : Links)
        if (l.from == from && l.Port == port)
            return l.to;
    return nullptr;
}

Shape* findStopNode()
{
    for (const auto& ptr : Draggable)
    {
        Shape* s = ptr.get();

        if (strcmp(s->Type(), "StopBlock") == 0)
            return s;
    }
    return nullptr;
}

vector<Shape*> outgoingAllPorts(Shape* from)
{
    vector<Shape*> out;
    for (auto& l : Links)
        if (l.from == from)
            out.push_back(l.to);
    return out;
}

bool reachableBFS(Shape* start, Shape* target)
{
    if (!start || !target) return false;
    if (start == target) return true;

    unordered_set<Shape*> vis;
    queue<Shape*> q;
    vis.insert(start);
    q.push(start);

    while (!q.empty())
    {
        Shape* u = q.front();
        q.pop();
        if (u == target) return true;

        for (auto* v : outgoingAllPorts(u))
        {
            if (!v) continue;
            if (!vis.count(v))
            {
                vis.insert(v);
                q.push(v);
            }
        }
    }
    return false;
}

bool detectWhile(Shape* romb, int& loopPort, Shape*& loopEntry, Shape*& exitEntry)
{
    loopPort = -1;
    loopEntry = exitEntry = nullptr;

    Shape* a0 = nextBuildNode(romb, 0);
    Shape* a1 = nextBuildNode(romb, 1);

    bool loop0 = (a0 && reachableBFS(a0, romb));
    bool loop1 = (a1 && reachableBFS(a1, romb));

    if (loop0 == loop1)
        return false;

    loopPort = loop0 ? 0 : 1;
    int exitPort = 1 - loopPort;

    loopEntry = nextBuildNode(romb, loopPort);
    exitEntry = nextBuildNode(romb, exitPort);

    return (loopEntry != nullptr && exitEntry != nullptr);
}

unordered_map<Shape*, int> distBFS(Shape* start)
{
    unordered_map<Shape*, int> dist;
    if (!start) return dist;

    queue<Shape*> q;
    dist[start] = 0;
    q.push(start);

    while (!q.empty())
    {
        Shape* u = q.front();
        q.pop();
        int du = dist[u];

        for (auto* v : outgoingAllPorts(u))
        {
            if (!v) continue;
            if (!dist.count(v))
            {
                dist[v] = du + 1;
                q.push(v);
            }
        }
    }
    return dist;
}

Shape* findJoinNode(Shape* a, Shape* b, Shape* forbid)
{
    if (!a || !b) return nullptr;

    auto da = distBFS(a);
    auto db = distBFS(b);

    Shape* best = nullptr;
    long long bestScore = (1LL<<60);

    for (auto& it : da)
    {
        Shape* node = it.first;
        if (!node) continue;
        if (node == forbid) continue;

        auto jt = db.find(node);
        if (jt == db.end()) continue;

        long long score = (long long)it.second + (long long)jt->second;
        if (score < bestScore)
        {
            bestScore = score;
            best = node;
        }
    }

    return best;
}

static Shape* buildSequence(Shape* node,unordered_set<Shape*>& stopSet,int& indent,bool& buildOk)
{
    unordered_set<Shape*> inPath;

    while (buildOk && node && !stopSet.count(node) && strcmp(node->Type(), "StopBlock") != 0)
    {
        if (inPath.count(node))
        {
            consoleAddLine("Build error: unsupported cycle (not a while-loop).");
            buildOk = false;
            return node;
        }
        inPath.insert(node);
        if (strcmp(node->Type(), "Trapezoid") == 0)
        {
            char s[300];
            strcpy(s, node->text);

            vector<string> vars;
            char* p = strtok(s, " ,");
            while (p)
            {
                vars.push_back(p);
                p = strtok(NULL, " ,");
            }

            if (!vars.empty())
            {
                string decl = "int ";
                for (auto& v : vars) decl += v + ", ";
                decl.pop_back();
                decl.pop_back();
                decl += ";";
                emit(indent, decl);

                for (auto& v : vars)
                    emit(indent, "cin >> " + v + ";");
            }

            Shape* nxt = nextBuildNode(node, 0);
            if (!nxt)
            {
                consoleAddLine("Build error: missing outgoing connection from READ block.");
                buildOk = false;
                return node;
            }
            node = nxt;
            continue;
        }

        if (strcmp(node->Type(), "InverseTrapezoid") == 0)
        {
            char s[300];
            strcpy(s, node->text);

            if (s[0] == '"')
            {
                emit(indent, "cout << " + string(s) + ";");
            }
            else
            {
                char* p = strtok(s, " ,");
                while (p)
                {
                    emit(indent, "cout << " + string(p) + ";");
                    p = strtok(NULL, " ,");
                }
            }

            Shape* nxt = nextBuildNode(node, 0);
            if (!nxt)
            {
                consoleAddLine("Build error: missing outgoing connection from WRITE block.");
                buildOk = false;
                return node;
            }
            node = nxt;
            continue;
        }

        if (strcmp(node->Type(), "CalcBlock") == 0)
        {
            emit(indent, string(node->text) + ";");

            Shape* nxt = nextBuildNode(node, 0);
            if (!nxt)
            {
                consoleAddLine("Build error: missing outgoing connection from EXPR block.");
                buildOk = false;
                return node;
            }
            node = nxt;
            continue;
        }

        if (strcmp(node->Type(), "Romb") == 0)
        {
            int loopPort = -1;
            Shape *loopEntry = nullptr, *exitEntry = nullptr;

            if (detectWhile(node, loopPort, loopEntry, exitEntry))
            {
                string cond = string(node->text);
                if (loopPort == 0)
                    cond = "!(" + cond + ")";

                emit(indent, "while ( " + cond + " )");
                emit(indent, "{");
                indent++;

                unordered_set<Shape*> loopStop;
                loopStop.insert(node);

                Shape* stoppedAt = buildSequence(loopEntry, loopStop, indent, buildOk);
                if (!buildOk) return stoppedAt;

                indent--;
                emit(indent, "}");

                node = exitEntry;
                continue;
            }

            Shape* yesEntry = nextBuildNode(node, 1);
            Shape* noEntry  = nextBuildNode(node, 0);

            if (!yesEntry || !noEntry)
            {
                consoleAddLine("Build error: IF block must have BOTH YES and NO connections.");
                buildOk = false;
                return node;
            }

            Shape* join = findJoinNode(yesEntry, noEntry, node);

            if (!join)
            {
                Shape* stop = findStopNode();
                if (stop && reachableBFS(yesEntry, stop) && reachableBFS(noEntry, stop))
                    join = stop;
            }

            if (!join)
            {
                consoleAddLine("Build error: cannot find a merge point for IF/ELSE (unstructured flow).");
                buildOk = false;
                return node;
            }

            emit(indent, "if ( " + string(node->text) + " )");
            emit(indent, "{");
            indent++;

            unordered_set<Shape*> stopYes;
            stopYes.insert(join);
            buildSequence(yesEntry, stopYes, indent, buildOk);
            if (!buildOk) return join;

            indent--;
            emit(indent, "}");
            emit(indent, "else");
            emit(indent, "{");
            indent++;

            unordered_set<Shape*> stopNo;
            stopNo.insert(join);
            buildSequence(noEntry, stopNo, indent, buildOk);
            if (!buildOk) return join;

            indent--;
            emit(indent, "}");

            node = join;
            continue;
        }

        consoleAddLine(string("Build error: unsupported block type: ") + node->Type());
        buildOk = false;
        return node;
    }

    return node;
}

void BuildBlockFunction()
{
    generatedCode.clear();
    codeScroll = 0;

    consoleLines.clear();
    consoleScroll = 0;

    if (Validate() != 1)
    {
        consoleAddLine("Build: Validate failed.");
        consoleSetPrompt("Press Enter to exit.");
        uiMode = UIMode::Console;
        return;
    }

    Shape* start = findStartNode();
    if (!start)
    {
        consoleAddLine("Build error: missing StartBlock.");
        consoleSetPrompt("Press Enter to exit.");
        uiMode = UIMode::Console;
        return;
    }

    Shape* first = nextBuildNode(start, 0);
    if (!first)
    {
        consoleAddLine("Build error: StartBlock has no outgoing connection.");
        consoleSetPrompt("Press Enter to exit.");
        uiMode = UIMode::Console;
        return;
    }

    int indent = 0;
    emit(indent, "#include <iostream>");
    emit(indent, "using namespace std;");
    emit(indent, "int main()");
    emit(indent, "{");
    indent++;

    bool buildOk = true;
    unordered_set<Shape*> stopNone;

    Shape* stoppedAt = buildSequence(first, stopNone, indent, buildOk);

    if (buildOk && (!stoppedAt || strcmp(stoppedAt->Type(), "StopBlock") != 0))
    {
        consoleAddLine("Build warning: did not reach StopBlock (check connections).");
    }

    if (!buildOk)
    {
        consoleSetPrompt("Build failed. Press Enter to exit.");
        uiMode = UIMode::Console;
        return;
    }

    emit(indent, "return 0;");
    indent--;
    emit(indent, "}");

    char NewFile[1000];
    strcpy(NewFile, File_Path);
    strcat(NewFile, "\\");
    strcat(NewFile, "Code\\");
    strcat(NewFile, FileName);
    strcat(NewFile, ".txt");

    ofstream f(NewFile);
    for (auto& line : generatedCode)
        f << line << '\n';
    f.close();

    consoleAddLine("Build OK: code generated.");
    consoleSetPrompt("Press Enter to exit.");
    uiMode = UIMode::Console;
}


vector<string> wrapLine(const string& line, int maxWidth)
{
    vector<string> out;
    string current;

    for (char c : line)
    {
        current += c;
        if (textwidth((char*)current.c_str()) > maxWidth)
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

void Redraw(int& page,bool MenuToggle,vector<Dreptunghi>& Menu,vector<Dreptunghi>& Buttons, const vector<unique_ptr<Shape>>& Draggable,vector<Link>& Links,bool editingText,char* overlayText)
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
        DrawManhattanLink(l,Draggable,highlight);
    }

    if (uiMode == UIMode::EditBlockText && overlayText)
    {
        int x = splitX + 5;
        int y = splitY + 10;
        int lineH = textheight("A") + 2;
        int maxW = width - x - 10;

        outtextxy(x, y, (char*)"Edit Text:");
        y += lineH + 4;

        auto w = wrapLine(string(overlayText), maxW);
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

        auto w = wrapLine(string(overlayText), maxW);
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
        outtextxy(splitX + 10, py + lineH, overlayText ? overlayText : (char*)"");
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
    char text[300] = "";
    int len = 0;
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
            Redraw(page, MenuToggle, Menu, Buttons, Draggable, Links, true, text);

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
                        char NewText[300], ToParse[300];
                        strcpy(ToParse, text);

                        if (strcmp(editing->Type(), "Trapezoid") == 0)
                            ParseRead(ToParse, NewText);
                        else if (strcmp(editing->Type(), "InverseTrapezoid") == 0)
                            ParseWrite(ToParse, NewText);
                        else if (strcmp(editing->Type(), "CalcBlock") == 0)
                            ParseCalcBlock(ToParse, NewText);
                        else if (strcmp(editing->Type(), "Romb") == 0)
                            ParseDecisionBlock(ToParse, NewText);
                        else
                            strcpy(NewText, ToParse);

                        strcpy(editing->text, NewText);
                        editing->FitText();

                        uiMode = UIMode::Normal;
                        editing = nullptr;
                    }
                    else if (uiMode == UIMode::EditFileName)
                    {
                        strcpy(FileName, text);
                        File();

                        uiMode = UIMode::Normal;
                    }
                    else if (uiMode == UIMode::Console)
                    {
                        if (waitingInput)
                        {
                            int val = atoi(text);
                            Var[inputTargetVar] = val;

                            consoleAddLine(inputTargetVar + " = " + std::to_string(val));

                            waitingInput = false;
                            inputTargetVar.clear();
                            inputIndex++;

                            len = 0;
                            text[0] = '\0';

                            runUntilPause();
                        }
                        else
                        {
                            uiMode = UIMode::Normal;
                        }
                    }

                    len = 0;
                    text[0] = '\0';

                    bool overlay = (uiMode != UIMode::Normal);
                    Redraw(page, MenuToggle, Menu, Buttons, Draggable, Links, overlay, overlay ? text : nullptr);
                }
                else if (ch == 8 && len > 0)
                {
                    text[--len] = '\0';
                }
                else if (len < 299 && ch >= 32)
                {
                    text[len++] = ch;
                    text[len] = '\0';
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

                strcpy(text, editing->text);
                len = strlen(text);
            }
        }
    }
    getch();
    closegraph();
    return 0;
}
