#include <stdio.h>
#include "HazardClasses/AnimationStatusSpell.hpp"
#include "HazardClasses/GameWindowSave.hpp"
#include "HazardExterns/GameWindowSave.hpp"
#include "HazardGlobals.hpp"
#include "HazardStructs/ActiveCharacter.hpp"
#include "HazardStructs/CharacterDetails.hpp"
#include "HazardStructs/CharacterEquipment.hpp"
#include "HazardStructs/GameState.hpp"
#include "HazardStructs/InventoryItemStruct.hpp"
#include "HazardStructs/NumericalCharacterStats.hpp"
#include "HazardStructs/ObjectWrapper.hpp"

void GameWindowSave::SaveGameToFile(int32_t slotIndex) {
  int32_t charCount;
  FILE* saveFileObject;
  int32_t checksumIdx;
  uint32_t checksumCounter;
  InventoryItemStruct* itemInventory;
  int32_t* gameFlagsPtr;
  InventoryItemStruct* saveInventory;
  int32_t* saveFlags;
  uint32_t checksumValue;
  int32_t benchIndex;
  SYSTEMTIME systemTime;
  GameState* saveState;

  checksumValue = 0;
  saveState = this->gameStateAddr + slotIndex;
  memset(saveState, 0, sizeof(GameState));
  GetLocalTime(&systemTime);

  sprintf(this->gameStateAddr[slotIndex].description, s___7s__02d__02d__02d__02d, this->saveDescription, systemTime.wMonth, systemTime.wDay, systemTime.wHour, systemTime.wMinute);

  this->gameStateAddr[slotIndex].coordX = this->savePointCoordX;
  this->gameStateAddr[slotIndex].coordY = this->savePointCoordY;
  memcpy(this->gameStateAddr[slotIndex].sceneLocationName, this->saveSceneName, strlen(this->saveSceneName) + 1);
  charCount = 0;
  this->gameStateAddr[slotIndex].goldAmount = GoldAmount;

  itemInventory = ItemInventory;
  saveInventory = this->gameStateAddr[slotIndex].inventoryItems;
  memcpy(saveInventory, itemInventory, sizeof(InventoryItemStruct) * 32);

  gameFlagsPtr = GameFlags;
  saveFlags = this->gameStateAddr[slotIndex].gameFlags;
  memcpy(saveFlags, gameFlagsPtr, sizeof(uint32_t) * 2048);

  if (TeamCharacterList[0] != nullptr) {
    do {
      this->gameStateAddr[slotIndex].characterDetails[charCount].partyFlag = TeamCharacterList[charCount]->characterId + 1;
      for (checksumIdx = 0; checksumIdx < 0x8000; checksumIdx++) {
        if (ObjectList[checksumIdx].sceneClassObjectPointer == TeamCharacterList[charCount]->sceneClassUser) {
          this->gameStateAddr[slotIndex].characterDetails[charCount].largeNumber = ObjectList[checksumIdx].scriptUserFlags;
        }
      }
      this->gameStateAddr[slotIndex].characterDetails[charCount].equipment = TeamCharacterList[charCount]->charEquip;
      this->gameStateAddr[slotIndex].characterDetails[charCount].stats = *TeamCharacterList[charCount]->characterBaseStats;
      charCount = charCount + 1;
    } while (TeamCharacterList[charCount] != nullptr);
  }

  if (BenchedCharacterList[0] != nullptr) {
    benchIndex = 0;
    do {
      this->gameStateAddr[slotIndex].characterDetails[charCount + benchIndex].partyFlag = BenchedCharacterList[benchIndex]->characterId + 11;
      for (checksumIdx = 0; checksumIdx < 0x8000; checksumIdx++) {
        if (ObjectList[checksumIdx].sceneClassObjectPointer == BenchedCharacterList[benchIndex]->sceneClassUser) {
          this->gameStateAddr[slotIndex].characterDetails[charCount + benchIndex].largeNumber = ObjectList[checksumIdx].scriptUserFlags;
        }
      }
      this->gameStateAddr[slotIndex].characterDetails[charCount + benchIndex].equipment = BenchedCharacterList[benchIndex]->charEquip;
      this->gameStateAddr[slotIndex].characterDetails[charCount + benchIndex].stats = *BenchedCharacterList[benchIndex]->characterBaseStats;
      benchIndex = benchIndex + 1;
    } while (BenchedCharacterList[benchIndex] != nullptr);
  }

  for (checksumCounter = 0; checksumCounter < 45136; checksumCounter = checksumCounter + 1) {
    checksumValue = ((byte)this->gameStateAddr[slotIndex].description[checksumCounter] + checksumValue) & 0x3ff;
  }
  this->gameStateAddr[slotIndex].gameFlags[0x7ff] = checksumValue;
  saveFileObject = fopen(s_hazard_sav, s_wb);
  fwrite(this->gameStateAddr, 1, 316176, saveFileObject);
  fclose(saveFileObject);
}
