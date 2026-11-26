#include "viewer_iface.h"
#include "util.h"

// Terminal UI and dashboard rendering using primitive parameters
#include"viewer_iface.h"
#include"util.h"
#include"level.h"
#include<iostream>
using namespace std;

static const char* const roomNames[NUM_FLOORS][ROOMS_PER_FLOOR]={
{"Entrance Lobby","Reception","Waiting Area","Utility Room"},
{"Lounge","Archive","Lab","Meeting Room"},
{"Stairwell Annex","Security Vestibule","Animal Room","Control Room"},
{"First Aid Station","Medical Room","Maintenance Corridor","Office"},
{"Security Room","Train Boarding Platform","Storage Room","Observation Deck"}
};

// Prints a 20-block bar followed by the value, e.g. [####----------------] 40/100
static void printBar(int value,int maxValue)
{
int blocks=clampInt(value,0,maxValue)*20/maxValue;
cout<<"[";
for(int i=0;i<20;i++){
if(i<blocks){
cout<<"#";
}else{
cout<<"-";
}
}
cout<<"] "<<value<<"/"<<maxValue<<endl;
}

void renderDashboard(int playerFloor,int playerRoom,int energy,int time,int score,
const char inventory[MAX_INVENTORY_CAPACITY],int inventoryCount,
int emergencyTripsLeft)
{
clearScreen();
printHeader("THE LAST TRAIN");

if(playerFloor>=1&&playerFloor<=NUM_FLOORS&&playerRoom>=1&&playerRoom<=ROOMS_PER_FLOOR){
cout<<"Location : F"<<playerFloor<<"-R"<<playerRoom<<" ("<<roomNames[playerFloor-1][playerRoom-1]<<")"<<endl;
}else{
cout<<"Location : unknown"<<endl;
}

cout<<"Energy   : ";
printBar(energy,MAX_ENERGY);
cout<<"Time     : ";
printBar(time,MAX_TIME);
cout<<"Score    : "<<score<<endl;
cout<<"Lift 2 emergency trips left: "<<emergencyTripsLeft<<endl;

cout<<"Inventory ("<<inventoryCount<<"/"<<MAX_INVENTORY_CAPACITY<<"):"<<endl;
if(inventory==nullptr||inventoryCount<0||inventoryCount>MAX_INVENTORY_CAPACITY){
cout<<"  (inventory data is not valid)"<<endl;
}else if(inventoryCount==0){
cout<<"  empty"<<endl;
}else{
for(int i=0;i<inventoryCount;i++){
cout<<"  ["<<inventory[i]<<"] "<<getEntityName(inventory[i])<<endl;
}
}

cout<<"Type 'help' to see all commands."<<endl;
}

void renderRoomDetails(int floor,int room,
const char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
int entityCount)
{
if(roomEntities == nullptr){
cout<<"Error:room datais missing." <<'\n';
 return;
}
if(floor<1||floor>NUM_FLOORS||room<1||room>ROOMS_PER_FLOOR){
cout<<"Error room F" << floor <<" -R" << room <<"does not exist"<<'\n';
 return;
}
if(entityCount<0||entityCount>MAX_ENTITIES_PER_ROOM){
cout<<"Error: item count of this room is not valid."<<endl;
return;
}

printHeader("ROOM DETAILS");
cout<<"F"<<floor<<"-R"<<room<<" ("<<roomNames[floor-1][room-1]<<")"<<endl;

if(entityCount==0){
cout<<"The room is empty."<<endl;
return;
}

cout<<"You can see:"<<endl;
for(int i=0;i<entityCount;i++){
char symbol=roomEntities[floor-1][room-1][i];
cout<<"  ["<<symbol<<"] "<<getEntityName(symbol)<<endl;
}
}

void renderAsciiBuilding(int playerFloor,int playerRoom)
{
const char* nameRows[NUM_FLOORS]={
"| F1-R1     W F1-R2    L1 F1-R3     D F1-R4   |",
"| F2-R1     D F2-R2    L1 F2-R3     D F2-R4   |",
"| F3-R1     L F3-R2     W F3-R3     D F3-R4   |",
"| F4-R1     W F4-R2     # F4-R3     D F4-R4   |",
"| F5-R1     D F5-R2     D F5-R3     W F5-R4   |"
};
const char* border="+-----------+-----------+-----------+-----------+";

printHeader("BUILDING MAP");

for(int f=NUM_FLOORS;f>=1;f--){
// Stairs are marked on floors 4, 2 and 1
if(f==4){
cout<<"S3---";
}else if(f==2){
cout<<"S2---";
}else if(f==1){
cout<<"S1---";
}else{
cout<<"     ";
}
cout<<border<<endl;

// Lift 2 stops on floors 2, 4 and 5
cout<<"     "<<nameRows[f-1];
if(f==2||f==4||f==5){
cout<<"  L2";
}
cout<<endl;

cout<<"     |";
for(int r=1;r<=ROOMS_PER_FLOOR;r++){
if(f==playerFloor&&r==playerRoom){
cout<<"     P     |";
}else{
cout<<"           |";
}
}
cout<<endl;
}
cout<<"     "<<border<<endl;

cout<<"D = Door   W = Window   L = Locked door   # = Wall"<<endl;
cout<<"S1/S2/S3 = Stairs   L1 = Lift 1 (F1-F2)   L2 = Lift 2 (F2, F4, F5)"<<endl;

if(playerFloor>=1&&playerFloor<=NUM_FLOORS&&playerRoom>=1&&playerRoom<=ROOMS_PER_FLOOR){
cout<<"P = You are in F"<<playerFloor<<"-R"<<playerRoom<<" ("<<roomNames[playerFloor-1][playerRoom-1]<<")"<<endl;
}else{
cout<<"Player position is not valid."<<endl;
}
}

void renderObjectivesChecklist(const bool objectives[NUM_OBJECTIVES])
{
if(objectives==nullptr){
cout<< "error Objectivedata is missing"<<endl;
return;
}

const char* labels[NUM_OBJECTIVES]={
"master Key Collected",
"clue digit 4 found",
"clue digit 2 found",
"clue digit 7 found",
"cabinet unlocked(code 427)",
"Train Key acquired",
"Fuse collected",
"Fuse installed at pontrol panel",
"lift pass collected",
"lift 2 active",
"passenger rescued",
"cat carrier collected",
"cat secured",
"train prepared and boarded",
"mission won",
"mission failed"
};

printHeader("OBJECTIVES");

int done=0;
for(int i=0;i<NUM_OBJECTIVES;i++){
if(objectives[i]){
cout<<"[X] "<<labels[i]<<endl;
done++;
}else{
cout<<"[ ] "<<labels[i]<<endl;
}
}

cout<<"Completed: "<<done<<"/"<<NUM_OBJECTIVES<<endl;
}