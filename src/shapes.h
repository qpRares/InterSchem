#pragma once

#include <functional>
#include <ostream>
#include <string>

#define PAD_X 10
#define PAD_Y 6

struct Point
{
    int x, y;
};

char* winText(const std::string& s);

class Shape
{
public:
    int x1, y1, x2, y2;
    int id;
    int midx, midy;

    std::string text;

    bool isbutton = false;
    bool iseditable = false;

    std::function<void()> onclick;

    Shape();
    Shape(int x1, int y1, int x2, int y2, const std::string& t);
    Shape(const std::string& t);

    virtual ~Shape() = default;

    void Normalize();
    void SetID(int id);
    void DrawShapeText();
    void MoveBy(int dx, int dy);
    void FitTextX1();

    virtual void FitText();
    virtual Point EntryPoint();
    virtual Point ExitPoint(int port = 0);

    virtual void Draw(bool highlighted = false) = 0;
    virtual bool Inside(int mx, int my) = 0;
    virtual const char* Type() const = 0;

    virtual bool LeftHit(int mx, int my);
    virtual bool RightHit(int mx, int my);

    friend std::ostream& operator<<(std::ostream& out, const Shape& a);
};


class Dreptunghi : public Shape
{
public:
    Dreptunghi() : Shape() {}
    Dreptunghi(int x1, int y1, int x2, int y2, const std::string& t)
        : Shape(x1, y1, x2, y2, t) {}
    Dreptunghi(const std::string& t) : Shape(t) {}

    void Draw(bool highlighted = false) override;
    const char* Type() const override;
    bool Inside(int mx, int my) override;
};

class Romb : public Shape
{
public:
    Romb() : Shape() {}
    Romb(int x1, int y1, int x2, int y2, const std::string& t)
        : Shape(x1, y1, x2, y2, t) {}
    Romb(const std::string& t) : Shape(t) {}

    void Draw(bool highlighted = false) override;
    void FitText() override;
    const char* Type() const override;
    bool Inside(int mx, int my) override;
    bool LeftHit(int mx, int my) override;
    bool RightHit(int mx, int my) override;
    Point ExitPoint(int port) override;
};

class Trapezoid : public Shape
{
public:
    Trapezoid() : Shape() {}
    Trapezoid(int x1, int y1, int x2, int y2, const std::string& t)
        : Shape(x1, y1, x2, y2, t) {}
    Trapezoid(const std::string& t) : Shape(t) {}

    void FitText() override;
    void Draw(bool highlighted = false) override;
    const char* Type() const override;
    bool Inside(int mx, int my) override;
};

class InverseTrapezoid : public Shape
{
public:
    InverseTrapezoid() : Shape() {}
    InverseTrapezoid(int x1, int y1, int x2, int y2, const std::string& t)
        : Shape(x1, y1, x2, y2, t) {}
    InverseTrapezoid(const std::string& t) : Shape(t) {}

    void FitText() override;
    void Draw(bool highlighted = false) override;
    const char* Type() const override;
    bool Inside(int mx, int my) override;
};

class CalcBlock : public Shape
{
public:
    CalcBlock() : Shape() {}
    CalcBlock(int x1, int y1, int x2, int y2, const std::string& t)
        : Shape(x1, y1, x2, y2, t) {}
    CalcBlock(const std::string& t) : Shape(t) {}

    void Draw(bool highlighted = false) override;
    const char* Type() const override;
    bool Inside(int mx, int my) override;
};

class StartBlock : public Shape
{
public:
    StartBlock() : Shape() {}
    StartBlock(int x1, int y1, int x2, int y2, const std::string& t)
        : Shape(x1, y1, x2, y2, t) {}
    StartBlock(const std::string& t) : Shape(t) {}

    void Draw(bool highlighted = false) override;
    const char* Type() const override;
    bool Inside(int mx, int my) override;
};

class StopBlock : public Shape
{
public:
    StopBlock() : Shape() {}
    StopBlock(int x1, int y1, int x2, int y2, const std::string& t)
        : Shape(x1, y1, x2, y2, t) {}
    StopBlock(const std::string& t) : Shape(t) {}

    void Draw(bool highlighted = false) override;
    const char* Type() const override;
    bool Inside(int mx, int my) override;
};

class Link
{
public:
    Shape* from;
    Shape* to;
    int Port;

    friend std::ostream& operator<<(std::ostream& out, const Link& a);
};
