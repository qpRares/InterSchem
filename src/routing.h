#pragma once

#include "shapes.h"

#include <memory>
#include <vector>

std::vector<Point> RouteDijkstra(Point A, Point B, const std::vector<std::unique_ptr<Shape>>& shapes, Shape* from, Shape* to, int exitPort);

void DrawDijkstraLink(Link& l, const std::vector<std::unique_ptr<Shape>>& shapes, bool highlighted);
