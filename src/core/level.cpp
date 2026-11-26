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
    const char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1])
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

    // Check every horizontal connection symbol.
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

