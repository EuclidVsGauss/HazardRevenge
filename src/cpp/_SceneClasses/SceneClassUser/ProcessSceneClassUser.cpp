#include <stdio.h>
#include "HazardClasses/AnimationStatusSpell.hpp"
#include "HazardClasses/CoreActClass.hpp"
#include "HazardClasses/EventHandler.hpp"
#include "HazardClasses/GameWindowBase.hpp"
#include "HazardClasses/GameWindowSpellcast.hpp"
#include "HazardClasses/GridHandler.hpp"
#include "HazardClasses/PathfindingState.hpp"
#include "HazardClasses/SceneClassAniBg_RestoreItemAndSpellcasterAura.hpp"
#include "HazardClasses/SceneClassCameraBase.hpp"
#include "HazardClasses/SceneClassItem.hpp"
#include "HazardClasses/SceneClassUser.hpp"
#include "HazardClasses/SceneHandler.hpp"
#include "HazardEnums/ItemFlag.hpp"
#include "HazardEnums/MapType.hpp"
#include "HazardEnums/UserFlag.hpp"
#include "HazardExterns/SceneClassUser.hpp"
#include "HazardGlobals.hpp"
#include "HazardInlineFunctions.hpp"
#include "HazardPatches.hpp"
#include "HazardStructs/ActContent.hpp"
#include "HazardStructs/ActiveCharacter.hpp"
#include "HazardStructs/CharacterEquipment.hpp"
#include "HazardStructs/DefaultCharacterStats.hpp"
#include "HazardStructs/DirectionOffsets.hpp"
#include "HazardStructs/ImageVectorWithHeader.hpp"
#include "HazardStructs/InventoryItemAccessory.hpp"
#include "HazardStructs/InventoryItemArmor.hpp"
#include "HazardStructs/InventoryItemBoots.hpp"
#include "HazardStructs/InventoryItemBracer.hpp"
#include "HazardStructs/InventoryItemSpell.hpp"
#include "HazardStructs/InventoryItemStruct.hpp"
#include "HazardStructs/InventoryItemWeapon.hpp"
#include "HazardStructs/ItemReferenceCollection.hpp"
#include "HazardStructs/ItemReferenceStruct.hpp"
#include "HazardStructs/ItemStatsTemplate.hpp"
#include "HazardStructs/NumericalCharacterStats.hpp"
#include "HazardStructs/ObjectWrapper.hpp"
#include "HazardStructs/PathfindingNode.hpp"
#include "HazardStructs/QueueEventContainer.hpp"
#include "memory.h"

void __dummy_function8() {
}

#define QUEUE_EVENT(value)                                                              \
  do {                                                                                  \
    if (this->queuedEventsArray[this->eventCounter >> 8] == nullptr) {                  \
      this->queuedEventsArray[this->eventCounter >> 8] = new QueueEventContainer;       \
    }                                                                                   \
    int32_t queueIndex = this->eventCounter;                                            \
    this->queuedEventsArray[queueIndex >> 8]->queueEvents[queueIndex & 0xff] = (value); \
    this->eventCounter = this->eventCounter + 1;                                        \
  } while (0)

void __fastcall ReturnMemoryPool(PathfindingState* param_1);

__forceinline int32_t __InlineIs2x2AreaNotVisible(SceneHandler* sceneHandler, int32_t coordX, int32_t coordY) {
  int32_t x;
  int32_t y;

  for (y = 0; y < 2; y++) {
    for (x = 0; x < 2; x++) {
      if (sceneHandler->PaddedGridMap_Visibility[(coordY + y) >> 1][(coordX + x) >> 1] != 0) {
        return 0;
      }
    }
  }
  return 1;
}

__forceinline void SceneClassUser::DispatchAutonomousUpdate_0x7d3c(intptr_t param_2) {
  if (param_2 == 0x0) {
    this->AutonomousSceneClassUserUpdate();
  }
}

__forceinline void SceneClassUser::DispatchQueuedEvents_0x7d40(intptr_t param_2, intptr_t param_3) {

  int32_t currentEvent;
  int32_t nextEvent;
  uint32_t eventMinusOne;
  int32_t eventIndex;
  int32_t* eventPtr;
  int32_t eventStack[106];

  currentEvent = this->__InlinePopEvent();

  eventStack[0] = currentEvent;
  eventIndex = 1;
  eventPtr = eventStack + 1;
  while (((currentEvent == 0x7d04) || (currentEvent == 0x7d00)) && (eventIndex < 100)) {
    nextEvent = this->eventCounter;
    if (currentEvent != 0x7d04) {
      if (nextEvent > 0) {
        eventMinusOne = nextEvent - 1;
        this->eventCounter = eventMinusOne;
        nextEvent = this->queuedEventsArray[(int32_t)eventMinusOne >> 8]->queueEvents[eventMinusOne & 0xff];
      }
      else {
        nextEvent = 0;
      }
      *eventPtr = nextEvent;
      eventIndex = eventIndex + 1;
      eventPtr = eventPtr + 1;
      nextEvent = this->eventCounter;
    }
    if (nextEvent > 0) {
      eventMinusOne = nextEvent - 1;
      this->eventCounter = eventMinusOne;
      nextEvent = this->queuedEventsArray[(int32_t)eventMinusOne >> 8]->queueEvents[eventMinusOne & 0xff];
    }
    else {
      nextEvent = 0;
    }
    *eventPtr = nextEvent;
    eventIndex = eventIndex + 1;
    eventPtr = eventPtr + 1;
    currentEvent = this->__InlinePopEvent();
    *eventPtr = currentEvent;
    eventIndex = eventIndex + 1;
    eventPtr = eventPtr + 1;
  }
  QUEUE_EVENT(currentEvent);

  if (eventIndex < 100) {
    QUEUE_EVENT(param_3);
    QueueEvent(param_2);
    QueueEvent(0x7d00);
  }
  eventIndex = eventIndex + -1;
  if (0 < eventIndex) {
    eventPtr = eventStack + eventIndex - 1;
    do {
      this->__InlineQueueEvent(*eventPtr);
      eventPtr = eventPtr + -1;
      eventIndex = eventIndex + -1;
    } while (eventIndex != 0);
  }
}

__forceinline void SceneClassUser::InitializeStarterEquipment_0x7d37(intptr_t param_2, intptr_t param_3) {
  ItemStatsTemplate* itemStats;
  uint32_t equipFlag;
  uint32_t rng;
  int32_t counter;
  int32_t attributeValue;
  int32_t step;
  int32_t* itemTemplateAttribute1;
  int32_t attributrPtr;
  int32_t* itemInstanceAttributePtr1;
  int32_t* itemInstanceAttributePtr2;
  int32_t* itemTemplateAttribute2;
  InventoryItemStruct* itemInstance;

  itemInstance = (InventoryItemStruct*)param_3;

  itemStats = ItemStruct12k->itemArray[param_2].stats;

  itemInstance->quantity = 1;
  itemInstance->typeId = param_2;
  itemInstance->equipFlags = ItemStruct12k->itemArray[param_2].equipFlags;
  itemInstance->actOffset = ItemStruct12k->itemArray[param_2].actOffset;

  memset(&itemInstance->itemGroup, 0x0, 30);

  counter = 1;
  if (itemStats->itemGroup == 5) {
    itemInstanceAttributePtr1 = &itemInstance->aParameter;
    itemInstanceAttributePtr2 = &itemInstance->bParameter;

    itemTemplateAttribute1 = &itemStats->aParameter;
    itemTemplateAttribute2 = &itemStats->bParameter;

    do {

      step = 1;
      if (((ItemStruct12k->itemArray[param_2].equipFlags & ItemFlag::CATEGORY_MASK) == ItemFlag::CATEGORY_WEAPON) && ((counter == 1) || (counter == 3))) {
        goto label_random_parameter;
      }
      if (((ItemStruct12k->itemArray[param_2].equipFlags & ItemFlag::CATEGORY_MASK) == ItemFlag::CATEGORY_ARMOR) && ((counter == 1) || (counter == 3) || (counter == 5) || (counter == 7))) {
        goto label_random_parameter;
      }
      if (((ItemStruct12k->itemArray[param_2].equipFlags & ItemFlag::CATEGORY_MASK) == ItemFlag::CATEGORY_BRACER) && ((counter == 1) || (counter == 3))) {
        goto label_random_parameter;
      }
      if (((ItemStruct12k->itemArray[param_2].equipFlags & ItemFlag::CATEGORY_MASK) == ItemFlag::CATEGORY_ACCESSORY) && ((counter == 8) || (counter == 10)) && (param_2 < 0xae)) {
        goto label_random_parameter;
      }
      counter = counter + 1;
      *itemInstanceAttributePtr1 = *itemTemplateAttribute1;
      goto label_next_parameter;
      {
      label_random_parameter:
        attributrPtr = *itemTemplateAttribute1;
        rng = PseudoRng();
        attributeValue = (int32_t)rng % (*itemTemplateAttribute2 + (1 - attributrPtr));
        *itemInstanceAttributePtr2 = (attributrPtr + attributeValue) * 100;
        if (attributeValue == 0) {
          attributeValue = 0;
        }
        else {
          rng = PseudoRng();
          attributeValue = (int32_t)rng % attributeValue;
        }
        *itemInstanceAttributePtr1 = (attributrPtr + attributeValue) * 100;
        counter = counter + 2;

        step = 2;
      }
    label_next_parameter:

      itemTemplateAttribute2 = itemTemplateAttribute2 + step;
      itemInstanceAttributePtr2 = itemInstanceAttributePtr2 + step;
      itemTemplateAttribute1 = itemTemplateAttribute1 + step;
      itemInstanceAttributePtr1 = itemInstanceAttributePtr1 + step;
    } while (counter <= 14);
  }
}

__forceinline void SceneClassUser::CenterCameraOnSelf_0x7d06() {
  if (this->mainSceneHandler != nullptr) {
    this->mainSceneHandler->primarySwitchSingleParam(0x7d21, (intptr_t)((int32_t)this->floatTimesMultiplier1), (intptr_t)((int32_t)this->floatTimesMultiplier2));
    this->mainSceneHandler->primarySwitchSingleParam(0x7d07, ((intptr_t)nullptr), (intptr_t)0);
  }
}

__forceinline void SceneClassUser::ResetEventCounter_0x7d32() {
  this->eventCounter = 0;
}

void SceneClassUser::primarySwitchSingleParam(int32_t switchParam, intptr_t param_2, intptr_t param_3) {

  switch (switchParam) {

  case 0x7d11: {
    this->mainSceneHandler = (SceneHandler*)param_2;
    this->mainSceneHandler->primarySwitchSingleParam_AddObjectToScene_0x7d0f(this, 0x0);
    this->pathfindingInputObj = new PathfindingState(this->mainSceneHandler);

    PathfindingState* allyPathfindingState;
    if ((this->userFlags & UserFlag::REVEALS_FOG) != 0) {
      allyPathfindingState = new PathfindingState(this->mainSceneHandler);
    }
    else {
      allyPathfindingState = nullptr;
    }
    this->allySupportPathfinding = allyPathfindingState;

    this->primarySwitchSingleParam(0x7d24, MapTypeEnum(param_3), 0x0);
    int32_t rngMod100 = PseudoRng() % 100;
    this->statusInternalTimer = rngMod100;
    CoreActClass* actObject = this->genericAct;
    this->currentSolidSpriteFrame = actObject->__InlineGetSolidSpriteFrameForActionWithOrientation(this->actStand, this->orientation - 1, rngMod100);
    this->currentShadowSpriteFrame = actObject->GetShadowSpriteForAction(this->actStand, rngMod100, (this->orientation - 1) & 7);
  } break;

  case 0x7d3b: {
    SceneHandler* sceneHandler;
    GameWindowBase* selectedUnit;
    int32_t coordX;
    int32_t distance;
    GameWindowBase** currentSelectedPtr;
    int32_t coordY;
    ActiveCharacter* teamCharacter;
    int32_t isViewportEnabled;
    GameWindowBase* sceneUserPtr;
    ActiveCharacter** activeCharacter;
    int32_t counter;
    int32_t tempDistance;
    int32_t layer;

    sceneHandler = this->mainSceneHandler;
    counter = 0x2;
    isViewportEnabled = sceneHandler->isViewportEnabled;
    if ((isViewportEnabled != 0) && ((this->userFlags & UserFlag::HIDDEN_IN_FOG) != 0)) {
      if (__InlineIs2x2AreaNotVisible(sceneHandler, this->matrixIndexXTimes16, this->matrixIndexYTimes16)) {
        return;
      }
    }
    if (((this->userFlags & UserFlag::SIDE_ENEMY) == 0) || (isViewportEnabled == 0)) {
    label_check_action_switch_flag:
      isViewportEnabled = this->voluntaryActionSwitchFlag;
      if ((((isViewportEnabled == 666) || (isViewportEnabled == 0x29b)) || (isViewportEnabled == 1818)) || (counter < 2)) {
        layer = -(int32_t)(this->floatTimesMultiplier2 + 481.0f);
      }
      else {
        layer = (int32_t)this->floatTimesMultiplier2 + 0x1f0;
      }
      sceneHandler->sceneCamera->DrawSprite((int32_t)this->floatTimesMultiplier1 + 0x10, (int32_t)this->floatTimesMultiplier2 + 0x10, this->currentSolidSpriteFrame, layer);

      this->mainSceneHandler->sceneCamera->DrawSprite((int32_t)this->floatTimesMultiplier1 + 0x10, (int32_t)this->floatTimesMultiplier2 + 0x10, this->currentShadowSpriteFrame, -0x1e0 - (int32_t)this->floatTimesMultiplier2);
    }
    else {
      counter = 0x0;

      if (TeamCharacterList[0] != nullptr) {
        activeCharacter = TeamCharacterList;
        teamCharacter = *TeamCharacterList;
        do {
          if (teamCharacter->sceneClassUser->mainSceneHandler == sceneHandler) {
            coordY = (*activeCharacter)->sceneClassUser->matrixIndexXTimes16 - this->matrixIndexXTimes16;
            if (coordY < 0) {
              tempDistance = -coordY;
            }
            else {
              tempDistance = coordY;
            }
            coordX = (*activeCharacter)->sceneClassUser->matrixIndexYTimes16 - this->matrixIndexYTimes16;
            if (coordX < 0) {
              isViewportEnabled = -coordX;
            }
            else {
              isViewportEnabled = coordX;
            }
            distance = ((*activeCharacter)->characterBaseStats->Eye * 30) / 100;
            if ((tempDistance + isViewportEnabled) / 2 < (distance * 70) / 100) {
              counter = (counter + 1);
            }
            if (coordY < 0) {
              coordY = -coordY;
            }
            if (coordX < 0) {
              coordX = -coordX;
            }
            if ((coordX + coordY) / 2 < (distance * 50) / 100) {
              counter = (counter + 1);
            }
          }
          activeCharacter = activeCharacter + 1;
          teamCharacter = (*activeCharacter);
        } while (teamCharacter != nullptr);

        if (counter != 0x0) {
          goto label_check_action_switch_flag;
        }
      }
    }
    sceneHandler = this->mainSceneHandler;
    for (counter = 0; sceneHandler->selectedUnits32[counter] != nullptr; counter++) {
      if (sceneHandler->selectedUnits32[counter] == this) {

        sceneHandler->sceneCamera->DrawSprite((int32_t)this->floatTimesMultiplier1 + 0x10, (int32_t)this->floatTimesMultiplier2 + 0x10, LoadMark2, -0x100 - (int32_t)this->floatTimesMultiplier2);
        return;
      }
    }
  } break;

  case 0x7d3c:
    this->DispatchAutonomousUpdate_0x7d3c(param_2);
    break;

  case 0x7d40:
    this->DispatchQueuedEvents_0x7d40(param_2, param_3);
    break;

  case 0x7d00: {
    this->eventCounter = 0;
    this->__InlineQueueEvent(param_3);
    QueueEvent(param_2);
    QueueEvent(0x7d00);
  } break;

  case 0x7d04: {
    this->eventCounter = 0;
    if ((ObjectList[param_2].scriptUserFlags & UserFlag::APPROACH_ADJACENT) != 0) {
      this->__InlineQueueEvent(param_2);
      QueueEvent(0x7d08);
      this->__InlineQueueEvent(param_2);
      QueueEvent(0x7d0f);
      return;
    }
    this->__InlineQueueEvent(param_2);
    QueueEvent(0x7d08);
    this->__InlineQueueEvent(param_2);
    QueueEvent(0x7d07);
  } break;

  case 0x7d15: {

    this->eventCounter = 0;
    this->__InlineQueueEvent(param_3);
    QueueEvent(0x7d08);
    this->__InlineQueueEventThenQueue(((int32_t*)param_2)[1], ((int32_t*)param_2)[0]);
    QueueEvent(0x7d00);
  } break;

  case 0x7d18: {

    this->eventCounter = 0;
    if ((ObjectList[param_2].scriptUserFlags & UserFlag::APPROACH_ADJACENT) != 0) {
      this->__InlineQueueEvent(param_3);
      QueueEvent(param_2);
      QueueEvent(0x7d19);
      this->__InlineQueueEvent(param_2);
      QueueEvent(0x7d0f);
      return;
    }
    this->__InlineQueueEvent(param_3);
    QueueEvent(param_2);
    QueueEvent(0x7d19);
    this->__InlineQueueEvent(param_2);
    QueueEvent(0x7d07);
  } break;

  case 0x7d3f: {
    int32_t eventCode;
    int32_t directionIndex;
    int32_t closestDistanceSquared;
    int32_t deltaX;
    int32_t deltaY;
    GameWindowBase* targetObject;

    if (param_2 == 0x0) {
      if ((this->voluntaryActionSwitchFlag != 0x7d04) && (this->voluntaryActionSwitchFlag != 0x7d21)) {
        return;
      }
      if (this->mainSceneHandler->mapType == MapType::Village) {
        return;
      }
      eventCode = this->genericAct->GetFrameCountForAction(this->actGuard1);
      if (eventCode <= 1) {
        return;
      }
      this->eventCounter = 0;
      this->__InlineQueueEvent(0);
      this->QueueEvent(0x7d2a);
      return;
    }
    if (param_2 == 0x1) {
      if (this->voluntaryActionSwitchFlag == 0x7d2a) {
        this->eventCounter = 0;
        this->__InlineQueueEvent(1);
        this->QueueEvent(0x7d2a);
      }
      return;
    }
    if (param_2 < 2) {
      return;
    }
    if (this->voluntaryActionSwitchFlag != 0x7d2a) {
      return;
    }
    closestDistanceSquared = 0x10000;
    for (directionIndex = 0; directionIndex < 8; directionIndex++) {
      eventCode = (int32_t)this->mainSceneHandler->PaddedGridMap_Collision[CollisionHelper_ARRAY[directionIndex].DeltaY1 + this->floatMultiplier2_pos2][this->floatMultiplier1_pos1 + CollisionHelper_ARRAY[directionIndex].DeltaX1];
      if ((eventCode >= 0) || (eventCode = (int32_t)this->mainSceneHandler->PaddedGridMap_Collision[CollisionHelper_ARRAY[directionIndex].DeltaY2 + this->floatMultiplier2_pos2][(CollisionHelper_ARRAY[directionIndex].DeltaX2 + this->floatMultiplier1_pos1)], eventCode >= 0)) {
        if ((*(byte*)&ObjectList[eventCode].scriptUserFlags & UserFlag::SIDE_ENEMY) != 0) {
          deltaX = param_2 - ObjectList[eventCode].sceneClassObjectPointer->matrixIndexXTimes16 - 2;
          deltaY = param_3 - ObjectList[eventCode].sceneClassObjectPointer->matrixIndexYTimes16;
          eventCode = (deltaY * deltaY) + (deltaX * deltaX);
          if (eventCode < closestDistanceSquared) {
            this->orientation = directionIndex;
            closestDistanceSquared = eventCode;
          }
        }
      }
    }
  } break;

  case 0x7d02: {
    int32_t eventValue;

    eventValue = this->__InlinePopEvent();
    if ((((eventValue == 0x7d0b) || (eventValue == 0x7d0c)) || (eventValue == 0x7d26)) || (eventValue == 0x7d27 || (eventValue == 0x7d0d))) {
      if ((this->mainSceneHandler->PaddedGridMap_Collision[CollisionHelper_ARRAY[this->orientation].DeltaY1 + this->floatMultiplier2_pos2][(CollisionHelper_ARRAY[this->orientation].DeltaX1 + this->floatMultiplier1_pos1)] == param_2) || (this->mainSceneHandler->PaddedGridMap_Collision[CollisionHelper_ARRAY[this->orientation].DeltaY2 + this->floatMultiplier2_pos2][(CollisionHelper_ARRAY[this->orientation].DeltaX2 + this->floatMultiplier1_pos1)] == param_2)) {
        goto label_requeue_event_7d02;
      }
    }
    this->eventCounter = 0;
    this->__InlineQueueEvent(param_2);
    QueueEvent(0x7d0a);
    this->__InlineQueueEvent(param_2);
    this->__InlineQueueEvent(0x7d0f);
    return;
  label_requeue_event_7d02:
    this->__InlineQueueEvent(eventValue);
  } break;

  case 0x7d03: {
    ActiveCharacter** nextTeamCharacter;
    int32_t guardValue;
    int32_t totalSpeed;
    GameWindowBase** selectedUnitPtr;
    ActiveCharacter** teamCharPtr;
    int32_t tempValue;
    ActiveCharacter* activeCharacter;
    int32_t tempStat;
    int32_t armorGuardBonus;
    GameWindowBase* sceneUser;
    int32_t minimumDamage;

    totalSpeed = this->numericalCharacterStats.Speed;
    activeCharacter = nullptr;

    if ((this->userFlags & UserFlag::SIDE_MASK) == UserFlag::SIDE_PLAYER) {

      tempStat = __InlineGetActiveCharacterIndex(this);
      activeCharacter = TeamCharacterList[tempStat];

      if (activeCharacter != nullptr) {
        if (activeCharacter->charEquip.equipmentArmor.quantity >= 0) {
          tempStat = activeCharacter->charEquip.equipmentArmor.maxSpeed;
          tempValue = activeCharacter->charEquip.equipmentArmor.currentSpeed + 1;
          if (tempValue <= tempStat) {
            tempStat = tempValue;
          }

          activeCharacter->charEquip.equipmentArmor.currentSpeed = tempStat;
          tempStat = tempStat / 100;
        }
        else {
          tempStat = 0;
        }
        totalSpeed = totalSpeed + (activeCharacter->charEquip.equipmentBoots.speed + tempStat);
        if (TeamCharacterList[0] != nullptr) {
          nextTeamCharacter = TeamCharacterList;
          teamCharPtr = nextTeamCharacter;
          do {
            if ((*nextTeamCharacter != activeCharacter) && (sceneUser = (*teamCharPtr)->sceneClassUser, sceneUser->mainSceneHandler == this->mainSceneHandler)) {
              sceneUser->primarySwitchSingleParam_0x7d23(this->objectListId, 0x0);
            }
            teamCharPtr = teamCharPtr + 1;
            nextTeamCharacter = teamCharPtr;
          } while (*teamCharPtr != nullptr);
        }
      }
    }
    if ((((this->userFlags & UserFlag::RETALIATES) != 0) && (param_3 != (int32_t)0xffffffff)) && (selectedUnitPtr = this->mainSceneHandler->selectedUnits32, *selectedUnitPtr != this || (selectedUnitPtr[1] != nullptr))) {
      this->primarySwitchSingleParam_0x7d02(param_3, 0x0);
    }
    if ((this->userFlags & UserFlag::SIDE_MASK) == UserFlag::SIDE_ENEMY) {
      if (PseudoRng() % 600 >= (((NumericalCharacterStats*)param_2)->ToHit + totalSpeed)) {
        return;
      }
      tempStat = ((NumericalCharacterStats*)param_2)->Power / 10;
      tempValue = ((NumericalCharacterStats*)param_2)->Power - this->numericalCharacterStats.Guard;
      if (tempStat >= tempValue) {
        tempValue = tempStat;
      }
      this->__InlineQueueEvent(param_3);
      this->__InlineQueueEvent(tempValue);
      this->QueueEvent(0x7d15);
      return;
    }
    else {
      if (PseudoRng() % 600 <= (((NumericalCharacterStats*)param_2)->ToHit + totalSpeed)) {
        return;
      }
      if ((activeCharacter == nullptr) || (activeCharacter->charEquip.equipmentArmor.quantity < 0)) {
        armorGuardBonus = 0;
      }
      else {
        armorGuardBonus = activeCharacter->charEquip.equipmentArmor.maxGuard;
        tempStat = activeCharacter->charEquip.equipmentArmor.currentGuard + 1;
        if (tempStat <= armorGuardBonus) {
          armorGuardBonus = tempStat;
        }
        activeCharacter->charEquip.equipmentArmor.currentGuard = armorGuardBonus;
        armorGuardBonus = armorGuardBonus / 100;
      }
      if ((activeCharacter == nullptr) || (activeCharacter->charEquip.equipmentBracer.quantity < 0)) {
        tempStat = 0;
      }
      else {
        tempStat = activeCharacter->charEquip.equipmentBracer.maxGuard;
        tempValue = activeCharacter->charEquip.equipmentBracer.currentGuard + 1;
        if (tempValue <= tempStat) {
          tempStat = tempValue;
        }
        activeCharacter->charEquip.equipmentBracer.currentGuard = tempStat;
        tempStat = tempStat / 100;
      }
      if ((activeCharacter == nullptr) || (activeCharacter->charEquip.equipmentAccessories[0].quantity < 0)) {
        tempValue = 0;
      }
      else {
        tempValue = activeCharacter->charEquip.equipmentAccessories[0].maxGuard;
        guardValue = activeCharacter->charEquip.equipmentAccessories[0].guard + 1;
        if (guardValue <= tempValue) {
          tempValue = guardValue;
        }
        activeCharacter->charEquip.equipmentAccessories[0].guard = tempValue;
        tempValue = tempValue / 100;
      }
      if ((activeCharacter == nullptr) || (activeCharacter->charEquip.equipmentAccessories[1].quantity < 0)) {
        guardValue = 0;
      }
      else {
        guardValue = activeCharacter->charEquip.equipmentAccessories[1].maxGuard;
        minimumDamage = activeCharacter->charEquip.equipmentAccessories[1].guard + 1;
        if (minimumDamage <= guardValue) {
          guardValue = minimumDamage;
        }
        activeCharacter->charEquip.equipmentAccessories[1].guard = guardValue;
        guardValue = guardValue / 100;
      }
      minimumDamage = ((NumericalCharacterStats*)param_2)->Power / 10;
      tempStat = ((NumericalCharacterStats*)param_2)->Power + ((((-guardValue - this->numericalCharacterStats.Guard) - tempValue) - tempStat) - armorGuardBonus);
      if (minimumDamage >= tempStat) {
        tempStat = minimumDamage;
      }
      this->__InlineQueueEvent(param_3);
      this->__InlineQueueEvent(tempStat);
    }
    this->QueueEvent(0x7d15);
  } break;

  case 0x7d33: {
    int32_t actionId;

    if ((this->userFlags & UserFlag::SIDE_MASK) != UserFlag::SIDE_ENEMY) {
      return;
    }

    actionId = this->genericAct->GetActionIndexByName(ListOfResistances[param_3]);
    if ((actionId == -1) || (actionId = *this->genericAct->txtContent[actionId].ptrFrameStart, actionId <= 0)) {
      actionId = 0;
    }
    this->__InlineQueueEvent(-1);
    this->__InlineQueueEvent(((100 - actionId) * param_2) / 100);
    this->QueueEvent(0x7d15);
  } break;

  case 0x7d19: {

    if ((this->voluntaryActionSwitchFlag != 0x7d19) && (this->triggerScriptIdOnTalk != 0)) {
      this->eventCounter = 0;
      this->__InlineQueueEvent(param_3);
      this->__InlineQueueEvent(param_2);
      this->QueueEvent(0x7d1a);
    }
  } break;

  case 0x7d2a: {

    this->eventCounter = 0;
    this->voluntaryActionSwitchFlag = 0x7d19;
    QUEUE_EVENT(param_2);
    QUEUE_EVENT(0x7d1b);
  } break;

  case 0x7d1b: {
    int32_t itemType;
    int32_t itemValue;
    int32_t statIndex;
    int32_t maxValue;
    int32_t newValue;
    SceneClassAniBg_RestoreItemAndSpellcasterAura* particleEffect;
    char errorMessage[16];

    itemType = ItemStruct12k->itemArray[param_2].stats->itemGroup;
    if (itemType != 0) {
      statIndex = 1;
      do {
        switch (itemType) {
        case 1:
          GoldAmount = GoldAmount + (&ItemStruct12k->itemArray[param_2].stats->itemGroup)[statIndex++];
          break;
        case 2:
          itemValue = (&ItemStruct12k->itemArray[param_2].stats->itemGroup)[statIndex++];
          if (this->voluntaryActionSwitchFlag != 0x29b) {
            if (itemValue < 0) {
              itemValue = (this->numericalCharacterStats.MaxHp * itemValue) / 100;
            }
            maxValue = this->numericalCharacterStats.MaxHp;
            newValue = this->numericalCharacterStats.CurrentHp + itemValue;
            if (newValue > maxValue) {
              newValue = maxValue;
            }
            this->numericalCharacterStats.CurrentHp = newValue;
          }
          this->mainSceneHandler->primarySwitchSingleParam(0x7d0a, 0x1e, 0x0);
          particleEffect = new SceneClassAniBg_RestoreItemAndSpellcasterAura(s_re_hp_act, this->floatMultiplier1_pos1, this->floatMultiplier2_pos2);
          this->mainSceneHandler->primarySwitchSingleParam_TriggerObjectInitialization_0x7d27(particleEffect, 0x0);
          break;
        case 3:
          itemValue = (&ItemStruct12k->itemArray[param_2].stats->itemGroup)[statIndex++];
          if (this->voluntaryActionSwitchFlag != 0x29b) {
            if (itemValue < 0) {
              itemValue = (this->numericalCharacterStats.MaxMp * itemValue) / 100;
            }
            maxValue = this->numericalCharacterStats.MaxMp;
            newValue = itemValue + this->numericalCharacterStats.CurrentMp;
            if (newValue <= maxValue) {
              maxValue = newValue;
            }
            this->numericalCharacterStats.CurrentMp = maxValue;
          }
          this->mainSceneHandler->primarySwitchSingleParam(0x7d0a, 0x1e, 0x0);
          particleEffect = new SceneClassAniBg_RestoreItemAndSpellcasterAura(s_re_mp_act, this->floatMultiplier1_pos1, this->floatMultiplier2_pos2);
          this->mainSceneHandler->primarySwitchSingleParam_TriggerObjectInitialization_0x7d27(particleEffect, 0x0);
          break;
        case 4:
          itemValue = (&ItemStruct12k->itemArray[param_2].stats->itemGroup)[statIndex++];
          if (itemValue == 1) {
            if (this->statusCondition == UnitStatusCondition::DarkenedEye) {
              goto label_cure_status_condition;
            }
          }
          else if (itemValue == 2) {
            if (this->statusCondition == UnitStatusCondition::Wander_Confused) {
              goto label_cure_status_condition;
            }
          }
          else if (itemValue == 3) {
            if (this->statusCondition == UnitStatusCondition::Gloomy_Stopped) {
              goto label_cure_status_condition;
            }
          }
          else if ((itemValue == 4) && (this->statusCondition == UnitStatusCondition::DyingRelatesToFlag0x400)) {
          label_cure_status_condition:
            this->statusCondition = UnitStatusCondition::Normal;
            this->eventCounter = 0;
            this->mainSceneHandler->primarySwitchSingleParam_TriggerObjectInitialization_0x7d27(new SceneClassAniBg_RestoreItemAndSpellcasterAura(s_re_dark_act, this->floatMultiplier1_pos1, this->floatMultiplier2_pos2), 0x0);
          }
          break;
        case 5:
          return;
        default:
          sprintf(errorMessage, s_Item__d___d, param_2, itemType);
          WrapperMessageBoxA(errorMessage, s_item_error);
          return;
        }
        itemType = (&ItemStruct12k->itemArray[param_2].stats->itemGroup)[statIndex++];
      } while (itemType != 0);
    }
  } break;

  case 0x7d1c: {
    int32_t characterId;
    int32_t itemTypeId;
    int32_t counter;
    ActiveCharacter* activeCharacter;
    InventoryItemSpell* itemSpell;

    characterId = __InlineGetActiveCharacterIndex(this);
    activeCharacter = TeamCharacterList[characterId];
    if ((activeCharacter != nullptr) && (itemTypeId = activeCharacter->charEquip.ActiveSlots[param_2].typeId, itemTypeId != 0)) {
      itemSpell = (InventoryItemSpell*)(&activeCharacter->charEquip.ActiveSlots[param_2]);
      if ((*itemSpell).quantity > 0) {
        this->mainSceneHandler->mainSceneHandler->primarySwitchSingleParam_TriggerObjectInitialization_0x7d27(new GameWindowSpellcast(this, itemSpell), 0x0);
      }
      else {
        for (counter = 0; counter < 19; counter++) {
          if ((((ItemInventory[counter].equipFlags & ItemFlag::CATEGORY_MASK) == 0) && (ItemInventory[counter].typeId == itemTypeId)) && (0 < ItemInventory[counter].quantity)) {
            this->primarySwitchSingleParam_0x7d1b(ItemInventory[counter].typeId, 0x0);
            ItemInventory[counter].quantity = ItemInventory[counter].quantity + -1;
            return;
          }
        }
        itemSpell->quantity = 0;
        activeCharacter->charEquip.ActiveSlots[param_2].typeId = 0;
      }
    }
  } break;

  case 0x7d05: {
    if ((ItemStruct12k->itemArray[param_2].equipFlags & ItemFlag::COLLECTABLE) == 0) {
      this->primarySwitchSingleParam_0x7d1b(param_2, 0x0);
    }
    else {
      this->mainSceneHandler->primarySwitchSingleParam(0x7d2b, param_2, (intptr_t)0x0);
    }
  } break;

  case 0x7d2b: {
    int32_t counter;
    ActiveCharacter* activeCharacter;
    InventoryItemStruct* item;

    counter = __InlineGetActiveCharacterIndex(this);

    activeCharacter = TeamCharacterList[counter];
    if (activeCharacter != nullptr) {
      item = (InventoryItemStruct*)(&activeCharacter->charEquip.equipmentWeapon + param_3);
      if ((&activeCharacter->charEquip.equipmentWeapon)[param_3].quantity != 0) {
        this->mainSceneHandler->primarySwitchSingleParam(0x7d2c, (intptr_t)item, 0x0);
      }
      this->primarySwitchSingleParam_0x7d37((intptr_t)(InventoryItemStruct*)param_2, (intptr_t)item);
    }
    else {
      for (counter = 0; BenchedCharacterList[counter] != nullptr; counter++) {
        if (BenchedCharacterList[counter]->sceneClassUser == this) {
          break;
        }
      }
      activeCharacter = BenchedCharacterList[counter];
      if (activeCharacter != nullptr) {
        if ((&activeCharacter->charEquip.equipmentWeapon)[param_3].quantity != 0) {
          this->mainSceneHandler->primarySwitchSingleParam(0x7d2c, (intptr_t)(&activeCharacter->charEquip.equipmentWeapon + param_3), 0x0);
        }
        this->primarySwitchSingleParam_0x7d37((intptr_t)(InventoryItemStruct*)param_2, (intptr_t)(InventoryItemStruct*)&(&BenchedCharacterList[counter]->charEquip.equipmentWeapon)[param_3]);
      }
    }
  } break;

  case 0x7d37:
    this->InitializeStarterEquipment_0x7d37(param_2, param_3);
    break;

  case 0x7d41: {
    int32_t eventCounter;
    int32_t orientation;
    PathfindingNode* pathfindinNode;

    if (this->eventCounter > 0) {
      this->eventCounter = this->eventCounter - 1;
      eventCounter = this->queuedEventsArray[this->eventCounter >> 8]->queueEvents[this->eventCounter & 0xff];
    }
    else {
      eventCounter = 0;
    }
    if (eventCounter == 0) {
      if ((this->voluntaryActionSwitchFlag == 0x7d21) && ((this->userFlags & UserFlag::NOT_PUSHABLE) == 0)) {
        for (pathfindinNode = this->pathfindingInputObj->AStarPathfinding_NavigateAroundObjects(this->matrixIndexXTimes16, this->matrixIndexYTimes16, (PseudoRng() % 3) + 3, this->userFlags); pathfindinNode != nullptr; pathfindinNode = pathfindinNode->linkToParentNode) {
          orientation = pathfindinNode->directionFromParent;
          QUEUE_EVENT(orientation);
          QUEUE_EVENT(0x7d04);
        }
        return;
      }
    }
    QUEUE_EVENT(eventCounter);
  } break;

  case 0x7d23: {
    int32_t eventCounter;
    int32_t foundObject;
    if ((*this->mainSceneHandler->selectedUnits32 == this) && (this->mainSceneHandler->selectedUnits32[1] == nullptr)) {
      return;
    }

    if (this->voluntaryActionSwitchFlag == 0x29b) {
      return;
    }

    eventCounter = this->eventCounter;
    if (eventCounter > 0) {
      this->eventCounter = eventCounter - 1;
      eventCounter = this->queuedEventsArray[this->eventCounter >> 8]->queueEvents[this->eventCounter & 0xff];
      if ((eventCounter == 0) || (eventCounter == 0x7d18)) {
        goto label_search_nearby_object;
      }
      QUEUE_EVENT(eventCounter);
      return;
    }
    eventCounter = 0;
  label_search_nearby_object:
    foundObject = this->pathfindingInputObj->FindObjectByFlags(this->floatMultiplier1_pos1, this->floatMultiplier2_pos2, ((int32_t)(this->numericalCharacterStats.Eye * 20) / 100) + 2, this->userFlags);
    if (foundObject != -1) {
      this->eventCounter = 0;
      this->__InlineQueueEvent(0x7d09);
      QUEUE_EVENT(foundObject);
      QUEUE_EVENT(0x7d0f);
      QUEUE_EVENT(0x7d09);
      return;
    }
    QUEUE_EVENT(eventCounter);
  } break;

  case 0x7d06:
    this->CenterCameraOnSelf_0x7d06();
    break;

  case 0x7d07: {
    if (this->mainSceneHandler != nullptr) {
      this->mainSceneHandler->primarySwitchSingleParam(0x7d1a, (intptr_t)(GameWindowBase*)nullptr, 0x0);
      this->mainSceneHandler->primarySwitchSingleParam(0x7d1a, (intptr_t)(GameWindowBase*)this, 0x0);
      this->primarySwitchSingleParam_0x7d06(0x0, 0x0);
    }
  } break;

  case 0x7d1a: {
    SceneHandler* sceneHandler;
    GameWindowBase** selectableUnits;
    int32_t counter;

    if (param_2 == 0x0) {
      sceneHandler = this->mainSceneHandler;
    }
    else {
      sceneHandler = (SceneHandler*)param_2;
    }
    if (ObjectList[this->objectListId].scriptUserFlags & UserFlag::SELECTABLE && sceneHandler != nullptr) {
      selectableUnits = sceneHandler->selectedUnits32;
      for (counter = 0; (selectableUnits[counter] != nullptr && (counter < 30)); counter = counter + 1) {
        if (selectableUnits[counter] == this) {
          return;
        }
      }
      selectableUnits[counter] = this;
      sceneHandler->selectedUnits32[counter + 1] = nullptr;
    }
  } break;

  case 0x7d2e: {

    if (this->mainSceneHandler != nullptr) {
      this->mainSceneHandler->primarySwitchSingleParam_TriggerObjectInitialization_0x7d27(new SceneClassItem(this->floatMultiplier1_pos1, this->floatMultiplier2_pos2, param_2, 0x7700), 0x0);
      this->mainSceneHandler->primarySwitchSingleParam(0x7d18, 0x9, 0x0);
    }
  } break;

  case 0x7d0c: {
    this->primarySwitchSingleParam_PrepareMapForUnit_0x7d12(0x0, 0x0);
    this->voluntaryActionSwitchFlag = 666;
    this->statusInternalTimer = 0;
  } break;

  case 0x7d12: {
    SceneHandler* sceneHandler;
    PathfindingState* allyPathfindingState;
    PathfindingState* pathfindingState;

    if (this->mainSceneHandler != nullptr) {

      this->mainSceneHandler->SetCollisionValueInRectangularRegion(this->floatMultiplier1_pos1, this->floatMultiplier2_pos2, 2, 2, -2);
      if (this->allySupportPathfinding != nullptr) {
        this->allySupportPathfinding->GenerateInitialPathNodes(this->floatMultiplier1_pos1, this->floatMultiplier2_pos2, -1);
        allyPathfindingState = this->allySupportPathfinding;
        if (allyPathfindingState != nullptr) {
          allyPathfindingState->ReturnMemoryPool();

          delete allyPathfindingState;
        }
        this->allySupportPathfinding = nullptr;
      }
      pathfindingState = this->pathfindingInputObj;
      if (pathfindingState != nullptr) {
        pathfindingState->ReturnMemoryPool();

        delete pathfindingState;
        this->pathfindingInputObj = nullptr;
      }
      this->mainSceneHandler->primarySwitchSingleParam_0x7d10((GameWindowBase*)this, 0x0);
      this->mainSceneHandler = nullptr;
      this->voluntaryActionSwitchFlag = 0x7d21;
      this->eventCounter = 0;
    }
  } break;

  case 0x7d22: {
    int32_t teamIndex;
    int32_t resistanceActIndex;
    int32_t totalFireResistance;
    int32_t totalIceResistance;
    int32_t totalWindResistance;
    int32_t totalLandResistance;
    int32_t resistedDamage;
    int32_t rng;
    ActiveCharacter* activeChar;
    CoreActClass* actObject;
    bool isCondition;
#if PATCH_FIX_RESISTANCES != 0
    int32_t totalLightningResistance = 0;
#endif

    teamIndex = __InlineGetActiveCharacterIndex(this);
    activeChar = TeamCharacterList[teamIndex];
    if (activeChar != nullptr) {
      totalFireResistance = activeChar->characterBaseStats->FireResistance;
      totalIceResistance = activeChar->characterBaseStats->IceResistance;
      totalWindResistance = activeChar->characterBaseStats->WindResistance;
      totalLandResistance = activeChar->characterBaseStats->LandResistance;
#if PATCH_FIX_RESISTANCES != 0
      totalLightningResistance = activeChar->characterBaseStats->LightningResistance;
#endif
      if (0 < activeChar->charEquip.equipmentWeapon.quantity) {
        totalFireResistance = totalFireResistance + activeChar->charEquip.equipmentWeapon.resFire;
        totalIceResistance = totalIceResistance + activeChar->charEquip.equipmentWeapon.resIce;
        totalWindResistance = totalWindResistance + activeChar->charEquip.equipmentWeapon.resWind;
        totalLandResistance = totalLandResistance + activeChar->charEquip.equipmentWeapon.resLand;
#if PATCH_FIX_RESISTANCES != 0
        totalLightningResistance = totalLightningResistance + (activeChar->charEquip).equipmentWeapon.resLightning;
#endif
      }
      if (0 < activeChar->charEquip.equipmentArmor.quantity) {
        totalFireResistance = totalFireResistance + activeChar->charEquip.equipmentArmor.resFire;
        totalIceResistance = totalIceResistance + activeChar->charEquip.equipmentArmor.resIce;
        totalWindResistance = totalWindResistance + activeChar->charEquip.equipmentArmor.resWind;
        totalLandResistance = totalLandResistance + activeChar->charEquip.equipmentArmor.resLand;
#if PATCH_FIX_RESISTANCES != 0
        totalLightningResistance = totalLightningResistance + (activeChar->charEquip).equipmentArmor.resLightning;
#endif
      }
      if (0 < activeChar->charEquip.equipmentBracer.quantity) {
        totalLandResistance = totalLandResistance + activeChar->charEquip.equipmentBracer.resLand;
      }
      if (0 < activeChar->charEquip.equipmentBoots.quantity) {
        totalFireResistance = totalFireResistance + activeChar->charEquip.equipmentBoots.resFire;
        totalIceResistance = totalIceResistance + activeChar->charEquip.equipmentBoots.resIce;
        totalWindResistance = totalWindResistance + activeChar->charEquip.equipmentBoots.resWind;
        totalLandResistance = totalLandResistance + activeChar->charEquip.equipmentBoots.resLand;
#if PATCH_FIX_RESISTANCES != 0
        totalLightningResistance = totalLightningResistance + (activeChar->charEquip).equipmentBoots.resLightning;
#endif
      }
      if (0 < activeChar->charEquip.equipmentAccessories[0].quantity) {
        totalLandResistance = totalLandResistance + activeChar->charEquip.equipmentAccessories[0].resLand;
        totalFireResistance = totalFireResistance + activeChar->charEquip.equipmentAccessories[0].resFire;
        totalWindResistance = totalWindResistance + activeChar->charEquip.equipmentAccessories[0].resWind;
        totalIceResistance = totalIceResistance + activeChar->charEquip.equipmentAccessories[0].resIce;
#if PATCH_FIX_RESISTANCES != 0
        totalLightningResistance = totalLightningResistance + (activeChar->charEquip).equipmentAccessories[0].resLightning;
#endif
      }

      if (0 < activeChar->charEquip.equipmentAccessories[1].quantity) {
        totalLandResistance = totalLandResistance + activeChar->charEquip.equipmentAccessories[1].resLand;
        totalFireResistance = totalFireResistance + activeChar->charEquip.equipmentAccessories[1].resFire;
        totalWindResistance = totalWindResistance + activeChar->charEquip.equipmentAccessories[1].resWind;
        totalIceResistance = totalIceResistance + activeChar->charEquip.equipmentAccessories[1].resIce;
#if PATCH_FIX_RESISTANCES != 0
        totalLightningResistance = totalLightningResistance + (activeChar->charEquip).equipmentAccessories[1].resLightning;
#endif
      }
    }
    else {
      actObject = this->genericAct;
      resistanceActIndex = actObject->GetActionIndexByName(s__res_f);
      if ((resistanceActIndex == -1) || (totalFireResistance = *actObject->txtContent[resistanceActIndex].ptrFrameStart, totalFireResistance <= 0)) {
        totalFireResistance = 0;
      }
      resistanceActIndex = actObject->GetActionIndexByName(s__res_i);
      if ((resistanceActIndex == -1) || (totalIceResistance = *actObject->txtContent[resistanceActIndex].ptrFrameStart, totalIceResistance <= 0)) {
        totalIceResistance = 0;
      }
#if PATCH_FIX_RESISTANCES == 0
      this->genericAct->GetActionIndexByName(s__res_li);
#else
      resistanceActIndex = actObject->GetActionIndexByName(s__res_li);
      if ((resistanceActIndex == -1) || (totalLightningResistance = *actObject->txtContent[resistanceActIndex].ptrFrameStart, totalLightningResistance <= 0)) {
        totalLightningResistance = 0;
      }
#endif
      actObject = this->genericAct;
      resistanceActIndex = actObject->GetActionIndexByName(s__res_w);
      if ((resistanceActIndex == -1) || (totalWindResistance = *actObject->txtContent[resistanceActIndex].ptrFrameStart, totalWindResistance <= 0)) {
        totalWindResistance = 0;
      }
      actObject = this->genericAct;
      resistanceActIndex = actObject->GetActionIndexByName(s__res_la);
      if ((resistanceActIndex == -1) || (totalLandResistance = *actObject->txtContent[resistanceActIndex].ptrFrameStart, totalLandResistance <= 0)) {
        totalLandResistance = 0;
      }
    }

    switch (param_3) {
    case 0x1:
      resistedDamage = param_2 - ((totalFireResistance * param_2) / 100);
      resistedDamage = resistedDamage > 0 ? resistedDamage : 0;
      QUEUE_EVENT(-1);
      QUEUE_EVENT(resistedDamage);
      QUEUE_EVENT(0x7d15);
      break;
    case 0x3:
#if PATCH_FIX_RESISTANCES == 0
      resistedDamage = param_2 - ((int32_t)(totalIceResistance * param_2) / 100);
#else
      resistedDamage = param_2 - ((int32_t)(totalLightningResistance * param_2) / 100);
#endif

      resistedDamage = resistedDamage > 0 ? resistedDamage : 0;
      QUEUE_EVENT(-1);
      QUEUE_EVENT(resistedDamage);
      QUEUE_EVENT(0x7d15);
      break;
    case 0x4:
      resistedDamage = param_2 - ((totalWindResistance * param_2) / 100);
      resistedDamage = resistedDamage > 0 ? resistedDamage : 0;
      QUEUE_EVENT(-1);
      QUEUE_EVENT(resistedDamage);
      QUEUE_EVENT(0x7d15);
      break;
    case 0x5:
      resistedDamage = param_2 - ((int32_t)(totalLandResistance * param_2) / 100);
      resistedDamage = resistedDamage > 0 ? resistedDamage : 0;
      QUEUE_EVENT(-1);
      QUEUE_EVENT(resistedDamage);
      QUEUE_EVENT(0x7d15);
      break;
    case 0x6: {
      if (param_2 < 0) {
        param_2 = this->numericalCharacterStats.CurrentHp * param_2 / 100;
      }
      int32_t newHp = param_2 + this->numericalCharacterStats.CurrentHp;
      if (newHp > this->numericalCharacterStats.MaxHp) {
        newHp = this->numericalCharacterStats.MaxHp;
      }
      this->numericalCharacterStats.CurrentHp = newHp;
      break;
    }
    case 0x2:
#if PATCH_FIX_RESISTANCES != 0
      actObject = this->genericAct;
#endif
      resistanceActIndex = actObject->GetActionIndexByName(s__res_i);
      if ((resistanceActIndex == -1) || (*actObject->txtContent[resistanceActIndex].ptrFrameStart < 100)) {
        this->statusCondition = UnitStatusCondition::Frozen_Stopped;
#if PATCH_FIX_RESISTANCES == 0
        this->statusConditionTimeLeft = param_2 << 5;
#else
        resistedDamage = param_2 - ((int32_t)(totalIceResistance * param_2) / 100);
        this->statusConditionTimeLeft = (resistedDamage > 0 ? resistedDamage : 0) << 5;
#endif
      }
      break;
    case 0x7:
      if ((this->userFlags & UserFlag::STATUS_IMMUNE) == 0) {
        this->statusCondition = UnitStatusCondition::Gloomy_Stopped;
        this->statusConditionTimeLeft = param_2 << 5;
      }
      break;
    case 0x8:
      if ((this->userFlags & UserFlag::STATUS_IMMUNE) == 0) {
        this->statusCondition = UnitStatusCondition::Wander_Confused;
        this->statusConditionTimeLeft = param_2 << 5;
      }
      break;
    case 0x9:
      isCondition = this->statusCondition == UnitStatusCondition::Gloomy_Stopped;
      if (isCondition) {
        this->eventCounter = 0;
        this->statusCondition = UnitStatusCondition::Normal;
      }
      break;
    case 0xa:
      isCondition = this->statusCondition == UnitStatusCondition::Wander_Confused;
      if (isCondition) {
        this->eventCounter = 0;
        this->statusCondition = UnitStatusCondition::Normal;
      }
      break;
    case 0xc:
      this->eventCounter = 0;
      this->statusCondition = UnitStatusCondition::Normal;
      break;
    case 0xb: {
      this->numericalCharacterStats.CurrentHp = this->numericalCharacterStats.CurrentHp - (this->numericalCharacterStats.CurrentHp / 2);
      break;
    }
    default:
      if ((this->userFlags & UserFlag::SIDE_MASK) == UserFlag::SIDE_ENEMY) {
        QUEUE_EVENT(-1);
        QUEUE_EVENT(param_2);
        QUEUE_EVENT(0x7d15);
      }
      WrapperMessageBoxA(s_magic, s_debug);
    }
    rng = PseudoRng() & 7;
    QUEUE_EVENT(rng);
    QUEUE_EVENT(0);
    QUEUE_EVENT(0x7d18);
  } break;

  case 0x7d1e: {
    uint32_t level;
    int32_t itemValue;
    InventoryItemStruct* item;
    ActiveCharacter* activeCharacter;
    char* sceneSpriteName;
    int32_t itemLoopCounter;

    if (ExperienceTable_Leveling[4] == 666) {
      float previousLevel = ExpRequirementLevel4;
      for (int32_t tmp = 3; tmp < 72; tmp++) {
        ExperienceTable_Leveling[tmp] = previousLevel;
        previousLevel = ExpIncreasePerLevel * previousLevel;
      }
    }

    this->numericalCharacterStats.Experience = param_2 + this->numericalCharacterStats.Experience;

    level = this->numericalCharacterStats.Level;
    while (((int32_t)level < 72 && (this->numericalCharacterStats.Experience > ExperienceTable_Leveling[level]))) {
      this->numericalCharacterStats.Level = level + 1;
      this->numericalCharacterStats.Power = this->numericalCharacterStats.Power + ((this->numericalCharacterStats.PowerGrowth * 20) / 100);
      this->numericalCharacterStats.ToHit = this->numericalCharacterStats.ToHit + ((this->numericalCharacterStats.ToHitGrowth * 20) / 100);
      this->numericalCharacterStats.Guard = this->numericalCharacterStats.Guard + ((this->numericalCharacterStats.GuardGrowth * 20) / 100);
      this->numericalCharacterStats.Speed = this->numericalCharacterStats.Speed + ((this->numericalCharacterStats.SpeedGrowth * 20) / 100);
      this->numericalCharacterStats.MaxHp = (this->numericalCharacterStats.MaxHp * 108) / 100;
      this->numericalCharacterStats.MaxMp = (this->numericalCharacterStats.MaxMp * 108) / 100;
      this->numericalCharacterStats.CurrentHp = this->numericalCharacterStats.MaxHp;
      this->numericalCharacterStats.CurrentMp = this->numericalCharacterStats.MaxMp;
      this->mainSceneHandler->primarySwitchSingleParam(0x7d0a, 0x49, 0x0);
      this->mainSceneHandler->primarySwitchSingleParam_TriggerObjectInitialization_0x7d27(new SceneClassAniBg_RestoreItemAndSpellcasterAura(s_levelup_act, this->floatMultiplier1_pos1, this->floatMultiplier2_pos2), 0x0);
      level = this->numericalCharacterStats.Level;
      if ((level == 20) || (level == 40)) {
        this->numericalCharacterStats.SpriteOutfitLevel = this->numericalCharacterStats.SpriteOutfitLevel + 1;
        this->numericalCharacterStats.Eye = this->numericalCharacterStats.Eye + 20;

        itemLoopCounter = __InlineGetActiveCharacterIndex(this);
        activeCharacter = TeamCharacterList[itemLoopCounter];
        if (activeCharacter != nullptr) {
          sceneSpriteName = (&ListOfDefaultCharacterStats[activeCharacter->characterId].Battle1)[this->numericalCharacterStats.SpriteOutfitLevel * 2];
          memcpy(this->names, sceneSpriteName, strlen(sceneSpriteName) + 1);
          sceneSpriteName = (&ListOfDefaultCharacterStats[activeCharacter->characterId].Town1)[this->numericalCharacterStats.SpriteOutfitLevel * 2];
          memcpy(this->townSpriteRelated, sceneSpriteName, strlen(sceneSpriteName) + 1);

          this->nameAsAct = nullptr;
          this->primarySwitchSingleParam_CreateControllableUnit_0x7d24(this->mainSceneHandler->mapType, 0x0);
          for (itemLoopCounter = 0; itemLoopCounter < 0x2c; itemLoopCounter++) {
            item = &((InventoryItemStruct*)&activeCharacter->charEquip.equipmentWeapon)[itemLoopCounter];
            if ((((item->equipFlags & ItemFlag::CATEGORY_MASK) == ItemFlag::CATEGORY_SPELL) && (item->aParameter == 2)) && (item->cParameter < 3)) {
              item->typeId = item->typeId + 1;
              item->actOffset = ItemStruct12k->itemArray[item->typeId].actOffset;
#if PATCH_FIX_SPECIAL_UPGRADE != 0
              ItemStatsTemplate* nextTier = ItemStruct12k->itemArray[item->typeId].stats;
              item->cParameter = item->cParameter + 1;
              item->fParameter = nextTier->fParameter;
              item->gParameter = nextTier->gParameter;
              item->hParameter = nextTier->hParameter;
#endif
            }
          }
        }
      }
      level = this->numericalCharacterStats.Level;
    }
  } break;

  case 0x7d13: {

    this->eventCounter = 0;
    this->floatMultiplier2_pos2 = param_3;
    this->floatMultiplier1_pos1 = param_2;
    QUEUE_EVENT(param_3);
    QUEUE_EVENT(param_2);
    QUEUE_EVENT(0x7d1f);

    this->floatTimesMultiplier1 = (float)this->floatMultiplier1_pos1 * GridMultiplier_16;
    this->floatTimesMultiplier2 = (float)this->floatMultiplier2_pos2 * GridMultiplier_16;
  } break;

  case 0x7d38: {
    this->orientation = (uint32_t)param_2;
    QUEUE_EVENT(0x7d28);
  } break;

  case 0x7d3a: {
    int32_t actionIndex;
    int32_t counter;
    int32_t frameCount;

    actionIndex = this->genericAct->GetActionIndexByName((char*)param_2);
    if (actionIndex >= 0) {
      counter = 0;
      frameCount = this->genericAct->GetFrameCountForAction(actionIndex);
      if (0 < frameCount) {
        do {
          QUEUE_EVENT(actionIndex);
          QUEUE_EVENT(0x7d27);
          counter = counter + 1;
          frameCount = this->genericAct->GetFrameCountForAction(actionIndex);
        } while (counter < frameCount);
      }
    }
    this->statusInternalTimer = 0;
  } break;

  case 0x7d3d: {
    ActiveCharacter** benchedCharacters;
    ActiveCharacter** teamCharacters;
    uint32_t stringLength;
    char* sourceString;

    memcpy(&this->numericalCharacterStats, (void*)param_2, sizeof(uint32_t) * 24);
    if (TeamCharacterList[0] != nullptr) {
      teamCharacters = TeamCharacterList;
      benchedCharacters = TeamCharacterList;
      do {
        if ((*benchedCharacters)->sceneClassUser == this) {
          stringLength = strlen((&ListOfDefaultCharacterStats[(*teamCharacters)->characterId].Battle1)[this->numericalCharacterStats.SpriteOutfitLevel * 2]) + 1;
          sourceString = (&ListOfDefaultCharacterStats[(*teamCharacters)->characterId].Battle1)[this->numericalCharacterStats.SpriteOutfitLevel * 2];
          memcpy(this->names, sourceString, stringLength);
          stringLength = strlen((&ListOfDefaultCharacterStats[(*teamCharacters)->characterId].Town1)[this->numericalCharacterStats.SpriteOutfitLevel * 2]) + 1;
          sourceString = (&ListOfDefaultCharacterStats[(*teamCharacters)->characterId].Town1)[this->numericalCharacterStats.SpriteOutfitLevel * 2];
          memcpy(this->townSpriteRelated, sourceString, stringLength);
        }
        teamCharacters = teamCharacters + 1;
        benchedCharacters = teamCharacters;
      } while (*teamCharacters != nullptr);
    }
    if (BenchedCharacterList[0] != nullptr) {
      teamCharacters = BenchedCharacterList;
      benchedCharacters = BenchedCharacterList;
      do {
        if ((*benchedCharacters)->sceneClassUser == this) {
          stringLength = strlen((&ListOfDefaultCharacterStats[(*teamCharacters)->characterId].Battle1)[this->numericalCharacterStats.SpriteOutfitLevel * 2]) + 1;
          sourceString = (&ListOfDefaultCharacterStats[(*teamCharacters)->characterId].Battle1)[this->numericalCharacterStats.SpriteOutfitLevel * 2];
          memcpy(this->names, sourceString, stringLength);
          stringLength = strlen((&ListOfDefaultCharacterStats[(*teamCharacters)->characterId].Town1)[this->numericalCharacterStats.SpriteOutfitLevel * 2]) + 1;
          sourceString = (&ListOfDefaultCharacterStats[(*teamCharacters)->characterId].Town1)[this->numericalCharacterStats.SpriteOutfitLevel * 2];
          memcpy(this->townSpriteRelated, sourceString, stringLength);
        }
        teamCharacters = teamCharacters + 1;
        benchedCharacters = teamCharacters;
      } while (*teamCharacters != nullptr);
    }
  } break;

  case 0x7d36: {
    int32_t characterIndex;
    ActiveCharacter* activeCharacter;
    SceneClassAniBg_RestoreItemAndSpellcasterAura* particleEffect;

    QUEUE_EVENT(0x7d1c);
    characterIndex = __InlineGetActiveCharacterIndex(this);
    activeCharacter = TeamCharacterList[characterIndex];
    if (activeCharacter == nullptr) {
      return;
    }
    if (PointersMagicAnimation[activeCharacter->characterId] == nullptr) {
      return;
    }
    particleEffect = new SceneClassAniBg_RestoreItemAndSpellcasterAura(PointersMagicAnimation[activeCharacter->characterId], this->floatMultiplier1_pos1, this->floatMultiplier2_pos2);
    this->mainSceneHandler->primarySwitchSingleParam(0x7d27, (intptr_t)(GameWindowBase*)particleEffect, 0x0);
  } break;

  case 0x7d34: {
    this->numericalCharacterStats.CurrentHp = this->numericalCharacterStats.MaxHp;
  } break;

  case 0x7d26: {
    if (this->allySupportPathfinding != nullptr) {
      this->allySupportPathfinding->GenerateInitialPathNodes(this->floatMultiplier1_pos1, this->floatMultiplier2_pos2, ((this->numericalCharacterStats.Eye * 20) / 100) + 2);
    }
  } break;

  case 0x7d32:
    this->ResetEventCounter_0x7d32();
    break;

  case 0x7d24: {
    int32_t counter;
    int32_t actionId;
    byte* namePtr;
    CoreActClass* actObject;
    SceneClassUser* worldMapSceneClassUser;
    ObjectWrapper* sceneObjectPtr;
    int32_t* actionPtr;

    if (param_2 == (int32_t)MapType::World) {
      if ((this->userFlags & UserFlag::WORLDMAP_CHARACTER) == 0) {
        counter = 0;
        sceneObjectPtr = ObjectList;
        do {
          if ((sceneObjectPtr->sceneClassObjectPointer != nullptr) && ((sceneObjectPtr->scriptUserFlags & UserFlag::WORLDMAP_CHARACTER) != 0)) {
            return;
          }
          counter = counter + 1;
          sceneObjectPtr = sceneObjectPtr + 1;
        } while (counter < 0x8000);

        worldMapSceneClassUser = new SceneClassUser(this->floatMultiplier1_pos1, this->floatMultiplier2_pos2, s_wtoby_act, UserFlag::WORLDMAP_CHARACTER | UserFlag::APPROACH_ADJACENT | UserFlag::REVEALS_FOG | UserFlag::SELECTABLE | UserFlag::KIND_PARTY | UserFlag::RETALIATES | UserFlag::SIDE_PLAYER, 0, 0);
        this->mainSceneHandler->primarySwitchSingleParam(0x7d27, (intptr_t)(GameWindowBase*)worldMapSceneClassUser, 0x0);
        return;
      }
      param_2 = 0x1;
    }
    if (this->genericAct != nullptr) {
      if (this->nameAsAct != nullptr) {
        counter = strcmp(this->nameAsAct, this->names + (param_2 * 0x10));
        if (counter == 0) {
          return;
        }
      }
    }
    if (this->genericAct != nullptr) {
      delete this->genericAct;
      this->genericAct = nullptr;
    }
    this->nameAsAct = this->names + (param_2 * 0x10);
    this->genericAct = new CoreActClass(this->nameAsAct);
    if (param_3 != 0x0) {
      FillMemory(&this->numericalCharacterStats, sizeof(NumericalCharacterStats), 0);
      int32_t hp = this->genericAct->__InlineGetActionIndexFromName(s__hp);
      this->numericalCharacterStats.MaxHp = hp;
      this->numericalCharacterStats.CurrentHp = hp;
      int32_t mp = this->genericAct->__InlineGetActionIndexFromName(s__mp);
      this->numericalCharacterStats.MaxMp = mp;
      this->numericalCharacterStats.CurrentMp = mp;
      this->numericalCharacterStats.Power = this->genericAct->__InlineGetActionIndexFromName(s__power);
#if PATCH_FIX_MONSTER_TOHIT_SPEED == 0
      this->numericalCharacterStats.ToHit = this->genericAct->__InlineGetActionIndexFromName(s__speed);
      this->numericalCharacterStats.Speed = this->genericAct->__InlineGetActionIndexFromName(s__tohit);
#else
      (this->numericalCharacterStats).ToHit = this->genericAct->__InlineGetActionIndexFromName(s__tohit);
      (this->numericalCharacterStats).Speed = this->genericAct->__InlineGetActionIndexFromName(s__speed);
#endif
      this->numericalCharacterStats.Guard = this->genericAct->__InlineGetActionIndexFromName(s__guard);
      this->numericalCharacterStats.Eye = this->genericAct->__InlineGetActionIndexFromName(s__eye);
      this->numericalCharacterStats.ExpPerKill = this->genericAct->__InlineGetActionIndexFromName(s__addexp);
      this->numericalCharacterStats.Experience = 0;
    }
    this->actStand = this->genericAct->GetActionIndexByName(s_stand);
    this->actWalk = this->genericAct->GetActionIndexByName(s_walk);
    this->act1Natt1 = this->genericAct->GetActionIndexByName(s_1natt1);
    this->act2Natt1 = this->genericAct->GetActionIndexByName(s_2natt1);
    this->act3Natt1 = this->genericAct->GetActionIndexByName(s_3natt1);
    actionPtr = &this->act1Natt2;
    *actionPtr = this->genericAct->GetActionIndexByName(s_1natt2);
    this->act2Natt2 = this->genericAct->GetActionIndexByName(s_2natt2);
    this->act3Natt2 = this->genericAct->GetActionIndexByName(s_3natt2);
    counter = 3;
    do {
      if (actionPtr[-3] < 0) {
        actionId = this->genericAct->GetActionIndexByName(s_natt1);
        actionPtr[-3] = actionId;
      }
      if (*actionPtr < 0) {
        actionId = this->genericAct->GetActionIndexByName(s_natt2);
        *actionPtr = actionId;
      }
      actionPtr = actionPtr + 1;
      counter = counter + -1;
    } while (counter != 0);
    this->actGuard1 = this->genericAct->GetActionIndexByName(s_guard1);
    this->actGuard2 = this->genericAct->GetActionIndexByName(s_guard2);
    this->actDamage = this->genericAct->GetActionIndexByName(s_damage);
    this->actDead = this->genericAct->GetActionIndexByName(s_dead);
    this->actMagic = this->genericAct->GetActionIndexByName(s_magic);
    this->actSpecialAtt = this->genericAct->GetActionIndexByName(s_satt);
    this->halfIndex = this->genericAct->GetFrameCountForAction(this->actWalk) / 2;
    this->currentSolidSpriteFrame = this->genericAct->__InlineGetSolidSpriteFrameForActionWithOrientation(this->actStand, this->orientation - 1, 0);
    this->currentShadowSpriteFrame = this->genericAct->__InlineGetShadowSpriteFrameForActionWithOrientation(this->actStand, this->orientation - 1, 0);
  } break;

  default:
    WrapperMessageBoxA(s_object, s___);
    break;
  }
}
