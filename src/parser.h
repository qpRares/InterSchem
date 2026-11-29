#pragma once

#include <string>
#include <unordered_map>
#include <vector>

std::string trim(const std::string& s);

std::string ParseRead(const std::string& s);
std::string ParseWrite(const std::string& s);
std::string ParseCalcBlock(const std::string& s);
std::string ParseDecisionBlock(const std::string& s);

int evalExpression(const std::string& expr, const std::unordered_map<std::string, int>& vars);

std::vector<std::string> splitVars(const std::string& txt);
