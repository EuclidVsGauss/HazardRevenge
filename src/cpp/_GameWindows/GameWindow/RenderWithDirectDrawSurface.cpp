#include "HazardClasses/AnimationStatusSpell.hpp"
#include "HazardClasses/GameWindow.hpp"
#include "HazardClasses/RenderArrays.hpp"
#include "HazardExterns/GameWindow.hpp"
#include "HazardGlobals.hpp"
#include "HazardPatches.hpp"
#include "HazardStructs/RenderListEntry.hpp"

void GameWindow::RenderWithDirectDrawSurface() {
  RenderListEntry* solidEntry;
  RenderListEntry* otherEntry;
  RenderListEntry* shadowEntry;
  int32_t pitchOffset;
  int32_t currentHeight;
  int32_t currentX;
  int32_t nextX;
  int32_t spanStart;
  int32_t spanEnd;
  int32_t pixelCount;
  int32_t sourceIndex;
  int16_t bound;
  uint16_t halfMask;
  uint16_t* rowPixel;
  RECT windowArea;
  DDSURFACEDESC surfaceDesc;

  pitchOffset = 0;
  windowArea.left = this->copyOrigin1;
  windowArea.right = this->copyWindowWidth + windowArea.left;
  windowArea.top = this->copyOrigin2;
  windowArea.bottom = this->copyWindowHeight + windowArea.top;

  if (DirectDrawSurface->IsLost() == -0x7789fe3e) {
    DirectDrawSurface->Restore();
    PauseState = 2;
  }
  surfaceDesc.dwSize = 108;
  DirectDrawSurface->Lock(&windowArea, &surfaceDesc, 0x21, (HANDLE) nullptr);
#if PATCH_FIX_BLACK_SIDEBAR
  PauseState = 1;
#endif

  currentHeight = 0;
  if (0 < this->copyWindowHeight) {
    do {
      if (PauseState == 0) {
        otherEntry = (*this->arrayHeight2_copyTo)[currentHeight];
        shadowEntry = (*this->arrayHeight2_shadows_copyFrom)[currentHeight];
        while (shadowEntry != nullptr) {
          if ((otherEntry == nullptr) || (shadowEntry->rightBound != otherEntry->rightBound) || (shadowEntry->leftBound != otherEntry->leftBound) || (shadowEntry->pixelTable != otherEntry->pixelTable)) {
            break;
          }
          shadowEntry = shadowEntry->next;
          otherEntry = otherEntry->next;
        }
        if ((shadowEntry != nullptr) || (otherEntry != nullptr)) {
          goto label_row_changed;
        }
        otherEntry = (*this->arrayHeight1_copyTo)[currentHeight];
        solidEntry = (*this->arrayHeight1_solids_copyFrom)[currentHeight];
        while (solidEntry != nullptr) {
          if ((otherEntry->pixelTable != solidEntry->pixelTable) || (otherEntry->leftBound != solidEntry->leftBound)) {
            break;
          }
          solidEntry = solidEntry->next;
          otherEntry = otherEntry->next;
        }
        if (solidEntry == nullptr) {
          goto label_next_row;
        }
      }
    label_row_changed:
      if (((*this->arrayHeight2_shadows_copyFrom)[currentHeight] == nullptr) && ((*this->arrayHeight2_copyTo)[currentHeight] == nullptr) && (PauseState == 0)) {
        if (otherEntry->pixelTable == solidEntry->pixelTable) {
          bound = solidEntry->leftBound;
          if (otherEntry->leftBound <= solidEntry->leftBound) {
            bound = otherEntry->leftBound;
          }
        }
        else {
          bound = solidEntry->rightBound;
        }
        currentX = bound;
        do {
          if (currentX == solidEntry->leftBound) {
            solidEntry = solidEntry->next;
          }
          if (currentX == otherEntry->leftBound) {
            otherEntry = otherEntry->next;
          }
          if ((otherEntry->pixelTable + (currentX - otherEntry->rightBound)) == (solidEntry->pixelTable + (currentX - solidEntry->rightBound))) {
            bound = otherEntry->leftBound;
            if (solidEntry->leftBound <= otherEntry->leftBound) {
              bound = solidEntry->leftBound;
            }
            nextX = bound;
          }
          else {
            bound = (solidEntry->leftBound > otherEntry->leftBound) ? otherEntry->leftBound : solidEntry->leftBound;
            nextX = bound;
            memcpy((byte*)((int16_t*)surfaceDesc.lpSurface + currentX) + pitchOffset, solidEntry->pixelTable + (currentX - solidEntry->rightBound), (nextX - currentX) * 2);
          }
          currentX = nextX;
        } while (currentX < this->copyWindowWidth);
      }
      else {
        for (solidEntry = (*this->arrayHeight1_solids_copyFrom)[currentHeight]; solidEntry != nullptr; solidEntry = solidEntry->next) {
          memcpy(SingleRowPixels640 + solidEntry->rightBound, solidEntry->pixelTable, (solidEntry->leftBound - solidEntry->rightBound) * 2);
        }
        for (shadowEntry = (*this->arrayHeight2_shadows_copyFrom)[currentHeight]; shadowEntry != nullptr; shadowEntry = shadowEntry->next) {
          for (solidEntry = (*this->arrayHeight1_solids_copyFrom)[currentHeight]; solidEntry != nullptr; solidEntry = solidEntry->next) {
            if (solidEntry->rightBound >= shadowEntry->leftBound) {
              break;
            }
            if ((shadowEntry->rightBound < solidEntry->leftBound) && (shadowEntry->layerIndex >= solidEntry->layerIndex)) {
              spanStart = ((shadowEntry->rightBound < solidEntry->rightBound) ? solidEntry->rightBound : shadowEntry->rightBound);
              spanEnd = ((shadowEntry->leftBound > solidEntry->leftBound) ? solidEntry->leftBound : shadowEntry->leftBound);
              sourceIndex = spanStart - shadowEntry->rightBound;
              if (spanStart < spanEnd) {
                halfMask = RgbMask >> 1;
                rowPixel = (uint16_t*)(SingleRowPixels640 + spanStart);
                pixelCount = spanEnd - spanStart;
                do {
                  *rowPixel = (((uint16_t)shadowEntry->pixelTable[sourceIndex] >> 1) & halfMask) + ((*rowPixel >> 1) & halfMask);
                  rowPixel = rowPixel + 1;
                  sourceIndex = sourceIndex + 1;
                  pixelCount = pixelCount - 1;
                } while (pixelCount != 0);
              }
            }
          }
        }
        memcpy((byte*)surfaceDesc.lpSurface + pitchOffset, SingleRowPixels640, this->copyWindowWidth * 2);
      }
    label_next_row:
      pitchOffset = pitchOffset + surfaceDesc.lPitch;
      currentHeight = currentHeight + 1;
    } while (currentHeight < this->copyWindowHeight);
  }
  PauseState = PauseState - (0 < PauseState);
  DirectDrawSurface->Unlock(nullptr);
}
