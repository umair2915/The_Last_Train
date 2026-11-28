
#include "util.h"
#include <iostream>
#include <cstring>
#include <cctype>
#include <cstdlib>
using namespace std;
// Keeps an integer within range.
int clampInt(int val, int minVal, int maxVal){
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
void trimWhitespace(char* str){
    if (str == nullptr) {
        return;
    }
    size_t len = strlen(str);
    size_t first = 0;
    size_t last = len;
    //first non-whitespace character.
    while (first < len &&
           isspace((unsigned char)str[first])) {
        first++;
    }
    //last non-whitespace character.
    while (last > first &&
           isspace((unsigned char)str[last - 1])) {
        last--;
    }
    // Calculate the remaining string length.
    size_t newLen = last - first;
    // Move the remaining characters safely.
    memmove(str, str + first, newLen);
    str[newLen] = '\0';
}
// Compares two C-style strings.
bool stringEquals(const char* a, const char* b){
    if (a == nullptr || b == nullptr) {
        return false;
    }

    return strcmp(a, b) == 0;
}
void printHeader(const char* title){
    if (title == nullptr) {
        title = "";
    }
    cout << endl;
    cout << "========================================" << endl;
    cout << "          " << title << endl;
    cout << "========================================" << endl;
}
void clearScreen(){
#ifdef _WIN32
    system("cls");
#else
    system("clear");
#endif
}
