#include "routing.h"
#include "state.h"

#include <graphics.h>
#include <winbgim.h>

#include <algorithm>
#include <climits>
#include <cstring>
#include <cstdlib>
#include <functional>
#include <queue>
#include <utility>

using namespace std;

static bool SegmentIntersectsRect(int x1, int y1, int x2, int y2, Shape* s)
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

static bool SegmentClear(int x1, int y1, int x2, int y2, const vector<unique_ptr<Shape>>& shapes,Shape* ignoreA, Shape* ignoreB)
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
