#include "util.h"
#include "state.h"
#include <iostream>
using namespace std;

// Counts the characters of a C-string (stops at the '\0' terminator).
int stringLength(const char* str)
{
if(str==nullptr){
return 0;
}
int length=0;
while(str[length]!='\0'){
length++;
}
return length;
}

// True if the character is a digit '0' to '9'.
bool isDigitChar(char c)
{
return c>='0'&&c<='9';
}

// True for space, tab, newline, carriage return, vertical tab and form feed.
bool isSpaceChar(char c)
{
return c==' '||c=='\t'||c=='\n'||c=='\r'||c=='\v'||c=='\f';
}

// Turns 'A'..'Z' into 'a'..'z'; every other character stays the same.
char toLowerChar(char c)
{
if(c>='A'&&c<='Z'){
return c-'A'+'a';
}
return c;
}

// Keeps an integer within the specified minimum and maximum.
int clampInt(int val,int minVal,int maxVal)
{
if(minVal>maxVal){
int temp=minVal;
minVal=maxVal;
maxVal=temp;
}
if(val<minVal){
return minVal;
}
if(val>maxVal){
return maxVal;
}
return val;
}

// Removes whitespace from the beginning and end of a string.
void trimWhitespace(char* str)
{
if(str==nullptr){
return;
}
int len=stringLength(str);
int first=0;
int last=len;
// Find the first non-whitespace character.
while(first<len&&isSpaceChar(str[first])){
first++;
}
// Find the last non-whitespace character.
while(last>first&&isSpaceChar(str[last-1])){
last--;
}
// Calculate the remaining string length.
int newLen=last-first;
// Move the remaining characters to the front, one by one.
for(int i=0;i<newLen;i++){
str[i]=str[first+i];
}
// Add the null terminator.
str[newLen]='\0';
}

// Compares two C-style strings.
bool stringEquals(const char* a,const char* b)
{
if(a==nullptr||b==nullptr){
return false;
}
int i=0;
while(a[i]!='\0'&&b[i]!='\0'){
if(a[i]!=b[i]){
return false;
}
i++;
}
// equal only if both strings ended at the same place
return a[i]==b[i];
}

// Displays a formatted heading.
void printHeader(const char* title)
{
if(title==nullptr){
title="";
}
cout<<endl;
cout<<"========================================"<<endl;
cout<<"          "<<title<<endl;
cout<<"========================================"<<endl;
}

// Clears the console screen by printing blank lines (no system() call needed).
void clearScreen()
{
for(int i=0;i<50;i++){
cout<<endl;
}
}

// Returns the text label of an objective.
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
}
return labels[index];
}