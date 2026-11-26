#include "level.h"
#include "util.h"


#include "level.h"
#include <iostream>
#include <fstream>
#include <cstring>

using namespace std;

bool isValidConnection(char connection)
{
    switch (connection)
    {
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

bool isValidEntity(char symbol)
{
    switch (symbol)
    {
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

bool loadBuildingMap(
    const char* filename,
    char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1],
    char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
    int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR])
{
    if (filename == nullptr ||
        horizontalConn == nullptr ||
        roomEntities == nullptr ||
        entityCounts == nullptr)
    {
        return false;
    }

    ifstream file(filename);

    if (!file.is_open())
    {
        return false;
    }

    char tempConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1];

    char tempEntities[NUM_FLOORS][ROOMS_PER_FLOOR]
                     [MAX_ENTITIES_PER_ROOM];

    int tempCounts[NUM_FLOORS][ROOMS_PER_FLOOR];

    for (int f = 0; f < NUM_FLOORS; f++)
    {
        for (int r = 0; r < ROOMS_PER_FLOOR - 1; r++)
        {
            tempConn[f][r] = CONN_NONE;
        }

        for (int r = 0; r < ROOMS_PER_FLOOR; r++)
        {
            tempCounts[f][r] = 0;

            for (int e = 0; e < MAX_ENTITIES_PER_ROOM; e++)
            {
                tempEntities[f][r][e] = ENT_NONE;
            }
        }
    }

    for (int f = 0; f < NUM_FLOORS; f++)
    {
        char connectionRow[ROOMS_PER_FLOOR];

        file.width(ROOMS_PER_FLOOR);

        if (!(file >> connectionRow))
        {
            return false;
        }

        if (strlen(connectionRow) != ROOMS_PER_FLOOR - 1)
        {
            return false;
        }

        for (int r = 0; r < ROOMS_PER_FLOOR - 1; r++)
        {
            char connection = connectionRow[r];

            if (connection == '-')
            {
                connection = CONN_NONE;
            }

            if (!isValidConnection(connection))
            {
                return false;
            }

            tempConn[f][r] = connection;
        }
    }

    for (int f = 0; f < NUM_FLOORS; f++)
    {
        for (int r = 0; r < ROOMS_PER_FLOOR; r++)
        {
            int count;

            if (!(file >> count))
            {
                return false;
            }


            if (count < 0 || count > MAX_ENTITIES_PER_ROOM)
            {
                return false;
            }

            tempCounts[f][r] = count;

            for (int e = 0; e < count; e++)
            {
                char symbol;

                if (!(file >> symbol))
                {
                    return false;
                }

                if (!isValidEntity(symbol) || symbol == ENT_NONE)
                {
                    return false;
                }

                tempEntities[f][r][e] = symbol;
            }
        }
    }

    file >> ws;

    if (!file.eof())
    {
        return false;
    }

    for (int f = 0; f < NUM_FLOORS; f++)
    {
        for (int r = 0; r < ROOMS_PER_FLOOR - 1; r++)
        {
            horizontalConn[f][r] = tempConn[f][r];
        }
    }

    for (int f = 0; f < NUM_FLOORS; f++)
    {
        for (int r = 0; r < ROOMS_PER_FLOOR; r++)
        {
            entityCounts[f][r] = tempCounts[f][r];

            for (int e = 0; e < MAX_ENTITIES_PER_ROOM; e++)
            {
                roomEntities[f][r][e] = tempEntities[f][r][e];
            }
        }
    }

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
    if (filename == nullptr ||
        inventory == nullptr ||
        objectives == nullptr)
    {
        return false;
    }

    ifstream file(filename);

    if (!file.is_open())
    {
        return false;
    }

    int tempFloor;
    int tempRoom;
    int tempEnergy;
    int tempTime;
    int tempScore;
    int tempInventoryCount;
    int tempEmergencyTrips;

    char tempInventory[MAX_INVENTORY_CAPACITY];

    bool tempObjectives[NUM_OBJECTIVES];

    if (!(file >> tempFloor >> tempRoom
              >> tempEnergy >> tempTime >> tempScore))
    {
        return false;
    }

    if (tempFloor < 1 || tempFloor > NUM_FLOORS ||
        tempRoom < 1 || tempRoom > ROOMS_PER_FLOOR)
    {
        return false;
    }

    if (tempEnergy < 0 || tempEnergy > MAX_ENERGY ||
        tempTime < 0 || tempTime > MAX_TIME ||
        tempScore < 0)
    {
        return false;
    }

    if (!(file >> tempInventoryCount))
    {
        return false;
    }

    if (tempInventoryCount < 0 ||
        tempInventoryCount > MAX_INVENTORY_CAPACITY)
    {
        return false;
    }

    for (int i = 0; i < tempInventoryCount; i++)
    {
        if (!(file >> tempInventory[i]))
        {
            return false;
        }

        if (!isValidEntity(tempInventory[i]) ||
            tempInventory[i] == ENT_NONE)
        {
            return false;
        }
    }

    for (int i = 0; i < NUM_OBJECTIVES; i++)
    {
        int objectiveValue;

        if (!(file >> objectiveValue))
        {
            return false;
        }

        if (objectiveValue != 0 && objectiveValue != 1)
        {
            return false;
        }

        tempObjectives[i] = (objectiveValue == 1);
    }

    if (!(file >> tempEmergencyTrips))
    {
        return false;
    }

    if (tempEmergencyTrips < 0)
    {
        return false;
    }

    file >> ws;

    if (!file.eof())
    {
        return false;
    }

    playerFloor = tempFloor;
    playerRoom = tempRoom;
    energy = tempEnergy;
    time = tempTime;
    score = tempScore;

    inventoryCount = tempInventoryCount;
    emergencyTripsLeft = tempEmergencyTrips;

    for (int i = 0; i < MAX_INVENTORY_CAPACITY; i++)
    {
        if (i < tempInventoryCount)
        {
            inventory[i] = tempInventory[i];
        }
        else
        {
            inventory[i] = ENT_NONE;
        }
    }

    for (int i = 0; i < NUM_OBJECTIVES; i++)
    {
        objectives[i] = tempObjectives[i];
    }

    return true;
}

bool validateStartingRoom(
    int startFloor,
    int startRoom,
    const char horizontalConn[NUM_FLOORS]
                             [ROOMS_PER_FLOOR - 1])
{
    if (horizontalConn == nullptr)
    {
        return false;
    }

    if (startFloor < 1 || startFloor > NUM_FLOORS)
    {
        return false;
    }

    if (startRoom < 1 || startRoom > ROOMS_PER_FLOOR)
    {
        return false;
    }

    for (int f = 0; f < NUM_FLOORS; f++)
    {
        for (int r = 0; r < ROOMS_PER_FLOOR - 1; r++)
        {
            if (!isValidConnection(horizontalConn[f][r]))
            {
                return false;
            }
        }
    }

    return true;
}

const char* getEntityName(char entitySymbol)
{
    switch (entitySymbol)
    {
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
