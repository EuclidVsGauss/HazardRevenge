#include "HazardClasses/GameWindowBase.hpp"
#include "HazardClasses/SceneClassUser.hpp"
#include "HazardGlobals.hpp"
#include "HazardStructs/ActiveCharacter.hpp"
#include "HazardStructs/NumericalCharacterStats.hpp"

int32_t __fastcall GameWindowBase::CreateCharacterAndInitialiseEquipment(NumericalCharacterStats* stats, int32_t characterId) {
  int32_t index;

  index = 0;
  while (TeamCharacterList[index] != nullptr) {
    index = index + 1;
  }

  if (index < 5) {
    TeamCharacterList[index] = new ActiveCharacter();
    TeamCharacterList[index]->sceneClassUser = this;
    TeamCharacterList[index]->characterBaseStats = stats;
    TeamCharacterList[index]->characterId = characterId;
    memset(&TeamCharacterList[index]->charEquip, 0, 836 * sizeof(int32_t));
  }
  else {
    index = 0;
    while (BenchedCharacterList[index] != nullptr) {
      index++;
    }

    BenchedCharacterList[index] = new ActiveCharacter();
    BenchedCharacterList[index]->sceneClassUser = this;
    BenchedCharacterList[index]->characterBaseStats = stats;
    BenchedCharacterList[index]->characterId = characterId;
    memset(&BenchedCharacterList[index]->charEquip, 0, 836 * sizeof(int32_t));
  }

  switch (characterId) {
  case 0:
    this->primarySwitchSingleParam_CreateItem_0x7d2b(44, 0x0);
    this->primarySwitchSingleParam_CreateItem_0x7d2b(244, 40);
    return index;
  case 1:
    this->primarySwitchSingleParam_CreateItem_0x7d2b(82, 0x0);
    this->primarySwitchSingleParam_CreateItem_0x7d2b(223, 40);
    return index;
  case 2:
    this->primarySwitchSingleParam_CreateItem_0x7d2b(54, 0x0);
    this->primarySwitchSingleParam_CreateItem_0x7d2b(250, 0x28);
    return index;
  case 3:
    this->primarySwitchSingleParam_CreateItem_0x7d2b(45, 0x0);
    this->primarySwitchSingleParam_CreateItem_0x7d2b(247, 0x28);
    return index;
  case 4:
    this->primarySwitchSingleParam_CreateItem_0x7d2b(0x24, 0x0);
    return index;
  case 5:
    this->primarySwitchSingleParam_CreateItem_0x7d2b(0x58, 0x0);
    this->primarySwitchSingleParam_CreateItem_0x7d2b(0xd0, 0x28);
    return index;
  case 6:
    this->primarySwitchSingleParam_CreateItem_0x7d2b(0x53, 0x0);
    this->primarySwitchSingleParam_CreateItem_0x7d2b(0xdf, 0x28);
    return index;
  case 7:
    this->primarySwitchSingleParam_CreateItem_0x7d2b(0x4d, 0x0);
    this->primarySwitchSingleParam_CreateItem_0x7d2b(0x7f, 0x1);
    this->primarySwitchSingleParam_CreateItem_0x7d2b(0xf8, 0x28);
    return index;
  case 8:
    this->primarySwitchSingleParam_CreateItem_0x7d2b(0x64, 0x0);
    this->primarySwitchSingleParam_CreateItem_0x7d2b(0x76, 0x1);
    this->primarySwitchSingleParam_CreateItem_0x7d2b(0xfe, 0x28);
    return index;
  case 9:
    this->primarySwitchSingleParam_CreateItem_0x7d2b(0x35, 0x0);
    this->primarySwitchSingleParam_CreateItem_0x7d2b(0x79, 0x1);
    this->primarySwitchSingleParam_CreateItem_0x7d2b(0xf2, 0x28);
  }
  return index;
}
