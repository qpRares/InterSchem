#include "codegen.h"
#include "interpreter.h"
#include "parser.h"
#include "state.h"

#include <cstring>
#include <fstream>
#include <queue>
#include <set>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

using namespace std;

static string makeIndent(int indent)
{
    return string(indent * 4, ' ');
}
static void emit(int indent, const string& line)
{
    generatedCode.push_back(makeIndent(indent) + line);
}


static Shape* nextBuildNode(Shape* from, int port)
{
    for (auto& l : Links)
        if (l.from == from && l.Port == port)
            return l.to;
    return nullptr;
}

static Shape* findStopNode()
{
    for (const auto& ptr : Draggable)
    {
        Shape* s = ptr.get();

        if (strcmp(s->Type(), "StopBlock") == 0)
            return s;
    }
    return nullptr;
}

static vector<Shape*> outgoingAllPorts(Shape* from)
{
    vector<Shape*> out;
    for (auto& l : Links)
        if (l.from == from)
            out.push_back(l.to);
    return out;
}

static bool reachableBFS(Shape* start, Shape* target)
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

static bool detectWhile(Shape* romb, int& loopPort, Shape*& loopEntry, Shape*& exitEntry)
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

static unordered_map<Shape*, int> distBFS(Shape* start)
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

static Shape* findJoinNode(Shape* a, Shape* b, Shape* forbid)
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

    // Declare CALC variables that are not already declared by READ blocks.
    set<string> readVars;
    set<string> calcVars;

    for (const auto& ptr : Draggable)
    {
        Shape* block = ptr.get();
        string type = block->Type();

        if (type == "Trapezoid")
        {
            for (const auto& name : splitVars(block->text))
                readVars.insert(name);
        }
        else if (type == "CalcBlock")
        {
            size_t pos = block->text.find('=');
            if (pos != string::npos)
            {
                string name = trim(block->text.substr(0, pos));
                if (!name.empty())
                    calcVars.insert(name);
            }
        }
    }

    string declaration = "int ";
    for (const auto& name : calcVars)
        if (!readVars.count(name))
            declaration += name + ", ";

    if (declaration.size() > 4)
    {
        declaration.resize(declaration.size() - 2);
        emit(indent, declaration + ";");
    }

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

    string NewFile = File_Path + "\\" + FileName + ".cpp";
    ofstream f(NewFile.c_str());

    if (!f.is_open())
    {
        consoleAddLine("Build error: cannot open output file.");
        consoleSetPrompt("Build failed. Press Enter to exit.");
        uiMode = UIMode::Console;
        return;
    }

    for (const auto& line : generatedCode)
        f << line << '\n';

    f.close();

    if (!f)
    {
        consoleAddLine("Build error: failed to write output file.");
        consoleSetPrompt("Build failed. Press Enter to exit.");
        uiMode = UIMode::Console;
        return;
    }

    consoleAddLine("Build OK: code generated.");
    consoleSetPrompt("Press Enter to exit.");
    uiMode = UIMode::Console;
}
