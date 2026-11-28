#include "simulator.h"
#include "physics.h"
#include "switches.h"
#include "logger.h"
#include "viewer_iface.h"
#include "level.h"
#include "util.h"
#include <iostream>
#include <iomanip>
using namespace std;

bool checkEndConditions(int energy, int time, const bool objectives[NUM_OBJECTIVES])
{
    if (energy <= 0 || time <= 0 || objectives[OBJ_MISSION_WON] == true)
    {
        return true;
    }
    else
        return false;
}

bool handleMoveCommand(int targetFloor, int targetRoom,
                       int &currentFloor, int &currentRoom,
                       int &energy, int &time,
                       const char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1],
                       const char inventory[MAX_INVENTORY_CAPACITY], int inventoryCount,
                       int &emergencyTripsLeft, bool lift2Operational)
{
    char connection = CONN_NONE;
    bool connected = isDirectlyConnected(currentFloor, currentRoom, targetFloor, targetRoom,
                                         horizontalConn, connection);
    if (connected == false)
    {
        cout << "There is no direct connection between the rooms" << endl;
        return false;
    }
    bool traverseable = canTraverse(targetFloor, targetRoom, connection,
                                    inventory, inventoryCount,
                                    emergencyTripsLeft, lift2Operational);
    if (traverseable == false)
    {
        if (connection == CONN_SOLID_WALL)
        {
            cout << "There is a solid wall " << endl;
        }
        else if (connection == CONN_LOCKED_DOOR)
        {
            cout << "This door is locked" << endl;
        }
        else if (connection == CONN_LIFT2)
        {
            cout << "This lift is not available" << endl;
        }
        else
        {
            cout << "This way is not tras=versable" << endl;
        }
        return false;
    }
    int costEnergy = COST_MOVE_ORDINARY_ENERGY;
    int costTime = COST_MOVE_ORDINARY_TIME;

    if (connection == CONN_WINDOW)
    {
        costEnergy = COST_MOVE_WINDOW_ENERGY;
        costTime = COST_MOVE_WINDOW_TIME;
    }
    else if (connection == CONN_LIFT1 || connection == CONN_LIFT2)
    {
        costEnergy = COST_MOVE_LIFT_ENERGY;
        costTime = COST_MOVE_LIFT_TIME;
    }
    applyResourceDelta(energy, time, costEnergy, costTime);
    bool usedEmergencyTrip = false;
    if (connection == CONN_LIFT2 && lift2Operational == false)
    {
        emergencyTripsLeft--;
        usedEmergencyTrip = true;
    }
    currentFloor = targetFloor;
    currentRoom = targetRoom;
    cout << "You moved to F" << currentFloor << "-R" << currentRoom << endl;
    ;
    if (usedEmergencyTrip)
    {
        cout << "emergency trips left: " << emergencyTripsLeft << endl;
    }
    return true;
}

bool handleInspectCommand(int currentFloor, int currentRoom,
                          int &energy, int &time,
                          const char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                          int entityCount,
                          bool objectives[NUM_OBJECTIVES], int &score)
{

    applyResourceDelta(energy, time, COST_INSPECT_ENERGY, COST_INSPECT_TIME);

    cout << "searching the room" << endl;
    renderRoomDetails(currentFloor, currentRoom, roomEntities, entityCount);

    for (int i = 0; i < entityCount; i++)
    {
        char e = roomEntities[currentFloor - 1][currentRoom - 1][i];
        if (e == ENT_CLUE_4 && objectives[OBJ_CLUE_4] == false)
        {
            objectives[OBJ_CLUE_4] = true;
            applyScoreDelta(score, SCORE_CLUE_FOUND);
            cout << "Clue found: first digit = 4." << endl;
        }
        else if (e == ENT_CLUE_2 && objectives[OBJ_CLUE_2] == false)
        {
            objectives[OBJ_CLUE_2] = true;
            applyScoreDelta(score, SCORE_CLUE_FOUND);
            cout << "Clue found: second digit = 2." << endl;
        }
        else if (e == ENT_CLUE_7 && objectives[OBJ_CLUE_7] == false)
        {
            objectives[OBJ_CLUE_7] = true;
            applyScoreDelta(score, SCORE_CLUE_FOUND);
            cout << "Clue found: third digit = 7." << endl;
        }
    }
    return true;
}
bool handleCollectCommand(char itemSymbol, int currentFloor, int currentRoom,
                          int &energy, int &time, int &score,
                          char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                          int &entityCount,
                          char inventory[MAX_INVENTORY_CAPACITY], int &inventoryCount,
                          bool objectives[NUM_OBJECTIVES])
{

    // Is the item in this room? (the room's items work like a small inventory)
    if (hasItem(roomEntities[currentFloor - 1][currentRoom - 1], entityCount, itemSymbol) == false)
    {
        cout << "There is no such item here." << endl;
        return false;
    }

    bool collected = false;

    // Each case fully handles one kind of item: refusals first, then the effect.
    // Nothing is charged or changed unless the case reaches its effect.
    switch (itemSymbol)
    {

    // ---- things that cannot be picked up ----
    case ENT_CLUE_4:
    case ENT_CLUE_2:
    case ENT_CLUE_7:
        cout << "Clue digits are found by inspecting the room." << endl;
        return false;

    case ENT_PASSENGER:
        cout << "The passenger needs the Medical Kit, not a pickup." << endl;
        return false;

    case ENT_CAT:
        cout << "The cat needs the Cat Carrier, not a pickup." << endl;
        return false;

    case ENT_CONTROL_PANEL:
        cout << "The control panel is fixed in place." << endl;
        return false;

    // ---- consumables: effect applies at once, never stored ----
    case ENT_ENERGY_PACK:
        applyResourceDelta(energy, time, BONUS_ENERGY_PACK, 0);
        cout << "Energy Pack used: +" << BONUS_ENERGY_PACK << " Energy." << endl;
        collected = true;
        break;

    case ENT_EMERGENCY_TOOLKIT:
        applyResourceDelta(energy, time, BONUS_EMERGENCY_TOOLKIT, 0);
        cout << "Emergency Toolkit used: +" << BONUS_EMERGENCY_TOOLKIT << " Energy." << endl;
        collected = true;
        break;

    case ENT_OBSERVATION_TOKEN:
        applyResourceDelta(energy, time, 0, BONUS_OBSERVATION_TOKEN);
        cout << "Observation Token used: +" << BONUS_OBSERVATION_TOKEN << " Time." << endl;
        collected = true;
        break;

    // ---- inventory items ----
    case ENT_MASTER_KEY:
        if (inventoryCount >= MAX_INVENTORY_CAPACITY)
        {
            cout << "Your inventory is full." << endl;
            return false;
        }
        addItem(inventory, inventoryCount, itemSymbol);
        applyResourceDelta(energy, time, COST_ITEM_PICKUP_ENERGY, COST_ITEM_PICKUP_TIME);
        objectives[OBJ_MASTER_KEY] = true;
        applyScoreDelta(score, SCORE_KEY_COLLECT);
        cout << "You picked up the Master Key." << endl;
        collected = true;
        break;

    case ENT_FUSE:
        if (inventoryCount >= MAX_INVENTORY_CAPACITY)
        {
            cout << "Your inventory is full." << endl;
            return false;
        }
        addItem(inventory, inventoryCount, itemSymbol);
        applyResourceDelta(energy, time, COST_ITEM_PICKUP_ENERGY, COST_ITEM_PICKUP_TIME);
        objectives[OBJ_FUSE_COLLECTED] = true;
        cout << "You picked up the Fuse." << endl;
        collected = true;
        break;

    case ENT_LIFT_PASS:
        if (inventoryCount >= MAX_INVENTORY_CAPACITY)
        {
            cout << "Your inventory is full." << endl;
            return false;
        }
        addItem(inventory, inventoryCount, itemSymbol);
        applyResourceDelta(energy, time, COST_ITEM_PICKUP_ENERGY, COST_ITEM_PICKUP_TIME);
        objectives[OBJ_LIFT_PASS] = true;
        applyScoreDelta(score, SCORE_LIFT_PASS);
        if (objectives[OBJ_FUSE_INSTALLED])
        {
            objectives[OBJ_LIFT2_ACTIVE] = true;
        }
        cout << "You picked up the Lift Pass." << endl;
        collected = true;
        break;

    case ENT_MEDICAL_KIT:
        if (inventoryCount >= MAX_INVENTORY_CAPACITY)
        {
            cout << "Your inventory is full." << endl;
            return false;
        }
        addItem(inventory, inventoryCount, itemSymbol);
        applyResourceDelta(energy, time, COST_ITEM_PICKUP_ENERGY, COST_ITEM_PICKUP_TIME);
        cout << "You picked up the Medical Kit." << endl;
        collected = true;
        break;

    case ENT_EMERGENCY_CARD:
        if (inventoryCount >= MAX_INVENTORY_CAPACITY)
        {
            cout << "Your inventory is full." << endl;
            return false;
        }
        addItem(inventory, inventoryCount, itemSymbol);
        applyResourceDelta(energy, time, COST_ITEM_PICKUP_ENERGY, COST_ITEM_PICKUP_TIME);
        cout << "You picked up the Emergency Access Card." << endl;
        collected = true;
        break;

    case ENT_CAT_CARRIER:
        if (inventoryCount >= MAX_INVENTORY_CAPACITY)
        {
            cout << "Your inventory is full." << endl;
            return false;
        }
        addItem(inventory, inventoryCount, itemSymbol);
        applyResourceDelta(energy, time, COST_ITEM_PICKUP_ENERGY, COST_ITEM_PICKUP_TIME);
        objectives[OBJ_CAT_CARRIER] = true;
        cout << "You picked up the Cat Carrier." << endl;
        collected = true;
        break;

    case ENT_CABINET_TRAIN_KEY:
        if (objectives[OBJ_CABINET_UNLOCKED] == false)
        {
            cout << "The cabinet is locked. Unlock it with the code first." << endl;
            return false;
        }
        if (inventoryCount >= MAX_INVENTORY_CAPACITY)
        {
            cout << "Your inventory is full." << endl;
            return false;
        }
        addItem(inventory, inventoryCount, itemSymbol);
        applyResourceDelta(energy, time, COST_ITEM_PICKUP_ENERGY, COST_ITEM_PICKUP_TIME);
        objectives[OBJ_TRAIN_KEY] = true;
        applyScoreDelta(score, SCORE_TRAIN_KEY);
        cout << "You picked up the Train Key." << endl;
        collected = true;
        break;

    default:
        cout << "That item cannot be collected." << endl;
        return false;
    }

    // Only reached when something was collected: take it out of the room's list
    if (collected == false)
    {
        return false;
    }

    removeItem(roomEntities[currentFloor - 1][currentRoom - 1], entityCount, itemSymbol);

    return true;
}
bool handleUseCommand(char itemSymbol, int currentFloor, int currentRoom,
                      int &energy, int &time, int &score,
                      char inventory[MAX_INVENTORY_CAPACITY], int &inventoryCount,
                      bool objectives[NUM_OBJECTIVES])
{
    if (!hasItem(inventory, inventoryCount, itemSymbol))
    {
        cout << "This item is not in the inventory" << endl;
        return false;
    }
    if (itemSymbol == ENT_FUSE)
    {
        if (currentFloor == 3 && currentRoom == 4)
        {
            if (objectives[OBJ_FUSE_INSTALLED] == true)
            {
                cout << "You have already used fuse" << endl;
                return false;
            }
            else if (installFuseControlPanel(inventory, inventoryCount, objectives, score))
            {
                applyResourceDelta(energy, time, COST_ITEM_USE_ENERGY, COST_ITEM_USE_TIME);
                cout << "Your have installed the fuse" << endl;
                return true;
            }
            else
            {
                cout << "Fuse cannot be installed" << endl;
                return false;
            }
        }
        else
        {
            cout << "fuse can only be used in F3 R4 " << endl;
            return false;
        }
    }
    if (itemSymbol == ENT_MEDICAL_KIT)
    {
        if (currentFloor == 4 && currentRoom == 1)
        {
            if (objectives[OBJ_PASSENGER_RESCUED] == true)
            {
                cout << "Patient is already rescued" << endl;
                return false;
            }
            else
            {
                objectives[OBJ_PASSENGER_RESCUED] = true;
                applyScoreDelta(score, SCORE_RESCUE_PASSENGER);
                removeItem(inventory, inventoryCount, ENT_MEDICAL_KIT);
                cout << "Medical kit used. Passenger is rescued" << endl;
                applyResourceDelta(energy, time, COST_ITEM_USE_ENERGY, COST_ITEM_USE_TIME);
                return true;
            }
        }
        else
        {
            cout << "Medical kit can only be used in F4 R1" << endl;
            return false;
        }
    }
    if (itemSymbol == ENT_CAT_CARRIER)
    {
        if (currentFloor == 3 && currentRoom == 3)
        {
            if (objectives[OBJ_CAT_SECURED] == true)
            {
                cout << "Cat carrier is already used" << endl;
                return false;
            }
            else
            {
                objectives[OBJ_CAT_SECURED] = true;
                applyScoreDelta(score, SCORE_SECURE_CAT);
                removeItem(inventory, inventoryCount, ENT_CAT_CARRIER);
                cout << "Cat carrier is used.Cat is now secured " << endl;
                applyResourceDelta(energy, time, COST_ITEM_USE_ENERGY, COST_ITEM_USE_TIME);
                return true;
            }
        }
        else
        {
            cout << "Cat carrier is used only in F3 R3" << endl;
            return false;
        }
    }
    if (itemSymbol == ENT_CABINET_TRAIN_KEY)
    {
        if (currentFloor == 5 && currentRoom == 2)
        {
            if (!objectives[OBJ_PASSENGER_RESCUED])
            {
                cout << "passenge is not rescued" << endl;
                return false;
            }
            else if (!objectives[OBJ_CAT_SECURED])
            {
                cout << "cat is not secured" << endl;
                return false;
            }
            else
            {
                objectives[OBJ_TRAIN_PREPARED] = true;
                applyScoreDelta(score, SCORE_PREPARE_TRAIN);
                objectives[OBJ_MISSION_WON] = true;
                applyScoreDelta(score, SCORE_MISSION_VICTORY);
                cout << "have completed the misson" << endl;
                cout << "VICOTRY" << endl;
                applyResourceDelta(energy, time, COST_ITEM_USE_ENERGY, COST_ITEM_USE_TIME);
                ;
                return true;
            }
        }
        else
        {
            cout << "Train key can only be used in F5 R2" << endl;
            return false;
        }
    }
    cout << "This item can not be used here" << endl;
    return false;
}
bool handleUnlockCabinetCommand(const char *code, int currentFloor, int currentRoom,
                                bool objectives[NUM_OBJECTIVES], int &score,
                                char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                                int &entityCount)
{
    if (currentFloor == 5 && currentRoom == 1)
    {
        if (objectives[OBJ_CABINET_UNLOCKED])
        {
            cout << " already used" << endl;
            return false;
        }
        else
        {
            if (!hasItem(roomEntities[currentFloor - 1][currentRoom - 1], entityCount, ENT_CABINET_TRAIN_KEY))
            {
                cout << " Not in room" << endl;
                return false;
            }
            else
            {
                if (verifyCabinetCode(code, objectives))
                {
                    objectives[OBJ_CABINET_UNLOCKED] = true;
                    applyScoreDelta(score, SCORE_CABINET_UNLOCK);
                    return true;
                }
                else
                {
                    cout << "incorrect code " << endl;
                    return false;
                }
            }
        }
    }
    else
    {
        cout << "cabinet is in F5 R1" << endl;
        return false;
    }
}
void runSimulation(int& playerFloor, int& playerRoom,
                   int& energy, int& time, int& score,
                   char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount,
                   bool objectives[NUM_OBJECTIVES], int& emergencyTripsLeft,
                   char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1],
                   char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                   int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR]) {

    const char* saveFile = "out/savegame.txt";
    const char* summaryFile = "out/game_summary.txt";
    int cardTrips = 3;

    // Step 1: the player chooses the starting room
    bool startOk = false;
    while (startOk == false) {
        int startFloor = 0;
        int startRoom = 0;
        cout << "Choose your starting room (floor 1-5, room 1-4): ";
        cin >> startFloor >> startRoom;

        if (cin.fail()) {
            if (cin.eof()) {
                return;
            }
            cin.clear();
            cin.ignore(1000, '\n');
            cout << "Please enter two numbers." << endl;
        } else if (startFloor >= 1 && startFloor <= NUM_FLOORS &&
                   startRoom >= 1 && startRoom <= ROOMS_PER_FLOOR) {
            if (validateStartingRoom(startFloor, startRoom, horizontalConn) == true) {
                playerFloor = startFloor;
                playerRoom = startRoom;
                startOk = true;
            } else {
                cout << "You cannot start in that room." << endl;
            }
        } else {
            cout << "That room does not exist." << endl;
        }
    }

    cout << "Type help to see the list of commands." << endl;
    renderRoomDetails(playerFloor, playerRoom, roomEntities,
                      entityCounts[playerFloor - 1][playerRoom - 1]);

    bool lift2Operational = false;
    bool quit = false;
    bool gameOver = false;

    // Step 2: the main game loop
    while (gameOver == false) {

        // Lift 2 works normally only with the Fuse installed AND the Lift Pass
        lift2Operational = false;
        if (objectives[OBJ_FUSE_INSTALLED] == true && objectives[OBJ_LIFT_PASS] == true) {
            lift2Operational = true;
        }
        objectives[OBJ_LIFT2_ACTIVE] = lift2Operational;

        renderDashboard(playerFloor, playerRoom, energy, time, score,
                        inventory, inventoryCount, emergencyTripsLeft);

        char command[MAX_NAME_LEN];
        cout << "Enter command: ";
        cin >> setw(MAX_NAME_LEN) >> command;

        if (cin.fail()) {
            // input has ended, so stop the game
            quit = true;
            gameOver = true;

        } else if (stringEquals(command, "move") == true) {
            int targetFloor = 0;
            int targetRoom = 0;
            cin >> targetFloor >> targetRoom;
            if (cin.fail()) {
                cin.clear();
                cin.ignore(1000, '\n');
                cout << "Use it like this: move <floor> <room>" << endl;
            } else {
                bool moved = handleMoveCommand(targetFloor, targetRoom,
                                               playerFloor, playerRoom,
                                               energy, time,
                                               horizontalConn,
                                               inventory, inventoryCount,
                                               emergencyTripsLeft, lift2Operational);
                if (moved == true) {
                    renderRoomDetails(playerFloor, playerRoom, roomEntities,
                                      entityCounts[playerFloor - 1][playerRoom - 1]);
                }
            }

        } else if (stringEquals(command, "inspect") == true) {
            handleInspectCommand(playerFloor, playerRoom, energy, time,
                                 roomEntities,
                                 entityCounts[playerFloor - 1][playerRoom - 1],
                                 objectives, score);

        } else if (stringEquals(command, "collect") == true) {
            char itemSymbol = ' ';
            cin >> itemSymbol;
            if (cin.fail()) {
                cin.clear();
                cin.ignore(1000, '\n');
                cout << "Use it like this: collect <item symbol>" << endl;
            } else {
                bool collected = handleCollectCommand(itemSymbol, playerFloor, playerRoom,
                                                      energy, time, score,
                                                      roomEntities,
                                                      entityCounts[playerFloor - 1][playerRoom - 1],
                                                      inventory, inventoryCount,
                                                      objectives);
                // the Emergency Access Card gives the emergency trips
                if (collected == true && itemSymbol == ENT_EMERGENCY_CARD) {
                    emergencyTripsLeft = cardTrips;
                    cout << "You can now make " << cardTrips << " emergency trips on Lift 2." << endl;
                }
            }

        } else if (stringEquals(command, "use") == true) {
            char itemSymbol = ' ';
            cin >> itemSymbol;
            if (cin.fail()) {
                cin.clear();
                cin.ignore(1000, '\n');
                cout << "Use it like this: use <item symbol>" << endl;
            } else {
                handleUseCommand(itemSymbol, playerFloor, playerRoom,
                                 energy, time, score,
                                 inventory, inventoryCount, objectives);
            }

        } else if (stringEquals(command, "unlock") == true) {
            char code[MAX_NAME_LEN];
            cin >> setw(MAX_NAME_LEN) >> code;
            if (cin.fail()) {
                cin.clear();
                cin.ignore(1000, '\n');
                cout << "Use it like this: unlock <code>" << endl;
            } else {
                bool unlocked = handleUnlockCabinetCommand(code, playerFloor, playerRoom,
                                                           objectives, score,
                                                           roomEntities,
                                                           entityCounts[playerFloor - 1][playerRoom - 1]);
                // this handler has no energy or time, so the cost is charged here
                if (unlocked == true) {
                    applyResourceDelta(energy, time, COST_ITEM_USE_ENERGY, COST_ITEM_USE_TIME);
                }
            }

        } else if (stringEquals(command, "map") == true) {
            renderAsciiBuilding(playerFloor, playerRoom);

        } else if (stringEquals(command, "objectives") == true) {
            renderObjectivesChecklist(objectives);

        } else if (stringEquals(command, "save") == true) {
            bool saved = saveGameStateToFile(saveFile, playerFloor, playerRoom,
                                             energy, time, score,
                                             inventory, inventoryCount,
                                             objectives, emergencyTripsLeft,
                                             roomEntities, entityCounts);
            if (saved == true) {
                cout << "Game saved." << endl;
            } else {
                cout << "The game could not be saved." << endl;
            }

        } else if (stringEquals(command, "load") == true) {
            bool loaded = loadGameStateFromFile(saveFile, playerFloor, playerRoom,
                                                energy, time, score,
                                                inventory, inventoryCount,
                                                objectives, emergencyTripsLeft,
                                                roomEntities, entityCounts);
            if (loaded == true) {
                cout << "Game loaded." << endl;
                renderRoomDetails(playerFloor, playerRoom, roomEntities,
                                  entityCounts[playerFloor - 1][playerRoom - 1]);
            } else {
                cout << "No saved game could be loaded." << endl;
            }

        } else if (stringEquals(command, "help") == true) {
            cout << "move <floor> <room>  - go to a connected room" << endl;
            cout << "inspect              - search the room for clues" << endl;
            cout << "collect <symbol>     - pick up an item" << endl;
            cout << "use <symbol>         - use an item you carry" << endl;
            cout << "unlock <code>        - enter the cabinet code" << endl;
            cout << "map                  - show the building" << endl;
            cout << "objectives           - show your objectives" << endl;
            cout << "save / load          - save or load the game" << endl;
            cout << "quit                 - end the game" << endl;

        } else if (stringEquals(command, "quit") == true) {
            quit = true;
            gameOver = true;

        } else {
            cout << "Unknown command. Type help to see the list of commands." << endl;
        }

        // Step 3: after every command, check if the game has ended
        if (checkEndConditions(energy, time, objectives) == true) {
            gameOver = true;
        }
    }

    // Step 4: the result
    bool victory = false;
    if (objectives[OBJ_MISSION_WON] == true) {
        victory = true;
    } else {
        objectives[OBJ_MISSION_FAILED] = true;
    }

    cout << "===========================================" << endl;
    if (victory == true) {
        cout << " MISSION COMPLETE - YOU CAUGHT THE LAST TRAIN" << endl;
    } else if (quit == true) {
        cout << " MISSION ABANDONED" << endl;
    } else {
        cout << " MISSION FAILED - YOU RAN OUT OF ENERGY OR TIME" << endl;
    }
    cout << " Final score: " << score << endl;
    cout << "===========================================" << endl;

    writeGameSummaryReport(summaryFile, score, energy, time, objectives, victory);
}