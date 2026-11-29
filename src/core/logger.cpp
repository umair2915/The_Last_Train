#include "logger.h"
#include "util.h"
#include <iostream>
#include <fstream>
#include <iomanip>
using namespace std;

static const int MAX_LOG_ENTRIES=500;
static const int LOG_LINE_LEN=96;
static char* actionLog=nullptr;
static int actionLogCount=0;
static int actionLogMissed=0;

// The three helpers below write into one log line (row) and return the next free position.
// They never write past LOG_LINE_LEN-1, so the '\0' always fits.

// Copies text into row starting at pos.
static int putText(char* row,int pos,const char* text)
{
for(int i=0;text[i]!='\0'&&pos<LOG_LINE_LEN-1;i++){
row[pos]=text[i];
pos++;
}
return pos;
}

// Writes text left-aligned in exactly width characters (cut if longer, spaces if shorter).
static int putPadded(char* row,int pos,const char* text,int width)
{
int i=0;
while(i<width&&text[i]!='\0'&&pos<LOG_LINE_LEN-1){
row[pos]=text[i];
pos++;
i++;
}
while(i<width&&pos<LOG_LINE_LEN-1){
row[pos]=' ';
pos++;
i++;
}
return pos;
}

// Writes a number right-aligned in at least width characters, e.g. 7 with width 3 -> "  7".
static int putNumber(char* row,int pos,int value,int width)
{
char digits[12];
int count=0;
bool negative=value<0;
if(negative){
value=-value;
}
// take the digits off from the right
do{
digits[count]=(char)('0'+value%10);
count++;
value=value/10;
}while(value>0&&count<11);
int length=count;
if(negative){
length++;
}
for(int i=length;i<width&&pos<LOG_LINE_LEN-1;i++){
row[pos]=' ';
pos++;
}
if(negative&&pos<LOG_LINE_LEN-1){
row[pos]='-';
pos++;
}
// digits were stored backwards, so copy them from the end
for(int i=count-1;i>=0&&pos<LOG_LINE_LEN-1;i--){
row[pos]=digits[i];
pos++;
}
return pos;
}

void initActionLog()
{
freeActionLog();
actionLog=new char[MAX_LOG_ENTRIES*LOG_LINE_LEN];
actionLogCount=0;
actionLogMissed=0;
}

void logAction(const char* command,int energy,int time,int score)
{
if(actionLog==nullptr||command==nullptr){
return;
}
if(actionLogCount>=MAX_LOG_ENTRIES){
actionLogMissed++;
return;
}
// row points to this command's line inside the dynamic actionLog array
char* row=actionLog+actionLogCount*LOG_LINE_LEN;
int pos=0;
pos=putNumber(row,pos,actionLogCount+1,3);
pos=putText(row,pos,"  ");
pos=putPadded(row,pos,command,24);
pos=putText(row,pos," Energy=");
pos=putNumber(row,pos,energy,3);
pos=putText(row,pos,"  Time=");
pos=putNumber(row,pos,time,3);
pos=putText(row,pos,"  Score=");
pos=putNumber(row,pos,score,3);
row[pos]='\0';
actionLogCount++;
}

void freeActionLog()
{
delete[] actionLog;
actionLog=nullptr;
actionLogCount=0;
actionLogMissed=0;
}

bool saveGameStateToFile(const char* filename,
int playerFloor,int playerRoom,
int energy,int time,int score,
const char inventory[MAX_INVENTORY_CAPACITY],int inventoryCount,
const bool objectives[NUM_OBJECTIVES],int emergencyTripsLeft,
const char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
const int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR]){
if(filename==nullptr||inventory==nullptr||objectives==nullptr||roomEntities==nullptr||entityCounts==nullptr){
return false;
}
if(playerFloor<1||playerFloor>NUM_FLOORS||playerRoom<1||playerRoom>ROOMS_PER_FLOOR){
return false;
}
if(inventoryCount<0||inventoryCount>MAX_INVENTORY_CAPACITY){
return false;
}
for(int f=0;f<NUM_FLOORS;f++){
for(int r=0;r<ROOMS_PER_FLOOR;r++){
if(entityCounts[f][r]<0||entityCounts[f][r]>MAX_ENTITIES_PER_ROOM){
return false;
}
}
}
ofstream out(filename);
if(!out.is_open()){
return false;
}
out<<"PLAYER_FLOOR: "<<playerFloor<<endl;
out<<"PLAYER_ROOM: "<<playerRoom<<endl;
out<<"ENERGY: "<<energy<<endl;
out<<"TIME: "<<time<<endl;
out<<"SCORE: "<<score<<endl;
out<<"EMERGENCY_TRIPS: "<<emergencyTripsLeft<<endl;
out<<"INVENTORY: "<<inventoryCount;
for(int i=0;i<inventoryCount;i++){
out<<" "<<inventory[i];
}
out<<endl;
out<<"OBJECTIVES:";
for(int i=0;i<NUM_OBJECTIVES;i++){
if(objectives[i]){
out<<" 1";
}else{
out<<" 0";
}
}
out<<endl;
for(int f=0;f<NUM_FLOORS;f++){
for(int r=0;r<ROOMS_PER_FLOOR;r++){
out<<"ROOM "<<f+1<<" "<<r+1<<" "<<entityCounts[f][r];
for(int i=0;i<entityCounts[f][r];i++){
out<<" "<<roomEntities[f][r][i];
}
out<<endl;
}
}
out<<"END"<<endl;
if(!out.good()){
return false;
}
out.close();
return true;
}

bool loadGameStateFromFile(const char* filename,
int& playerFloor,int& playerRoom,
int& energy,int& time,int& score,
char inventory[MAX_INVENTORY_CAPACITY],int& inventoryCount,
bool objectives[NUM_OBJECTIVES],int& emergencyTripsLeft,
char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR]){
if(filename==nullptr||inventory==nullptr||objectives==nullptr||roomEntities==nullptr||entityCounts==nullptr){
return false;
}
ifstream in(filename);
if(!in.is_open()){
return false;
}
int tFloor=0;
int tRoom=0;
int tEnergy=0;
int tTime=0;
int tScore=0;
int tTrips=0;
int tInvCount=0;
char tInventory[MAX_INVENTORY_CAPACITY];
bool tObjectives[NUM_OBJECTIVES];
char tEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM];
int tCounts[NUM_FLOORS][ROOMS_PER_FLOOR];
char label[MAX_NAME_LEN];
in>>setw(MAX_NAME_LEN)>>label>>tFloor;
if(!in||!stringEquals(label,"PLAYER_FLOOR:")){
return false;
}
in>>setw(MAX_NAME_LEN)>>label>>tRoom;
if(!in||!stringEquals(label,"PLAYER_ROOM:")){
return false;
}
in>>setw(MAX_NAME_LEN)>>label>>tEnergy;
if(!in||!stringEquals(label,"ENERGY:")){
return false;
}
in>>setw(MAX_NAME_LEN)>>label>>tTime;
if(!in||!stringEquals(label,"TIME:")){
return false;
}
in>>setw(MAX_NAME_LEN)>>label>>tScore;
if(!in||!stringEquals(label,"SCORE:")){
return false;
}
in>>setw(MAX_NAME_LEN)>>label>>tTrips;
if(!in||!stringEquals(label,"EMERGENCY_TRIPS:")){
return false;
}
if(tFloor<1||tFloor>NUM_FLOORS||tRoom<1||tRoom>ROOMS_PER_FLOOR){
return false;
}
if(tEnergy<0||tEnergy>MAX_ENERGY||tTime<0||tTime>MAX_TIME||tScore<0||tTrips<0||tTrips>3){
return false;
}
in>>setw(MAX_NAME_LEN)>>label>>tInvCount;
if(!in||!stringEquals(label,"INVENTORY:")){
return false;
}
if(tInvCount<0||tInvCount>MAX_INVENTORY_CAPACITY){
return false;
}
for(int i=0;i<tInvCount;i++){
in>>tInventory[i];
char c=tInventory[i];
if(c!=ENT_MASTER_KEY&&c!=ENT_ENERGY_PACK&&c!=ENT_EMERGENCY_TOOLKIT&&c!=ENT_FUSE&&c!=ENT_LIFT_PASS&&c!=ENT_MEDICAL_KIT&&c!=ENT_EMERGENCY_CARD&&c!=ENT_CABINET_TRAIN_KEY&&c!=ENT_CAT_CARRIER&&c!=ENT_OBSERVATION_TOKEN){
return false;
}
}

for(int i=tInvCount;i<MAX_INVENTORY_CAPACITY;i++){
tInventory[i]=ENT_NONE;
}
if(!in){
return false;
}
in>>setw(MAX_NAME_LEN)>>label;
if(!in||!stringEquals(label,"OBJECTIVES:")){
return false;
}
for(int i=0;i<NUM_OBJECTIVES;i++){
int value=-1;
in>>value;
if(!in||(value!=0&&value!=1)){
return false;
}
tObjectives[i]=(value==1);
}
bool roomSeen[NUM_FLOORS][ROOMS_PER_FLOOR];
for(int f=0;f<NUM_FLOORS;f++){
for(int r=0;r<ROOMS_PER_FLOOR;r++){
roomSeen[f][r]=false;
tCounts[f][r]=0;
for(int i=0;i<MAX_ENTITIES_PER_ROOM;i++){
tEntities[f][r][i]=ENT_NONE;
}
}
}
for(int k=0;k<NUM_FLOORS*ROOMS_PER_FLOOR;k++){
int f=0;
int r=0;
int count=0;
in>>setw(MAX_NAME_LEN)>>label>>f>>r>>count;
if(!in||!stringEquals(label,"ROOM")){
return false;
}
if(f<1||f>NUM_FLOORS||r<1||r>ROOMS_PER_FLOOR||roomSeen[f-1][r-1]){
return false;
}
if(count<0||count>MAX_ENTITIES_PER_ROOM){
return false;
}
roomSeen[f-1][r-1]=true;
tCounts[f-1][r-1]=count;
for(int i=0;i<count;i++){
in>>tEntities[f-1][r-1][i];
}
if(!in){
return false;
}
}
in>>setw(MAX_NAME_LEN)>>label;
if(!in||!stringEquals(label,"END")){
return false;
}
in.close();
playerFloor=tFloor;
playerRoom=tRoom;
energy=tEnergy;
time=tTime;
score=tScore;
emergencyTripsLeft=tTrips;
inventoryCount=tInvCount;
for(int i=0;i<MAX_INVENTORY_CAPACITY;i++){
inventory[i]=tInventory[i];
}
for(int i=0;i<NUM_OBJECTIVES;i++){
objectives[i]=tObjectives[i];
}
for(int f=0;f<NUM_FLOORS;f++){
for(int r=0;r<ROOMS_PER_FLOOR;r++){
entityCounts[f][r]=tCounts[f][r];
for(int i=0;i<MAX_ENTITIES_PER_ROOM;i++){
roomEntities[f][r][i]=tEntities[f][r][i];
}
}
}
return true;
}

void writeGameSummaryReport(const char* filename,
int score,int remainingEnergy,int remainingTime,
const bool objectives[NUM_OBJECTIVES],bool victory)
{
if(filename==nullptr||objectives==nullptr){
cout<<"Error: cannot write the game summary."<<endl;
return;
}
ofstream out(filename);
if(!out.is_open()){
cout<<"Error: could not open "<<filename<<" (check that the out folder exists)."<<endl;
return;
}

const int points[NUM_OBJECTIVES]={
SCORE_KEY_COLLECT,SCORE_CLUE_FOUND,SCORE_CLUE_FOUND,SCORE_CLUE_FOUND,
SCORE_CABINET_UNLOCK,SCORE_TRAIN_KEY,0,SCORE_INSTALL_FUSE,
SCORE_LIFT_PASS,0,SCORE_RESCUE_PASSENGER,0,
SCORE_SECURE_CAT,SCORE_PREPARE_TRAIN,SCORE_MISSION_VICTORY,0
};
int maxScore=0;
for(int i=0;i<NUM_OBJECTIVES;i++){
maxScore=maxScore+points[i];
}
out<<"========================================"<<endl;
out<<"     THE LAST TRAIN - GAME SUMMARY"<<endl;
out<<"========================================"<<endl;
if(victory){
out<<"Result          : VICTORY"<<endl;
}else if(objectives[OBJ_MISSION_FAILED]){
out<<"Result          : DEFEAT"<<endl;
}else{
out<<"Result          : NOT COMPLETED (player quit)"<<endl;
}
out<<"Final Score     : "<<score<<" / "<<maxScore<<endl;
out<<"Remaining Energy: "<<remainingEnergy<<" / "<<MAX_ENERGY<<endl;
out<<"Remaining Time  : "<<remainingTime<<" / "<<MAX_TIME<<endl;
out<<endl;
out<<"---------- Objective Checklist ----------"<<endl;
int done=0;
for(int i=0;i<NUM_OBJECTIVES;i++){
if(objectives[i]){
out<<"[X] "<< getObjectiveLabel(i) <<endl;
done++;
}else{
out<<"[ ] "<< getObjectiveLabel(i) <<endl;
}
}
out<<"Completed: "<<done<<" / "<<NUM_OBJECTIVES<<endl;
out<<endl;
out<<"---------- Session Audit (points) ----------"<<endl;
int earned=0;
for(int i=0;i<NUM_OBJECTIVES;i++){
if(points[i]>0){
if(objectives[i]){
out<<"+"<<setw(3)<<points[i]<<"  "<< getObjectiveLabel(i) <<endl;
earned=earned+points[i];
}else{
out<<"   0  "<< getObjectiveLabel(i) <<" (missed, worth "<<points[i]<<")"<<endl;
}
}
}
out<<"Points from objectives: "<<earned<<endl;
if(!victory){
if(remainingEnergy<=0){
out<<"Reason: Energy reached 0."<<endl;
}else if(remainingTime<=0){
out<<"Reason: Time reached 0."<<endl;
}
}

out<<endl;
out<<"---------- Action Log (Energy, Time, Score after each command) ----------"<<endl;
for(int i=0;i<actionLogCount;i++){
out<<actionLog+i*LOG_LINE_LEN<<endl;
}
if(actionLogMissed>0){
out<<"... "<<actionLogMissed<<" more commands were not logged (log is full)"<<endl;
}

out<<"========================================"<<endl;
out.close();
}