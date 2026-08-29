#include "HazardClasses/GameWindow.hpp"
#include "HazardClasses/RenderArrays.hpp"
#include "HazardGlobals.hpp"
#include "HazardStructs/RenderBufferWrapper.hpp"
#include "HazardStructs/RenderListEntry.hpp"
#include "HazardStructs/RenderNodeBlock.hpp"

void RenderArrays::ManageRenderLayers(int32_t runningHeight, int32_t flooredWidth, int32_t cappedWidth, int16_t* runningValue, int32_t layerIndex) {
  uint16_t layerIndexAsU16;
  int16_t leftBoundTemp;
  int16_t rightBoundTemp;
  uint16_t layerIndexAsU16_2;
  RenderNodeBlock* nextBlockCandidate;
  RenderListEntry* currentShadowEntry;
  RenderNodeBlock* writeBlockCandidate;

  RenderListEntry* currentSolidEntry;
  RenderListEntry* nextSolidEntry;
  RenderNodeBlock* newBlockCandidate;
  RenderListEntry* rightBoundaryEntry;
  int32_t startX;
  int32_t endX;
  RenderListEntry* solidHead;
  RenderListEntry* newEntry;

  RenderBufferWrapper* bufferWrapper;

  layerIndexAsU16_2 = (uint16_t)layerIndex;
  rightBoundTemp = (int16_t)layerIndex;

  if (layerIndex < 0) {

    bufferWrapper = this->ptrWrapper;
    if (bufferWrapper->entryIndex == 0x10000) {
      if (bufferWrapper->writeBlock->nextBlock == nullptr) {
        nextBlockCandidate = new RenderNodeBlock;
        nextBlockCandidate->nextBlock = nullptr;
        bufferWrapper->writeBlock->nextBlock = nextBlockCandidate;
      }
      writeBlockCandidate = bufferWrapper->writeBlock->nextBlock;
      bufferWrapper->entryIndex = 0;
      bufferWrapper->writeBlock = writeBlockCandidate;
    }
    currentShadowEntry = bufferWrapper->writeBlock->entries + bufferWrapper->entryIndex;
    bufferWrapper->entryIndex = bufferWrapper->entryIndex + 1;
    currentShadowEntry->rightBound = (int16_t)flooredWidth;
    currentShadowEntry->leftBound = (int16_t)cappedWidth;
    currentShadowEntry->layerIndex = (uint16_t)-rightBoundTemp;
    currentShadowEntry->pixelTable = runningValue;

    solidHead = (*this->arrayHeight2_shadows_copyFrom)[runningHeight];
    if ((solidHead != nullptr) && ((int32_t)solidHead->layerIndex <= -layerIndex)) {
      while ((solidHead->next != nullptr) && ((int32_t)solidHead->next->layerIndex <= -layerIndex)) {
        solidHead = solidHead->next;
      }
      currentShadowEntry->next = solidHead->next;
      solidHead->next = currentShadowEntry;
      return;
    }
    currentShadowEntry->next = solidHead;
    (*this->arrayHeight2_shadows_copyFrom)[runningHeight] = currentShadowEntry;
    return;
  }

  solidHead = (*this->arrayHeight1_solids_copyFrom)[runningHeight];
  while (solidHead->rightBound > flooredWidth || flooredWidth >= solidHead->leftBound) {
    solidHead = solidHead->next;
  }

  if (cappedWidth > 0) {
    do {
      layerIndexAsU16 = solidHead->layerIndex;
      currentSolidEntry = solidHead;
      while ((int32_t)layerIndexAsU16 > layerIndex && currentSolidEntry->leftBound < cappedWidth) {
        currentSolidEntry = currentSolidEntry->next;
        layerIndexAsU16 = currentSolidEntry->layerIndex;
      }

      if ((int32_t)currentSolidEntry->layerIndex > layerIndex) {
        break;
      }

      leftBoundTemp = currentSolidEntry->leftBound;
      solidHead = currentSolidEntry;
      while (leftBoundTemp < cappedWidth && (int32_t)solidHead->layerIndex <= layerIndex) {
        solidHead = solidHead->next;
        leftBoundTemp = solidHead->leftBound;
      }

      leftBoundTemp = currentSolidEntry->rightBound;
      startX = leftBoundTemp;
      if (startX < flooredWidth) {
        startX = flooredWidth;
      }
      startX = (int16_t)startX;
      if ((int32_t)solidHead->layerIndex <= layerIndex) {
        endX = solidHead->leftBound;
        if (endX > cappedWidth) {
          endX = cappedWidth;
        }
      }
      else {
        endX = solidHead->rightBound;
      }
      endX = (int16_t)endX;

      if (currentSolidEntry == solidHead) {

        if (endX != currentSolidEntry->leftBound) {
          bufferWrapper = this->ptrWrapper;
          if (bufferWrapper->entryIndex == 0x10000) {
            if (bufferWrapper->writeBlock->nextBlock == nullptr) {
              writeBlockCandidate = new RenderNodeBlock;
              writeBlockCandidate->nextBlock = nullptr;
              bufferWrapper->writeBlock->nextBlock = writeBlockCandidate;
            }
            writeBlockCandidate = bufferWrapper->writeBlock->nextBlock;
            bufferWrapper->entryIndex = 0;
            bufferWrapper->writeBlock = writeBlockCandidate;
          }
          newEntry = bufferWrapper->writeBlock->entries + bufferWrapper->entryIndex;
          bufferWrapper->entryIndex = bufferWrapper->entryIndex + 1;
          newEntry->rightBound = endX;
          newEntry->leftBound = currentSolidEntry->leftBound;
          newEntry->pixelTable = currentSolidEntry->pixelTable + (endX - currentSolidEntry->rightBound);
          newEntry->layerIndex = currentSolidEntry->layerIndex;
          newEntry->next = currentSolidEntry->next;
        }
        else {
          newEntry = currentSolidEntry->next;
        }

        if (currentSolidEntry->rightBound != startX) {
          currentSolidEntry->leftBound = startX;
          bufferWrapper = this->ptrWrapper;
          if (bufferWrapper->entryIndex == 0x10000) {
            if (bufferWrapper->writeBlock->nextBlock == nullptr) {
              writeBlockCandidate = new RenderNodeBlock;
              writeBlockCandidate->nextBlock = nullptr;
              bufferWrapper->writeBlock->nextBlock = writeBlockCandidate;
            }
            writeBlockCandidate = bufferWrapper->writeBlock->nextBlock;
            bufferWrapper->entryIndex = 0;
            bufferWrapper->writeBlock = writeBlockCandidate;
          }
          nextSolidEntry = bufferWrapper->writeBlock->entries + bufferWrapper->entryIndex;
          bufferWrapper->entryIndex = bufferWrapper->entryIndex + 1;
          currentSolidEntry->next = nextSolidEntry;
          currentSolidEntry = nextSolidEntry;
        }

        currentSolidEntry->rightBound = startX;
        currentSolidEntry->leftBound = endX;
        currentSolidEntry->layerIndex = layerIndexAsU16_2;
        currentSolidEntry->next = newEntry;
        currentSolidEntry->pixelTable = runningValue + (startX - flooredWidth);
      }
      else {

        if (leftBoundTemp != startX) {
          currentSolidEntry->leftBound = startX;
          bufferWrapper = this->ptrWrapper;
          if (bufferWrapper->entryIndex == 0x10000) {
            if (bufferWrapper->writeBlock->nextBlock == nullptr) {
              newBlockCandidate = new RenderNodeBlock;
              newBlockCandidate->nextBlock = nullptr;
              bufferWrapper->writeBlock->nextBlock = newBlockCandidate;
            }
            writeBlockCandidate = bufferWrapper->writeBlock->nextBlock;
            bufferWrapper->entryIndex = 0;
            bufferWrapper->writeBlock = writeBlockCandidate;
          }
          rightBoundaryEntry = bufferWrapper->writeBlock->entries + bufferWrapper->entryIndex;
          bufferWrapper->entryIndex = bufferWrapper->entryIndex + 1;
          currentSolidEntry->next = rightBoundaryEntry;
          currentSolidEntry = rightBoundaryEntry;
        }

        currentSolidEntry->rightBound = startX;
        currentSolidEntry->leftBound = endX;
        currentSolidEntry->layerIndex = layerIndexAsU16_2;
        currentSolidEntry->pixelTable = runningValue + (startX - flooredWidth);

        if (solidHead->leftBound == endX) {
          currentSolidEntry->next = solidHead->next;
        }
        else {
          currentSolidEntry->next = solidHead;
          leftBoundTemp = solidHead->rightBound;
          solidHead->rightBound = endX;
          solidHead->pixelTable = solidHead->pixelTable + (endX - leftBoundTemp);
        }
      }
    } while (endX < cappedWidth);
  }
}
