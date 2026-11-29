
#include "simulator.h"
#include "physics.h"
#include "switches.h"
#include "logger.h"
#include "viewer_iface.h"
#include "util.h"
#include "level.h"


#include <iostream>

using namespace std;

// After a line was too long for cin.getline, throw away the rest of that line.
static void skipRestOfLine()
{
char c;
while(cin.get(c)&&c!='\n'){
}
}

// Copies up to maxWords space-separated words of line into words[].
// Each word keeps at most MAX_NAME_LEN-1 characters. Returns how many words were found.
static int splitWords(const char* line,char words[][MAX_NAME_LEN],int maxWords)
{
int count=0;
int i=0;
while(line[i]!='\0'&&count<maxWords){
// skip spaces before the word
while(line[i]!='\0'&&isSpaceChar(line[i])){
i++;
}
if(line[i]=='\0'){
break;
}
// copy the word
int len=0;
while(line[i]!='\0'&&!isSpaceChar(line[i])){
if(len<MAX_NAME_LEN-1){
words[count][len]=line[i];
len++;
}
i++;
}
words[count][len]='\0';
count++;
}
return count;
}

// Reads a whole number such as 3, -2 or +15 (at most 6 digits).
// Returns false if the text has anything that is not part of the number.
static bool parseNumber(const char* text,int& value)
{
int i=0;
bool negative=false;
if(text[0]=='-'||text[0]=='+'){
negative=(text[0]=='-');
i=1;
}
if(text[i]=='\0'){
return false;
}
int result=0;
int digits=0;
while(text[i]!='\0'){
if(!isDigitChar(text[i])||digits>=6){
return false;
}
result=result*10+(text[i]-'0');
digits++;
i++;
}
if(negative){
result=-result;
}
value=result;
return true;
}

bool handleMoveCommand(int targetFloor, int targetRoom,
                       int& currentFloor, int& currentRoom,
                       int& energy, int& time,
                       const char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1],
                       const char inventory[MAX_INVENTORY_CAPACITY], int inventoryCount,
                       int& emergencyTripsLeft, bool lift2Operational)
{
    if (horizontalConn == nullptr || inventory == nullptr) {
        return false;
    }

    if (targetFloor < 1 || targetFloor > NUM_FLOORS ||
        targetRoom < 1 || targetRoom > ROOMS_PER_FLOOR) {
        cout << "Room F" << targetFloor << "-R" << targetRoom
             << " does not exist." << endl;
        return false;
    }

    if (targetFloor == currentFloor && targetRoom == currentRoom) {
        cout << "You are already in this room." << endl;
        return false;
    }

    char connType = CONN_NONE;

    if (!isDirectlyConnected(currentFloor, currentRoom, targetFloor,
                             targetRoom, horizontalConn, connType)) {
        if (connType == CONN_SOLID_WALL) {
            cout << "A solid wall blocks the way. No passage here." << endl;
        }
        else {
            cout << "There is no direct passage to F" << targetFloor
                 << "-R" << targetRoom << " from here." << endl;
        }

        return false;
    }

    if (!canTraverse(targetFloor, targetRoom, connType, inventory,
                     inventoryCount, emergencyTripsLeft, lift2Operational)) {
        if (connType == CONN_LOCKED_DOOR) {
            cout << "The door is locked. You need the Master Key." << endl;
        }
        else if (connType == '2') {
            cout << "Lift 2 is not working. Install the Fuse and get the Lift Pass, "
                 << "or use the Emergency Access Card." << endl;
        }
        else {
            cout << "You cannot go that way." << endl;
        }

        return false;
    }

    if (connType == CONN_WINDOW) {
        applyResourceDelta(energy, time, COST_MOVE_WINDOW_ENERGY,
                           COST_MOVE_WINDOW_TIME);
        cout << "You climb through the window." << endl;
    }
    else if (connType == '1' || connType == '2') {
        applyResourceDelta(energy, time, COST_MOVE_LIFT_ENERGY,
                           COST_MOVE_LIFT_TIME);

        cout << "You ride Lift " << connType << "." << endl;

        // Lift 2 without repair uses one emergency trip
        if (connType == '2' &&
            !(lift2Operational && hasItem(inventory, inventoryCount, ENT_LIFT_PASS))) {
            emergencyTripsLeft--;
            cout << "Emergency trip used. Trips left: "
                 << emergencyTripsLeft << endl;
        }
    }
    else {
        applyResourceDelta(energy, time, COST_MOVE_ORDINARY_ENERGY,
                           COST_MOVE_ORDINARY_TIME);
        cout << "You move through the passage." << endl;
    }

    currentFloor = targetFloor;
    currentRoom = targetRoom;

    cout << "You are now in F" << currentFloor << "-R"
         << currentRoom << "." << endl;

    return true;
}


bool handleInspectCommand(int currentFloor, int currentRoom,
                          int& energy, int& time,
                          const char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                          int entityCount,
                          bool objectives[NUM_OBJECTIVES], int& score)
{
    if (roomEntities == nullptr || objectives == nullptr) {
        return false;
    }

    if (currentFloor < 1 || currentFloor > NUM_FLOORS ||
        currentRoom < 1 || currentRoom > ROOMS_PER_FLOOR) {
        return false;
    }

    if (entityCount < 0 || entityCount > MAX_ENTITIES_PER_ROOM) {
        return false;
    }

    applyResourceDelta(energy, time, COST_INSPECT_ENERGY, COST_INSPECT_TIME);

    renderRoomDetails(currentFloor, currentRoom, roomEntities, entityCount);

    for (int i = 0; i < entityCount; i++) {
        char symbol = roomEntities[currentFloor - 1][currentRoom - 1][i];

        if (symbol == ENT_CLUE_4 && !objectives[OBJ_CLUE_4]) {
            objectives[OBJ_CLUE_4] = true;
            applyScoreDelta(score, SCORE_CLUE_FOUND);
            cout << "You discovered Clue Digit 4!" << endl;
        }

        if (symbol == ENT_CLUE_2 && !objectives[OBJ_CLUE_2]) {
            objectives[OBJ_CLUE_2] = true;
            applyScoreDelta(score, SCORE_CLUE_FOUND);
            cout << "You discovered Clue Digit 2!" << endl;
        }

        if (symbol == ENT_CLUE_7 && !objectives[OBJ_CLUE_7]) {
            objectives[OBJ_CLUE_7] = true;
            applyScoreDelta(score, SCORE_CLUE_FOUND);
            cout << "You discovered Clue Digit 7!" << endl;
        }
    }

    return true;
}


bool handleCollectCommand(char itemSymbol, int currentFloor, int currentRoom,
                          int& energy, int& time, int& score,
                          char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                          int& entityCount,
                          char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount,
                          bool objectives[NUM_OBJECTIVES])
{
    if (roomEntities == nullptr || inventory == nullptr || objectives == nullptr) {
        return false;
    }

    if (currentFloor < 1 || currentFloor > NUM_FLOORS ||
        currentRoom < 1 || currentRoom > ROOMS_PER_FLOOR) {
        return false;
    }

    if (entityCount < 0 || entityCount > MAX_ENTITIES_PER_ROOM) {
        return false;
    }

    int index = -1;

    for (int i = 0; i < entityCount; i++) {
        if (roomEntities[currentFloor - 1][currentRoom - 1][i] == itemSymbol) {
            index = i;
            break;
        }
    }

    if (index == -1) {
        cout << "There is no item '" << itemSymbol << "' in this room." << endl;
        return false;
    }

    if (itemSymbol == ENT_CONTROL_PANEL ||
        itemSymbol == ENT_CABINET_TRAIN_KEY ||
        itemSymbol == ENT_PASSENGER ||
        itemSymbol == ENT_CAT) {
        cout << "The " << getEntityName(itemSymbol)
             << " cannot be picked up." << endl;
        return false;
    }

    if (itemSymbol == ENT_CLUE_4 ||
        itemSymbol == ENT_CLUE_2 ||
        itemSymbol == ENT_CLUE_7) {
        cout << "Clue digits are found by using the inspect command." << endl;
        return false;
    }

    bool isBonus = (itemSymbol == ENT_ENERGY_PACK ||
                    itemSymbol == ENT_EMERGENCY_TOOLKIT ||
                    itemSymbol == ENT_OBSERVATION_TOKEN);

    if (!isBonus && inventoryCount >= MAX_INVENTORY_CAPACITY) {
        cout << "Your inventory is full." << endl;
        return false;
    }

    applyResourceDelta(energy, time, COST_ITEM_PICKUP_ENERGY,
                       COST_ITEM_PICKUP_TIME);

    for (int i = index; i < entityCount - 1; i++) {
        roomEntities[currentFloor - 1][currentRoom - 1][i] =
            roomEntities[currentFloor - 1][currentRoom - 1][i + 1];
    }

    entityCount--;

    roomEntities[currentFloor - 1][currentRoom - 1][entityCount] = ENT_NONE;

    if (itemSymbol == ENT_ENERGY_PACK) {
        applyResourceDelta(energy, time, BONUS_ENERGY_PACK, 0);
        cout << "Energy Pack used: +" << BONUS_ENERGY_PACK << " Energy." << endl;
    }
    else if (itemSymbol == ENT_EMERGENCY_TOOLKIT) {
        applyResourceDelta(energy, time, BONUS_EMERGENCY_TOOLKIT, 0);
        cout << "Emergency Toolkit used: +" << BONUS_EMERGENCY_TOOLKIT
             << " Energy." << endl;
    }
    else if (itemSymbol == ENT_OBSERVATION_TOKEN) {
        applyResourceDelta(energy, time, 0, BONUS_OBSERVATION_TOKEN);
        cout << "Observation Token used: +" << BONUS_OBSERVATION_TOKEN
             << " Time." << endl;
    }
    else {
        addItem(inventory, inventoryCount, itemSymbol);

        cout << getEntityName(itemSymbol) << " added to inventory." << endl;

        if (itemSymbol == ENT_MASTER_KEY && !objectives[OBJ_MASTER_KEY]) {
            objectives[OBJ_MASTER_KEY] = true;
            applyScoreDelta(score, SCORE_KEY_COLLECT);
        }

        if (itemSymbol == ENT_LIFT_PASS && !objectives[OBJ_LIFT_PASS]) {
            objectives[OBJ_LIFT_PASS] = true;
            applyScoreDelta(score, SCORE_LIFT_PASS);
        }

        if (itemSymbol == ENT_FUSE) {
            objectives[OBJ_FUSE_COLLECTED] = true;
        }

        if (itemSymbol == ENT_CAT_CARRIER) {
            objectives[OBJ_CAT_CARRIER] = true;
        }
    }

    return true;
}


bool handleUseCommand(char itemSymbol, int currentFloor, int currentRoom,
                      int& energy, int& time, int& score,
                      char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount,
                      bool objectives[NUM_OBJECTIVES])
{
    if (inventory == nullptr || objectives == nullptr) {
        return false;
    }

    // Medical Kit: rescue the passenger in F4-R1
    if (itemSymbol == ENT_MEDICAL_KIT) {
        if (!hasItem(inventory, inventoryCount, ENT_MEDICAL_KIT)) {
            cout << "You do not have the Medical Kit." << endl;
            return false;
        }

        if (currentFloor != 4 || currentRoom != 1) {
            cout << "The Medical Kit must be used on the passenger in F4-R1."
                 << endl;
            return false;
        }

        if (objectives[OBJ_PASSENGER_RESCUED]) {
            cout << "The passenger is already rescued." << endl;
            return false;
        }

        removeItem(inventory, inventoryCount, ENT_MEDICAL_KIT);

        applyResourceDelta(energy, time, COST_ITEM_USE_ENERGY, COST_ITEM_USE_TIME);

        objectives[OBJ_PASSENGER_RESCUED] = true;
        applyScoreDelta(score, SCORE_RESCUE_PASSENGER);

        cout << "You treated the injured passenger. Passenger rescued!" << endl;

        return true;
    }

    if (itemSymbol == ENT_CAT_CARRIER) {
        if (!hasItem(inventory, inventoryCount, ENT_CAT_CARRIER)) {
            cout << "You do not have the Cat Carrier." << endl;
            return false;
        }

        if (currentFloor != 3 || currentRoom != 3) {
            cout << "The Cat Carrier must be used on the cat in F3-R3." << endl;
            return false;
        }

        if (objectives[OBJ_CAT_SECURED]) {
            cout << "The cat is already secured." << endl;
            return false;
        }

        removeItem(inventory, inventoryCount, ENT_CAT_CARRIER);

        applyResourceDelta(energy, time, COST_ITEM_USE_ENERGY, COST_ITEM_USE_TIME);

        objectives[OBJ_CAT_SECURED] = true;
        applyScoreDelta(score, SCORE_SECURE_CAT);

        cout << "The cat is safely inside the carrier. Cat secured!" << endl;

        return true;
    }

    if (itemSymbol == ENT_FUSE) {
        if (currentFloor != 3 || currentRoom != 4) {
            cout << "The Fuse must be installed at the Control Panel in F3-R4."
                 << endl;
            return false;
        }

        if (objectives[OBJ_FUSE_INSTALLED]) {
            cout << "The Fuse is already installed." << endl;
            return false;
        }

        if (!installFuseControlPanel(inventory, inventoryCount, objectives, score)) {
            cout << "You do not have the Fuse." << endl;
            return false;
        }

        applyResourceDelta(energy, time, COST_ITEM_USE_ENERGY, COST_ITEM_USE_TIME);

        cout << "Fuse installed. Lift 2 now has power!" << endl;

        return true;
    }

    if (itemSymbol == ENT_CABINET_TRAIN_KEY) {
        if (!objectives[OBJ_TRAIN_KEY]) {
            cout << "You do not have the Train Key. Unlock the cabinet first."
                 << endl;
            return false;
        }

        if (currentFloor != 5 || currentRoom != 2) {
            cout << "The Train Key must be used at the Train Boarding Platform (F5-R2)."
                 << endl;
            return false;
        }

        if (!objectives[OBJ_PASSENGER_RESCUED] ||
            !objectives[OBJ_CAT_SECURED]) {
            cout << "You cannot leave yet. Rescue the passenger and secure the cat first."
                 << endl;
            return false;
        }

        if (objectives[OBJ_TRAIN_PREPARED]) {
            cout << "The train is already prepared." << endl;
            return false;
        }

        applyResourceDelta(energy, time, COST_ITEM_USE_ENERGY, COST_ITEM_USE_TIME);

        objectives[OBJ_TRAIN_PREPARED] = true;
        applyScoreDelta(score, SCORE_PREPARE_TRAIN);

        objectives[OBJ_MISSION_WON] = true;
        applyScoreDelta(score, SCORE_MISSION_VICTORY);

        cout << "The train is prepared and everyone is on board. Mission complete!"
             << endl;

        return true;
    }

    if (itemSymbol == ENT_MASTER_KEY) {
        cout << "The Master Key is used automatically when you move through the locked door."
             << endl;
        return false;
    }

    if (itemSymbol == ENT_LIFT_PASS || itemSymbol == ENT_EMERGENCY_CARD) {
        cout << "This card is used automatically when you ride Lift 2." << endl;
        return false;
    }

    cout << "You cannot use '" << itemSymbol << "' here." << endl;

    return false;
}


bool handleUnlockCabinetCommand(const char* code, int currentFloor, int currentRoom,
                                bool objectives[NUM_OBJECTIVES], int& score,
                                char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                                int& entityCount)
{
    if (code == nullptr || objectives == nullptr || roomEntities == nullptr) {
        return false;
    }

    if (currentFloor != 5 || currentRoom != 1) {
        cout << "The cabinet is in the Security Room (F5-R1)." << endl;
        return false;
    }

    if (objectives[OBJ_CABINET_UNLOCKED]) {
        cout << "The cabinet is already unlocked." << endl;
        return false;
    }

    if (!objectives[OBJ_CLUE_4] ||
        !objectives[OBJ_CLUE_2] ||
        !objectives[OBJ_CLUE_7]) {
        cout << "You have not found all three clue digits yet." << endl;
        return false;
    }

    if (!verifyCabinetCode(code, objectives)) {
        cout << "Wrong code. The cabinet stays locked." << endl;
        return false;
    }

    objectives[OBJ_CABINET_UNLOCKED] = true;
    applyScoreDelta(score, SCORE_CABINET_UNLOCK);

    objectives[OBJ_TRAIN_KEY] = true;
    applyScoreDelta(score, SCORE_TRAIN_KEY);

    // the cabinet is opened, so remove it from the room
    if (entityCount >= 0 && entityCount <= MAX_ENTITIES_PER_ROOM) {
        for (int i = 0; i < entityCount; i++) {
            if (roomEntities[currentFloor - 1][currentRoom - 1][i] ==
                ENT_CABINET_TRAIN_KEY) {

                for (int j = i; j < entityCount - 1; j++) {
                    roomEntities[currentFloor - 1][currentRoom - 1][j] =
                        roomEntities[currentFloor - 1][currentRoom - 1][j + 1];
                }

                entityCount--;

                roomEntities[currentFloor - 1][currentRoom - 1][entityCount] =
                    ENT_NONE;

                break;
            }
        }
    }

    cout << "Code accepted! The cabinet opens and you take the Train Key."
         << endl;

    return true;
}


bool checkEndConditions(int energy, int time,
                        const bool objectives[NUM_OBJECTIVES])
{
    if (energy <= 0 || time <= 0) {
        return true;
    }

    if (objectives != nullptr && objectives[OBJ_MISSION_WON]) {
        return true;
    }

    return false;
}


void runSimulation(int& playerFloor, int& playerRoom,
                   int& energy, int& time, int& score,
                   char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount,
                   bool objectives[NUM_OBJECTIVES], int& emergencyTripsLeft,
                   char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1],
                   char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                   int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR])
{
    const char* saveFile = "./out/savegame.txt";
    const char* summaryFile = "./out/game_summary.txt";
if(playerFloor==0){
bool startChosen=false;
while(!startChosen){
cout<<"Choose your start room (type: floor room, for example 1 1): ";
char startLine[MAX_LINE_LEN];
if(!cin.getline(startLine,MAX_LINE_LEN)){
if(cin.eof()){
return;
}
cin.clear();
skipRestOfLine();
cout<<"Input is too long. Try again."<<endl;
continue;
}
int startFloor=0;
int startRoom=0;
char startWords[3][MAX_NAME_LEN];
int startCount=splitWords(startLine,startWords,3);
if(startCount!=2||!parseNumber(startWords[0],startFloor)||!parseNumber(startWords[1],startRoom)){
cout<<"Please type two numbers, for example 1 1"<<endl;
continue;
}
if(!validateStartingRoom(startFloor,startRoom,horizontalConn)){
cout<<"That start room is not valid."<<endl;
continue;
}
 playerFloor=startFloor;
 playerRoom=startRoom;
 startChosen=true;
 }
 }else if(!validateStartingRoom(playerFloor,playerRoom,horizontalConn)){
 cout<<"Error: the starting room F"<<playerFloor<<"-R"<<playerRoom<<" is not valid."<<endl;
 return;
 }
 cout<<"You start in F"<<playerFloor<<"-R"<<playerRoom<<"."<<endl;
 cout<<"Type 'help' to see all commands."<<endl;
initActionLog();
    bool quit = false;
    char line[MAX_LINE_LEN];

    while (!checkEndConditions(energy, time, objectives)) {

        renderDashboard(playerFloor, playerRoom, energy, time, score,
                        inventory, inventoryCount, emergencyTripsLeft);

        cout << "> ";

        if (!cin.getline(line, MAX_LINE_LEN)) {
            if (cin.eof()) {
                quit = true;
                break;
            }

            cin.clear();
            skipRestOfLine();

            cout << "Input is too long. Try again." << endl;
            continue;
        }

        trimWhitespace(line);

        if (line[0] == '\0') {
            continue;
        }

        // split the line into at most 4 words: command, arg1, arg2, extra
        char words[4][MAX_NAME_LEN] = {"", "", "", ""};
        int parts = splitWords(line, words, 4);
        char* cmd = words[0];
        char* arg1 = words[1];
        char* arg2 = words[2];

        // make the command lowercase so MOVE and move both work
        for (int i = 0; cmd[i] != '\0'; i++) {
            cmd[i] = toLowerChar(cmd[i]);
        }

        int f = playerFloor - 1;
        int r = playerRoom - 1;

        bool lift2Operational = objectives[OBJ_LIFT2_ACTIVE];

        if (stringEquals(cmd, "move")) {
            int targetFloor = 0;
            int targetRoom = 0;
            // floor and room must each be exactly one digit
            if (parts != 3 || stringLength(arg1) != 1 || stringLength(arg2) != 1 ||
                !isDigitChar(arg1[0]) || !isDigitChar(arg2[0])) {

                cout << "Usage: move <floor> <room>   e.g. move 1 2" << endl;
                continue;
            }
            targetFloor = arg1[0] - '0';
            targetRoom = arg2[0] - '0';

            handleMoveCommand(targetFloor, targetRoom,
                              playerFloor, playerRoom, energy, time,
                              horizontalConn, inventory, inventoryCount,
                              emergencyTripsLeft, lift2Operational);
        }

        else if (stringEquals(cmd, "inspect")) {
            if (parts != 1) {
                cout << "Usage: inspect" << endl;
                continue;
            }

            handleInspectCommand(playerFloor, playerRoom, energy, time,
                                 roomEntities, entityCounts[f][r],
                                 objectives, score);
        }

        else if (stringEquals(cmd, "collect")) {
            if (parts != 2 || stringLength(arg1) != 1) {
                cout << "Usage: collect <symbol>   e.g. collect <" << endl;
                continue;
            }

            if (handleCollectCommand(arg1[0], playerFloor, playerRoom,
                                     energy, time, score,
                                     roomEntities, entityCounts[f][r],
                                     inventory, inventoryCount, objectives)) {

                if (arg1[0] == ENT_EMERGENCY_CARD) {
                    emergencyTripsLeft = 3;
                    cout << "You now have 3 emergency trips on Lift 2." << endl;
                }
            }
        }

        else if (stringEquals(cmd, "use")) {
            if (parts != 2 || stringLength(arg1) != 1) {
                cout << "Usage: use <symbol>   e.g. use %" << endl;
                continue;
            }

            handleUseCommand(arg1[0], playerFloor, playerRoom,
                             energy, time, score,
                             inventory, inventoryCount, objectives);
        }

        else if (stringEquals(cmd, "unlock")) {
            if (parts != 2) {
                cout << "Usage: unlock <code>   e.g. unlock 123" << endl;
                continue;
            }

            if (handleUnlockCabinetCommand(arg1, playerFloor, playerRoom,
                                           objectives, score,
                                           roomEntities, entityCounts[f][r])) {

                applyResourceDelta(energy, time, COST_ITEM_USE_ENERGY,
                                   COST_ITEM_USE_TIME);
            addItem(inventory,inventoryCount,ENT_CABINET_TRAIN_KEY);
            }
        }

        else if (stringEquals(cmd, "map")) {
            renderAsciiBuilding(playerFloor, playerRoom,horizontalConn);
        }

        else if (stringEquals(cmd, "objectives")) {
            renderObjectivesChecklist(objectives);
        }

        else if (stringEquals(cmd, "save")) {
            if (saveGameStateToFile(saveFile, playerFloor, playerRoom,
                                    energy, time, score, inventory, inventoryCount,
                                    objectives, emergencyTripsLeft,
                                    roomEntities, entityCounts)) {

                cout << "Game saved to " << saveFile << endl;
            }
            else {
                cout << "Error: could not save the game." << endl;
            }
        }

        else if (stringEquals(cmd, "load")) {
            if (loadGameStateFromFile(saveFile, playerFloor, playerRoom,
                                      energy, time, score, inventory, inventoryCount,
                                      objectives, emergencyTripsLeft,
                                      roomEntities, entityCounts)) {

                cout << "Game loaded from " << saveFile << endl;
            }
            else {
                cout << "Error: could not load the saved game." << endl;
            }
        }

        else if (stringEquals(cmd, "help")) {
            printHeader("COMMANDS");

            cout << "move <floor> <room>  - go to a connected room (e.g. move 1 2)" << endl;
            cout << "inspect              - search the room for clues" << endl;
            cout << "collect <symbol>     - pick up an item (e.g. collect <)" << endl;
            cout << "use <symbol>         - use an item (e.g. use %)" << endl;
            cout << "unlock <code>        - enter the cabinet code" << endl;
            cout << "map                  - show the building map" << endl;
            cout << "objectives           - show the objectives checklist" << endl;
            cout << "save / load          - save or resume the game" << endl;
            cout << "quit                 - end the game" << endl;
        }

        else if (stringEquals(cmd, "quit")) {
            quit = true;
            break;
        }

        else {
            cout << "Unknown command '" << cmd
                 << "'. Type 'help' to see all commands." << endl;
        }
        logAction(line,energy,time,score);
    }

    bool victory = objectives[OBJ_MISSION_WON];

    if (!victory && (energy <= 0 || time <= 0)) {
        objectives[OBJ_MISSION_FAILED] = true;
    }

    printHeader("GAME OVER");

    if (victory) {
        cout << "VICTORY! You escaped on the last train." << endl;
    }
    else if (objectives[OBJ_MISSION_FAILED]) {
        if (energy <= 0) {
            cout << "DEFEAT. You ran out of Energy." << endl;
        }
        else {
            cout << "DEFEAT. You ran out of Time." << endl;
        }
    }
    else if (quit) {
        cout << "You left the game before finishing the mission." << endl;
    }

    cout << "Final Score: " << score << endl;
    cout << "Energy: " << energy << "  Time: " << time << endl;

    renderObjectivesChecklist(objectives);

    writeGameSummaryReport(summaryFile, score, energy, time,
                           objectives, victory);
                           
    cout << "Summary written to " << summaryFile << endl;
    freeActionLog();
}