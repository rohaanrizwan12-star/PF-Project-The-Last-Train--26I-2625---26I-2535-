#include "simulator.h"
#include "physics.h"
#include "switches.h"
#include "logger.h"
#include "viewer_iface.h"
#include "util.h"
#include "config.h"
#include "state.h"

#include <iostream>
#include <string>
#include <sstream>

using namespace std;

// Modular simulation loop using primitive variables
const char stairsconection= 'S';
const char lift1conection= '1';
const char lift2conection= '2';
const int emergencytriplimit=3;

const char savepath[]="out/savegame.txt";
const char summary[]= "out/game_summary.txt";


//checking for valid room
bool validroom(int floor, int room)
{
    if (floor<1 || floor>NUM_FLOORS || room<1 || room>ROOMS_PER_FLOOR)
    {
        return false;
    }
    return true;
}

//checking for entities count

bool validentitycount(int count)
{
    if (count<0 || count>MAX_ENTITIES_PER_ROOM)
    {
        return false;
    }
    return true;
}

// finding the entity
int findentity(const char entities[],int count, char entitysymbol)
{
    for(int i=0;i<count;i++)
    {
        if(entities[i]==entitysymbol)
        {
            return i;
        }
    }
    return -1;
}


bool handleMoveCommand(int targetFloor, int targetRoom,
                       int& currentFloor, int& currentRoom,
                       int& energy, int& time,
                       const char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1],
                       const char inventory[MAX_INVENTORY_CAPACITY], int inventoryCount,
                       int& emergencyTripsLeft, bool lift2Operational)
{
    if (targetFloor == currentFloor && targetRoom == currentRoom)
    {
        cout << "Error. Already in the specified room" << endl;
        return false;
    }

    if (!validroom(targetFloor, targetRoom))
    {
        cout << "Error. Invalid target room coordinates" << endl;
        return false;
    }

    char connType = ' ';

    if (!isDirectlyConnected(currentFloor, currentRoom, targetFloor, targetRoom, horizontalConn, connType))
    {
        cout << "Error. Target room is not directly connected" << endl;
        return false;
    }

    if (!canTraverse(targetFloor, targetRoom, connType, inventory, inventoryCount, emergencyTripsLeft, lift2Operational))
    {
        cout << "Error. Cannot traverse to the target room with current resources" << endl;
        return false;
    }

    int energyy=0;
    int timee=0;

    switch (connType)
    {
        case 'S':
        case 'L':
        case 'D':
            energyy= COST_MOVE_ORDINARY_ENERGY;
            timee= COST_MOVE_ORDINARY_TIME;
            break;
        case 'W':
            energyy= COST_MOVE_WINDOW_ENERGY;
            timee= COST_MOVE_WINDOW_TIME;
            break;
        case '1':
            energyy= COST_MOVE_LIFT_ENERGY;
            timee= COST_MOVE_LIFT_TIME;
            break;
        case '2':
            energyy= COST_MOVE_LIFT_ENERGY;
            timee= COST_MOVE_LIFT_TIME;
            break;

        default:
            cout << "Error. Invalid connection type" << endl;
            return false;
    }

    bool emergency;
    if (connType == '2' && !lift2Operational)
    {
        emergency = true;
    }
    else
    {
        emergency = false;
    }

    if (emergency && (emergencyTripsLeft <= 0 || !hasItem(inventory, inventoryCount, ENT_EMERGENCY_CARD)))
    {
        cout << "Error. Cannot use emergency lift without emergency card and no emergency trips left" << endl;
        return false;
    }

    currentFloor = targetFloor;
    currentRoom = targetRoom;
    applyResourceDelta(energy, time, energyy, timee);

    if (emergency)
    {
        emergencyTripsLeft--; //reducing the trip counts after one sucessfull trip.
    }
    return true;
}



bool handleInspectCommand(int currentFloor, int currentRoom,
                          int& energy, int& time,
                          const char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                          int entityCount,
                          bool objectives[NUM_OBJECTIVES], int& score)
{
if (!validroom(currentFloor, currentRoom) || !validentitycount(entityCount))
    {
        cout << "Error. Invalid current room coordinates or entity count" << endl;
        return false;
    }
 renderRoomDetails(currentFloor, currentRoom, roomEntities, entityCount);

const char* entities=roomEntities[currentFloor-1][currentRoom-1];
const char cluesymbol[]={ENT_CLUE_4, ENT_CLUE_2, ENT_CLUE_7};
const char objectivesymbol[]={OBJ_CLUE_4, OBJ_CLUE_2, OBJ_CLUE_7};

for (int i=0;i<3;i++)
{
    int objective=objectivesymbol[i];
    if (!objectives[objective])
    {
        int index=findentity(entities, entityCount, cluesymbol[i]);
        if (index!=-1)
        {
            objectives[objective]=true;
            applyScoreDelta(score, SCORE_CLUE_FOUND);
            cout << "Clue found: " << cluesymbol[i] << endl;
        }
    }
}
applyResourceDelta(energy, time, COST_INSPECT_ENERGY, COST_INSPECT_TIME);
return true;
}


bool handleCollectCommand(char itemSymbol, int currentFloor, int currentRoom,
                          int& energy, int& time, int& score,
                          char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                          int& entityCount,
                          char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount,
                          bool objectives[NUM_OBJECTIVES])
{
    if (!validroom(currentFloor, currentRoom) || !validentitycount(entityCount))
    {
        cout << "Error. Invalid current room coordinates or entity count" << endl;
        return false;
    }

    char *entities = roomEntities[currentFloor - 1][currentRoom - 1];
    int index = findentity(entities, entityCount, itemSymbol);

    if (index == -1)
    {
        cout << "Error. Item not found in the current room" << endl;
        return false;
    }

    bool storeinventory=true;
    int energypick=COST_ITEM_PICKUP_ENERGY;
    int timepick=COST_ITEM_PICKUP_TIME;
    int objective=-1;
    int points=0;

    switch (itemSymbol)
    {
        case ENT_ENERGY_PACK:
            storeinventory=false; 
            energypick= BONUS_ENERGY_PACK;
            timepick=0;
            break;

        case ENT_EMERGENCY_TOOLKIT:
            storeinventory=false;
            energypick=BONUS_EMERGENCY_TOOLKIT;
            timepick=0;
            break;

        case ENT_OBSERVATION_TOKEN:
            storeinventory=false;
            energypick=0;
            timepick=BONUS_OBSERVATION_TOKEN;
            break;

        case ENT_MASTER_KEY:
            objective= OBJ_MASTER_KEY;
            points= SCORE_KEY_COLLECT;
            break;

        case ENT_FUSE:
            objective= OBJ_FUSE_COLLECTED;
            break;

        case ENT_LIFT_PASS:
            objective= OBJ_LIFT_PASS;
            points= SCORE_LIFT_PASS;
            break;

        case ENT_CAT_CARRIER:
            objective= OBJ_CAT_CARRIER;
            break;
        
        case ENT_CABINET_TRAIN_KEY:
            if(!objectives[OBJ_CABINET_UNLOCKED])
                return false;
            
            objective= OBJ_TRAIN_KEY;
            points= SCORE_TRAIN_KEY;
            break;
        
        case ENT_MEDICAL_KIT:
        case ENT_EMERGENCY_CARD:
            break;

        default:
            return false;
    }

    if (objective !=-1 && objectives[objective])
        return false;

    if (storeinventory)
    {
        if (hasItem(inventory, inventoryCount, itemSymbol) || !addItem(inventory,inventoryCount,itemSymbol))
        {    return false;
        }
    }

    //fill the gap after iteam has been collected

    for(int i=index; i<entityCount-1; i++)
    {
        entities[i]=entities[i+1];
    }

    entityCount-=1;
    entities[entityCount]=ENT_NONE;

    applyResourceDelta(energy,time,energypick,timepick);

    if(objective !=-1)
        objectives[objective]=true;
    if(points>0)
        applyScoreDelta(score,points);

    objectives[OBJ_LIFT2_ACTIVE]=objectives[OBJ_FUSE_INSTALLED] && objectives[OBJ_LIFT_PASS];
    
    return true;
}

bool handleUseCommand(char itemSymbol, int currentFloor, int currentRoom,
                      int& energy, int& time, int& score,
                      char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount,
                      bool objectives[NUM_OBJECTIVES])
{
    if (!hasItem(inventory, inventoryCount, itemSymbol))
    {
        return false;
    }

    switch (itemSymbol)
    {
    case ENT_FUSE:
        if (currentFloor !=3 || currentRoom !=4 || objectives[OBJ_FUSE_INSTALLED])
            return false;
        if (!installFuseControlPanel(inventory,inventoryCount,objectives,score ))
            return false;
        objectives[OBJ_LIFT2_ACTIVE] =objectives[OBJ_LIFT_PASS];
        break;
    
    case ENT_MEDICAL_KIT:
        if (currentFloor !=4 || currentRoom !=1 || objectives[OBJ_PASSENGER_RESCUED])
            return false;
        if (!removeItem(inventory, inventoryCount, itemSymbol))
            return false;
        objectives[OBJ_PASSENGER_RESCUED]=true;
        applyScoreDelta(score, SCORE_RESCUE_PASSENGER);
        break;
    
    case ENT_CAT_CARRIER:
        if (currentFloor !=3 || currentRoom !=3 || objectives[OBJ_CAT_SECURED])
            return false;
        objectives[OBJ_CAT_SECURED]= true;
        applyScoreDelta(score, SCORE_SECURE_CAT);
        break;

    case ENT_CABINET_TRAIN_KEY:
        if (currentFloor !=5 || currentRoom !=2 || objectives[OBJ_TRAIN_PREPARED])
            return false;
        if (!objectives[OBJ_PASSENGER_RESCUED] || !objectives[OBJ_CAT_SECURED])
            return false;
        objectives[OBJ_TRAIN_PREPARED]=true;
        applyScoreDelta(score, SCORE_PREPARE_TRAIN);
        break;

    default:
        return false;
    }
    applyResourceDelta(energy,time, COST_ITEM_USE_ENERGY, COST_ITEM_USE_TIME);
    return true;
}


bool handleUnlockCabinetCommand(const char* code, int currentFloor, int currentRoom,
                                bool objectives[NUM_OBJECTIVES], int& score,
                                char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                                int& entityCount)
{
    if (currentFloor !=5 || currentRoom !=1 || objectives[OBJ_CABINET_UNLOCKED])
        return false;
    
    if (!validentitycount(entityCount) || code ==nullptr)
        return false;
    
    const char* entity= roomEntities[currentFloor-1][currentRoom-1];
    if (findentity(entity,entityCount, ENT_CABINET_TRAIN_KEY)== -1)
        return false;
    
    if (!verifyCabinetCode(code, objectives))
        return false;

    objectives[OBJ_CABINET_UNLOCKED]=true;
    applyScoreDelta(score, SCORE_CABINET_UNLOCK);

    return true;
}


bool checkEndConditions(int energy, int time, const bool objectives[NUM_OBJECTIVES])
{
    return energy <=0 || time <= 0 || objectives[OBJ_TRAIN_PREPARED] || objectives[OBJ_MISSION_WON] ||objectives[OBJ_MISSION_FAILED];

}

void runSimulation(int& playerFloor, int& playerRoom,
                   int& energy, int& time, int& score,
                   char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount,
                   bool objectives[NUM_OBJECTIVES], int& emergencyTripsLeft,
                   char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1],
                   char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                   int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR])
{

    const char savePath[]="out/savegame.txt";
    const char summarypath[]="out/game_summary.txt";
    cout<<"Commands:\n Move \n Inspect \n Collect \n Use \n Unlock \n Map \n Objectives \n Save \n Load \n Quit"<<endl;

    while (!checkEndConditions(energy, time, objectives))
    {
        if (!validroom(playerFloor,playerRoom))
        {
            cout<<"Invalid Player Location"<<endl;
            return;
        }

        renderDashboard(playerFloor, playerRoom, energy, time, score, inventory, inventoryCount,emergencyTripsLeft);

        cout<<"Enter command ";
        string command;
        if (!(cin >> command))
            break; //input ends but will write the summary
        
        int &count= entityCounts[playerFloor-1][playerRoom -1];
        bool sucess=false;

        if (command== "Move")
        {
            int floor,room;
            cout<<"To which Floor and Room"<<endl;

            if (!(cin>>floor>>room))
                return;
            
            if (!validroom(floor,room))
            {
                cout<<"Choose a room from 1 to 4 and a floor from 1 to 5"<<endl;
                continue;
            }
            sucess= handleMoveCommand(floor,room,playerFloor,playerRoom,energy,time,horizontalConn,inventory,inventoryCount,
            emergencyTripsLeft, objectives[OBJ_LIFT2_ACTIVE]);
        }
        else if (command =="Inspect")
        {
            sucess= handleInspectCommand(playerFloor, playerRoom,energy,time, roomEntities, count, objectives, score);
        }
        else if (command== "Collect" || command =="Use")
        {
            string symbol;
            cout<<"Input Item symbol"<<endl;

            if (!(cin>>symbol))
                break;

            if (symbol[1] != '\0')
            {
                cout<<"Enter only one symbol"<<endl;
                continue;
            }

            char item= symbol[0];

            if (command=="Collect")
            {
                sucess= handleCollectCommand(item, playerFloor, playerRoom, energy, time, score, roomEntities,
                count, inventory, inventoryCount, objectives);

                if (sucess && item== ENT_EMERGENCY_CARD)
                    emergencyTripsLeft=3;
            }    
            else 
            {
                sucess= handleUseCommand(item, playerFloor, playerRoom, energy, time, score, 
                    inventory, inventoryCount, objectives);
            }
        }
        else if (command=="Unlock")
        {
            string code;
            cout<<"Input the Cabinet code: "<<endl;

            if (!(cin>>code))
              break;
            
            sucess= handleUnlockCabinetCommand(&code[0], playerFloor, playerRoom, objectives, score, roomEntities, count);
            if (sucess)
                applyResourceDelta(energy,time, COST_ITEM_USE_ENERGY, COST_ITEM_USE_TIME);
        }
        else if (command =="Map")
        {
            renderAsciiBuilding(playerFloor,playerRoom);
            continue;
        }
        else if (command =="Objectives")
        {
            renderObjectivesChecklist(objectives);
            continue;
        }
        else if (command =="Save")
        {
            sucess=saveGameStateToFile(savePath, playerFloor, playerRoom, energy, time, score, inventory, 
                inventoryCount, objectives, emergencyTripsLeft, roomEntities, entityCounts);
            if (sucess)
            cout<<"Game saved. "<<endl;
        }
        else if (command =="Load")
        {
            sucess= loadGameStateFromFile(savePath, playerFloor, playerRoom, energy, time, score, inventory, 
                inventoryCount, objectives, emergencyTripsLeft, roomEntities, entityCounts);

            if (sucess)
            cout<<"Game loaded."<<endl;
        }
        else if (command =="Quit")
        {
            break;
        }
        else
        {
            cout<<"Unknown command"<<endl;
            continue;
        }
        
        if (!sucess)
            cout<<"Command Failed!"<<endl;
    }
    bool win= objectives[OBJ_MISSION_WON] || (objectives[OBJ_TRAIN_PREPARED] && !objectives[OBJ_MISSION_FAILED]);

    if (win && !objectives[OBJ_MISSION_WON])
        applyScoreDelta(score, SCORE_MISSION_VICTORY);
    
    objectives[OBJ_MISSION_WON]= win;
    objectives[OBJ_MISSION_FAILED]= !win;

    if (win)
    cout<<"You won!!"<<endl;
    else
    cout<<"Mission Failed"<<endl;

    writeGameSummaryReport(summarypath, score, energy, time, objectives, win);
}