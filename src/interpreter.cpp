#include "interpreter.h"
#include "parser.h"
#include "state.h"

#include <cstring>
#include <exception>
#include <string>
#include <unordered_map>
#include <vector>
#include <stdexcept>
#include <queue>
#include <unordered_set>

using namespace std;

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

    Shape* start = findStartNode();

    if (!start)
        return false;

    unordered_set<Shape*> visited;
    queue<Shape*> q;

    visited.insert(start);
    q.push(start);

    while (!q.empty())
    {
        Shape* current = q.front();
        q.pop();

        for (const auto& link : Links)
        {
            if (link.from != current || !link.to)
                continue;

            if (visited.insert(link.to).second)
                q.push(link.to);
        }
    }

    if (visited.size() != Draggable.size())
        return false;

    return true;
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

static Shape* nextNodeFrom(Shape* node, int port)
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
                        auto it = Var.find(v);

                        if (it == Var.end())
                            throw runtime_error("Undefined variable: " + v);

                        consoleAddLine(v + " = " + to_string(it->second));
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
