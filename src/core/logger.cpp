#include "logger.h"
#include "util.h"
#include <iostream>
#include <fstream>
using namespace std;

// File persistence for savegame.txt and game_summary.txt using primitive variables
bool saveGameStateToFile(const char* filename,
                         int playerFloor, int playerRoom,
                         int energy, int time, int score,
                         const char inventory[MAX_INVENTORY_CAPACITY], int inventoryCount,
                         const bool objectives[NUM_OBJECTIVES], int emergencyTripsLeft,
                         const char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                         const int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR])
 {ofstream file(filename);
  if (!file.is_open())
   return false;
 // Player Location as F R //
 file << "Location " << playerFloor + 1 << " " << playerRoom + 1 << endl;
 file << "Energy: " << energy << endl;
 file << "Time: " << time << endl;
 file << "Score: " << score << endl;
 file << "EmTrips: " << emergencyTripsLeft << endl;
 file << "Inventory: " << inventoryCount << endl;
 // Inventory Items //
 // Consecutively joined //
 for (int i = 0; i < inventoryCount; i++)
  {file << inventory[i] << " ";}
 file << endl;
 // 1 or 0 here //
 file << "Objectives: ";
 for (int i = 0; i < NUM_OBJECTIVES; i++)
  {file << objectives[i] << " ";}
 file << endl;
 // Room: (Floor Number) (Room Number) (Number of Entities) (Entities) //
 for (int i = 0; i < NUM_FLOORS; i++)
  {for (int j = 0; j < ROOMS_PER_FLOOR; j++)
    {file << "Room: " << i+1 << " " << j+1 << " " << entityCounts[i][j] << " ";
     for (int k = 0; k < entityCounts[i][j]; k++)
      {file << roomEntities[i][j][k] << " ";}
     file << endl;
    }
  }
 file.close();
 return true;
}

bool loadGameStateFromFile(const char* filename,
                           int& playerFloor, int& playerRoom,
                           int& energy, int& time, int& score,
                           char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount,
                           bool objectives[NUM_OBJECTIVES], int& emergencyTripsLeft,
                           char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                           int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR])
 {char types[MAX_LINE_LEN];
  for (int i = 0; i < NUM_FLOORS; i++)
   {for (int j = 0; j < ROOMS_PER_FLOOR; j++)
     {entityCounts[i][j] = 0;
      for (int k = 0; k < MAX_ENTITIES_PER_ROOM; k++)
        {roomEntities[i][j][k] = ENT_NONE;}
     }
   }
  int objCheck = 1;
  ifstream file(filename);
  if (!file.is_open())
   return false;
 // Player Location as F R //
 file >> types >> playerFloor >> playerRoom;
 playerFloor -= 1;
 playerRoom -= 1;
 file >> types >> energy;
 file >> types >> time;
 file >> types >> score;
 file >> types >> emergencyTripsLeft;
 file >> types >> inventoryCount;
 // Inventory Items //
 // Consecutively joined //
 if (inventoryCount < 0 || inventoryCount > MAX_INVENTORY_CAPACITY)
  {return 0;}
 for (int i = 0; i < inventoryCount; i++)
  {file >> inventory[i];}
 // 1 or 0 here //
 file >> types;
 for (int i = 0; i < NUM_OBJECTIVES; i++)
  {file >> objCheck;
   objectives[i] = (objCheck == 1);}
 // Room: (Floor Number) (Room Number) (Number of Entities) (Entities) //
 int fl, rm, count;
 for (int i = 0; i < NUM_FLOORS; i++)
  {for (int j = 0; j < ROOMS_PER_FLOOR; j++)
    {file >> types >> fl >> rm >> count;
     fl -= 1;
     rm -= 1;
     if (fl < 0 || fl >= NUM_FLOORS || rm < 0 || rm >= ROOMS_PER_FLOOR)
      {return false;}
     if (count < 0 || count > MAX_ENTITIES_PER_ROOM)
      {return false;}
     entityCounts[fl][rm] = count;
     for (int k = 0; k < count; k++)
      {file >> roomEntities[fl][rm][k];}
    }
  }
 if (!file)
  {return false;}
 file.close();
 return true;}

 void writeGameSummaryReport(const char* filename,
                            int score, int remainingEnergy, int remainingTime,
                            const bool objectives[NUM_OBJECTIVES], bool victory)
 {ofstream file(filename);
  if (!file.is_open())
   return;
  file << "- The Last Train -" << endl;
  file << "- - Game Summary - -" << endl;
  if (victory)
   {file << "You won!" << endl;}
  else
   {file << "You lost." << endl;}
  file << "Final Score: " << score << endl;
  file << "Remaining Energy: " << remainingEnergy << endl;
  file << "Remaining Time: " << remainingTime << endl;
  const char* objectiveDisplay[14] = {"MASTER_KEY:", "CLUE_4:", "CLUE_2:", "CLUE_7:", "CABINET_UNLOCKED:",
                                  "TRAIN_KEY:", "FUSE_COLLECTED:", "FUSE_INSTALLED:", "LIFT_PASS:",
                                  "LIFT2_ACTIVE:", "PASSENGER_RESCUED:", "CAT_CARRIER:", "CAT_SECURED:",
                                  "TRAIN_PREPARED:"};
  int completed = 0;
  for (int i = 0; i < 14; i++)
   {if (objectives[i] == true)
     {file << objectiveDisplay[i] << " [X]" << endl;
     completed++;}
    else
     {file << objectiveDisplay[i] << " -" << endl;}
   }
  file << "Objectives done: " << completed << "/14" << endl;
  file.close();
 }