#include "level.h"
#include "physics.h"
#include "util.h"
#include <iostream>
#include <fstream>
using namespace std;

static const int MAP_LEFT_BORDER=8;
static const int MAP_ROOM_WIDTH=12;
static const int MAP_FIRST_ROOM_COL=9;
static const int MAP_RIGHT_BORDER=MAP_LEFT_BORDER+ROOMS_PER_FLOOR*MAP_ROOM_WIDTH;
static const int MAP_MIN_LINE_LEN=MAP_RIGHT_BORDER+1;
// The PDF says  two Energy Packs exist in F1-R4 but the map draws only one ')'.
static const int ENERGY_PACKS_REQUIRED=2;


static const int NUM_INIT_KEYS=17;
static const char* const INIT_KEYS[NUM_INIT_KEYS]={
"GAME_STATUS","START_ROOM","INITIAL_ENERGY","INITIAL_TIME","INITIAL_SCORE",
"MAX_ENERGY","MAX_TIME","INITIAL_INVENTORY","PASSENGER_RESCUED","CAT_RESCUED",
"CLUES_COLLECTED","CABINET_UNLOCKED","TRAIN_KEY_COLLECTED","FUSE_INSTALLED",
"LIFT_PASS_COLLECTED","TRAIN_PREPARED","PLAYER_AT_TRAIN"
};
static const int K_GAME_STATUS=0;
static const int K_START_ROOM=1;
static const int K_INIT_ENERGY=2;
static const int K_INIT_TIME=3;
static const int K_INIT_SCORE=4;
static const int K_MAX_ENERGY=5;
static const int K_MAX_TIME=6;
static const int K_INVENTORY=7;
static const int K_PASSENGER=8;
static const int K_CAT=9;
static const int K_CLUES=10;
static const int K_CABINET=11;
static const int K_TRAIN_KEY=12;
static const int K_FUSE=13;
static const int K_LIFT_PASS=14;
static const int K_TRAIN_PREPARED=15;
static const int K_AT_TRAIN=16;


static bool failAt(const char* filename,int lineNo,const char* message)
{
cerr<<"Error ("<<filename<<", line "<<lineNo<<"): "<<message<<endl;
return false;
}

static void stripLineEnd(char* text)
{
int length=stringLength(text);
while(length>0&&(text[length-1]=='\r'||text[length-1]=='\n')){
length--;
text[length]='\0';
}
}

static void stripBom(char* text)
{
if((unsigned char)text[0]==0xEF&&(unsigned char)text[1]==0xBB&&(unsigned char)text[2]==0xBF){
// shift every character (and the '\0') three places to the left
int i=0;
while(text[i+3]!='\0'){
text[i]=text[i+3];
i++;
}
text[i]='\0';
}
}

static bool isValidConnection(char connection)
{
switch(connection){
case CONN_NONE:
case CONN_DOOR:
case CONN_WINDOW:
case CONN_LOCKED_DOOR:
case CONN_SOLID_WALL:
return true;
default:
return false;
}
}


static bool isValidEntity(char symbol)
{
switch(symbol){
case ENT_NONE:
case ENT_MASTER_KEY:
case ENT_ENERGY_PACK:
case ENT_EMERGENCY_TOOLKIT:
case ENT_CLUE_4:
case ENT_FUSE:
case ENT_CAT:
case ENT_CONTROL_PANEL:
case ENT_LIFT_PASS:
case ENT_PASSENGER:
case ENT_MEDICAL_KIT:
case ENT_EMERGENCY_CARD:
case ENT_CLUE_2:
case ENT_CLUE_7:
case ENT_CABINET_TRAIN_KEY:
case ENT_CAT_CARRIER:
case ENT_OBSERVATION_TOKEN:
return true;
default:
return false;
}
}
static bool isCarryable(char symbol)
{
return symbol==ENT_MASTER_KEY||symbol==ENT_FUSE||symbol==ENT_LIFT_PASS||
symbol==ENT_MEDICAL_KIT||symbol==ENT_EMERGENCY_CARD||symbol==ENT_CAT_CARRIER;
}

static bool isNameRow(const char* line)
{
int length=stringLength(line);
if(length<MAP_MIN_LINE_LEN){
return false;
}
return line[10]=='F'&&isDigitChar(line[11])&&
line[12]=='-'&&line[13]=='R'&&line[14]=='1';
}
static bool parseNameRow(const char* line,int floorNumber,char conn[ROOMS_PER_FLOOR-1],
const char* filename,int lineNo)
{
if(line[MAP_LEFT_BORDER]!='|'||line[MAP_RIGHT_BORDER]!='|'){
return failAt(filename,lineNo,"room row must start and end with '|' at the expected columns");
}
for(int k=0;k<ROOMS_PER_FLOOR;k++){
int labelCol=MAP_FIRST_ROOM_COL+1+k*MAP_ROOM_WIDTH;
if(line[labelCol]!='F'||line[labelCol+1]!=(char)('0'+floorNumber)||
line[labelCol+2]!='-'||line[labelCol+3]!='R'||line[labelCol+4]!=(char)('1'+k)){
return failAt(filename,lineNo,"room label is missing or in the wrong column");
}
}
for(int k=0;k<ROOMS_PER_FLOOR-1;k++){
int sepCol=MAP_LEFT_BORDER+(k+1)*MAP_ROOM_WIDTH;
char symbol=line[sepCol];
if(symbol=='D'){
conn[k]=CONN_DOOR;
}else if(symbol=='W'){
conn[k]=CONN_WINDOW;
}else if(symbol=='L'){
conn[k]=CONN_LOCKED_DOOR;
}else if(symbol=='#'){
conn[k]=CONN_SOLID_WALL;
}else if(symbol=='1'){

if(line[sepCol-1]!='L'){
return failAt(filename,lineNo,"lone '1' found, expected the 'L1' lift marker");
}
conn[k]=CONN_NONE;
}else if(symbol==' '){
conn[k]=CONN_NONE;
}else{
return failAt(filename,lineNo,"unknown connection symbol between two rooms");
}
}
return true;
}

static bool parseEntityRow(const char* line,char rooms[ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
int counts[ROOMS_PER_FLOOR],const char* filename,int lineNo)
{
int length=stringLength(line);
if(length<MAP_MIN_LINE_LEN){
return failAt(filename,lineNo,"item row is too short");
}
if(line[MAP_LEFT_BORDER]!='|'||line[MAP_RIGHT_BORDER]!='|'){
return failAt(filename,lineNo,"item row must start and end with '|' at the expected columns");
}
for(int k=0;k<ROOMS_PER_FLOOR-1;k++){
if(line[MAP_LEFT_BORDER+(k+1)*MAP_ROOM_WIDTH]!='|'){
return failAt(filename,lineNo,"item row separator '|' is missing or misaligned");
}
}
for(int k=0;k<ROOMS_PER_FLOOR;k++){
int firstCol=MAP_FIRST_ROOM_COL+k*MAP_ROOM_WIDTH;
int lastCol=firstCol+MAP_ROOM_WIDTH-2;
for(int col=firstCol;col<=lastCol;col++){
char symbol=line[col];
if(symbol==' '){
continue;
}
if(!isValidEntity(symbol)){
return failAt(filename,lineNo,"unknown item symbol inside a room");
}
if(counts[k]>=MAX_ENTITIES_PER_ROOM){
return failAt(filename,lineNo,"too many items in one room");
}
rooms[k][counts[k]]=symbol;
counts[k]++;
}
}
return true;
}

static bool ensureEnergyPacks(char rooms[ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],int counts[ROOMS_PER_FLOOR])
{
int room=3;
int packs=0;
for(int i=0;i<counts[room];i++){
if(rooms[room][i]==ENT_ENERGY_PACK){
packs++;
}
}
while(packs<ENERGY_PACKS_REQUIRED){
if(counts[room]>=MAX_ENTITIES_PER_ROOM){
return false;
}
rooms[room][counts[room]]=ENT_ENERGY_PACK;
counts[room]++;
packs++;
}
return true;
}

bool loadBuildingMap(
const char* filename,
char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR-1],
char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR])
{
if(filename==nullptr||horizontalConn==nullptr||roomEntities==nullptr||entityCounts==nullptr){
return false;
}
ifstream file(filename);
if(!file.is_open()){
cerr<<"Error: cannot open map file "<<filename<<endl;
return false;
}

char tempConn[NUM_FLOORS][ROOMS_PER_FLOOR-1];
char tempEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM];
int tempCounts[NUM_FLOORS][ROOMS_PER_FLOOR];
bool floorSeen[NUM_FLOORS];
for(int f=0;f<NUM_FLOORS;f++){
floorSeen[f]=false;
for(int r=0;r<ROOMS_PER_FLOOR-1;r++){
tempConn[f][r]=CONN_NONE;
}
for(int r=0;r<ROOMS_PER_FLOOR;r++){
tempCounts[f][r]=0;
for(int e=0;e<MAX_ENTITIES_PER_ROOM;e++){
tempEntities[f][r][e]=ENT_NONE;
}
}
}

char line[MAX_LINE_LEN];
int lineNo=0;
while(file.getline(line,MAX_LINE_LEN)){
lineNo++;
stripLineEnd(line);
if(!isNameRow(line)){
continue;
}
int floorNumber=line[11]-'0';
if(floorNumber<1||floorNumber>NUM_FLOORS){
return failAt(filename,lineNo,"floor number is outside 1..5");
}
if(floorSeen[floorNumber-1]){
return failAt(filename,lineNo,"this floor appears twice in the map");
}
if(!parseNameRow(line,floorNumber,tempConn[floorNumber-1],filename,lineNo)){
return false;
}
if(!file.getline(line,MAX_LINE_LEN)){
return failAt(filename,lineNo,"the item row under this floor is missing");
}
lineNo++;
stripLineEnd(line);
if(!parseEntityRow(line,tempEntities[floorNumber-1],tempCounts[floorNumber-1],filename,lineNo)){
return false;
}
floorSeen[floorNumber-1]=true;
}
if(!file.eof()){
return failAt(filename,lineNo,"a line is longer than the allowed length");
}
for(int f=0;f<NUM_FLOORS;f++){
if(!floorSeen[f]){
cerr<<"Error ("<<filename<<"): floor "<<f+1<<" was not found in the map"<<endl;
return false;
}
}
if(!ensureEnergyPacks(tempEntities[0],tempCounts[0])){
cerr<<"Error ("<<filename<<"): no space for the Energy Packs in F1-R4"<<endl;
return false;
}

for(int f=0;f<NUM_FLOORS;f++){
for(int r=0;r<ROOMS_PER_FLOOR-1;r++){
horizontalConn[f][r]=tempConn[f][r];
}
for(int r=0;r<ROOMS_PER_FLOOR;r++){
entityCounts[f][r]=tempCounts[f][r];
for(int e=0;e<MAX_ENTITIES_PER_ROOM;e++){
roomEntities[f][r][e]=tempEntities[f][r][e];
}
}
}
return true;
}

static bool splitKeyValue(char* line,char*& key,char*& value)
{
// find the first ':' in the line
char* colon=nullptr;
for(int i=0;line[i]!='\0';i++){
if(line[i]==':'){
colon=line+i;
break;
}
}
if(colon==nullptr){
return false;
}
*colon='\0';
key=line;
value=colon+1;
trimWhitespace(key);
trimWhitespace(value);
return key[0]!='\0'&&value[0]!='\0';
}

static int findInitKey(const char* key)
{
for(int i=0;i<NUM_INIT_KEYS;i++){
if(stringEquals(key,INIT_KEYS[i])){
return i;
}
}
return -1;
}

static bool parseYesNo(const char* text,bool& result)
{
if(stringEquals(text,"YES")){
result=true;
return true;
}
if(stringEquals(text,"NO")){
result=false;
return true;
}
return false;
}

static bool parseWholeNumber(const char* text,int& result)
{
int length=stringLength(text);
if(length<1||length>6){
return false;
}
int value=0;
for(int i=0;i<length;i++){
if(!isDigitChar(text[i])){
return false;
}
value=value*10+(text[i]-'0');
}
result=value;
return true;
}

static bool parseClues(const char* text,bool clues[3])
{
clues[0]=false;
clues[1]=false;
clues[2]=false;
if(stringEquals(text,"NONE")){
return true;
}
int length=stringLength(text);
for(int i=0;i<length;i++){
char c=text[i];
if(c==' '||c==','){
continue;
}
char next=text[i+1];
if(next!='\0'&&next!=' '&&next!=','){
return false;
}
if(c==ENT_CLUE_4){
clues[0]=true;
}else if(c==ENT_CLUE_2){
clues[1]=true;
}else if(c==ENT_CLUE_7){
clues[2]=true;
}else{
return false;
}
}
return true;
}

static bool parseInventory(const char* text,char inventory[MAX_INVENTORY_CAPACITY],int& count)
{
count=0;
for(int i=0;i<MAX_INVENTORY_CAPACITY;i++){
inventory[i]=ENT_NONE;
}
if(stringEquals(text,"NONE")){
return true;
}
int length=stringLength(text);
for(int i=0;i<length;i++){
char c=text[i];
if(c==' '||c==','){
continue;
}
char next=text[i+1];
if(next!='\0'&&next!=' '&&next!=','){
return false;
}
if(!isCarryable(c)||count>=MAX_INVENTORY_CAPACITY){
return false;
}
for(int j=0;j<count;j++){
if(inventory[j]==c){
return false;
}
}
inventory[count]=c;
count++;
}
return true;
}

static bool parseStartRoom(const char* text,int& floorOut,int& roomOut)
{
if(stringEquals(text,"PLAYER_SELECTS")){
floorOut=0;
roomOut=0;
return true;
}
if(stringLength(text)!=5||text[0]!='F'||text[2]!='-'||text[3]!='R'||
!isDigitChar(text[1])||!isDigitChar(text[4])){
return false;
}
int floorValue=text[1]-'0';
int roomValue=text[4]-'0';
if(floorValue<1||floorValue>NUM_FLOORS||roomValue<1||roomValue>ROOMS_PER_FLOOR){
return false;
}
floorOut=floorValue;
roomOut=roomValue;
return true;
}

bool loadInitialState(
const char* filename,
int& playerFloor,
int& playerRoom,
int& energy,
int& time,
int& score,
char inventory[MAX_INVENTORY_CAPACITY],
int& inventoryCount,
bool objectives[NUM_OBJECTIVES],
int& emergencyTripsLeft)
{
if(filename==nullptr||inventory==nullptr||objectives==nullptr){
return false;
}
ifstream file(filename);
if(!file.is_open()){
cerr<<"Error: cannot open initial state file "<<filename<<endl;
return false;
}

int tFloor=0;
int tRoom=0;
int tEnergy=0;
int tTime=0;
int tScore=0;
int tMaxEnergy=0;
int tMaxTime=0;
int tTrips=0;
int tInvCount=0;
char tInventory[MAX_INVENTORY_CAPACITY];
bool tObjectives[NUM_OBJECTIVES];
bool clues[3]={false,false,false};
bool startExplicit=false;
bool atTrain=false;
bool keySeen[NUM_INIT_KEYS];
for(int i=0;i<NUM_INIT_KEYS;i++){
keySeen[i]=false;
}
for(int i=0;i<NUM_OBJECTIVES;i++){
tObjectives[i]=false;
}
for(int i=0;i<MAX_INVENTORY_CAPACITY;i++){
tInventory[i]=ENT_NONE;
}

char line[MAX_LINE_LEN];
int lineNo=0;
while(file.getline(line,MAX_LINE_LEN)){
lineNo++;

if(lineNo==1){
stripBom(line);
}

stripLineEnd(line);
trimWhitespace(line);
if(line[0]=='\0'){
continue;
}
char* key=nullptr;
char* value=nullptr;
if(!splitKeyValue(line,key,value)){
return failAt(filename,lineNo,"expected the form KEY: VALUE");
}
int index=findInitKey(key);
if(index<0){
return failAt(filename,lineNo,"unknown key");
}
if(keySeen[index]){
return failAt(filename,lineNo,"this key appears twice");
}
keySeen[index]=true;

bool flag=false;
bool ok=true;
if(index==K_GAME_STATUS){
ok=stringEquals(value,"NOT_STARTED");
}else if(index==K_START_ROOM){
ok=parseStartRoom(value,tFloor,tRoom);
startExplicit=(tFloor!=0);
}else if(index==K_INIT_ENERGY){
ok=parseWholeNumber(value,tEnergy);
}else if(index==K_INIT_TIME){
ok=parseWholeNumber(value,tTime);
}else if(index==K_INIT_SCORE){
ok=parseWholeNumber(value,tScore);
}else if(index==K_MAX_ENERGY){
ok=parseWholeNumber(value,tMaxEnergy);
}else if(index==K_MAX_TIME){
ok=parseWholeNumber(value,tMaxTime);
}else if(index==K_INVENTORY){
ok=parseInventory(value,tInventory,tInvCount);
}else if(index==K_CLUES){
ok=parseClues(value,clues);
}else{
ok=parseYesNo(value,flag);
if(ok){
if(index==K_PASSENGER){
tObjectives[OBJ_PASSENGER_RESCUED]=flag;
}else if(index==K_CAT){
tObjectives[OBJ_CAT_SECURED]=flag;
}else if(index==K_CABINET){
tObjectives[OBJ_CABINET_UNLOCKED]=flag;
}else if(index==K_TRAIN_KEY){
tObjectives[OBJ_TRAIN_KEY]=flag;
}else if(index==K_FUSE){
tObjectives[OBJ_FUSE_INSTALLED]=flag;
}else if(index==K_LIFT_PASS){
tObjectives[OBJ_LIFT_PASS]=flag;
}else if(index==K_TRAIN_PREPARED){
tObjectives[OBJ_TRAIN_PREPARED]=flag;
}else if(index==K_AT_TRAIN){
atTrain=flag;
}
}
}
if(!ok){
return failAt(filename,lineNo,"invalid value for this key");
}
}
if(!file.eof()){
return failAt(filename,lineNo,"a line is longer than the allowed length");
}
for(int i=0;i<NUM_INIT_KEYS;i++){
if(!keySeen[i]){
cerr<<"Error ("<<filename<<"): missing key "<<INIT_KEYS[i]<<endl;
return false;
}
}

if(tMaxEnergy!=MAX_ENERGY||tMaxTime!=MAX_TIME){
cerr<<"Error ("<<filename<<"): MAX_ENERGY/MAX_TIME do not match config.h"<<endl;
return false;
}
if(tEnergy<1||tEnergy>MAX_ENERGY||tTime<1||tTime>MAX_TIME){
cerr<<"Error ("<<filename<<"): INITIAL_ENERGY/INITIAL_TIME must be between 1 and the maximum"<<endl;
return false;
}

tObjectives[OBJ_CLUE_4]=clues[0];
tObjectives[OBJ_CLUE_2]=clues[1];
tObjectives[OBJ_CLUE_7]=clues[2];
if(tObjectives[OBJ_FUSE_INSTALLED]){
tObjectives[OBJ_FUSE_COLLECTED]=true;
tObjectives[OBJ_LIFT2_ACTIVE]=true;
}
for(int i=0;i<tInvCount;i++){
if(tInventory[i]==ENT_MASTER_KEY){
tObjectives[OBJ_MASTER_KEY]=true;
}else if(tInventory[i]==ENT_FUSE){
tObjectives[OBJ_FUSE_COLLECTED]=true;
}else if(tInventory[i]==ENT_LIFT_PASS){
tObjectives[OBJ_LIFT_PASS]=true;
}else if(tInventory[i]==ENT_CAT_CARRIER){
tObjectives[OBJ_CAT_CARRIER]=true;
}else if(tInventory[i]==ENT_EMERGENCY_CARD){
tTrips=3;
}
}

if(tObjectives[OBJ_CABINET_UNLOCKED]&&!(clues[0]&&clues[1]&&clues[2])){
cerr<<"Error ("<<filename<<"): CABINET_UNLOCKED needs all three clues"<<endl;
return false;
}
if(tObjectives[OBJ_TRAIN_KEY]&&!tObjectives[OBJ_CABINET_UNLOCKED]){
cerr<<"Error ("<<filename<<"): TRAIN_KEY_COLLECTED needs CABINET_UNLOCKED"<<endl;
return false;
}
if(tObjectives[OBJ_TRAIN_PREPARED]&&!(tObjectives[OBJ_TRAIN_KEY]&&
tObjectives[OBJ_PASSENGER_RESCUED]&&tObjectives[OBJ_CAT_SECURED])){
cerr<<"Error ("<<filename<<"): TRAIN_PREPARED needs the Train Key, the passenger and the cat"<<endl;
return false;
}
if(atTrain){
if(startExplicit){
cerr<<"Error ("<<filename<<"): PLAYER_AT_TRAIN conflicts with an explicit START_ROOM"<<endl;
return false;
}
tFloor=5;
tRoom=2;
}

playerFloor=tFloor;
playerRoom=tRoom;
energy=tEnergy;
time=tTime;
score=tScore;
inventoryCount=tInvCount;
emergencyTripsLeft=tTrips;
for(int i=0;i<MAX_INVENTORY_CAPACITY;i++){
inventory[i]=tInventory[i];
}
for(int i=0;i<NUM_OBJECTIVES;i++){
objectives[i]=tObjectives[i];
}
return true;
}

bool validateStartingRoom(
int startFloor,
int startRoom,
const char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR-1])
{
if(horizontalConn==nullptr){
return false;
}
if(startFloor<1||startFloor>NUM_FLOORS||startRoom<1||startRoom>ROOMS_PER_FLOOR){
return false;
}
for(int f=0;f<NUM_FLOORS;f++){
for(int r=0;r<ROOMS_PER_FLOOR-1;r++){
if(!isValidConnection(horizontalConn[f][r])){
return false;
}
}
}

bool visited[NUM_FLOORS][ROOMS_PER_FLOOR];
for(int f=0;f<NUM_FLOORS;f++){
for(int r=0;r<ROOMS_PER_FLOOR;r++){
visited[f][r]=false;
}
}
int queueFloor[TOTAL_ROOMS];
int queueRoom[TOTAL_ROOMS];
int head=0;
int tail=0;
visited[startFloor-1][startRoom-1]=true;
queueFloor[tail]=startFloor;
queueRoom[tail]=startRoom;
tail++;
int reached=1;
while(head<tail){
int currentFloor=queueFloor[head];
int currentRoom=queueRoom[head];
head++;
for(int f=1;f<=NUM_FLOORS;f++){
for(int r=1;r<=ROOMS_PER_FLOOR;r++){
if(visited[f-1][r-1]){
continue;
}
char connType=CONN_NONE;
if(isDirectlyConnected(currentFloor,currentRoom,f,r,horizontalConn,connType)){
visited[f-1][r-1]=true;
queueFloor[tail]=f;
queueRoom[tail]=r;
tail++;
reached++;
}
}
}
}
return reached==TOTAL_ROOMS;
}

const char* getEntityName(char entitySymbol)
{
switch(entitySymbol){
case ENT_NONE:
return "Empty";
case ENT_MASTER_KEY:
return "Master Key";
case ENT_ENERGY_PACK:
return "Energy Pack";
case ENT_EMERGENCY_TOOLKIT:
return "Emergency Toolkit";
case ENT_CLUE_4:
return "Clue 4";
case ENT_FUSE:
return "Fuse";
case ENT_CAT:
return "Stranded Cat";
case ENT_CONTROL_PANEL:
return "Control Panel";
case ENT_LIFT_PASS:
return "Lift Pass";
case ENT_PASSENGER:
return "Passenger";
case ENT_MEDICAL_KIT:
return "Medical Kit";
case ENT_EMERGENCY_CARD:
return "Emergency Access Card";
case ENT_CLUE_2:
return "Clue 2";
case ENT_CLUE_7:
return "Clue 7";
case ENT_CABINET_TRAIN_KEY:
return "Cabinet / Train Key";
case ENT_CAT_CARRIER:
return "Cat Carrier";
case ENT_OBSERVATION_TOKEN:
return "Observation Token";
default:
return "Unknown Entity";
}
}