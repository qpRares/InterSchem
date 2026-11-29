#include "shapes.h"

#include <algorithm>
#include <graphics.h>
#include <winbgim.h>

using namespace std;

char* winText(const string& s)
{
    return const_cast<char*>(s.c_str());
}

Shape::Shape()
{
    x1 = y1 = x2 = y2 = midx = midy = 0;
}

Shape::Shape(int x1, int y1, int x2, int y2, const string& t)
{
    this->x1 = x1;
    this->x2 = x2;
    this->y1 = y1;
    this->y2 = y2;

    text = t;

    Normalize();

    midx = (x1 + x2) / 2;
    midy = (y1 + y2) / 2;
}

Shape::Shape(const string& t)
{
    x1 = x2 = y1 = y2 = midx = midy = 0;
    text = t;
}

void Shape::Normalize()
{
    if (x1 > x2) swap(x1, x2);
    if (y1 > y2) swap(y1, y2);
}

void Shape::SetID(int id)
{
    this->id = id;
}

void Shape::DrawShapeText()
{
    if (text.empty()) return;

    int tw = textwidth(winText(text));
    int th = textheight(winText(text));

    outtextxy(midx - tw / 2, midy - th / 2, winText(text));
}

void Shape::MoveBy(int dx, int dy)
{
    x1 += dx;
    x2 += dx;
    y1 += dy;
    y2 += dy;

    midx += dx;
    midy += dy;
}

void Shape::FitTextX1()
{
    if (text.empty()) return;

    int tw = textwidth(winText(text));
    int th = textheight(winText(text));

    midy = (y1 + y2) / 2;

    x2 = x1 + tw + 2 * PAD_X;

    y1 = midy - th / 2 - PAD_Y;
    y2 = midy + th / 2 + PAD_Y;
}

void Shape::FitText()
{
    if (text.empty()) return;

    int tw = textwidth(winText(text));
    int th = textheight(winText(text));

    midx = (x1 + x2) / 2;
    midy = (y1 + y2) / 2;

    x1 = midx - tw / 2 - PAD_X;
    x2 = midx + tw / 2 + PAD_X;

    y1 = midy - th / 2 - PAD_Y;
    y2 = midy + th / 2 + PAD_Y;

    Normalize();
}

Point Shape::EntryPoint()
{
    return {midx, y1};
}

Point Shape::ExitPoint(int port)
{
    return {midx, y2};
}

bool Shape::LeftHit(int mx, int my)
{
    return mx >= x1 && mx < midx && my >= y1 && my <= y2;
}

bool Shape::RightHit(int mx, int my)
{
    return mx > midx && mx <= x2 && my >= y1 && my <= y2;
}

ostream& operator<<(ostream& out, const Shape& a)
{
    out << a.Type() << ' ' << a.id << ' ' << a.x1 << ' ' << a.y1 << ' ' << a.x2 << ' ' << a.y2 << ' ' << a.text << '\n';

    return out;
}


// Dreptunghi

void Dreptunghi::Draw(bool highlighted)
{
    setcolor(highlighted ? YELLOW : WHITE);

    line(x1, y1, x2, y1);
    line(x1, y1, x1, y2);
    line(x1, y2, x2, y2);
    line(x2, y1, x2, y2);

    midx = (x1 + x2) / 2;
    midy = (y1 + y2) / 2;

    DrawShapeText();
    setcolor(WHITE);
}

const char* Dreptunghi::Type() const
{
    return "Dreptunghi";
}

bool Dreptunghi::Inside(int mx, int my)
{
    return mx >= x1 && mx <= x2 && my >= y1 && my <= y2;
}


// Romb

void Romb::Draw(bool highlighted)
{
    setcolor(highlighted ? YELLOW : WHITE);

    int LABEL_Y_OFFSET = 20;
    int LABEL_X_OFFSET = 6;

    outtextxy(x1 - textwidth("YES") - LABEL_X_OFFSET, midy - LABEL_Y_OFFSET, "YES");

    outtextxy(x2 + LABEL_X_OFFSET, midy - LABEL_Y_OFFSET, "NO");

    line(midx, y1, x2, midy);
    line(x1, midy, midx, y1);
    line(midx, y2, x2, midy);
    line(x1, midy, midx, y2);

    DrawShapeText();
    setcolor(WHITE);
}

void Romb::FitText()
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

const char* Romb::Type() const
{
    return "Romb";
}

bool Romb::Inside(int mx, int my)
{
    return mx >= x1 && mx <= x2 && my >= y1 && my <= y2;
}

bool Romb::LeftHit(int mx, int my)
{
    return mx >= x1 && mx < midx && my >= y1 && my <= y2;
}

bool Romb::RightHit(int mx, int my)
{
    return mx > midx && mx <= x2 && my >= y1 && my <= y2;
}

Point Romb::ExitPoint(int port)
{
    if (port == 1)
        return {x1, midy};

    return {x2, midy};
}


// Trapezoid

void Trapezoid::FitText()
{
    if (text.empty()) return;

    int tw = textwidth(winText(text));
    int th = textheight(winText(text));

    int dx = max(10, tw / 6);

    midx = (x1 + x2) / 2;
    midy = (y1 + y2) / 2;

    x1 = midx - tw / 2 - PAD_X - dx;
    x2 = midx + tw / 2 + PAD_X + dx;
    y1 = midy - th / 2 - PAD_Y;
    y2 = midy + th / 2 + PAD_Y;

    Normalize();
}

void Trapezoid::Draw(bool highlighted)
{
    setcolor(highlighted ? YELLOW : WHITE);

    int dx = (x2 - x1) / 6;

    line(x1 + dx, y1, x2 - dx, y1);
    line(x2 - dx, y1, x2, y2);
    line(x2, y2, x1, y2);
    line(x1, y2, x1 + dx, y1);

    DrawShapeText();
    setcolor(WHITE);
}

const char* Trapezoid::Type() const
{
    return "Trapezoid";
}

bool Trapezoid::Inside(int mx, int my)
{
    return mx >= x1 && mx <= x2 && my >= y1 && my <= y2;
}


// InverseTrapezoid

void InverseTrapezoid::FitText()
{
    if (text.empty()) return;

    int tw = textwidth(winText(text));
    int th = textheight(winText(text));

    int dx = max(10, tw / 6);

    midx = (x1 + x2) / 2;
    midy = (y1 + y2) / 2;

    x1 = midx - tw / 2 - PAD_X - dx;
    x2 = midx + tw / 2 + PAD_X + dx;
    y1 = midy - th / 2 - PAD_Y;
    y2 = midy + th / 2 + PAD_Y;

    Normalize();
}

void InverseTrapezoid::Draw(bool highlighted)
{
    setcolor(highlighted ? YELLOW : WHITE);

    int dx = (x2 - x1) / 6;

    line(x1, y1, x2, y1);
    line(x2, y1, x2 - dx, y2);
    line(x2 - dx, y2, x1 + dx, y2);
    line(x1 + dx, y2, x1, y1);

    DrawShapeText();
    setcolor(WHITE);
}

const char* InverseTrapezoid::Type() const
{
    return "InverseTrapezoid";
}

bool InverseTrapezoid::Inside(int mx, int my)
{
    return mx >= x1 && mx <= x2 && my >= y1 && my <= y2;
}


// CalcBlock

void CalcBlock::Draw(bool highlighted)
{
    setcolor(highlighted ? YELLOW : WHITE);

    line(x1, y1, x2, y1);
    line(x1, y1, x1, y2);
    line(x1, y2, x2, y2);
    line(x2, y1, x2, y2);

    midx = (x1 + x2) / 2;
    midy = (y1 + y2) / 2;

    DrawShapeText();
    setcolor(WHITE);
}

const char* CalcBlock::Type() const
{
    return "CalcBlock";
}

bool CalcBlock::Inside(int mx, int my)
{
    return mx >= x1 && mx <= x2 && my >= y1 && my <= y2;
}


// StartBlock

void StartBlock::Draw(bool highlighted)
{
    setcolor(highlighted ? YELLOW : WHITE);

    line(x1, y1, x2, y1);
    line(x1, y1, x1, y2);
    line(x1, y2, x2, y2);
    line(x2, y1, x2, y2);

    midx = (x1 + x2) / 2;
    midy = (y1 + y2) / 2;

    DrawShapeText();
    setcolor(WHITE);
}

const char* StartBlock::Type() const
{
    return "StartBlock";
}

bool StartBlock::Inside(int mx, int my)
{
    return mx >= x1 && mx <= x2 && my >= y1 && my <= y2;
}


// StopBlock

void StopBlock::Draw(bool highlighted)
{
    setcolor(highlighted ? YELLOW : WHITE);

    line(x1, y1, x2, y1);
    line(x1, y1, x1, y2);
    line(x1, y2, x2, y2);
    line(x2, y1, x2, y2);

    midx = (x1 + x2) / 2;
    midy = (y1 + y2) / 2;

    DrawShapeText();
    setcolor(WHITE);
}

const char* StopBlock::Type() const
{
    return "StopBlock";
}

bool StopBlock::Inside(int mx, int my)
{
    return mx >= x1 && mx <= x2 && my >= y1 && my <= y2;
}


// Link serialization

ostream& operator<<(ostream& out, const Link& a)
{
    out << a.from->Type() << ' ' << a.from->id << ' ' << '|' << ' ' << a.to->Type() << ' ' << a.to->id << ' ' << a.Port << '\n';

    return out;
}
