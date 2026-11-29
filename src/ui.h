#pragma once

#include "shapes.h"

#include <memory>
#include <string>
#include <vector>

void Redraw(int& page, bool MenuToggle, std::vector<Dreptunghi>& Menu, std::vector<Dreptunghi>& Buttons, const std::vector<std::unique_ptr<Shape>>& Draggable, std::vector<Link>& Links, bool editingText, const std::string* overlayText);
void Toggle();
void FileFunction();
