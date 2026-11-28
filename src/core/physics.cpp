#include "physics.h"
#include "util.h"
#include "switches.h"
// Movement validation
static bool isValidRoomNumber(int floor,int room){
if(floor<1||floor>NUM_FLOORS){
return false;
}
if(room<1||room>ROOMS_PER_FLOOR){
return false;
}
return true;
}
// Staircases
static bool isStairLink(int fromF,int fromR,int toF,int toR){
if(fromR!=1||toR!=1){
return false;
}
if((fromF==1&&toF==2)||(fromF==2&&toF==1)){
return true;
}
if((fromF==2&&toF==3)||(fromF==3&&toF==2)){
return true;
}
if((fromF==4&&toF==5)||(fromF==5&&toF==4)){
return true;
}
return false;
}
// Lift 1
static bool isLift1Link(int fromF,int fromR,int toF,int toR){
bool fromOk=(fromR==2||fromR==3);
bool toOk=(toR==2||toR==3);
if(!fromOk||!toOk){
return false;
}
if((fromF==1&&toF==2)||(fromF==2&&toF==1)){
return true;
}
return false;
}
// Lift 2
static bool isLift2Link(int fromF,int fromR,int toF,int toR){
if(fromR!=4||toR!=4){
return false;
}
if(fromF==toF){
return false;
}
bool fromOk=(fromF==2||fromF==4||fromF==5);
bool toOk=(toF==2||toF==4||toF==5);
return fromOk&&toOk;
}

bool isDirectlyConnected(int fromF,int fromR,int toF,int toR,
const char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR-1],
char& outConnType)
{
outConnType=CONN_NONE;
if(horizontalConn==nullptr){
return false;
}
if(!isValidRoomNumber(fromF,fromR)||!isValidRoomNumber(toF,toR)){
return false;
}
if(fromF==toF&&fromR==toR){
return false;
}
// same floor
if(fromF==toF){
int diff=fromR-toR;
if(diff!=1&&diff!=-1){
return false;
}
// link between room i+1 and room i+2
int smallerRoom=fromR;
if(toR<smallerRoom){
smallerRoom=toR;
}
char conn=horizontalConn[fromF-1][smallerRoom-1];
outConnType=conn;
if(conn==CONN_DOOR||conn==CONN_WINDOW||conn==CONN_LOCKED_DOOR){
return true;
}
// wall or no connection
return false;
}
if(isStairLink(fromF,fromR,toF,toR)){
outConnType=CONN_DOOR;
return true;
}
// '1' means Lift 1
if(isLift1Link(fromF,fromR,toF,toR)){
outConnType='1';
return true;
}
// '2' means Lift 2
if(isLift2Link(fromF,fromR,toF,toR)){
outConnType='2';
return true;
}
return false;
}
bool canTraverse(int targetFloor,int targetRoom,char connType,
const char inventory[MAX_INVENTORY_CAPACITY],int inventoryCount,
int emergencyTripsLeft,bool lift2Operational){
if(!isValidRoomNumber(targetFloor,targetRoom)){
return false;
}
if(connType==CONN_DOOR||connType==CONN_WINDOW){
return true;
}
if(connType=='1'){
return true;
}
if(connType==CONN_LOCKED_DOOR){
return unlockFloor3Door(inventory,inventoryCount);
}
if(connType=='2'){
if(lift2Operational&&hasItem(inventory,inventoryCount,ENT_LIFT_PASS)){
return true;
}
if(emergencyTripsLeft>0){
return true;
}
return false;
}
return false;
}
void applyResourceDelta(int& energy,int& time,int deltaEnergy,int deltaTime){
energy=clampInt(energy+deltaEnergy,0,MAX_ENERGY);
time=clampInt(time+deltaTime,0,MAX_TIME);
}
void applyScoreDelta(int& score,int deltaScore){
score=score+deltaScore;
if(score<0){
score=0;
}
}
bool hasItem(const char inventory[MAX_INVENTORY_CAPACITY],int inventoryCount,char itemSymbol){
if(inventory==nullptr){
return false;
}
if(inventoryCount<0||inventoryCount>MAX_INVENTORY_CAPACITY){
return false;
}
for(int i=0;i<inventoryCount;i++){
if(inventory[i]==itemSymbol){
return true;
}
}
return false;
}
bool addItem(char inventory[MAX_INVENTORY_CAPACITY],int& inventoryCount,char itemSymbol){
if(inventory==nullptr){
return false;
}
if(itemSymbol==ENT_NONE){
return false;
}
if(inventoryCount<0||inventoryCount>=MAX_INVENTORY_CAPACITY){
return false;
}
inventory[inventoryCount]=itemSymbol;
inventoryCount++;
return true;
}
bool removeItem(char inventory[MAX_INVENTORY_CAPACITY],int& inventoryCount,char itemSymbol){
if(inventory==nullptr){
return false;
}
if(inventoryCount<=0||inventoryCount>MAX_INVENTORY_CAPACITY){
return false;
}
int index=-1;
for(int i=0;i<inventoryCount;i++){
if(inventory[i]==itemSymbol){
index=i;
break;
}
}
if(index==-1){
return false;
}
for(int i=index;i<inventoryCount-1;i++){
inventory[i]=inventory[i+1];
}
inventoryCount--;
inventory[inventoryCount]=ENT_NONE;
return true;
}
