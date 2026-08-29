#include "HazardClasses/GameWindow.hpp"
#include "HazardClasses/GameWindowBase.hpp"
#include "HazardClasses/GameWindowSave.hpp"
#include "HazardEnums/DrawLayer.hpp"
#include "HazardExterns/GameWindowSave.hpp"
#include "HazardGlobals.hpp"
#include "HazardStructs/ImageVectorWithHeader.hpp"

void GameWindowSave::PrintSaveWindowText(int32_t currentX, int32_t currentY, char* text, int32_t fontIndex) {
  char currentChar;
  int32_t spriteIdx;
  int32_t rangeIndex;
  ImageVectorWithHeader* spriteFrame;

  int32_t x = currentX - 0x140;
  int32_t y = currentY - 0xf0;

  if (text[0] == '\0') {
    return;
  }

  for (int32_t tmp = 0; text[tmp] != '\0'; tmp++) {
    currentChar = text[tmp];
    if (currentChar == ' ') {
      x = x + 11;
    }
    else {
      for (rangeIndex = 0; rangeIndex < 7; rangeIndex++) {
        if ((SaveWindowSupportedCharacterRanges[2 * rangeIndex] <= currentChar) &&
            (currentChar <= SaveWindowSupportedCharacterRanges[(2 * rangeIndex) + 1])) {
          int currentFrame = (currentChar - SaveWindowSupportedCharacterRanges[rangeIndex * 2]);
          CoreActClass* actObject = this->actWin9;
          spriteIdx = (&this->frame)[fontIndex + rangeIndex];
          spriteFrame = actObject->__InlineGetSolidSpriteFrameForAction(spriteIdx, currentFrame);
          GameWindowRightSide->RenderClippedSprite(x, y, spriteFrame, DrawLayer::Layer0xFFF9);
          x = x + 11;
          break;
        }
      }
    }
  }
}
