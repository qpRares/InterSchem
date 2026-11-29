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

const string File_Path = "D:\\InterSchemSaves";
string FileName = "interschem";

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

char* winText(const string& s)
{
    return const_cast<char*>(s.c_str());
}

class Shape
{
public:
    int x1,y1,x2,y2;
    int id;
    int midx,midy;
    string text;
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
    }
    Shape(int x1,int y1,int x2,int y2,const string& t)
    {
        this->x1 = x1;
        this->x2 = x2;
        this->y1 = y1;
        this->y2 = y2;
        text = t;
        Normalize();
        midx = (x1+x2)/2;
        midy = (y1+y2)/2;
    }
    Shape(const string& t)
    {
        x1=x2=y1=y2=midx=midy=0;
        text = t;
    }
    virtual ~Shape() = default;
    void SetID(int id)
    {
        this->id = id;
    }
    void DrawText()
    {
        if(text.empty()) return;

        int tw = textwidth(winText(text));
        int th = textheight(winText(text));
        outtextxy(midx - tw/2, midy - th/2, winText(text));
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
        if(text.empty()) return;
        int tw = textwidth(winText(text));
        int th = textheight(winText(text));

        midy = (y1+y2) / 2;

        x2 = x1 + tw + 2*PAD_X;

        y1 = midy - th/2 - PAD_Y;
        y2 = midy + th/2 + PAD_Y;
    }

    virtual void FitText()
    {
        if(text.empty()) return;

        int tw = textwidth(winText(text));
        int th = textheight(winText(text));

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
    Dreptunghi(int x1,int y1,int x2,int y2,const string& t) : Shape(x1,y1,x2,y2,t) {}
    Dreptunghi(const string& t) : Shape(t) {}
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
    Romb(int x1,int y1,int x2,int y2,const string& t) : Shape(x1,y1,x2,y2,t) {}
    Romb(const string& t) : Shape(t) {}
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
        if (text.empty()) return;

        int tw = textwidth(winText(text));
        int th = textheight(winText(text));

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
    Trapezoid(int x1,int y1,int x2,int y2,const string& t) : Shape(x1,y1,x2,y2,t) {}
    Trapezoid(const string& t) : Shape(t) {}
    void FitText() override
    {
        if (text.empty()) return;

        int tw = textwidth(winText(text));
        int th = textheight(winText(text));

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
    InverseTrapezoid(int x1,int y1,int x2,int y2,const string& t) : Shape(x1,y1,x2,y2,t) {}
    InverseTrapezoid(const string& t) : Shape(t) {}
    void FitText() override
    {
        if (text.empty()) return;

        int tw = textwidth(winText(text));
        int th = textheight(winText(text));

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
    CalcBlock(int x1,int y1,int x2,int y2,const string& t) : Shape(x1,y1,x2,y2,t) {}
    CalcBlock(const string& t) : Shape(t) {}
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
    StartBlock(int x1,int y1,int x2,int y2,const string& t) : Shape(x1,y1,x2,y2,t) {}
    StartBlock(const string& t) : Shape(t) {}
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
    StopBlock(int x1,int y1,int x2,int y2,const string& t) : Shape(x1,y1,x2,y2,t) {}
    StopBlock(const string& t) : Shape(t) {}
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


vector<Point> RouteDijkstra(Point A, Point B, const vector<unique_ptr<Shape>>& shapes, Shape* from,Shape* to, int exitPort)
{
    const int STUB = 24;
    const int GAP = 12;
    const int TURN_COST = 16;

    const int MIN_X = 8;
    const int MAX_X = splitX - 8;
    const int MIN_Y = 40;
    const int MAX_Y = height - 8;

    // First, exit the source block.
    Point S = A;

    if (strcmp(from->Type(), "Romb") == 0)
        S.x += (exitPort == 1 ? -STUB : STUB);
    else
        S.y += STUB;

    // Always approach the destination from above.
    Point T = {B.x, B.y - STUB};

    auto inBounds = [&](Point p)
    {
        return p.x >= MIN_X && p.x <= MAX_X &&
               p.y >= MIN_Y && p.y <= MAX_Y;
    };

    if (!inBounds(S) || !inBounds(T))
        return {};

    // Check the connector segments.
    if (!SegmentClear(A.x, A.y, S.x, S.y, shapes, from, nullptr))
        return {};

    if (!SegmentClear(T.x, T.y, B.x, B.y, shapes, nullptr, to))
        return {};

    // Build compressed X/Y coordinates.
    vector<int> xs = {MIN_X, MAX_X, S.x, T.x};
    vector<int> ys = {MIN_Y, MAX_Y, S.y, T.y};

    for (const auto& ptr : shapes)
    {
        const Shape* q = ptr.get();

        xs.push_back(q->x1 - GAP);
        xs.push_back(q->x2 + GAP);

        ys.push_back(q->y1 - GAP);
        ys.push_back(q->y2 + GAP);
    }

    auto normalize = [](vector<int>& v, int lo, int hi)
    {
        v.erase(
            remove_if(v.begin(), v.end(),
                [&](int a) { return a < lo || a > hi; }),
            v.end()
        );

        sort(v.begin(), v.end());
        v.erase(unique(v.begin(), v.end()), v.end());
    };

    normalize(xs, MIN_X, MAX_X);
    normalize(ys, MIN_Y, MAX_Y);

    const int nx = (int)xs.size();
    const int ny = (int)ys.size();

    auto index = [&](int x, int y)
    {
        return y * nx + x;
    };

    int startX = lower_bound(xs.begin(), xs.end(), S.x) - xs.begin();
    int startY = lower_bound(ys.begin(), ys.end(), S.y) - ys.begin();

    int endX = lower_bound(xs.begin(), xs.end(), T.x) - xs.begin();
    int endY = lower_bound(ys.begin(), ys.end(), T.y) - ys.begin();

    int start = index(startX, startY);
    int goal = index(endX, endY);

    // Determine which nodes are outside all blocks.
    vector<char> freeNode(nx * ny, false);

    for (int y = 0; y < ny; ++y)
    {
        for (int x = 0; x < nx; ++x)
        {
            freeNode[index(x, y)] = SegmentClear(
                xs[x], ys[y], xs[x], ys[y],
                shapes, nullptr, nullptr
            );
        }
    }

    if (!freeNode[start] || !freeNode[goal])
        return {};

    // Dijkstra: state = node + incoming direction.
    const long long INF = LLONG_MAX / 4;

    vector<long long> dist(nx * ny * 5, INF);
    vector<int> previous(nx * ny * 5, -1);

    priority_queue<pair<long long, int>, vector<pair<long long, int>>, greater<pair<long long, int>>> pq;

    int startState = start * 5 + 4;

    dist[startState] = 0;
    pq.push({0, startState});

    const int dx[4] = {-1, 1, 0, 0};
    const int dy[4] = {0, 0, -1, 1};

    while (!pq.empty())
    {
        pair<long long, int> current = pq.top();
        pq.pop();

        long long cost = current.first;
        int state = current.second;

        if (cost != dist[state])
            continue;

        int node = state / 5;
        int previousDirection = state % 5;

        if (node == goal)
            break;

        int x = node % nx;
        int y = node / nx;

        for (int dir = 0; dir < 4; ++dir)
        {
            int xx = x + dx[dir];
            int yy = y + dy[dir];

            if (xx < 0 || xx >= nx || yy < 0 || yy >= ny)
                continue;

            int next = index(xx, yy);

            if (!freeNode[next])
                continue;

            // An edge must not intersect any block.
            if (!SegmentClear(xs[x], ys[y], xs[xx], ys[yy], shapes, nullptr, nullptr))
                continue;

            long long weight =
                abs(xs[x] - xs[xx]) +
                abs(ys[y] - ys[yy]);

            if (previousDirection != 4 &&
                previousDirection != dir)
            {
                weight += TURN_COST;
            }

            int nextState = next * 5 + dir;

            if (dist[nextState] > cost + weight)
            {
                dist[nextState] = cost + weight;
                previous[nextState] = state;

                pq.push({dist[nextState], nextState});
            }
        }
    }

    // Find the best arrival direction.
    int endState = -1;

    for (int dir = 0; dir < 5; ++dir)
    {
        int candidate = goal * 5 + dir;

        if (dist[candidate] != INF &&
            (endState == -1 || dist[candidate] < dist[endState]))
        {
            endState = candidate;
        }
    }

    if (endState == -1)
        return {};

    // Reconstruct the path.
    vector<Point> middle;

    for (int state = endState;
         state != -1;
         state = previous[state])
    {
        int node = state / 5;

        middle.push_back({
            xs[node % nx],
            ys[node / nx]
        });
    }

    reverse(middle.begin(), middle.end());

    vector<Point> path;
    path.push_back(A);

    for (Point p : middle)
    {
        if (path.back().x != p.x || path.back().y != p.y)
            path.push_back(p);
    }

    if (path.back().x != B.x || path.back().y != B.y)
        path.push_back(B);

    // Remove unnecessary collinear points.
    vector<Point> simplified;

    for (Point p : path)
    {
        if (!simplified.empty() &&
            simplified.back().x == p.x &&
            simplified.back().y == p.y)
            continue;

        while (simplified.size() >= 2)
        {
            Point a = simplified[simplified.size() - 2];
            Point b = simplified.back();

            if ((a.x == b.x && b.x == p.x) ||
                (a.y == b.y && b.y == p.y))
            {
                simplified.pop_back();
            }
            else
                break;
        }

        simplified.push_back(p);
    }

    return simplified;
}

void DrawDijkstraLink(Link& l, const vector<unique_ptr<Shape>>& shapes, bool highlighted)
{
    Point A = l.from->ExitPoint(l.Port);
    Point B = l.to->EntryPoint();

    vector<Point> path = RouteDijkstra(A, B, shapes, l.from, l.to, l.Port);

    // No collision-free route exists.
    if (path.size() < 2)
        return;

    setcolor(highlighted ? YELLOW : WHITE);

    for (size_t i = 1; i < path.size(); ++i)
    {
        line(
            path[i - 1].x, path[i - 1].y,
            path[i].x, path[i].y
        );
    }

    // Arrow always points downward into the target.
    const int arrow = 6;

    line(B.x, B.y, B.x - arrow, B.y - arrow);
    line(B.x, B.y, B.x + arrow, B.y - arrow);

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

void Create(const string& s)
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

void CreateLink(const string& s)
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

string trim(const string& s)
{
    size_t first = s.find_first_not_of(" \t\r\n");

    if (first == string::npos)
        return "";

    size_t last = s.find_last_not_of(" \t\r\n");

    return s.substr(first, last - first + 1);
}

string normalizeSpaces(const string& s)
{
    istringstream in(s);
    string word, result;

    while (in >> word)
    {
        if (!result.empty())
            result += " ";

        result += word;
    }

    return result;
}

string ParseRead(const string& s)
{
    string cleaned = s;

    replace(cleaned.begin(), cleaned.end(), ';', ',');

    istringstream in(cleaned);
    string token, result;

    while (getline(in, token, ','))
    {
        token = normalizeSpaces(token);

        if (token.empty())
            continue;

        if (!result.empty())
            result += ", ";

        result += token;
    }

    return result;
}

string ParseWrite(const string& s)
{
    if (!s.empty() && s.front() == '"')
        return s;

    return ParseRead(s);
}

string ParseCalcBlock(const string& s)
{
    string result;

    for (char c : s)
    {
        if (c == '=')
            result += " = ";
        else
            result += c;
    }

    return normalizeSpaces(result);
}

string ParseDecisionBlock(const string& s)
{
    string result;

    for (size_t i = 0; i < s.size(); i++)
    {
        char c = s[i];

        if ((c == '=' || c == '!' || c == '<' || c == '>') && i + 1 < s.size() && s[i + 1] == '=')
        {
            result += " ";
            result += c;
            result += "= ";
            i++;
        }
        else if (c == '<' || c == '>')
        {
            result += " ";
            result += c;
            result += " ";
        }
        else
        {
            result += c;
        }
    }

    return normalizeSpaces(result);
}

bool Validate()
{
    int StopNr=0,StartNr=0;
    unordered_map<Shape*,bool> Vis;
    for(auto it = Draggable.begin(); it!=Draggable.end(); it++)
    {

        if((*it)->text.empty())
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

    for(auto it : Vis)
        if(it.second==0)
            return 0;

    if(StopNr==0 || StartNr ==0)
        return 0;

    if(StopNr>1 || StartNr >1)
        return 0;

    for (const auto& ptr : Draggable)
    {
        Shape* s = ptr.get();
        string type = s->Type();

        bool port0 = false;
        bool port1 = false;

        for (const auto& l : Links)
        {
            if (l.from != s)
                continue;

            if (l.Port == 0) port0 = true;
            if (l.Port == 1) port1 = true;
        }

        if (type == "StopBlock")
        {
            if (port0 || port1)
                return false;

            continue;
        }

        if (!port0)
            return false;

        if (type == "Romb" && !port1)
            return false;
    }

    return 1;
}

class ExpressionParser
{
    const string& s;
    const unordered_map<string, int>& vars;
    size_t pos = 0;

    void skipSpaces()
    {
        while (pos < s.size() && isspace(static_cast<unsigned char>(s[pos])))
            ++pos;
    }

    static int checked(long long value)
    {
        if (value < INT_MIN || value > INT_MAX)
            throw runtime_error("Integer overflow.");

        return static_cast<int>(value);
    }

    long long factor()
    {
        skipSpaces();

        if (pos == s.size())
            throw runtime_error("Missing operand.");

        if (s[pos] == '+' || s[pos] == '-')
        {
            char sign = s[pos++];
            long long value = factor();

            return checked(sign == '-' ? -value : value);
        }

        if (s[pos] == '(')
        {
            ++pos;
            long long value = expression();

            skipSpaces();

            if (pos == s.size() || s[pos] != ')')
                throw runtime_error("Missing closing parenthesis.");

            ++pos;
            return value;
        }

        if (isdigit(static_cast<unsigned char>(s[pos])))
        {
            long long value = 0;

            while (pos < s.size() &&
                   isdigit(static_cast<unsigned char>(s[pos])))
            {
                int digit = s[pos++] - '0';
                value = value * 10 + digit;

                if (value > static_cast<long long>(INT_MAX) + 1)
                    throw runtime_error("Integer overflow.");
            }

            return value;
        }

        if (isalpha(static_cast<unsigned char>(s[pos])) ||
            s[pos] == '_')
        {
            size_t begin = pos++;

            while (pos < s.size() && (isalnum(static_cast<unsigned char>(s[pos])) || s[pos] == '_'))
                ++pos;

            string name = s.substr(begin, pos - begin);

            auto it = vars.find(name);

            if (it == vars.end())
                throw runtime_error("Undefined variable: " + name);

            return it->second;
        }

        throw runtime_error("Invalid character in expression.");
    }

    long long term()
    {
        long long value = factor();

        while (true)
        {
            skipSpaces();

            if (pos == s.size() || (s[pos] != '*' && s[pos] != '/' && s[pos] != '%'))
                break;

            char op = s[pos++];
            long long right = factor();

            if ((op == '/' || op == '%') && right == 0)
                throw runtime_error("Division by zero.");

            if (op == '*')
                value = checked(value * right);
            else if (op == '/')
                value = checked(value / right);
            else
                value = checked(value % right);
        }

        return value;
    }

    long long expression()
    {
        long long value = term();

        while (true)
        {
            skipSpaces();

            if (pos == s.size() || (s[pos] != '+' && s[pos] != '-'))
                break;

            char op = s[pos++];
            long long right = term();

            value = checked(op == '+' ? value + right : value - right);
        }

        return value;
    }

public:
    ExpressionParser(const string& expr, const unordered_map<string, int>& values) : s(expr), vars(values) {}

    int evaluate()
    {
        int result = checked(expression());

        skipSpaces();

        if (pos != s.size())
            throw runtime_error("Unexpected token in expression.");

        return result;
    }
};

int evalExpression(const string& expr, const unordered_map<string, int>& vars)
{
    return ExpressionParser(expr, vars).evaluate();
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

vector<string> splitVars(const string& txt)
{
    vector<string> vars;

    string cleaned = txt;
    replace(cleaned.begin(), cleaned.end(), ',', ' ');

    istringstream in(cleaned);
    string var;

    while (in >> var)
        vars.push_back(var);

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
        try
        {
            execSteps++;

            // READ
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

            // WRITE
            else if (strcmp(execNode->Type(), "InverseTrapezoid") == 0)
            {
                const string& s = execNode->text;

                if (!s.empty() && s.front() == '"')
                {
                    if (s.size() >= 2 && s.back() == '"')
                        consoleAddLine(s.substr(1, s.size() - 2));
                    else
                        consoleAddLine(s);
                }
                else
                {
                    auto vars = splitVars(s);

                    for (const auto& v : vars)
                    {
                        consoleAddLine(v + " = " + std::to_string(Var[v]));
                    }
                }
            }

            // CALC
            else if (strcmp(execNode->Type(), "CalcBlock") == 0)
            {
                const string& s = execNode->text;

                size_t pos = s.find('=');

                if (pos == string::npos)
                {
                    isRunning = false;
                    consoleAddLine("Error: assignment operator missing.");
                    consoleSetPrompt("Execution stopped. Press Enter to exit.");
                    return;
                }

                string VarName = trim(s.substr(0, pos));
                string Expression = trim(s.substr(pos + 1));

                if (VarName.empty() || Expression.empty())
                {
                    isRunning = false;
                    consoleAddLine("Error: invalid assignment.");
                    consoleSetPrompt("Execution stopped. Press Enter to exit.");
                    return;
                }

                Var[VarName] = evalExpression(Expression, Var);
            }

            // IF / WHILE
            else if (strcmp(execNode->Type(), "Romb") == 0)
            {
                const string& s = execNode->text;

                const vector<string> ops = { "==", "!=", "<=", ">=", "<", ">" };

                size_t pos = string::npos;
                string oper;

                for (const auto& op : ops)
                {
                    pos = s.find(op);

                    if (pos != string::npos)
                    {
                        oper = op;
                        break;
                    }
                }

                if (oper.empty())
                {
                    isRunning = false;
                    consoleAddLine("Error: comparison operator missing.");
                    consoleSetPrompt("Execution stopped. Press Enter to exit.");
                    return;
                }

                string leftExpr = trim(s.substr(0, pos));
                string rightExpr = trim(s.substr(pos + oper.size()));

                if (leftExpr.empty() || rightExpr.empty())
                {
                    isRunning = false;
                    consoleAddLine("Error: invalid comparison.");
                    consoleSetPrompt("Execution stopped. Press Enter to exit.");
                    return;
                }

                int L = evalExpression(leftExpr, Var);
                int R = evalExpression(rightExpr, Var);

                bool result = false;

                if (oper == "==") result = (L == R);
                else if (oper == "!=") result = (L != R);
                else if (oper == "<") result = (L < R);
                else if (oper == "<=") result = (L <= R);
                else if (oper == ">") result = (L > R);
                else if (oper == ">=") result = (L >= R);

                execPort = result ? 1 : 0;
            }

            // Move to next block
            Shape* nxt = nextNodeFrom(execNode, execPort);

            execNode = nxt;
            execPort = 0;
        }
        catch (const exception& e)
        {
            isRunning = false;
            waitingInput = false;

            inputVars.clear();
            inputTargetVar.clear();
            execNode = nullptr;

            consoleAddLine(string("Error: ") + e.what());
            consoleSetPrompt("Execution stopped. Press Enter to exit.");

            uiMode = UIMode::Console;
            return;
        }
    }

    // Execution finished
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
            vector<string> vars = splitVars(node->text);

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
            if (!node->text.empty() && node->text.front() == '"')
            {
                emit(indent, "cout << " + node->text + ";");
            }
            else
            {
                auto vars = splitVars(node->text);

                for (const auto& v : vars)
                    emit(indent, "cout << " + v + ";");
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

    string NewFile = File_Path + "\\Code\\" + FileName + ".txt";
    ofstream f(NewFile.c_str());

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
