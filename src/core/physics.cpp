#include "physics.h"
#include "util.h"

// Movement validation and resource adjustments without structures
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