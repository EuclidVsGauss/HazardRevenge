#include "HazardClasses/AnimationStatusSpell.hpp"
#include "HazardClasses/GameWindow.hpp"
#include "HazardClasses/GameWindowBase.hpp"
#include "HazardClasses/GameWindowDialogue.hpp"
#include "HazardClasses/GameWindowRegroup.hpp"
#include "HazardClasses/MusicObjectBase.hpp"
#include "HazardClasses/SceneClassUser.hpp"
#include "HazardClasses/SceneHandler.hpp"
#include "HazardClasses/SfxObject.hpp"
#include "HazardEnums/DrawLayer.hpp"
#include "HazardGlobals.hpp"
#include "HazardStructs/ActiveCharacter.hpp"
#include "HazardStructs/ImageVectorWithHeader.hpp"

const int32_t GameWindowA_OkButton_LowerX_509 = 509;
const int32_t GameWindowA_OkButton_UpperX_555 = 555;
const int32_t GameWindowA_OkButton_LowerY_18 = 18;
const int32_t GameWindowA_OkButton_UpperY_30 = 30;

const int32_t GameWindowA_CancelButton_LowerX_565 = 565;
const int32_t GameWindowA_CancelButton_UpperX_616 = 616;
const int32_t GameWindowA_CancelButton_LowerY_18 = 18;
const int32_t GameWindowA_CancelButton_UpperY_30 = 30;

const int32_t GameWindowA_Grid_LowerX_164 = 164;
const int32_t GameWindowA_Grid_UpperX_206 = 206;
const int32_t GameWindowA_Grid_LowerY_50 = 50;
const int32_t GameWindowA_Grid_UpperY_101 = 101;
const int32_t GameWindowA_Grid_StepX_237 = 237;
const int32_t GameWindowA_Grid_StepY_84 = 84;

__forceinline void GameWindowRegroup::DrawObject_0x7d3b() {
  ImageVectorWithHeader* spriteToDraw;
  int32_t inventorySlotIndex;

  spriteToDraw = this->winaAct->__InlineGetSolidSpriteFrameForAction(this->frame, 0);
  GameWindowRightSide->RenderClippedSprite(-0x91, 0, spriteToDraw, DrawLayer::Layer0xFFF8);
  if (this->sprite != nullptr) {
    GameWindowRightSide->RenderClippedSprite(-0x91, 0, this->sprite, DrawLayer::Layer0xFFFB);
  }
  for (inventorySlotIndex = 0; this->allCharacterInventories[inventorySlotIndex] != nullptr; inventorySlotIndex++) {
    this->DisplayCharacterValues((inventorySlotIndex % 2) * GameWindowA_Grid_StepX_237, (inventorySlotIndex / 2) * GameWindowA_Grid_StepY_84, this->allCharacterInventories[inventorySlotIndex]);
  }
}

__forceinline void GameWindowRegroup::HandleMouseInput_0x7d0e() {
  int32_t colIndex;
  ActiveCharacter** activeChar1;
  ActiveCharacter** activeChar2;
  int32_t charIndexInTeam;
  int32_t gridRowYOffset;
  int32_t charIndexInBench;
  int32_t inventorySlotIndex;
  SceneHandler* sceneHandler;
  int32_t i;

  this->sprite = nullptr;
  if ((((GameWindowA_OkButton_LowerX_509 < CursorXCoord) && (CursorXCoord < GameWindowA_OkButton_UpperX_555)) && (GameWindowA_OkButton_LowerY_18 < CursorYCoord)) && (CursorYCoord < GameWindowA_OkButton_UpperY_30)) {
    this->sprite = this->winaAct->__InlineGetSolidSpriteFrameForAction(this->button, 0);
    if (((MouseButtonClick & 0x11) == 1) && (TeamCharacterList[0] != nullptr)) {
      for (i = 0; this->allCharacterInventories[i] != nullptr; i++) {
        sceneHandler = this->allCharacterInventories[i]->mainSceneHandler;
        this->allCharacterInventories[i]->primarySwitchSingleParam_PrepareMapForUnit_0x7d12(0, 0);
        if ((sceneHandler != this->mainSceneHandlerCopy) && (sceneHandler != nullptr)) {
          sceneHandler->primarySwitchSingleParam_0x7d0d(0, 0x0);
        }
      }
      for (i = 0; TeamCharacterList[i] != nullptr; i++) {
        TeamCharacterList[i]->sceneClassUser->primarySwitchSingleParam_SetUserLocationOnScene_0x7d13(this->partyCoord1, this->partyCoord2);
        this->mainSceneHandlerCopy->primarySwitchSingleParam(0x7d27, (intptr_t)(GameWindowBase*)TeamCharacterList[i]->sceneClassUser, 0x0);
        this->mainSceneHandlerCopy->primarySwitchSingleParam(0x7d1a, (intptr_t)(GameWindowBase*)TeamCharacterList[i]->sceneClassUser, 0x0);
        TeamCharacterList[i]->sceneClassUser->primarySwitchSingleParam_0x7d06(0x0, 0x0);
      }
      this->gameWindow4->primarySwitchSingleParam_CancelOrCloseWindow_0x7d0c(this, 0x0);
    }
  }
  if ((((GameWindowA_CancelButton_LowerX_565 < CursorXCoord) && (CursorXCoord < GameWindowA_CancelButton_UpperX_616)) && (GameWindowA_CancelButton_LowerY_18 < CursorYCoord)) && (CursorYCoord < GameWindowA_CancelButton_UpperY_30)) {
    this->sprite = this->winaAct->__InlineGetSolidSpriteFrameForAction(this->button, 1);
    ;
    if ((MouseButtonClick & 0x11) == 1) {

      charIndexInTeam = 0;
      while (BenchedCharacterList[charIndexInTeam] != nullptr) {
        charIndexInTeam++;
      }

      for (i = 0; TeamCharacterList[i] != nullptr; i++) {
        BenchedCharacterList[charIndexInTeam] = TeamCharacterList[i];
        charIndexInTeam++;
      }
      BenchedCharacterList[charIndexInTeam] = nullptr;

      for (i = 0; i < this->counter; i++) {
        TeamCharacterList[i] = this->teamCharacterInventories[i];
      }
      TeamCharacterList[i] = nullptr;

      if (BenchedCharacterList[0] != nullptr) {
        activeChar1 = BenchedCharacterList;
        do {
          for (charIndexInTeam = 0; TeamCharacterList[charIndexInTeam] != nullptr; charIndexInTeam++) {
            if (TeamCharacterList[charIndexInTeam] == *activeChar1) {
              break;
            }
          }
          if (TeamCharacterList[charIndexInTeam] == *activeChar1) {
            activeChar2 = activeChar1;
            while ((*activeChar2 = activeChar2[1]) != nullptr) {
              activeChar2++;
            }
          }
          else {
            activeChar1 = activeChar1 + 1;
          }
        } while (*activeChar1 != nullptr);
      }
      this->gameWindow4->primarySwitchSingleParam_CancelOrCloseWindow_0x7d0c(this, 0x0);
    }
  }
  if ((MouseButtonClick & 0x11) != 1) {
    return;
  }
  for (inventorySlotIndex = 0; this->allCharacterInventories[inventorySlotIndex] != nullptr; inventorySlotIndex++) {
    colIndex = inventorySlotIndex % 2;
    if (((((colIndex * GameWindowA_Grid_StepX_237) + GameWindowA_Grid_LowerX_164) <= CursorXCoord) && (CursorXCoord <= ((colIndex * GameWindowA_Grid_StepX_237) + GameWindowA_Grid_UpperX_206))) && (gridRowYOffset = (inventorySlotIndex / 2) * GameWindowA_Grid_StepY_84, gridRowYOffset + GameWindowA_Grid_LowerY_50 <= CursorYCoord && (CursorYCoord <= gridRowYOffset + GameWindowA_Grid_UpperY_101))) {
      for (charIndexInTeam = 0; TeamCharacterList[charIndexInTeam] != nullptr; charIndexInTeam++) {
        if (TeamCharacterList[charIndexInTeam]->sceneClassUser == this->allCharacterInventories[inventorySlotIndex]) {
          break;
        }
      }

      if (TeamCharacterList[charIndexInTeam] != nullptr) {
        int32_t benchLength = 0;
        while (BenchedCharacterList[benchLength] != nullptr) {
          benchLength++;
        }
        BenchedCharacterList[benchLength] = TeamCharacterList[charIndexInTeam];
        BenchedCharacterList[benchLength + 1] = nullptr;

        while ((TeamCharacterList[charIndexInTeam] = TeamCharacterList[charIndexInTeam + 1]) != nullptr) {
          charIndexInTeam++;
        }
        TeamCharacterList[charIndexInTeam] = nullptr;
      }
      else {
        for (charIndexInTeam = 0; BenchedCharacterList[charIndexInTeam]->sceneClassUser != this->allCharacterInventories[inventorySlotIndex]; charIndexInTeam++) {
        }
        for (charIndexInBench = 0; TeamCharacterList[charIndexInBench] != nullptr; charIndexInBench++) {
        }
        if (charIndexInBench >= 5) {
          goto label_play_sound;
        }
        TeamCharacterList[charIndexInBench] = BenchedCharacterList[charIndexInTeam];
        TeamCharacterList[charIndexInBench + 1] = nullptr;
        while ((BenchedCharacterList[charIndexInTeam] = BenchedCharacterList[charIndexInTeam + 1]) != nullptr) {
          charIndexInTeam++;
        }
        BenchedCharacterList[charIndexInTeam] = nullptr;
      }
    label_play_sound:
      PtrSfxObject->RunPlay(ListOfSfxBuffers[66], 0xff, PseudoRng() % 256);
      return;
    }
  }
}

void GameWindowRegroup::primarySwitchSingleParam(int32_t param_1, intptr_t param2, intptr_t param_3) {
  (void)param2;
  (void)param_3;

  switch (param_1) {
  case 0x7d3b:
    this->DrawObject_0x7d3b();
    return;

  case 0x7d0e:
    this->HandleMouseInput_0x7d0e();
    return;

  default:
    return;
  }
}
