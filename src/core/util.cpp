
#include "util.h"
#include <iostream>
#include <cstring>
#include <cctype>
#include <cstdlib>
using namespace std;

// Keeps an integer within the specified minimum and maximum.
int clampInt(int val, int minVal, int maxVal)
{
    // Correct the bounds if they are provided in reverse order.
    if (minVal > maxVal) {
        int temp = minVal;
        minVal = maxVal;
        maxVal = temp;
    }

    if (val < minVal) {
        return minVal;
    }

    if (val > maxVal) {
        return maxVal;
    }

    return val;
}

// Removes whitespace from the beginning and end of a string.
void trimWhitespace(char* str)
{
    if (str == nullptr) {
        return;
    }

    size_t len = strlen(str);
    size_t first = 0;
    size_t last = len;

    // Find the first non-whitespace character.
    while (first < len &&
           isspace((unsigned char)str[first])) {
        first++;
    }

    // Find the last non-whitespace character.
    while (last > first &&
           isspace((unsigned char)str[last - 1])) {
        last--;
    }

    // Calculate the remaining string length.
    size_t newLen = last - first;

    // Move the remaining characters safely.
    memmove(str, str + first, newLen);

    // Add the null terminator.
    str[newLen] = '\0';
}

// Compares two C-style strings.
bool stringEquals(const char* a, const char* b)
{
    if (a == nullptr || b == nullptr) {
        return false;
    }

    return strcmp(a, b) == 0;
}

// Displays a formatted heading.
void printHeader(const char* title)
{
    if (title == nullptr) {
        title = "";
    }

    cout << endl;
    cout << "========================================" << endl;
    cout << "          " << title << endl;
    cout << "========================================" << endl;
}

// Clears the console screen.
void clearScreen()
{
#ifdef _WIN32
    system("cls");
#else
    system("clear");
#endif
}
