#include <stdio.h>
#include "HazardClasses/AnimationSpell.hpp"
#include "HazardClasses/AnimationStatusSpell.hpp"
#include "HazardClasses/BloodObject.hpp"
#include "HazardClasses/CoreActClass.hpp"
#include "HazardClasses/EventHandler.hpp"
#include "HazardClasses/GameWindowBase.hpp"
#include "HazardClasses/GridHandler.hpp"
#include "HazardClasses/PathfindingState.hpp"
#include "HazardClasses/SceneClassItem.hpp"
#include "HazardClasses/SceneClassUser.hpp"
#include "HazardClasses/SceneHandler.hpp"
#include "HazardEnums/MapType.hpp"
#include "HazardEnums/SpriteFrameSceneClass.hpp"
#include "HazardEnums/UserFlag.hpp"
#include "HazardExterns/SceneClassUser.hpp"
#include "HazardGlobals.hpp"
#include "HazardInlineFunctions.hpp"
#include "HazardStructs/ActContent.hpp"
#include "HazardStructs/ActiveCharacter.hpp"
#include "HazardStructs/CharacterEquipment.hpp"
#include "HazardStructs/DirectionOffsets.hpp"
#include "HazardStructs/DirectionalTuple.hpp"
#include "HazardStructs/InventoryItemAccessory.hpp"
#include "HazardStructs/InventoryItemArmor.hpp"
#include "HazardStructs/InventoryItemBracer.hpp"
#include "HazardStructs/InventoryItemSharant.hpp"
#include "HazardStructs/InventoryItemStruct.hpp"
#include "HazardStructs/InventoryItemWeapon.hpp"
#include "HazardStructs/ItemReferenceCollection.hpp"
#include "HazardStructs/ItemReferenceStruct.hpp"
#include "HazardStructs/ItemStatsTemplate.hpp"
#include "HazardStructs/NumericalCharacterStats.hpp"
#include "HazardStructs/ObjectWrapper.hpp"
#include "HazardStructs/PathfindingNode.hpp"
#include "HazardStructs/QueueEventContainer.hpp"

#define POP_EVENT_ON_L(obj, out)                                                           \
  do {                                                                                     \
    int32_t popCounter_ = (obj)->eventCounter;                                             \
    if (popCounter_ > 0) {                                                                 \
      popCounter_--;                                                                       \
      (obj)->eventCounter = popCounter_;                                                   \
      (out) = (obj)->queuedEventsArray[popCounter_ >> 8]->queueEvents[popCounter_ & 0xff]; \
    }                                                                                      \
    else {                                                                                 \
      (out) = 0;                                                                           \
    }                                                                                      \
  } while (0)
#define POP_EVENT_ON(obj, out)                                                                             \
  do {                                                                                                     \
    if ((obj)->eventCounter > 0) {                                                                         \
      (obj)->eventCounter = (obj)->eventCounter - 1;                                                       \
      (out) = (obj)->queuedEventsArray[(obj)->eventCounter >> 8]->queueEvents[(obj)->eventCounter & 0xff]; \
    }                                                                                                      \
    else {                                                                                                 \
      (out) = 0;                                                                                           \
    }                                                                                                      \
  } while (0)

#define QUEUE_EVENT_ON(obj, v)                                                                         \
  do {                                                                                                 \
    if ((obj)->queuedEventsArray[(obj)->eventCounter >> 8] == nullptr) {                               \
      (obj)->queuedEventsArray[(obj)->eventCounter >> 8] = new QueueEventContainer;                    \
    }                                                                                                  \
    (obj)->queuedEventsArray[(obj)->eventCounter >> 8]->queueEvents[(obj)->eventCounter & 0xff] = (v); \
    (obj)->eventCounter = (obj)->eventCounter + 1;                                                     \
  } while (0)
#define TILE_CAT2_(a, b) a##b
#define TILE_CAT_(a, b) TILE_CAT2_(a, b)
#define FIRST_BLOCKED_TILE(out, grid, startCol, startRow, excludeValue) \
  do {                                                                  \
    int32_t fbRow_;                                                     \
    int32_t fbCol_;                                                     \
    int32_t fbTile_;                                                    \
    for (fbRow_ = 0; fbRow_ < 2; fbRow_++) {                            \
      for (fbCol_ = 0; fbCol_ < 2; fbCol_++) {                          \
        fbTile_ = (grid)[(startRow) + fbRow_][(startCol) + fbCol_];     \
        if ((fbTile_ >= 0) && (fbTile_ != (excludeValue))) {            \
          (out) = fbTile_;                                              \
          goto TILE_CAT_(fbDone_, __LINE__);                            \
        }                                                               \
      }                                                                 \
    }                                                                   \
    (out) = -1;                                                         \
    TILE_CAT_(fbDone_, __LINE__) :;                                     \
  } while (0)
#define IS_2X2_BLOCKED(out, s, coordX, coordY)                                                            \
  do {                                                                                                    \
    int32_t ibRow_;                                                                                       \
    int32_t ibCol_;                                                                                       \
    for (ibRow_ = 0; ibRow_ < 2; ibRow_++) {                                                              \
      for (ibCol_ = 0; ibCol_ < 2; ibCol_++) {                                                            \
        if ((s)->mainSceneHandler->PaddedGridMap_Collision[(coordY) + ibRow_][(coordX) + ibCol_] == -1) { \
          (out) = 1;                                                                                      \
          goto TILE_CAT_(ibDone_, __LINE__);                                                              \
        }                                                                                                 \
      }                                                                                                   \
    }                                                                                                     \
    (out) = 0;                                                                                            \
    TILE_CAT_(ibDone_, __LINE__) :;                                                                       \
  } while (0)
typedef int32_t ItemSlotEnum;

struct ItemSlot {
  enum Value {
    Weapon = 0,
    Armor = 1,
    Bracer = 2,
    Boots = 3,
    Accessory1 = 4,
    Accessory2 = 5,
  };
};

typedef int32_t ItemAttributeEnum;

struct ItemAttribute {
  enum Value {
    CurrentPower = 5,
    MaxPower = 6,
    CurrentToHit = 7,
    MaxToHit = 8,
    AccessoryCurrentPower = 12,
    AccessoryMaxPower = 13,
  };
};

__forceinline int32_t __InlineIs2x2AreaBlocked(SceneClassUser* sceneClassUser, int32_t coordX, int32_t coordY) {
  int32_t x;
  int32_t y;

  for (y = 0; y < 2; y++) {
    for (x = 0; x < 2; x++) {
      if (sceneClassUser->mainSceneHandler->PaddedGridMap_Collision[coordY + y][coordX + x] == -1) {
        return 1;
      }
    }
  }
  return 0;
}

#define EQUIP_POWER(out, ch, item, curField, maxField)              \
  do {                                                              \
    int32_t maxPower_;                                              \
    int32_t latestPower_;                                           \
    if (((ch) == nullptr) || ((ch)->charEquip.item.quantity < 0)) { \
      (out) = 0x0;                                                  \
    }                                                               \
    else {                                                          \
      maxPower_ = (ch)->charEquip.item.maxField;                    \
      latestPower_ = (ch)->charEquip.item.curField + 1;             \
      if (latestPower_ <= maxPower_) {                              \
        maxPower_ = latestPower_;                                   \
      }                                                             \
      (ch)->charEquip.item.curField = maxPower_;                    \
      (out) = (maxPower_ / 100);                                    \
    }                                                               \
  } while (0)
#define ATTR_POWER(out, ch, itemSlot, curAttr, maxAttr)                                                              \
  do {                                                                                                               \
    int32_t maxPower_;                                                                                               \
    int32_t latestPower_;                                                                                            \
    InventoryItemStruct* item_;                                                                                      \
    if (((ch) == nullptr) || (item_ = &((InventoryItemStruct*)&(ch)->charEquip)[(itemSlot)], item_->quantity < 0)) { \
      (out) = 0x0;                                                                                                   \
    }                                                                                                                \
    else {                                                                                                           \
      maxPower_ = ((ItemAttributeEnum*)item_)[(maxAttr)];                                                            \
      latestPower_ = ((ItemAttributeEnum*)item_)[(curAttr)] + 1;                                                     \
      if (latestPower_ <= maxPower_) {                                                                               \
        maxPower_ = latestPower_;                                                                                    \
      }                                                                                                              \
      ((ItemAttributeEnum*)item_)[(curAttr)] = maxPower_;                                                            \
      (out) = (maxPower_ / 100);                                                                                     \
    }                                                                                                                \
  } while (0)
#define TEAM_CHARACTER(out, s)                                                              \
  do {                                                                                      \
    GameWindowBase* teamUser_ = (s);                                                        \
    int32_t teamIndex_;                                                                     \
    for (teamIndex_ = 0; TeamCharacterList[teamIndex_] != nullptr; teamIndex_++) { \
      if (TeamCharacterList[teamIndex_]->sceneClassUser == teamUser_) {            \
        break;                                                                              \
      }                                                                                     \
    }                                                                                       \
    (out) = TeamCharacterList[teamIndex_];                                         \
  } while (0)
#define CAPPED_POP(out, s, cap)                                                                      \
  do {                                                                                               \
    if ((s)->eventCounter > 0) {                                                                     \
      (s)->eventCounter--;                                                                           \
      (out) = (s)->queuedEventsArray[(s)->eventCounter >> 8]->queueEvents[(s)->eventCounter & 0xff]; \
      if ((out) >= (cap)) {                                                                          \
        (out) = (cap);                                                                               \
      }                                                                                              \
    }                                                                                                \
    else {                                                                                           \
      (out) = 0;                                                                                     \
    }                                                                                                \
  } while (0)
#define SIGN_DIFF(a, b) (((a) != (b)) ? ((((a) <= (b)) - 1) & 2) - 1 : 0)

#define UPDATE_SPRITE_FRAMES(s, act, idx)                                                                                                                                                                                                                                                                                     \
  do {                                                                                                                                                                                                                                                                                                                        \
    CoreActClass* spriteAct_ = (s)->genericAct;                                                                                                                                                                                                                                                                               \
    int32_t maxNumberFrames_;                                                                                                                                                                                                                                                                                                 \
    int32_t spriteFrame_ = (idx);                                                                                                                                                                                                                                                                                             \
    (s)->currentSolidSpriteFrame = (((act) >= 0) && ((maxNumberFrames_ = spriteAct_->txtContent[(act)].numberFrames) > 0)) ? spriteAct_->solidSpriteMap[spriteAct_->txtContent[(act)].ptrFrameStart[(uint16_t)spriteFrame_ % maxNumberFrames_] + ((byte)((s)->orientation - 1) & 7) * spriteAct_->numberSprFrames] : nullptr; \
    (s)->currentShadowSpriteFrame = spriteAct_->GetShadowSpriteForAction((act), spriteFrame_, ((s)->orientation - 1) & 7);                                                                                                                                                                                                    \
  } while (0)

void SceneClassUser::AutonomousSceneClassUserUpdate() {
  SceneHandler* mainSceneHandler;
  int32_t mainSwitchValue;
  int32_t mainValue2;
  UserFlagEnum mainValue3;
  CoreActClass* coreAct;

  SceneClassUser* sceneClassUser = this;

  if ((sceneClassUser->statusCondition != UnitStatusCondition::Normal) && (mainSwitchValue = sceneClassUser->statusConditionTimeLeft, sceneClassUser->statusConditionTimeLeft = mainSwitchValue + -1, mainSwitchValue <= 0)) {
    sceneClassUser->eventCounter = 0;
    sceneClassUser->statusCondition = UnitStatusCondition::Normal;
  }

  mainSwitchValue = sceneClassUser->voluntaryActionSwitchFlag;

  switch (mainSwitchValue) {

  case 0x7d17: {
    UserFlagEnum mainValue3;
    int32_t mainValue2;
    int32_t mainSwitchValue;
    mainValue3 = sceneClassUser->statusInternalTimer;
    sceneClassUser->statusInternalTimer++;
    UPDATE_SPRITE_FRAMES(sceneClassUser, sceneClassUser->actDead, mainValue3);
    mainSwitchValue = sceneClassUser->genericAct->GetFrameCountForAction(sceneClassUser->actDead);
    if (sceneClassUser->statusInternalTimer < mainSwitchValue) {
      return;
    }

    sceneClassUser->mainSceneHandler->SetCollisionValueInRectangularRegion(sceneClassUser->floatMultiplier1_pos1, sceneClassUser->floatMultiplier2_pos2, 2, 2, -2);
    if (((sceneClassUser->userFlags & UserFlag::DROPS_ITEM) != 0) && (mainSwitchValue = sceneClassUser->genericAct->GetActionIndexByName(s__item), 0 <= mainSwitchValue)) {
      coreAct = sceneClassUser->genericAct;
      mainSwitchValue = coreAct->GetActionIndexByName(s__item);
      mainSwitchValue = coreAct->GetFrameCountForAction(mainSwitchValue);
      if (0 < mainSwitchValue) {
        coreAct = sceneClassUser->genericAct;
        mainSwitchValue = coreAct->GetActionIndexByName(s__item);
        mainSwitchValue = coreAct->GetFrameCountForAction(mainSwitchValue);
        mainValue3 = PseudoRng() % mainSwitchValue;
        coreAct = sceneClassUser->genericAct;
        mainValue2 = coreAct->GetActionIndexByName(s__item);

        if ((mainValue2 != -1) && (mainSwitchValue = coreAct->txtContent[mainValue2].ptrFrameStart[mainValue3], 0 < mainSwitchValue)) {
          SceneClassItem* sceneItem = new SceneClassItem(sceneClassUser->floatMultiplier1_pos1, sceneClassUser->floatMultiplier2_pos2, mainSwitchValue, 0x8c0);
          sceneClassUser->mainSceneHandler->primarySwitchSingleParam_TriggerObjectInitialization_0x7d27(sceneItem, 0x0);
        }
      }
    }
    sceneClassUser->statusInternalTimer = 0;
    sceneClassUser->voluntaryActionSwitchFlag = ((~sceneClassUser->userFlags & UserFlag::DROPS_ITEM) | 0xa6800) >> 10;
    if (sceneClassUser->triggerScriptIdOnDeath != 0) {
      sceneClassUser->primarySwitchSingleParam(0x7d06, 0x0, 0x0);
      sceneClassUser->mainSceneHandler->primarySwitchSingleParam(0x7d18, sceneClassUser->triggerScriptIdOnDeath, (intptr_t)(GameWindowBase*)sceneClassUser);
      sceneClassUser->voluntaryActionSwitchFlag = 0x71a;
    }
    {
      ActiveCharacter** slotIterator;
      ActiveCharacter** activeListIterator;
      int32_t teamListIndex;
      ActiveCharacter* currentCharacter;
      ActiveCharacter** teamListIterator;
      int32_t activeSlotCounter;
      SceneClassUser* targetSceneUser;
      int32_t benchedListIndex;

      teamListIndex = 0;
      if (TeamCharacterList[0] != nullptr) {
        teamListIterator = TeamCharacterList;
        currentCharacter = TeamCharacterList[0];
        do {
          if (sceneClassUser == nullptr) {
            targetSceneUser = nullptr;
          }
          else {
            targetSceneUser = sceneClassUser;
          }
          if (currentCharacter->sceneClassUser == targetSceneUser) {
            break;
          }
          currentCharacter = teamListIterator[1];
          teamListIterator = teamListIterator + 1;
          teamListIndex = teamListIndex + 1;
        } while (currentCharacter != nullptr);
      }
      currentCharacter = TeamCharacterList[teamListIndex];
      teamListIterator = TeamCharacterList + teamListIndex;
      if (currentCharacter == nullptr) {
        return;
      }
      activeSlotCounter = 0;
      for (benchedListIndex = 0; benchedListIndex < 5; benchedListIndex++) {
        if (ActiveTeamCharacterSlots[benchedListIndex] == nullptr) {
          if (activeSlotCounter == teamListIndex) {
            ActiveTeamCharacterSlots[benchedListIndex] = currentCharacter;
            break;
          }
          activeSlotCounter = activeSlotCounter + 1;
        }
      }
      benchedListIndex = 0;
      if (BenchedCharacterList[0] != nullptr) {
        activeListIterator = BenchedCharacterList;
        do {
          slotIterator = activeListIterator + 1;
          activeListIterator = activeListIterator + 1;
          benchedListIndex = benchedListIndex + 1;
        } while (*slotIterator != nullptr);
      }
      BenchedCharacterList[benchedListIndex] = currentCharacter;
      BenchedCharacterList[benchedListIndex + 1] = nullptr;
      currentCharacter = TeamCharacterList[teamListIndex + 1];
      *teamListIterator = currentCharacter;
      while (currentCharacter != nullptr) {
        currentCharacter = teamListIterator[2];
        teamListIterator = teamListIterator + 1;
        *teamListIterator = currentCharacter;
      }
      sceneClassUser->numericalCharacterStats.CurrentHp = 1;
      sceneClassUser->numericalCharacterStats.CurrentMp = 1;
      if (TeamCharacterList[0] == nullptr) {
        sceneClassUser->mainSceneHandler->primarySwitchSingleParam(0x7d39, 0x0, 0x0);
      }
      sceneClassUser->primarySwitchSingleParam_PrepareMapForUnit_0x7d12(0x0, 0x0);
    }
    return;
  }

  case 0x7d04:
    mainSwitchValue = sceneClassUser->statusInternalTimer;
    mainValue3 = (sceneClassUser->halfIndex + sceneClassUser->frameIndexRelated) - mainSwitchValue;
    sceneClassUser->statusInternalTimer = mainSwitchValue + -1;

    UPDATE_SPRITE_FRAMES(sceneClassUser, sceneClassUser->actWalk, mainValue3);
    if (0 < sceneClassUser->statusInternalTimer) {
      sceneClassUser->floatTimesMultiplier1 = sceneClassUser->float1 + sceneClassUser->floatTimesMultiplier1;
      sceneClassUser->floatTimesMultiplier2 = sceneClassUser->float2 + sceneClassUser->floatTimesMultiplier2;

      return;
    }
    sceneClassUser->statusInternalTimer = 0;
    sceneClassUser->voluntaryActionSwitchFlag = 0x7d21;
    sceneClassUser->floatTimesMultiplier1 = (float)sceneClassUser->floatMultiplier1_pos1 * GridMultiplier_16;
    sceneClassUser->floatTimesMultiplier2 = (float)sceneClassUser->floatMultiplier2_pos2 * GridMultiplier_16;
    break;

  case 0x71a: {
    int32_t statusCounter;

    statusCounter = sceneClassUser->statusInternalTimer;
    sceneClassUser->statusInternalTimer = statusCounter + 1;
    if (statusCounter <= 0x140) {
      return;
    }

    sceneClassUser->mainSceneHandler->primarySwitchSingleParam(0x7d0c, (intptr_t)(GameWindowBase*)sceneClassUser, 0x0);
  }
    return;

  case 0x29a:
  case 0x29b: {
    int32_t internalTimer;

    internalTimer = sceneClassUser->statusInternalTimer;
    sceneClassUser->statusInternalTimer = internalTimer + 1;
    if (internalTimer <= 0x140) {
      return;
    }
    sceneClassUser->mainSceneHandler->primarySwitchSingleParam(0x7d0c, (intptr_t)(GameWindowBase*)sceneClassUser, 0x0);
  }
    return;

  case 0x7d21:
    break;

  case 0x7d2a:
    if ((MouseButtonClick & 34) == 0) {
      sceneClassUser->eventCounter = 0;
      sceneClassUser->QueueEvent(1);
      sceneClassUser->QueueEvent(0x7d2a);
    }
    break;

  default: {
    char* messageBox1 = s_debug;
    char* messageBox2 = s___;
    WrapperMessageBoxA(messageBox2, messageBox1);
    return;
  }
  }

  mainSwitchValue = sceneClassUser->eventCounter;
  if (mainSwitchValue <= 0) {
  label_handle_combat_case_0:
    {
      int32_t userFlag;
      ActiveCharacter* activeCharacter;
      int32_t isVisible;

      if (sceneClassUser->statusCondition != UnitStatusCondition::Frozen_Stopped) {
        userFlag = sceneClassUser->statusInternalTimer;
        sceneClassUser->statusInternalTimer = userFlag + 1;
        sceneClassUser->SetSpriteFrames(SpriteFrameSceneClassUser::Stand, userFlag);
      }
      userFlag = sceneClassUser->userFlags;
      if (((userFlag & UserFlag::AUTONOMOUS) != 0) &&
          (((userFlag & UserFlag::WAKE_WHEN_VISIBLE) == 0 && ((userFlag & UserFlag::SIDE_MASK) == UserFlag::SIDE_ENEMY || (0x140 <= sceneClassUser->statusInternalTimer))) ||
           ((userFlag & UserFlag::WAKE_WHEN_VISIBLE) != 0 &&
            (isVisible = sceneClassUser->mainSceneHandler->HasVisibleTileInRectangularRegion(sceneClassUser->floatMultiplier1_pos1, sceneClassUser->floatMultiplier2_pos2, 2, 2), isVisible != 0)))) {
        sceneClassUser->statusInternalTimer = 0;
        sceneClassUser->QueueEvent(0x7d11);
      }
      if ((sceneClassUser->userFlags & UserFlag::SIDE_MASK) != UserFlag::SIDE_PLAYER) {

        return;
      }
      if ((*(byte*)&sceneClassUser->statusInternalTimer & 3) != 0) {

        return;
      }
      activeCharacter = ((GameWindowBase*)sceneClassUser)->GetCharacterObject();
      if (activeCharacter == nullptr) {

        return;
      }
      userFlag = Maximum(0, activeCharacter->characterBaseStats->TimeGauge - 1);
      activeCharacter->characterBaseStats->TimeGauge = userFlag;
    }
    return;
  }

  mainValue3 = mainSwitchValue - 1;
  sceneClassUser->eventCounter = mainValue3;
  mainValue2 = sceneClassUser->queuedEventsArray[sceneClassUser->eventCounter >> 8]->queueEvents[sceneClassUser->eventCounter & 0xff];

  switch (mainValue2) {
  case 0x7d08: {
    int32_t mainValue2;
    int32_t mainSwitchValue;
    GameWindowBase* sceneObject;
    int16_t** collisionMap;
    int32_t counter;
    int32_t objectIndex;

    if (mainValue3 > 0) {
      mainValue3 = mainValue3 - 1;
      sceneClassUser->eventCounter = mainValue3;
      objectIndex = sceneClassUser->queuedEventsArray[mainValue3 >> 8]->queueEvents[mainValue3 & 0xff];
      if (objectIndex < 0) {

        return;
      }
    }
    else {
      objectIndex = 0x0;
    }
    sceneObject = ObjectList[objectIndex].sceneClassObjectPointer;
    if (sceneObject == nullptr) {

      return;
    }
    mainSceneHandler = sceneClassUser->mainSceneHandler;
    if (sceneObject->mainSceneHandler != mainSceneHandler) {

      return;
    }
    mainSwitchValue = sceneClassUser->floatMultiplier2_pos2;
    for (counter = 0; counter < 8; counter++) {
      mainValue3 = sceneClassUser->orientation;
      collisionMap = mainSceneHandler->PaddedGridMap_Collision;
      mainValue2 = sceneClassUser->floatMultiplier1_pos1;
      if ((collisionMap[HitRngRelated1[mainValue3].DeltaY1 + mainSwitchValue][(HitRngRelated1[mainValue3].DeltaX1 + mainValue2)] == objectIndex) || (collisionMap[HitRngRelated1[mainValue3].DeltaY2 + mainSwitchValue][(HitRngRelated1[mainValue3].DeltaX2 + mainValue2)] == objectIndex)) {
        sceneObject = ObjectList[objectIndex].sceneClassObjectPointer;
        sceneObject->primarySwitchSingleParam(0x7d04, sceneClassUser->objectListId, 0);
        break;
      }
      sceneClassUser->orientation = (mainValue3 + 1) & 7;
    }
    return;
  }

  case 0x7d09: {
    UserFlagEnum mainValue3;
    int32_t mainValue2;
    int32_t mainSwitchValue;
    int32_t directionIndex;
    int32_t objectIndex;

    mainSwitchValue = sceneClassUser->floatMultiplier2_pos2;
    mainValue2 = sceneClassUser->floatMultiplier1_pos1;
    directionIndex = 0;
    while ((
        (objectIndex = (int32_t)sceneClassUser->mainSceneHandler->PaddedGridMap_Collision[HitRngRelated1[directionIndex].DeltaY1 + mainSwitchValue][(HitRngRelated1[directionIndex].DeltaX1 + mainValue2)], objectIndex < 0 &&
                                                                                                                                                                                                                                  (objectIndex = (int32_t)sceneClassUser->mainSceneHandler->PaddedGridMap_Collision[HitRngRelated1[directionIndex].DeltaY2 + mainSwitchValue][(HitRngRelated1[directionIndex].DeltaX2 + mainValue2)], objectIndex < 0)) ||
        ((mainValue3 = sceneClassUser->userFlags & UserFlag::SIDE_MASK, mainValue3 != UserFlag::SIDE_ENEMY ||
                                                                            ((ObjectList[objectIndex].scriptUserFlags & UserFlag::SIDE_MASK) != UserFlag::SIDE_PLAYER)) &&
         ((mainValue3 != UserFlag::SIDE_PLAYER || ((ObjectList[objectIndex].scriptUserFlags & UserFlag::SIDE_MASK) != UserFlag::SIDE_ENEMY)) && (sceneClassUser->statusCondition != UnitStatusCondition::Wander_Confused))))) {
      directionIndex = directionIndex + 1;
      if (directionIndex >= 8) {

        return;
      }
    }
    QUEUE_EVENT_ON(sceneClassUser, objectIndex);
    sceneClassUser->QueueEvent(0x7d0a);
    return;
  }

  case 0x7d0a: {
    SceneHandler* sceneHandler;
    GameWindowBase* sceneObject;
    GameWindowBase** selectableUnits;
    int32_t coordX;
    int32_t coordY;
    int32_t counter;
    ActiveCharacter* activeCharacter;
    int32_t orientation;
    int32_t objectIndex;

    POP_EVENT_ON(sceneClassUser, objectIndex);
    if (sceneClassUser->statusCondition == UnitStatusCondition::Frozen_Stopped) {

      return;
    }
    if (objectIndex < 0) {

      return;
    }
    sceneObject = ObjectList[objectIndex].sceneClassObjectPointer;
    if (sceneObject == nullptr) {

      return;
    }
    sceneHandler = sceneClassUser->mainSceneHandler;
    if (sceneObject->mainSceneHandler != sceneHandler) {

      return;
    }
    coordY = sceneClassUser->floatMultiplier2_pos2;

    for (counter = 0x0; counter < 8; counter++) {
      orientation = sceneClassUser->orientation;
      coordX = sceneClassUser->floatMultiplier1_pos1;
      if ((sceneHandler->PaddedGridMap_Collision[HitRngRelated1[orientation].DeltaY1 + coordY][(HitRngRelated1[orientation].DeltaX1 + coordX)] == objectIndex) || (sceneHandler->PaddedGridMap_Collision[HitRngRelated1[orientation].DeltaY2 + coordY][(HitRngRelated1[orientation].DeltaX2 + coordX)] == objectIndex)) {
        goto label_check_selected_unit;
      }
      sceneClassUser->orientation = (orientation + 1) & 7;
    }
    return;

  label_check_selected_unit:
    selectableUnits = sceneHandler->selectedUnits32;
    if ((*selectableUnits != (GameWindowBase*)sceneClassUser) || (selectableUnits[1] != nullptr)) {
      QUEUE_EVENT_ON(sceneClassUser, objectIndex);
      sceneClassUser->QueueEvent(0x7d0a);
    }
    sceneObject = ObjectList[objectIndex].sceneClassObjectPointer;
    orientation = (((sceneClassUser->floatMultiplier2_pos2 - sceneObject->matrixIndexYTimes16) * 5) - sceneObject->matrixIndexXTimes16) + 0xc + sceneClassUser->floatMultiplier1_pos1;
    if (orientation < 0) {

      return;
    }
    if (0x19 <= orientation) {
      return;
    }

    if ((orientation & 1) == 0) {
      sceneClassUser->orientation = MovementLookupTable2[orientation];

      TEAM_CHARACTER(activeCharacter, sceneClassUser);

      if (((activeCharacter != nullptr) && (coordY = (uint32_t)(0 < activeCharacter->charEquip.equipmentSharants[5].quantity) + (uint32_t)(0 < activeCharacter->charEquip.equipmentSharants[4].quantity) + (uint32_t)(0 < activeCharacter->charEquip.equipmentSharants[3].quantity) + (uint32_t)(0 < activeCharacter->charEquip.equipmentSharants[2].quantity) + (uint32_t)(0 < activeCharacter->charEquip.equipmentSharants[1].quantity) + (uint32_t)(0 < activeCharacter->charEquip.equipmentSharants[0].quantity) + activeCharacter->characterBaseStats->Barrage, 4 <= coordY)) && (orientation = PseudoRng(), orientation % 20 <= coordY)) {
        QUEUE_EVENT_ON(sceneClassUser, coordY / 2);
        sceneClassUser->QueueEvent(1);
        sceneClassUser->QueueEvent(0x7d26);
        return;
      }

      if ((UserFlag::AI_CASTER_3 <= (sceneClassUser->userFlags & UserFlag::AI_TYPE_MASK)) && (orientation = PseudoRng(), orientation % 5 <= (int32_t)((sceneClassUser->userFlags & UserFlag::AI_TYPE_MASK) - 0x80001) >> 0x12)) {
        QUEUE_EVENT_ON(sceneClassUser, objectIndex);
        sceneClassUser->QueueEvent(0x7d14);
        return;
      }

      sceneClassUser->__InlineQueueEvent(PseudoRng() % 3);
      sceneClassUser->QueueEvent(0);
      sceneClassUser->QueueEvent(0x7d0b);
    }
    else {
      if ((sceneClassUser->userFlags & UserFlag::SIDE_MASK) == UserFlag::SIDE_ENEMY) {
        sceneClassUser->__InlineQueueEvent((PseudoRng() & 7) + 8);
        sceneClassUser->QueueEvent(0);
        sceneClassUser->QueueEvent(0x7d18);
      }
      sceneClassUser->__InlineQueueEvent(MovementLookupTable1[orientation]);
      sceneClassUser->QueueEvent(0x7d04);
      return;
    }
    return;
  }

  case 0x7d0b: {
    int32_t frameIndex;
    int32_t nextFrameIndex;
    int32_t maxFrameIndex;
    int32_t actionType;

    POP_EVENT_ON(sceneClassUser, frameIndex);
    POP_EVENT_ON(sceneClassUser, actionType);
    UPDATE_SPRITE_FRAMES(sceneClassUser, (&sceneClassUser->act1Natt1)[actionType], frameIndex);

    nextFrameIndex = frameIndex + 1;
    maxFrameIndex = sceneClassUser->genericAct->GetFrameCountForAction((&sceneClassUser->act1Natt1)[actionType]);
    if (nextFrameIndex >= maxFrameIndex) {
      QUEUE_EVENT_ON(sceneClassUser, actionType);
      sceneClassUser->QueueEvent(0);
      sceneClassUser->QueueEvent(0x7d0c);
      QUEUE_EVENT_ON(sceneClassUser, 0x7d0d);
      return;
    }
    QUEUE_EVENT_ON(sceneClassUser, actionType);
    sceneClassUser->QueueEvent(nextFrameIndex);
    sceneClassUser->QueueEvent(0x7d0b);
    break;
  }

  case 0x7d0d: {

    GameWindowBase* sceneObject;
    uint32_t userFlag;
    int32_t powerArmor;
    int32_t powerAccessory2;
    int32_t powerAccessory1;
    int32_t totalPower;
    int32_t powerBracer;
    int32_t orientation;
    int32_t powerWeapon;
    int32_t collisionValue;
    ActiveCharacter* activeCharacter;

    orientation = sceneClassUser->orientation;
    int32_t coordY = sceneClassUser->floatMultiplier2_pos2;
    int32_t coordX = sceneClassUser->floatMultiplier1_pos1;

    collisionValue = sceneClassUser->mainSceneHandler->PaddedGridMap_Collision[HitRngRelated1[orientation].DeltaY1 + coordY][HitRngRelated1[orientation].DeltaX1 + coordX];
    if ((collisionValue < 0) && (collisionValue = sceneClassUser->mainSceneHandler->PaddedGridMap_Collision[HitRngRelated1[orientation].DeltaY2 + coordY][(HitRngRelated1[orientation].DeltaX2 + coordX)], collisionValue < 0)) {
      return;
    }

    TEAM_CHARACTER(activeCharacter, sceneClassUser);
    EQUIP_POWER(powerWeapon, activeCharacter, equipmentWeapon, currentPower, maxPower);
    EQUIP_POWER(powerArmor, activeCharacter, equipmentArmor, currentPower, maxPower);
    EQUIP_POWER(powerBracer, activeCharacter, equipmentBracer, currentPower, maxPower);
    ATTR_POWER(powerAccessory1, activeCharacter, ItemSlot::Accessory1, ItemAttribute::AccessoryCurrentPower, ItemAttribute::AccessoryMaxPower);
    ATTR_POWER(powerAccessory2, activeCharacter, ItemSlot::Accessory2, ItemAttribute::AccessoryCurrentPower, ItemAttribute::AccessoryMaxPower);
    totalPower = powerBracer + powerWeapon + powerArmor + powerAccessory2 + powerAccessory1;

    ATTR_POWER(powerArmor, activeCharacter, ItemSlot::Weapon, ItemAttribute::CurrentToHit, ItemAttribute::MaxToHit);
    ATTR_POWER(powerBracer, activeCharacter, ItemSlot::Armor, ItemAttribute::CurrentToHit, ItemAttribute::MaxToHit);

    sceneClassUser->numericalCharacterStats.Power = sceneClassUser->numericalCharacterStats.Power + totalPower;
    sceneClassUser->numericalCharacterStats.ToHit = sceneClassUser->numericalCharacterStats.ToHit + powerArmor + powerBracer;

    sceneObject = ObjectList[collisionValue].sceneClassObjectPointer;
    sceneObject->primarySwitchSingleParam_0x7d03(&sceneClassUser->numericalCharacterStats, sceneClassUser->objectListId);
    userFlag = sceneClassUser->userFlags;
    sceneClassUser->numericalCharacterStats.Power = sceneClassUser->numericalCharacterStats.Power - totalPower;
    sceneClassUser->numericalCharacterStats.ToHit = sceneClassUser->numericalCharacterStats.ToHit - (powerArmor + powerBracer);
    if ((userFlag & UserFlag::SIDE_MASK) != UserFlag::SIDE_PLAYER) {
      return;
    }
    sceneClassUser->mainSceneHandler->primarySwitchSingleParam_PlaySoundEffect_0x7d0a(__InlineGetSoundEffectIndex(sceneClassUser->genericAct, (PseudoRng() & 1) + 2), sceneClassUser);
    return;
  }

  case 0x7d0c: {
    int32_t mainValue2;
    int32_t attackFrameCount;
    int32_t attackFrameIndex;
    POP_EVENT_ON(sceneClassUser, attackFrameCount);
    POP_EVENT_ON(sceneClassUser, attackFrameIndex);
    UPDATE_SPRITE_FRAMES(sceneClassUser, (&sceneClassUser->act1Natt2)[attackFrameIndex], attackFrameCount);
    mainValue2 = sceneClassUser->genericAct->GetFrameCountForAction((&sceneClassUser->act1Natt2)[attackFrameIndex]);
    if ((attackFrameCount + 1) >= mainValue2) {
      return;
    }
    QUEUE_EVENT_ON(sceneClassUser, attackFrameIndex);
    sceneClassUser->QueueEvent(attackFrameCount + 1);
    sceneClassUser->QueueEvent(0x7d0c);
    return;
  }

  case 0x7d0f: {
    GameWindowBase* targetUser;
    int32_t coordX;
    int32_t coordY;
    int32_t coord1;
    int32_t deltaCoord2;
    int32_t counter;
    int32_t objectIndex;
    int32_t rng;

    POP_EVENT_ON(sceneClassUser, objectIndex);

    if ((sceneClassUser->statusCondition == UnitStatusCondition::Wander_Confused) && (rng = PseudoRng(), (rng & 1) == 0)) {
      return;
    }
    if (objectIndex < 0) {
      return;
    }

    targetUser = ObjectList[objectIndex].sceneClassObjectPointer;
    if (targetUser == nullptr) {
      return;
    }
    if (targetUser->mainSceneHandler != sceneClassUser->mainSceneHandler) {
      return;
    }
    coordX = targetUser->matrixIndexXTimes16;
    coordY = targetUser->matrixIndexYTimes16;
    int32_t diffX = SIGN_DIFF(sceneClassUser->floatMultiplier1_pos1, targetUser->matrixIndexXTimes16);
    int32_t diffY = SIGN_DIFF(sceneClassUser->floatMultiplier2_pos2, targetUser->matrixIndexYTimes16);
    while (
        (diffX != DirectionalTuples[OrientationRelated].rng1 || diffY != DirectionalTuples[OrientationRelated].rng2) &&
        (sceneClassUser->floatMultiplier1_pos1 != coordX + (DirectionalTuples[OrientationRelated].rng1 * 2) || (sceneClassUser->floatMultiplier2_pos2 != coordY + (DirectionalTuples[OrientationRelated].rng2 * 2)))) {
      OrientationRelated = (OrientationRelated + 1) & 7;
    }

    for (counter = 0; counter < 8; counter++) {
      coord1 = coordX + (DirectionalTuples[OrientationRelated].rng1 * 2);
      deltaCoord2 = DirectionalTuples[OrientationRelated].rng2 * 2;
      if ((sceneClassUser->floatMultiplier1_pos1 != coord1) || (sceneClassUser->floatMultiplier2_pos2 != coordY + deltaCoord2)) {
        FIRST_BLOCKED_TILE(rng, sceneClassUser->mainSceneHandler->PaddedGridMap_Collision, coord1, coordY + deltaCoord2, sceneClassUser->objectListId);
        if (rng != -1) {
          goto label_rotate_orientation;
        }
        if (__InlineIs2x2AreaBlocked(sceneClassUser, coord1, coordY + deltaCoord2)) {
          goto label_rotate_orientation;
        }

        sceneClassUser->pathfindingInputObj->SetStartAndTargetCoordinates(sceneClassUser->floatMultiplier1_pos1, sceneClassUser->floatMultiplier2_pos2, coordX + (DirectionalTuples[OrientationRelated].rng1 * 2), coordY + deltaCoord2);
        if (sceneClassUser->voluntaryActionSwitchFlag != 0x7d23) {
          QUEUE_EVENT_ON(sceneClassUser, objectIndex);
          sceneClassUser->QueueEvent(0x7d0f);
        }
        QUEUE_EVENT_ON(sceneClassUser, objectIndex);
        sceneClassUser->QueueEvent(0);
        sceneClassUser->QueueEvent(0x7d10);
      }
      break;

    label_rotate_orientation:
      OrientationRelated = (OrientationRelated - 1) & 7;
    }
    if (counter < 8) {
      return;
    }
    QUEUE_EVENT_ON(sceneClassUser, coordY);
    sceneClassUser->QueueEvent(coordX);
    sceneClassUser->QueueEvent(0x7d00);
    return;
  }

  case 0x7d10: {
    PathfindingNode* pathfindingNode;
    int32_t objectIndex;
    int32_t actionState;

    POP_EVENT_ON(sceneClassUser, actionState);
    POP_EVENT_ON(sceneClassUser, objectIndex);

    if (actionState < 0x20) {
      pathfindingNode = sceneClassUser->pathfindingInputObj->FindPath_AvoidWallsAndUnits();
      if (pathfindingNode != nullptr) {
        actionState = (int32_t)pathfindingNode->pathCostToThisNode / 3;
        if (actionState < 3) {
          actionState = 3;
        }
        actionState = pathfindingNode->pathCostToThisNode - actionState;
        do {
          if (actionState < 0) {
            for (; pathfindingNode != nullptr; pathfindingNode = pathfindingNode->linkToParentNode) {
              sceneClassUser->__InlineQueueEvent(*(&pathfindingNode->directionFromParent));
              sceneClassUser->QueueEvent(0x7d04);
            }

            return;
          }
          pathfindingNode = pathfindingNode->linkToParentNode;
          actionState = actionState + -1;
        } while (pathfindingNode != nullptr);

        return;
      }
      if (actionState >= 8) {
        int32_t standFrame = actionState - 8;
        UPDATE_SPRITE_FRAMES(sceneClassUser, sceneClassUser->actStand, standFrame);
      }
      QUEUE_EVENT_ON(sceneClassUser, objectIndex);
      sceneClassUser->QueueEvent(actionState + 1);
      sceneClassUser->QueueEvent(0x7d10);
      return;
    }
    if (sceneClassUser->eventCounter <= 0) {
      return;
    }
    sceneClassUser->eventCounter--;
    actionState = sceneClassUser->queuedEventsArray[sceneClassUser->eventCounter >> 8]->queueEvents[sceneClassUser->eventCounter & 0xff];

    if (actionState == 0x7d07) {
      if ((sceneClassUser->userFlags & UserFlag::SIDE_MASK) == UserFlag::SIDE_ENEMY) {
        return;
      }
      if (ObjectList[objectIndex].sceneClassObjectPointer == nullptr) {
        return;
      }
      if ((ObjectList[objectIndex].scriptUserFlags & UserFlag::SIDE_MASK) == UserFlag::SIDE_ENEMY) {
        return;
      }
      QUEUE_EVENT_ON(sceneClassUser, objectIndex);
      sceneClassUser->QueueEvent(0x7d07);
      QUEUE_EVENT_ON(sceneClassUser, PseudoRng() & 7);
      sceneClassUser->QueueEvent(0);
      sceneClassUser->QueueEvent(0x7d18);

      return;
    }
    if (actionState == 0) {

      return;
    }
    sceneClassUser->__InlineQueueEvent(actionState);
    return;
  }

  case 0x7d11: {
    int32_t filteredFlag;

    if (sceneClassUser->statusCondition == UnitStatusCondition::Frozen_Stopped) {
      return;
    }
    mainValue3 = sceneClassUser->userFlags;
    filteredFlag = mainValue3 & UserFlag::AI_TYPE_MASK;
    switch (filteredFlag) {
    case UserFlag::AI_GUARD:
      QUEUE_EVENT_ON(sceneClassUser, 0x7d12);
      return;
    case UserFlag::AI_WANDERER:
      QUEUE_EVENT_ON(sceneClassUser, 0x7d13);
      return;
    case UserFlag::AI_HUNTER:
      if (sceneClassUser->voluntaryActionSwitchFlag != 0x7d23) {
        mainSwitchValue = sceneClassUser->pathfindingInputObj->FindObjectByFlags(sceneClassUser->floatMultiplier1_pos1, sceneClassUser->floatMultiplier2_pos2, ((int32_t)(sceneClassUser->numericalCharacterStats.Eye * 0x14) / 100) + 2, mainValue3);
      }
      else {
        mainSwitchValue = sceneClassUser->pathfindingInputObj->SearchForNearestObject(sceneClassUser->floatMultiplier1_pos1, sceneClassUser->floatMultiplier2_pos2, ((int32_t)(sceneClassUser->numericalCharacterStats.Eye * 0x14) / 100) + 2, mainValue3, sceneClassUser->objectListId);
      }

      if (mainSwitchValue != -1) {
        QUEUE_EVENT_ON(sceneClassUser, 0x7d09);
        sceneClassUser->__InlineQueueEvent(mainSwitchValue);
        sceneClassUser->QueueEvent(0x7d0f);
        QUEUE_EVENT_ON(sceneClassUser, 0x7d09);
        return;
      }
      else {
        QUEUE_EVENT_ON(sceneClassUser, 0x7d13);
        return;
      }
    case UserFlag::AI_CASTER_3:
    case UserFlag::AI_CASTER_4:
    case UserFlag::AI_CASTER_5:
      break;
    default:
      return;
    }
    if (sceneClassUser->voluntaryActionSwitchFlag != 0x7d23) {
      mainSwitchValue = sceneClassUser->pathfindingInputObj->FindObjectByFlags(sceneClassUser->floatMultiplier1_pos1, sceneClassUser->floatMultiplier2_pos2, ((int32_t)(sceneClassUser->numericalCharacterStats.Eye * 0x14) / 100) + 2, mainValue3);
    }
    else {
      mainSwitchValue = sceneClassUser->pathfindingInputObj->SearchForNearestObject(sceneClassUser->floatMultiplier1_pos1, sceneClassUser->floatMultiplier2_pos2, ((int32_t)(sceneClassUser->numericalCharacterStats.Eye * 0x14) / 100) + 2, mainValue3, sceneClassUser->objectListId);
    }
    if (mainSwitchValue != -1) {
      int32_t rng = PseudoRng();
      if ((rng % 5) <= ((sceneClassUser->userFlags & UserFlag::AI_TYPE_MASK) - 0x80001) >> 0x12) {
        QUEUE_EVENT_ON(sceneClassUser, 0x7d09);
        QUEUE_EVENT_ON(sceneClassUser, mainSwitchValue);
        sceneClassUser->QueueEvent(0x7d0f);
        QUEUE_EVENT_ON(sceneClassUser, 0x7d09);
        QUEUE_EVENT_ON(sceneClassUser, 0x20);
        sceneClassUser->QueueEvent(0);
        sceneClassUser->QueueEvent(0x7d18);
        break;
      }
      QUEUE_EVENT_ON(sceneClassUser, mainSwitchValue);
      sceneClassUser->QueueEvent(0x7d14);
      return;
    }
    QUEUE_EVENT_ON(sceneClassUser, 0x60);
    sceneClassUser->QueueEvent(0);
    sceneClassUser->QueueEvent(0x7d18);

    return;
  }

  case 0x7d12: {
    UserFlagEnum mainValue3;
    if (sceneClassUser->statusCondition == UnitStatusCondition::Wander_Confused) {
      mainValue3 = sceneClassUser->userFlags;
    }
    else {
      mainValue3 = sceneClassUser->userFlags;
    }
    mainSwitchValue = sceneClassUser->pathfindingInputObj->FindObjectByFlags(sceneClassUser->floatMultiplier1_pos1, sceneClassUser->floatMultiplier2_pos2, ((int32_t)(sceneClassUser->numericalCharacterStats.Eye * 20) / 100) + 2, mainValue3);
    if (mainSwitchValue >= 0) {
      sceneClassUser->__InlineQueueEvent(0x7d09);
      sceneClassUser->__InlineQueueEvent(mainSwitchValue);
      sceneClassUser->QueueEvent(0x7d0f);
      QUEUE_EVENT_ON(sceneClassUser, 0x7d09);
      return;
    }

    QUEUE_EVENT_ON(sceneClassUser, 0x7d11);
    int32_t rng = PseudoRng() % 16;
    sceneClassUser->QueueEvent(rng + 0x20);
    sceneClassUser->QueueEvent(0);
    sceneClassUser->QueueEvent(0x7d18);

    return;
  }
  case 0x7d04: {
    GameWindowBase* sceneObject;
    int32_t localEventCounter;
    int32_t secondEventCounter;
    int32_t actionIndexRelated;
    int32_t* localCounter;
    int32_t userFlags;
    int32_t coordY;
    UnitStatusConditionEnum statusCondition;
    int32_t collisionStatus;
    int32_t coordY_2;
    int32_t value;
    int32_t loopCounter;
    int32_t* loopPtr;
    int32_t localArray[100];

    POP_EVENT_ON(sceneClassUser, value);
    statusCondition = sceneClassUser->statusCondition;
    sceneClassUser->orientation = value;
    if (statusCondition == UnitStatusCondition::Frozen_Stopped) {
      return;
    }
    if (statusCondition == UnitStatusCondition::Gloomy_Stopped) {
      return;
    }

    coordY = sceneClassUser->floatMultiplier2_pos2;
    FIRST_BLOCKED_TILE(collisionStatus, sceneClassUser->mainSceneHandler->PaddedGridMap_Collision, DirectionalTuples[value].rng1 + sceneClassUser->floatMultiplier1_pos1, DirectionalTuples[value].rng2 + coordY, sceneClassUser->objectListId);
    if (collisionStatus >= 0) {
      userFlags = sceneClassUser->userFlags;
      if (((userFlags & 8) == 1) && ((userFlags = userFlags & UserFlag::SIDE_MASK, userFlags == UserFlag::SIDE_ENEMY && ((ObjectList[collisionStatus].scriptUserFlags & UserFlag::SIDE_MASK) == UserFlag::SIDE_PLAYER)) || (userFlags == UserFlag::SIDE_PLAYER && ((ObjectList[collisionStatus].scriptUserFlags & UserFlag::SIDE_MASK) == UserFlag::SIDE_ENEMY)))) {
        sceneClassUser->eventCounter = 0;
        sceneClassUser->QueueEvent(collisionStatus);
        sceneClassUser->QueueEvent(0x7d0a);
        return;
      }

      sceneClassUser->QueueEvent(value);
      sceneClassUser->QueueEvent(0x7d04);
      coordY_2 = sceneClassUser->floatMultiplier2_pos2;
      value = sceneClassUser->floatMultiplier1_pos1;
      loopPtr = localArray;
      loopCounter = 0;
      for (;;) {
        coordY = sceneClassUser->eventCounter;
        if (coordY <= 0) {
          actionIndexRelated = 0;
          break;
        }
        localEventCounter = coordY + -1;
        sceneClassUser->eventCounter = localEventCounter;
        actionIndexRelated = sceneClassUser->queuedEventsArray[localEventCounter >> 8]->queueEvents[localEventCounter & 0xff];
        if (actionIndexRelated != 0x7d04) {
          break;
        }
        if (localEventCounter > 0) {
          secondEventCounter = localEventCounter - 1;
          sceneClassUser->eventCounter = secondEventCounter;
          coordY = sceneClassUser->queuedEventsArray[secondEventCounter >> 8]->queueEvents[secondEventCounter & 0xff];
        }
        else {
          coordY = 0;
        }
        value = value + DirectionalTuples[coordY].rng1;
        *loopPtr = coordY;
        coordY_2 = coordY_2 + DirectionalTuples[coordY].rng2;
        FIRST_BLOCKED_TILE(userFlags, sceneClassUser->mainSceneHandler->PaddedGridMap_Collision, value, coordY_2, sceneClassUser->objectListId);
        if (userFlags == -1) {
          value = loopCounter + 1;
          if ((sceneClassUser->userFlags & UserFlag::SIDE_MASK) != UserFlag::SIDE_ENEMY) {
            sceneObject = ObjectList[collisionStatus].sceneClassObjectPointer;
            coordY = sceneClassUser->orientation;
            sceneObject->primarySwitchSingleParam(0x7d41, (DirectionalTuples[coordY].rng1 + sceneClassUser->floatMultiplier1_pos1), (DirectionalTuples[coordY].rng2 + sceneClassUser->floatMultiplier2_pos2));
          }

          for (localCounter = localArray + loopCounter; value > 0; value--, localCounter--) {
            sceneClassUser->QueueEvent(*localCounter);
            sceneClassUser->QueueEvent(0x7d04);
          }

          sceneClassUser->QueueEvent(0);
          sceneClassUser->QueueEvent(0x7d05);
          sceneClassUser->QueueEvent((PseudoRng() & 7) + 4);
          sceneClassUser->QueueEvent(0);
          sceneClassUser->QueueEvent(0x7d18);
          return;
        }
        loopCounter = loopCounter + 1;
        loopPtr = loopPtr + 1;
      }
      QUEUE_EVENT_ON(sceneClassUser, actionIndexRelated);
      return;
    }

    if (__InlineIs2x2AreaBlocked(sceneClassUser, DirectionalTuples[value].rng1 + sceneClassUser->floatMultiplier1_pos1, DirectionalTuples[value].rng2 + sceneClassUser->floatMultiplier2_pos2)) {
      sceneClassUser->eventCounter = 0;
      sceneClassUser->QueueEvent((PseudoRng() & 0xf) + 4);
      sceneClassUser->QueueEvent(0);
      sceneClassUser->QueueEvent(0x7d18);
      return;
    }
    actionIndexRelated = sceneClassUser->halfIndex;
    sceneClassUser->statusInternalTimer = actionIndexRelated;
    sceneClassUser->frameIndexRelated = actionIndexRelated - sceneClassUser->frameIndexRelated;
    sceneClassUser->voluntaryActionSwitchFlag = 0x7d04;
    sceneClassUser->float1 = ((float)DirectionalTuples[value].rng1 * GridMultiplier_16) / (float)actionIndexRelated;
    sceneClassUser->float2 = ((float)DirectionalTuples[value].rng2 * GridMultiplier_16) / (float)actionIndexRelated;
    sceneClassUser->mainSceneHandler->SetCollisionValueInRectangularRegion(sceneClassUser->floatMultiplier1_pos1, coordY, 2, 2, -2);

    int32_t orientation = sceneClassUser->orientation;
    int32_t newCoordY = sceneClassUser->floatMultiplier2_pos2 + DirectionalTuples[orientation].rng2;
    sceneClassUser->floatMultiplier2_pos2 = newCoordY;
    int32_t newCoordX = sceneClassUser->floatMultiplier1_pos1 + DirectionalTuples[orientation].rng1;
    sceneClassUser->floatMultiplier1_pos1 = newCoordX;
    sceneClassUser->mainSceneHandler->SetCollisionValueInRectangularRegion(newCoordX, newCoordY, 2, 2, (int16_t)sceneClassUser->objectListId);
    sceneClassUser->UpdateObjectOnGrid(sceneClassUser->floatMultiplier1_pos1 << 4, sceneClassUser->floatMultiplier2_pos2 << 4);
    sceneClassUser->primarySwitchSingleParam_0x7d26(NULL, NULL);
  }
    return;

  case 0x7d05: {
    int32_t coord1;
    int32_t eventValue;
    int32_t direction;
    int32_t cellValueRange;
    int32_t targetCellValue;
    int32_t coord2;
    int32_t currentOrientation;

    POP_EVENT_ON(sceneClassUser, targetCellValue);
    UPDATE_SPRITE_FRAMES(sceneClassUser, sceneClassUser->actStand, targetCellValue);

    if (targetCellValue < 0x10) {
      currentOrientation = sceneClassUser->orientation;
      if ((__InlineFirstBlockedTileInRect(sceneClassUser->mainSceneHandler->PaddedGridMap_Collision, DirectionalTuples[currentOrientation].rng1 + sceneClassUser->floatMultiplier1_pos1, DirectionalTuples[currentOrientation].rng2 + sceneClassUser->floatMultiplier2_pos2, 2, 2, sceneClassUser->objectListId) != -1)) {
        sceneClassUser->QueueEvent(targetCellValue + 1);
        sceneClassUser->QueueEvent(0x7d05);
      }
      return;
    }
    coord1 = sceneClassUser->floatMultiplier1_pos1;
    coord2 = sceneClassUser->floatMultiplier2_pos2;

    while (sceneClassUser->eventCounter > 0) {
      sceneClassUser->eventCounter--;
      eventValue = sceneClassUser->queuedEventsArray[sceneClassUser->eventCounter >> 8]->queueEvents[sceneClassUser->eventCounter & 0xff];
      if (eventValue == 0x7d04) {
        POP_EVENT_ON(sceneClassUser, direction);
        coord2 = coord2 + DirectionalTuples[direction].rng2;
        coord1 = coord1 + DirectionalTuples[direction].rng1;

        if ((__InlineFirstBlockedTileInRect(sceneClassUser->mainSceneHandler->PaddedGridMap_Collision, coord1, coord2, 2, 2, sceneClassUser->objectListId) == -1)) {
          sceneClassUser->QueueEvent(coord2);
          sceneClassUser->QueueEvent(coord1);
          sceneClassUser->QueueEvent(0x7d02);
          return;
        }
      }
      else if (eventValue != 0) {
        QUEUE_EVENT_ON(sceneClassUser, eventValue);
        break;
      }
    }

    FIRST_BLOCKED_TILE(targetCellValue, sceneClassUser->mainSceneHandler->PaddedGridMap_Collision, coord1, coord2, sceneClassUser->objectListId);
    if (targetCellValue >= 0) {
      currentOrientation = sceneClassUser->orientation;
      FIRST_BLOCKED_TILE(cellValueRange, sceneClassUser->mainSceneHandler->PaddedGridMap_Collision, HitRngRelated1[currentOrientation].DeltaX1 + sceneClassUser->floatMultiplier1_pos1, HitRngRelated1[currentOrientation].DeltaY1 + sceneClassUser->floatMultiplier2_pos2, sceneClassUser->objectListId);
      if (cellValueRange == targetCellValue) {
        return;
      }

      FIRST_BLOCKED_TILE(cellValueRange, sceneClassUser->mainSceneHandler->PaddedGridMap_Collision, HitRngRelated1[currentOrientation].DeltaX2 + sceneClassUser->floatMultiplier1_pos1, HitRngRelated1[currentOrientation].DeltaY2 + sceneClassUser->floatMultiplier2_pos2, sceneClassUser->objectListId);
      if (cellValueRange == targetCellValue) {
        return;
      }
      if ((ObjectList[targetCellValue].scriptUserFlags & UserFlag::KIND_MASK) == UserFlag::KIND_WARP) {
        sceneClassUser->QueueEvent(coord2);
        sceneClassUser->QueueEvent(coord1);
        sceneClassUser->QueueEvent(0x7d00);
        QUEUE_EVENT_ON(sceneClassUser, 0x20);
        sceneClassUser->QueueEvent(0);
        sceneClassUser->QueueEvent(0x7d18);
        return;
      }
      sceneClassUser->QueueEvent(targetCellValue);
      sceneClassUser->QueueEvent(0x7d07);
      targetCellValue = (PseudoRng() & 7) + 7;
      QUEUE_EVENT_ON(sceneClassUser, targetCellValue);
      sceneClassUser->QueueEvent(0);
      sceneClassUser->QueueEvent(0x7d18);
    }
  }
    return;

  case 0x7d06: {
    UserFlagEnum mainValue3;
    int32_t coordY;
    int32_t coordX;
    int32_t counter;

    POP_EVENT_ON(sceneClassUser, mainSwitchValue);
    POP_EVENT_ON(sceneClassUser, mainValue2);
    coordX = SIGN_DIFF(sceneClassUser->floatMultiplier1_pos1, mainSwitchValue);
    coordY = SIGN_DIFF(sceneClassUser->floatMultiplier2_pos2, mainValue2);

    for (mainValue3 = 0; mainValue3 < 8; mainValue3 = mainValue3 + 1) {
      if ((coordX == DirectionalTuples[mainValue3].rng1) && (coordY == DirectionalTuples[mainValue3].rng2)) {
        break;
      }
    }

    for (counter = 0; counter < 8; counter = counter + 1) {
      coordX = mainSwitchValue + (DirectionalTuples[mainValue3].rng1 * 2);
      coordY = mainValue2 + (DirectionalTuples[mainValue3].rng2 * 2);
      if ((coordX >= 0) && (coordY >= 0) &&
          (__InlineFirstBlockedTileInRect(sceneClassUser->mainSceneHandler->PaddedGridMap_Collision, coordX, coordY, 2, 2, sceneClassUser->objectListId) == -1) &&
          !__InlineIs2x2AreaBlocked(sceneClassUser, coordX, coordY)) {
        sceneClassUser->QueueEvent(coordY);
        sceneClassUser->QueueEvent(coordX);
        sceneClassUser->QueueEvent(0x7d02);
        return;
      }
      mainValue3 = (mainValue3 + 1) & 7;
    }
    return;
  }
  case 0x7d07: {
    int32_t mainSwitchValue;
    GameWindowBase* sceneObject;

    if (mainValue3 > 0) {
      mainValue3 = mainValue3 - 1;
      sceneClassUser->eventCounter = mainValue3;
      mainSwitchValue = sceneClassUser->queuedEventsArray[mainValue3 >> 8]->queueEvents[mainValue3 & 0xff];
      if (mainSwitchValue < 0) {
        return;
      }
    }
    else {
      mainSwitchValue = 0;
    }
    sceneObject = ObjectList[mainSwitchValue].sceneClassObjectPointer;
    if (sceneObject == nullptr) {
      return;
    }
    if (sceneObject->mainSceneHandler != sceneClassUser->mainSceneHandler) {
      return;
    }
    QUEUE_EVENT_ON(sceneClassUser, sceneObject->matrixIndexYTimes16);
    sceneClassUser->QueueEvent(sceneObject->matrixIndexXTimes16);
    sceneClassUser->QueueEvent(0x7d06);
    return;
  }

  case 0x7d01: {
    PathfindingNode* pathfindingNode;
    int32_t eventValue;

    if (sceneClassUser->eventCounter > 0) {
      int32_t popCounter_ = sceneClassUser->eventCounter - 1;
      sceneClassUser->eventCounter = popCounter_;
      eventValue = sceneClassUser->queuedEventsArray[popCounter_ >> 8]->queueEvents[popCounter_ & 0xff];
      if (eventValue >= 0x40) {
        goto label_update_stand_sprite;
      }
    }
    else {
      eventValue = 0;
    }

    pathfindingNode = sceneClassUser->pathfindingInputObj->FindPath_AvoidWallsOnly();
    if (pathfindingNode != nullptr) {
      do {
        sceneClassUser->__InlineQueueEvent(pathfindingNode->directionFromParent);
        sceneClassUser->QueueEvent(0x7d04);
        pathfindingNode = pathfindingNode->linkToParentNode;
      } while (pathfindingNode != nullptr);
    }
    else {
      sceneClassUser->QueueEvent(eventValue + 1);
      sceneClassUser->QueueEvent(0x7d01);
    }
  label_update_stand_sprite:
    if (eventValue < 0x18) {
      return;
    }
    UPDATE_SPRITE_FRAMES(sceneClassUser, sceneClassUser->actStand, eventValue - 0x18);
  }
    return;
  case 0x7d03: {
    PathfindingNode* pathfindingNode;
    int32_t eventValue;

    POP_EVENT_ON(sceneClassUser, eventValue);
    if (eventValue < 0x20) {
      pathfindingNode = sceneClassUser->pathfindingInputObj->FindPath_AvoidWallsAndUnits();
      if (pathfindingNode == nullptr) {
        sceneClassUser->__InlineQueueEvent(eventValue + 1);
        sceneClassUser->QueueEvent(0x7d03);
      }
      else {
        do {
          sceneClassUser->QueueEvent(pathfindingNode->directionFromParent);
          sceneClassUser->QueueEvent(0x7d04);
          pathfindingNode = pathfindingNode->linkToParentNode;
        } while (pathfindingNode != nullptr);
      }
    }
    if (eventValue < 0x18) {
      return;
    }
    UPDATE_SPRITE_FRAMES(sceneClassUser, sceneClassUser->actStand, eventValue - 0x18);
  }
    return;
  case 0:
    goto label_handle_combat_case_0;
  case 0x7d00: {
    int32_t directionCounter;
    int32_t targetCoord1;
    int32_t targetCoord2;

    POP_EVENT_ON(sceneClassUser, targetCoord1);
    POP_EVENT_ON(sceneClassUser, targetCoord2);
    if ((targetCoord1 == sceneClassUser->floatMultiplier1_pos1) && (targetCoord2 == sceneClassUser->floatMultiplier2_pos2)) {
      return;
    }

    if (__InlineIs2x2AreaBlocked(sceneClassUser, targetCoord1, targetCoord2)) {
      for (directionCounter = 0x0; directionCounter < 8; directionCounter = directionCounter + 1) {
        if (!__InlineIs2x2AreaBlocked(sceneClassUser, DirectionalTuples[directionCounter].rng1 + targetCoord1, DirectionalTuples[directionCounter].rng2 + targetCoord2)) {
          targetCoord1 = targetCoord1 + DirectionalTuples[directionCounter].rng1;
          targetCoord2 = targetCoord2 + DirectionalTuples[directionCounter].rng2;
          break;
        }
      }
    }

    sceneClassUser->pathfindingInputObj->SetStartAndTargetCoordinates(sceneClassUser->floatMultiplier1_pos1, sceneClassUser->floatMultiplier2_pos2, targetCoord1, targetCoord2);
    sceneClassUser->__InlineQueueEvent(0);
    sceneClassUser->QueueEvent(0x7d01);
  }
    return;
  case 0x7d02: {
    int32_t targetX;
    int32_t targetY;
    int32_t counter;
    int32_t cellCollisionStatus;

    POP_EVENT_ON(sceneClassUser, targetX);
    POP_EVENT_ON(sceneClassUser, targetY);
    if ((targetX == sceneClassUser->floatMultiplier1_pos1) && (targetY == sceneClassUser->floatMultiplier2_pos2)) {
      return;
    }

    if (
        __InlineIs2x2AreaBlocked(sceneClassUser, targetX, targetY) ||
        (__InlineFirstBlockedTileInRect(sceneClassUser->mainSceneHandler->PaddedGridMap_Collision, targetX, targetY, 2, 2, sceneClassUser->objectListId) != -1)) {
      for (counter = 0; counter < 8; counter++) {
        if (!__InlineIs2x2AreaBlocked(sceneClassUser, DirectionalTuples[counter].rng1 + targetX, DirectionalTuples[counter].rng2 + targetY) &&
            (cellCollisionStatus = __InlineFirstBlockedTileInRect(sceneClassUser->mainSceneHandler->PaddedGridMap_Collision, DirectionalTuples[counter].rng1 + targetX, DirectionalTuples[counter].rng2 + targetY, 2, 2, sceneClassUser->objectListId), cellCollisionStatus == -1)) {
          targetX = targetX + DirectionalTuples[counter].rng1;
          targetY = targetY + DirectionalTuples[counter].rng2;
          goto label_set_pathfinding_target;
        }
      }
      return;
    }
  label_set_pathfinding_target:
    sceneClassUser->pathfindingInputObj->SetStartAndTargetCoordinates(sceneClassUser->floatMultiplier1_pos1, sceneClassUser->floatMultiplier2_pos2, targetX, targetY);
    sceneClassUser->QueueEvent(0);
    sceneClassUser->QueueEvent(0x7d03);
  }
    return;

  case 0x7d26: {
    int32_t mainValue2;
    int32_t counter;
    int32_t frameCount;

    POP_EVENT_ON_L(sceneClassUser, mainSwitchValue);
    CAPPED_POP(mainValue2, sceneClassUser, 5);

    if ((mainSwitchValue <= 0) || (5 < mainSwitchValue)) {
      sceneClassUser->eventCounter = 0;

      return;
    }
    if (mainSwitchValue != mainValue2) {
      QUEUE_EVENT_ON(sceneClassUser, mainValue2);
      sceneClassUser->QueueEvent(mainSwitchValue + 1);
      sceneClassUser->QueueEvent(0x7d26);
    }
    mainValue2 = sceneClassUser->genericAct->GetActionIndexByName((char*)CattIndexes[(mainSwitchValue * 2) - 1]);
    counter = 0;
    frameCount = sceneClassUser->genericAct->GetFrameCountForAction(mainValue2);
    if (0 < frameCount) {
      do {
        QUEUE_EVENT_ON(sceneClassUser, mainValue2);
        sceneClassUser->QueueEvent(counter);
        sceneClassUser->QueueEvent(0x7d27);
        counter = counter + 1;
        frameCount = sceneClassUser->genericAct->GetFrameCountForAction(mainValue2);
      } while (counter < frameCount);
    }
    QUEUE_EVENT_ON(sceneClassUser, 0x7d0d);
    coreAct = sceneClassUser->genericAct;
    mainSwitchValue = coreAct->GetActionIndexByName((char*)CattIndexes[(mainSwitchValue * 2) - 2]);
    frameCount = 0;
    mainValue2 = sceneClassUser->genericAct->GetFrameCountForAction(mainSwitchValue);
    if (mainValue2 <= 0) {

      return;
    }
    do {
      QUEUE_EVENT_ON(sceneClassUser, mainSwitchValue);
      sceneClassUser->QueueEvent(frameCount);
      sceneClassUser->QueueEvent(0x7d27);
      frameCount = frameCount + 1;
      mainValue2 = sceneClassUser->genericAct->GetFrameCountForAction(mainSwitchValue);
    } while (frameCount < mainValue2);

    return;
  }

  case 0x7d27: {
    int32_t frameIndex;
    int32_t actionType;

    POP_EVENT_ON(sceneClassUser, frameIndex);
    POP_EVENT_ON(sceneClassUser, actionType);
    sceneClassUser->actDynamicallyLoadedFrameFromIndex = actionType;
    UPDATE_SPRITE_FRAMES(sceneClassUser, sceneClassUser->actDynamicallyLoadedFrameFromIndex, frameIndex);
  }
    return;

  case 0x7d14: {
    int32_t mainValue2;
    int32_t mainSwitchValue;
    char spellAnimationFile[20];
    ItemStatsTemplate* itemStatsPtr;
    ItemReferenceCollection* itemCollectionPtr;
    GameWindowBase* spellAnimation;
    int32_t itemAttributeB;
    AnimationStatusSpell* spellAnimationStatus;
    int32_t coordY;
    int32_t coordX;
    int32_t directionY;
    int32_t directionX;
    GameWindowBase* sceneObject;

    POP_EVENT_ON(sceneClassUser, mainSwitchValue);

    coreAct = sceneClassUser->genericAct;
    sceneObject = ObjectList[mainSwitchValue].sceneClassObjectPointer;
    coordX = sceneObject->matrixIndexXTimes16;
    coordY = sceneObject->matrixIndexYTimes16;
    mainValue2 = coreAct->GetActionIndexByName(s__magic);
    itemCollectionPtr = ItemStruct12k;
    if (mainValue2 == -1) {

      return;
    }
    mainValue2 = *coreAct->txtContent[mainValue2].ptrFrameStart;
    if (mainValue2 <= 0) {

      return;
    }

    itemStatsPtr = ItemStruct12k->itemArray[mainValue2].stats;
    itemAttributeB = itemStatsPtr->bParameter;
    switch (itemAttributeB) {
    case 1:
    case 3:
    case 4:
    case 5:
      ObjectList[mainSwitchValue].sceneClassObjectPointer->primarySwitchSingleParam(0x7d22, itemStatsPtr->hParameter / 4, itemAttributeB);
      break;
    case 2:
    case 7:
    case 8:
      ObjectList[mainSwitchValue].sceneClassObjectPointer->primarySwitchSingleParam(0x7d22, itemStatsPtr->hParameter / 4, itemAttributeB);
      if (itemCollectionPtr->itemArray[mainValue2].stats->cParameter >= 5) {
        ObjectList[mainSwitchValue].sceneClassObjectPointer->primarySwitchSingleParam(0x7d22, 0, 0xb);
      }
      if (itemCollectionPtr->itemArray[mainValue2].stats->aParameter == 0x2) {

        spellAnimationStatus = new AnimationStatusSpell(spellAnimationFile, ObjectList[mainSwitchValue].sceneClassObjectPointer->matrixIndexXTimes16, ObjectList[mainSwitchValue].sceneClassObjectPointer->matrixIndexYTimes16, (itemCollectionPtr->itemArray[mainValue2].stats->hParameter * 0x40) + 0x20);

        sceneClassUser->mainSceneHandler->StoreAndInitializeObject(spellAnimationStatus);
      }
      break;
    case 6:
    case 9:
    case 10:
    case 0xb:
      if ((ObjectList[mainSwitchValue].scriptUserFlags & UserFlag::STATUS_IMMUNE) != UserFlag::STATUS_IMMUNE) {
        ObjectList[mainSwitchValue].sceneClassObjectPointer->primarySwitchSingleParam(0x7d22, itemStatsPtr->hParameter / 4, itemAttributeB);
      }
      break;
    }

  label_update_unit_orientation:

    directionX = SIGN_DIFF(sceneClassUser->matrixIndexXTimes16 / 2, coordX / 2);
    directionY = SIGN_DIFF(sceneClassUser->matrixIndexYTimes16 / 2, coordY / 2);
    sceneClassUser->orientation = 0;
    do {
      mainValue3 = sceneClassUser->orientation;
      if ((directionX == DirectionalTuples[mainValue3].rng1) && (directionY == DirectionalTuples[mainValue3].rng2)) {
        break;
      }
      mainValue3 = (mainValue3 + 1) & 7;
      sceneClassUser->orientation = mainValue3;
    } while (mainValue3 < 8);
    sceneClassUser->orientation = (sceneClassUser->orientation - 4) & 7;
    sprintf(spellAnimationFile, s__d_act, itemCollectionPtr->itemArray[mainValue2].stats->fParameter);

    spellAnimation = new AnimationSpell(spellAnimationFile, sceneObject->matrixIndexXTimes16, sceneObject->matrixIndexYTimes16);

    sceneClassUser->mainSceneHandler->StoreAndInitializeObject(spellAnimation);
    QUEUE_EVENT_ON(sceneClassUser, 0x60);
    sceneClassUser->QueueEvent(0);
    sceneClassUser->QueueEvent(0x7d18);
    QUEUE_EVENT_ON(sceneClassUser, 0x7d1c);
    return;
  }

  case 0x7d13: {
    int32_t rng;
    PathfindingNode* pathfindingNode;

    rng = PseudoRng();
    if ((rng & 7) == 0) {
      QUEUE_EVENT_ON(sceneClassUser, 10);
      sceneClassUser->QueueEvent(0);
      sceneClassUser->QueueEvent(0x7d18);
    }
    pathfindingNode = sceneClassUser->pathfindingInputObj->VisionTargetSearch(sceneClassUser->floatMultiplier1_pos1, sceneClassUser->floatMultiplier2_pos2, (sceneClassUser->numericalCharacterStats.Eye << 4) / 100, sceneClassUser->userFlags);
    rng = PseudoRng();
    int32_t scaledEye = (rng % 3) + ((sceneClassUser->numericalCharacterStats.Eye * 10) / 100);
    while (true) {
      if (pathfindingNode == nullptr) {
        return;
      }
      if (scaledEye <= 0) {
        break;
      }
      sceneClassUser->QueueEvent(pathfindingNode->directionFromParent);
      sceneClassUser->QueueEvent(0x7d04);
      pathfindingNode = pathfindingNode->linkToParentNode;
      scaledEye = scaledEye + -1;
    }
  }
    return;

  case 0x7d2a: {
    int32_t mainValue2;
    int32_t mainSwitchValue;
    int32_t eventSwitch;

    if (mainValue3 > 0) {
      mainValue3 = mainValue3 - 1;
      sceneClassUser->eventCounter = mainValue3;
      eventSwitch = sceneClassUser->queuedEventsArray[mainValue3 >> 8]->queueEvents[mainValue3 & 0xff];
    }
    else {
      eventSwitch = 0;
    }
    switch (eventSwitch) {
    case 0:
      QUEUE_EVENT_ON(sceneClassUser, 0);

      break;
    case 1:
      if (sceneClassUser->voluntaryActionSwitchFlag != 0x7d2a) {

        return;
      }
      QUEUE_EVENT_ON(sceneClassUser, 0);
      sceneClassUser->QueueEvent(4);
      sceneClassUser->QueueEvent(0x7d2a);
      sceneClassUser->voluntaryActionSwitchFlag = 0x7d21;

      return;
    case 2:

      POP_EVENT_ON(sceneClassUser, mainValue3);
      mainSwitchValue = sceneClassUser->actGuard1;

      UPDATE_SPRITE_FRAMES(sceneClassUser, sceneClassUser->actGuard1, mainValue3);
      mainSwitchValue = sceneClassUser->genericAct->GetFrameCountForAction(sceneClassUser->actGuard1);
      if ((int32_t)(mainValue3 + 1) < mainSwitchValue) {
        sceneClassUser->QueueEvent(mainValue3 + 1);
        break;
      }
      sceneClassUser->QueueEvent(3);
      sceneClassUser->QueueEvent(0x7d2a);
      sceneClassUser->voluntaryActionSwitchFlag = 0x7d2a;
      return;
    case 3:
      sceneClassUser->voluntaryActionSwitchFlag = 0x7d2a;
      mainValue2 = sceneClassUser->genericAct->GetFrameCountForAction(sceneClassUser->actGuard1);
      UPDATE_SPRITE_FRAMES(sceneClassUser, sceneClassUser->actGuard1, mainValue2 - 1);
      sceneClassUser->QueueEvent(3);
      sceneClassUser->QueueEvent(0x7d2a);
      return;
    case 4:
      POP_EVENT_ON(sceneClassUser, mainValue3);
      UPDATE_SPRITE_FRAMES(sceneClassUser, sceneClassUser->actGuard2, mainValue3);
      mainSwitchValue = sceneClassUser->genericAct->GetFrameCountForAction(sceneClassUser->actGuard2);
      if ((mainValue3 + 1) >= mainSwitchValue) {
        return;
      }
      sceneClassUser->QueueEvent(mainValue3 + 1);
      sceneClassUser->QueueEvent(4);
      sceneClassUser->QueueEvent(0x7d2a);
      return;
    default:
      return;
    }
    sceneClassUser->QueueEvent(2);
    sceneClassUser->QueueEvent(0x7d2a);
    return;
  }

  case 0x7d15: {
    UserFlagEnum mainValue3;
    int32_t mainValue2;
    GameWindowBase* sceneObject;
    int32_t soundEffectIndex;
    BloodObject* bloodObject;

    int32_t hpBoost = 0;
    int32_t damageApplied;
    POP_EVENT_ON(sceneClassUser, damageApplied);
    POP_EVENT_ON(sceneClassUser, mainSwitchValue);

    if (sceneClassUser->voluntaryActionSwitchFlag == 0x7d2a) {
      mainValue3 = sceneClassUser->orientation;
      mainValue2 = sceneClassUser->floatMultiplier2_pos2;
      int32_t directionX = sceneClassUser->floatMultiplier1_pos1;

      if (sceneClassUser->mainSceneHandler->PaddedGridMap_Collision[HitRngRelated1[mainValue3].DeltaY1 + mainValue2][HitRngRelated1[mainValue3].DeltaX1 + directionX] == mainSwitchValue) {
        return;
      }
      if (sceneClassUser->mainSceneHandler->PaddedGridMap_Collision[HitRngRelated1[mainValue3].DeltaY2 + mainValue2][HitRngRelated1[mainValue3].DeltaX2 + directionX] == mainSwitchValue) {
        return;
      }
    }
    sceneClassUser->numericalCharacterStats.CurrentHp = sceneClassUser->numericalCharacterStats.CurrentHp - damageApplied;
    ActiveCharacter* activeCharacter;
    TEAM_CHARACTER(activeCharacter, sceneClassUser);

    if (activeCharacter != nullptr) {
      if (0 < activeCharacter->charEquip.equipmentAccessories[0].quantity) {
        hpBoost = activeCharacter->charEquip.equipmentAccessories[0].hp;
      }
      if (0 < activeCharacter->charEquip.equipmentAccessories[1].quantity) {
        hpBoost = hpBoost + activeCharacter->charEquip.equipmentAccessories[1].hp;
      }
    }
    if ((mainSwitchValue >= 0) && (sceneObject = ObjectList[mainSwitchValue].sceneClassObjectPointer, sceneObject != nullptr)) {
      mainValue3 = sceneClassUser->numericalCharacterStats.MaxHp;
      if (mainValue3 <= damageApplied) {
        damageApplied = mainValue3;
      }
      sceneObject->primarySwitchSingleParam(0x7d1e, ((sceneClassUser->numericalCharacterStats.ExpPerKill * damageApplied) / mainValue3) + 1, 0);
    }
    sceneClassUser->mainSceneHandler->primarySwitchSingleParam_PlaySoundEffect_0x7d0a(__InlineGetSoundEffectIndex(sceneClassUser->genericAct, 0 < (hpBoost + sceneClassUser->numericalCharacterStats.CurrentHp)), sceneClassUser);

    if ((hpBoost + sceneClassUser->numericalCharacterStats.CurrentHp) <= 0) {
      sceneClassUser->voluntaryActionSwitchFlag = 0x7d17;
      sceneClassUser->statusInternalTimer = 0;
    }
    else {
      QUEUE_EVENT_ON(sceneClassUser, 0);
      sceneClassUser->QueueEvent(0x7d16);
    }
    bloodObject = new BloodObject(sceneClassUser->matrixIndexXTimes16, sceneClassUser->matrixIndexYTimes16, (sceneClassUser->orientation + 3) & 7);
    sceneClassUser->mainSceneHandler->primarySwitchSingleParam(0x7d27, (intptr_t)(GameWindowBase*)bloodObject, 0x0);
    return;
  }

  case 0x7d16: {
    int32_t eventValue = mainValue3;
    int32_t actionId = mainSwitchValue;
    POP_EVENT_ON(sceneClassUser, eventValue);
    if (sceneClassUser->statusCondition == UnitStatusCondition::Frozen_Stopped) {
      return;
    }

    UPDATE_SPRITE_FRAMES(sceneClassUser, sceneClassUser->actDamage, eventValue);
    actionId = sceneClassUser->genericAct->GetFrameCountForAction(sceneClassUser->actDamage);
    if ((eventValue + 1) >= actionId) {
      if (sceneClassUser->eventCounter <= 0) {
        return;
      }
      sceneClassUser->eventCounter--;
      actionId = sceneClassUser->queuedEventsArray[sceneClassUser->eventCounter >> 8]->queueEvents[sceneClassUser->eventCounter & 0xff];
      if (actionId == 0x7d0c) {
        if (sceneClassUser->eventCounter > 0) {
          sceneClassUser->eventCounter--;
        }
        if (sceneClassUser->eventCounter > 0) {
          sceneClassUser->eventCounter--;
        }
        sceneClassUser->__InlineQueueEvent(PseudoRng() % 3);
        sceneClassUser->QueueEvent(0);
        sceneClassUser->QueueEvent(0x7d0b);
        return;
      }
      if (actionId == 0) {
        return;
      }
      sceneClassUser->__InlineQueueEvent(actionId);
      return;
    }
    sceneClassUser->QueueTwoEvents(0x7d16, eventValue + 1);
  }
    return;

  case 0x7d17:
    sceneClassUser->voluntaryActionSwitchFlag = 0x7d17;
    sceneClassUser->statusInternalTimer = 0;
    return;

  case 0x7d19: {
    int32_t counter;
    int32_t orientation;
    int32_t collisionValue;

    int32_t objectIndex = sceneClassUser->PopQueuedElement();
    int32_t value = sceneClassUser->PopQueuedElement();
    if (objectIndex < 0) {
      return;
    }
    if (ObjectList[objectIndex].sceneClassObjectPointer == nullptr) {
      return;
    }
    counter = 0;
    while ((orientation = sceneClassUser->orientation, collisionValue = sceneClassUser->mainSceneHandler->GetCollisionMapValueAtCoordindate(HitRngRelated1[orientation].DeltaX1 + sceneClassUser->floatMultiplier1_pos1, HitRngRelated1[orientation].DeltaY1 + sceneClassUser->floatMultiplier2_pos2), collisionValue != objectIndex && (orientation = sceneClassUser->orientation, collisionValue = sceneClassUser->mainSceneHandler->GetCollisionMapValueAtCoordindate(HitRngRelated1[orientation].DeltaX2 + sceneClassUser->floatMultiplier1_pos1, HitRngRelated1[orientation].DeltaY2 + sceneClassUser->floatMultiplier2_pos2), collisionValue != objectIndex))) {
      counter = counter + 1;
      sceneClassUser->orientation = (sceneClassUser->orientation + 1) & 7;
      if (counter >= 8) {
        goto label_check_full_rotation;
      }
    }
    ObjectList[objectIndex].sceneClassObjectPointer->primarySwitchSingleParam(0x7d19, sceneClassUser->objectListId, value);
  label_check_full_rotation:
    if (counter != 8) {
      return;
    }
    sceneClassUser->QueueThreeEvents(0x7d19, objectIndex, value);
    sceneClassUser->QueueTwoEvents(0x7d07, objectIndex);
  }
    return;

  case 0x7d1a: {
    UserFlagEnum mainValue3;
    int32_t mainValue2;
    int32_t mainSwitchValue;
    mainSwitchValue = sceneClassUser->PopQueuedElement();
    mainValue2 = sceneClassUser->PopQueuedElement();
    for (int32_t counter = 0; counter < 8; counter = counter + 1) {
      mainValue3 = sceneClassUser->orientation;
      int32_t collisionValue = sceneClassUser->mainSceneHandler->GetCollisionMapValueAtCoordindate(HitRngRelated1[mainValue3].DeltaX1 + sceneClassUser->floatMultiplier1_pos1, HitRngRelated1[mainValue3].DeltaY1 + sceneClassUser->floatMultiplier2_pos2);
      if ((collisionValue == mainSwitchValue) || (mainValue3 = sceneClassUser->orientation, collisionValue = sceneClassUser->mainSceneHandler->GetCollisionMapValueAtCoordindate(HitRngRelated1[mainValue3].DeltaX2 + sceneClassUser->floatMultiplier1_pos1, HitRngRelated1[mainValue3].DeltaY2 + sceneClassUser->floatMultiplier2_pos2), collisionValue == mainSwitchValue)) {
        break;
      }
      sceneClassUser->orientation = (sceneClassUser->orientation + 1) & 7;
    }
    mainValue3 = sceneClassUser->statusInternalTimer;
    sceneClassUser->statusInternalTimer = mainValue3 + 1;
    sceneClassUser->SetSpriteFrames(SpriteFrameSceneClassUser::Stand, mainValue3);
    if (FrameRelated != mainValue2) {
      sceneClassUser->mainSceneHandler->primarySwitchSingleParam(0x7d18, sceneClassUser->triggerScriptIdOnTalk, (intptr_t)ObjectList[mainSwitchValue].sceneClassObjectPointer);
      FrameRelated = mainValue2;
    }
    sceneClassUser->ResetEventCounter();
    return;
  }

  case 0x7d18: {
    int32_t currentFrame = sceneClassUser->PopQueuedElement();
    int32_t maxFrame = sceneClassUser->PopQueuedElement();
    if (currentFrame < maxFrame) {
      sceneClassUser->QueueThreeEvents(0x7d18, currentFrame + 1, maxFrame);
    }
    if (sceneClassUser->statusCondition == UnitStatusCondition::Frozen_Stopped) {
      return;
    }
    sceneClassUser->SetSpriteFrames(SpriteFrameSceneClassUser::Stand, currentFrame);
  }
    return;

  case 0x7d1c:
    sceneClassUser->QueueTwoEvents(0x7d1d, 0);
    return;

  case 0x7d1d:
    mainValue3 = sceneClassUser->PopQueuedElement();
    sceneClassUser->SetSpriteFrames(SpriteFrameSceneClassUser::Magic, mainValue3);
    mainSwitchValue = sceneClassUser->genericAct->GetFrameCountForAction(sceneClassUser->actMagic);
    if (mainSwitchValue <= (mainValue3 + 1)) {
      return;
    }
    sceneClassUser->QueueTwoEvents(0x7d1d, mainValue3 + 1);
    return;

  case 0x7d28:
    sceneClassUser->QueueTwoEvents(0x7d29, 0);
    return;

  case 0x7d29: {
    int32_t mainSwitchValue;
    int32_t attackFrameCount = sceneClassUser->PopQueuedElement();
    sceneClassUser->SetSpriteFrames(SpriteFrameSceneClassUser::SpecialAttack, attackFrameCount);
    mainSwitchValue = sceneClassUser->genericAct->GetFrameCountForAction(sceneClassUser->actSpecialAtt);
    if (mainSwitchValue <= (attackFrameCount + 1)) {
      return;
    }
    sceneClassUser->QueueTwoEvents(0x7d29, attackFrameCount + 1);
    return;
  }

  case 0x7d1f: {
    UserFlagEnum mainValue3;
    int32_t mainValue2;
    int32_t mainSwitchValue;
    int32_t mapWidth;
    int32_t packedIndex;
    ActiveCharacter* activeCharacter;
    ActiveCharacter** activeCharacterList;
    ActiveCharacter** teamCharacterSlot;
    int32_t loopIndex1;
    int32_t loopIndex2;

    mainSwitchValue = sceneClassUser->PopQueuedElement();
    mainValue2 = sceneClassUser->PopQueuedElement();
    sceneClassUser->voluntaryActionSwitchFlag = 0x7d21;
    if (((sceneClassUser->userFlags & UserFlag::WORLDMAP_CHARACTER) == 0) || (sceneClassUser->mainSceneHandler->mapType == MapType::World)) {
      loopIndex1 = 4;
      loopIndex2 = 0x0;
      do {
        packedIndex = loopIndex1 / 8;
        mapWidth = (sceneClassUser->mainSceneHandler->mapWidth / 16) + -4;
        mainValue3 = PseudoRng();
        mapWidth = Minimum((((mainValue3 % loopIndex1) / 4) - packedIndex) + mainSwitchValue, mapWidth);
        mapWidth = Maximum(1, mapWidth);
        mainSceneHandler = sceneClassUser->mainSceneHandler;
        sceneClassUser->floatMultiplier1_pos1 = mapWidth;
        mapWidth = (mainSceneHandler->mapHeight / 16) + -4;
        mainValue3 = PseudoRng();
        mapWidth = Minimum((((mainValue3 % loopIndex1) / 4) - packedIndex) + mainValue2, mapWidth);
        mapWidth = Maximum(1, mapWidth);
        mainSceneHandler = sceneClassUser->mainSceneHandler;
        sceneClassUser->floatMultiplier2_pos2 = mapWidth;
        mapWidth = mainSceneHandler->HasUnoccupiedTileInRectangularRegion(sceneClassUser->floatMultiplier1_pos1, mapWidth, 2, 2);
        if ((mapWidth == 0) && (mapWidth = sceneClassUser->mainSceneHandler->HasUnoccupiedTileExcludingTypeInRectangularRegion(sceneClassUser->floatMultiplier1_pos1, sceneClassUser->floatMultiplier2_pos2, 2, 2, -1), mapWidth == -1)) {
          break;
        }
        if (loopIndex1 >= 0x80) {
          loopIndex1 = 9;
          loopIndex2 = loopIndex2 + 1;
        }
        loopIndex1 = loopIndex1 + 1;
      } while (loopIndex2 < 3);
      sceneClassUser->mainSceneHandler->SetCollisionValueInRectangularRegion(sceneClassUser->floatMultiplier1_pos1, sceneClassUser->floatMultiplier2_pos2, 2, 2, *(uint16_t*)&sceneClassUser->objectListId);
      sceneClassUser->floatTimesMultiplier1 = (float)sceneClassUser->floatMultiplier1_pos1 * GridMultiplier_16;
      sceneClassUser->floatTimesMultiplier2 = (float)sceneClassUser->floatMultiplier2_pos2 * GridMultiplier_16;
      mainValue3 = PseudoRng();
      sceneClassUser->statusInternalTimer = mainValue3 & 0x3f;
      sceneClassUser->UpdateObjectOnGrid(sceneClassUser->floatMultiplier1_pos1 << 4, sceneClassUser->floatMultiplier2_pos2 << 4);
      sceneClassUser->primarySwitchSingleParam_0x7d26(0x0, 0x0);
      if ((sceneClassUser->userFlags & UserFlag::WORLDMAP_CHARACTER) == 0) {
        return;
      }
      sceneClassUser->primarySwitchSingleParam(0x7d06, 0x0, 0x0);
      mainSceneHandler = sceneClassUser->mainSceneHandler;
      mainSceneHandler->primarySwitchSingleParam(0x7d1a, 0, 0x0);
      mainSceneHandler->primarySwitchSingleParam(0x7d1a, (intptr_t)(GameWindowBase*)sceneClassUser, 0x0);
      return;
    }
    if (TeamCharacterList[0] != nullptr) {
      activeCharacterList = TeamCharacterList;
      teamCharacterSlot = TeamCharacterList;
      activeCharacter = TeamCharacterList[0];
      do {
        activeCharacter->sceneClassUser->primarySwitchSingleParam_SetUserLocationOnScene_0x7d13(sceneClassUser->floatMultiplier1_pos1, sceneClassUser->floatMultiplier2_pos2);
        sceneClassUser->mainSceneHandler->primarySwitchSingleParam(0x7d27, (intptr_t)(*teamCharacterSlot)->sceneClassUser, 0x0);
        sceneClassUser->mainSceneHandler->primarySwitchSingleParam(0x7d1a, (intptr_t)(*teamCharacterSlot)->sceneClassUser, 0x0);
        activeCharacter = activeCharacterList[1];
        activeCharacterList = activeCharacterList + 1;
        teamCharacterSlot = activeCharacterList;
      } while (activeCharacter != nullptr);
    }

    sceneClassUser->mainSceneHandler->primarySwitchSingleParam(0x7d0c, (intptr_t)(GameWindowBase*)sceneClassUser, 0x0);
    return;
  }

  case 0x7d20:
    sceneClassUser->primarySwitchSingleParam_PrepareMapForUnit_0x7d12(0x0, 0x0);
    return;

  default: {
    sceneClassUser->ResetEventCounter();
    char* messageBox1 = s_AI;
    char* messageBox2 = s_Miss_Match;
    WrapperMessageBoxA(messageBox2, messageBox1);
    return;
  }
  }
}
