#include "viewer_iface.h"
#include "util.h"
#include "logger.h"
#include "state.h"
#include "level.h"

// Terminal UI and dashboard rendering using primitive parameter

#include <iostream>
using namespace std;

void renderDashboard(int playerFloor, int playerRoom, int energy, int time, int score,
                     const char inventory[MAX_INVENTORY_CAPACITY], int inventoryCount,
                        int emergencyTripsLeft) {

cout << "Player's Floor:" << playerFloor << endl << "Player's Room:" << playerRoom << endl;
cout << "Player's Remaining Energy:" << energy << endl;
cout << "Time Remaining:" << time << endl;
cout << "Player's Current Score:" << score << endl;
cout << "Inventory:" << endl;

if (inventoryCount == 0) {
    cout << "Empty" << endl;    
}
else
{
    for (int i = 0; i < inventoryCount; i++) {
    cout << inventory[i] << endl;
}
}
cout << "Emergency Trips Left:" << emergencyTripsLeft << endl;
}



void renderRoomDetails(int floor, int room, const char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM], int entityCount) {
    cout << "Current Floor:" << floor << endl;
    cout << "Current Room:" << room << endl;
    cout << "Entities in the Room:" << entityCount << endl;

    if (entityCount == 0) {
        cout << "No entities in this room, it's empty." << endl;
    }
    else
    {
        cout << "Entities in this room:" << endl;
        for (int i=0; i < entityCount; i++) {
            char item = roomEntities[floor - 1][room - 1][i];
            cout << item << " " << getEntityName(item) << endl;
        }
    }


} 


void renderAsciiBuilding(int playerFloor, int playerRoom) {
    // Connections between neighbouring rooms, as in data/building.txt
    // (CONN_NONE = no walkway: Lift 1 sits between R2 and R3 on floors 1 and 2)
    const char connections[NUM_FLOORS][ROOMS_PER_FLOOR - 1] = {
        { CONN_WINDOW,      CONN_NONE,       CONN_DOOR   },   // F1
        { CONN_DOOR,        CONN_NONE,       CONN_DOOR   },   // F2
        { CONN_LOCKED_DOOR, CONN_WINDOW,     CONN_DOOR   },   // F3
        { CONN_WINDOW,      CONN_SOLID_WALL, CONN_DOOR   },   // F4
        { CONN_DOOR,        CONN_DOOR,       CONN_WINDOW }    // F5
    };
    cout << "ASCII Representation of the Building:" << endl;
    cout << "Legend: [ P ]=You  D=Door  W=Window  L=Locked door  #=Wall  L1/L2=Lifts" << endl;

    for (int f = NUM_FLOORS - 1; f >= 0; f--) {
        cout << "F" << (f + 1) << " ";
        for (int r = 0; r < ROOMS_PER_FLOOR; r++) {
            if (f + 1 == playerFloor && r + 1 == playerRoom) {
                cout << "[ P ]";
            } else {
                cout << "[ R" << (r + 1) << "]";
            }
            if (r < ROOMS_PER_FLOOR - 1) {
                if (connections[f][r] == CONN_NONE) {
                    cout << "L1";
                } else {
                    cout << " " << connections[f][r];
                }
            }
        }
        if (f == 1 || f == 3 || f == 4) {
            cout << " L2";               // Lift 2 stops at F2, F4, F5 (room 4)
        }
        cout << endl;
    }
    cout << "Stairs (room 1): F1-F2, F2-F3, F4-F5" << endl;
}

        

void renderObjectivesChecklist(const bool objectives[NUM_OBJECTIVES]) {
    const char* objectiveNames[NUM_OBJECTIVES] = {
        "Master Key",
        "Clue 4",
        "Clue 2",
        "Clue 7",
        "Cabinet Unlocked",
        "Train Key",
        "Fuse Collected",
         "Fuse Installed",
         "Lift Pass",
         "Second Lift Activated",
         "Passenger Rescued",
         "Cat Carrier",
         "Cat Secured",
         "Train Prepared",
         "Mission Won",
         "Mission Failed"
     };


    for (int i = 0; i < NUM_OBJECTIVES; i++) {

        if (objectives[i]) {
            cout << "[YES]" << objectiveNames[i] << " - Completed" << endl;
        }
        else {
            cout << "[NO]" << objectiveNames[i] << " - Not Completed" << endl;
        }
    }
}

