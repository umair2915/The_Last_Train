#include "switches.h"
#include "util.h"
// Door lock mechanics
bool canUseLift1(int fromFloor,int toFloor){
if(fromFloor==1&&toFloor==2){
return true;
}
if(fromFloor==2&&toFloor==1){
return true;
}
return false;
}
// Lift 2 stops
bool canUseLift2(int fromFloor,int toFloor,bool lift2Operational,int emergencyTripsLeft){
if(fromFloor==toFloor){
return false;
}
if(fromFloor!=2&&fromFloor!=4&&fromFloor!=5){
return false;
}
if(toFloor!=2&&toFloor!=4&&toFloor!=5){
return false;
}
if(lift2Operational||emergencyTripsLeft>0){
return true;
}
return false;
}
// Locked door
bool unlockFloor3Door(const char inventory[MAX_INVENTORY_CAPACITY],int inventoryCount){
if(inventory==nullptr||inventoryCount<0||inventoryCount>MAX_INVENTORY_CAPACITY){
return false;
}
for(int i=0;i<inventoryCount;i++){
if(inventory[i]==ENT_MASTER_KEY){
return true;
}
}
return false;
}
//Puts the Fuse into the Control Panel in F3-R4
bool installFuseControlPanel(char inventory[MAX_INVENTORY_CAPACITY],int& inventoryCount,
bool objectives[NUM_OBJECTIVES],int& score){
if(inventory==nullptr||objectives==nullptr){
return false;
}
if(inventoryCount<=0||inventoryCount>MAX_INVENTORY_CAPACITY){
return false;
}
if(objectives[OBJ_FUSE_INSTALLED]){
return false;
}
int index=-1;
for(int i=0;i<inventoryCount;i++){
if(inventory[i]==ENT_FUSE){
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
objectives[OBJ_FUSE_INSTALLED]=true;
objectives[OBJ_LIFT2_ACTIVE]=true;
score=score+SCORE_INSTALL_FUSE;
return true;
}
//Cabinet code
bool verifyCabinetCode(const char* enteredCode,const bool objectives[NUM_OBJECTIVES])
{
if(enteredCode==nullptr||objectives==nullptr){
return false;
}
if(!objectives[OBJ_CLUE_4]||!objectives[OBJ_CLUE_2]||!objectives[OBJ_CLUE_7]){
return false;
}
return stringEquals(enteredCode,"427");
}