#include "HazardClasses/AnimationStatusSpell.hpp"
#include "HazardClasses/GridHandler.hpp"
#include "HazardClasses/SceneClassCameraBase.hpp"
#include "HazardEnums/DrawLayer.hpp"
#include "HazardExterns/GridHandler.hpp"
#include "HazardGlobals.hpp"

void GridHandler::UpdateVisibilityRendering(uint32_t positionX, uint32_t positionY, SceneClassCameraBase* camera, int32_t mode) {
  byte currentTile;
  int32_t relativeY;
  int32_t runLength;
  int32_t drawWidth;
  int32_t alignedX;
  int32_t tileX;
  int32_t tileY;
  byte* scanPtr;

  if (mode != 0) {
    alignedX = positionX & 0xfffffff0;
    tileY = camera->cameraCoordX & 0xfffffff0;
    tileX = camera->cameraCoordY & 0xfffffff0;
    positionY = positionY & 0xfffffff0;
    for (; tileX < camera->cameraCoordY + 0x1e0; tileX = tileX + 0x10) {
      relativeY = tileX - positionY;
      if ((relativeY >= -0x10) && (relativeY < 0x30)) {
        if (tileY < alignedX - 0x10) {
          camera->DrawRectangle(tileY, tileX, CameraCanvas, (alignedX - tileY) - 0x10, 0x10, DrawLayer::Layer0xFFFF000B);
        }
        camera->DrawRectangle(alignedX + 0x30, tileX, CameraCanvas, 0x20f, 0x10, DrawLayer::Layer0xFFFF000B);
      }
      else {
        camera->DrawRectangle(tileY, tileX, CameraCanvas, 0x20f, 0x10, DrawLayer::Layer0xFFFF000B);
      }
    }
  }
  else {
    tileY = camera->cameraCoordX & 0xffffffe0;
    for (tileX = camera->cameraCoordY & 0xffffffe0; tileX < camera->cameraCoordY + 0x1e0; tileX = tileX + 0x20) {
      scanPtr = this->PaddedGridMap_Visibility[tileX >> 5] + (tileY >> 5);
      runLength = 0;
      do {
        if (*scanPtr == '\0') {
          currentTile = scanPtr[1];
          drawWidth = 0x20;
          runLength = runLength + 0x20;
          scanPtr = scanPtr + 1;
          while ((currentTile == '\0') && (runLength <= 0x20f)) {
            currentTile = scanPtr[1];
            drawWidth = drawWidth + 0x20;
            runLength = runLength + 0x20;
            scanPtr = scanPtr + 1;
          }
          camera->DrawRectangle((runLength - drawWidth) + tileY, tileX, CameraCanvas, drawWidth, 0x20, DrawLayer::Layer0xFFFF000B);
        }
        else {
          currentTile = scanPtr[1];
          runLength = runLength + 0x10;
          scanPtr = scanPtr + 1;
          while ((currentTile != '\0') && (runLength <= 0x20f)) {
            currentTile = scanPtr[1];
            runLength = runLength + 0x20;
            scanPtr = scanPtr + 1;
          }
        }
      } while (runLength <= 0x1ef);
    }
  }
}
