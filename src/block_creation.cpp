#include "block_creation.h"
#include "state.h"

#include <memory>
#include <utility>

using namespace std;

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
