#include "util.h"

#include "util.h"
#include <iostream>
#include <cstring>
#include <cctype>
#include <cstdlib>

using namespace std;

int clampInt(int val, int minVal, int maxVal)
{
    if (val < minVal)
    {
        return minVal;
    }

    if (val > maxVal)
    {
        return maxVal;
    }

    return val;
}

void trimWhitespace(char* str)
{
    if (str == nullptr)
    {
        return;
    }

    int start = 0;
    int end = strlen(str) - 1;

    while (str[start] != '\0' &&
           isspace(static_cast<unsigned char>(str[start])))
    {
        start++;
    }

    while (end >= start &&
           isspace(static_cast<unsigned char>(str[end])))
    {
        end--;
    }

    int i = 0;

    while (start <= end)
    {
        str[i] = str[start];
        i++;
        start++;
    }

    str[i] = '\0';
}

bool stringEquals(const char* a, const char* b)
{
    if (a == nullptr || b == nullptr)
    {
        return false;
    }

    return strcmp(a, b) == 0;
}

void printHeader(const char* title)
{
    if (title == nullptr)
    {
        title = "";
    }

    cout << "\n========================================\n";
    cout << "          " << title << "\n";
    cout << "========================================\n";
}

void clearScreen()
{
#ifdef _WIN32
    system("cls");
#else
    system("clear");
#endif
}
