#include "parser.h"

#include <algorithm>
#include <cctype>
#include <climits>
#include <sstream>
#include <stdexcept>

using namespace std;

string trim(const string& s)
{
    size_t first = s.find_first_not_of(" \t\r\n");

    if (first == string::npos)
        return "";

    size_t last = s.find_last_not_of(" \t\r\n");

    return s.substr(first, last - first + 1);
}

static string normalizeSpaces(const string& s)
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
