
    #include "util.h"
    #include <iostream>
    #include <cstring>
    #include <cctype>
    #include <cstdlib>
    #include "state.h"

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
const char* getObjectiveLabel(int index)
{
const char* labels[NUM_OBJECTIVES]={
"Master Key collected",
"Clue Digit 4 found",
"Clue Digit 2 found",
"Clue Digit 7 found",
"Cabinet unlocked (code 427)",
"Train Key acquired",
"Fuse collected",
"Fuse installed at Control Panel",
"Lift Pass collected",
"Lift 2 active",
"Passenger rescued",
"Cat Carrier collected",
"Cat secured",
"Train prepared and boarded",
"Mission won",
"Mission failed"
};
if(index<0||index>=NUM_OBJECTIVES){
return "Unknown objective";
=======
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
>>>>>>> ef953d951cac4308a1c5afa2bb13fc4b5d93c04a
}
return labels[index];
}