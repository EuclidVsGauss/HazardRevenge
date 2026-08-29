#include "HazardClasses/AnimationStatusSpell.hpp"
#include "HazardClasses/GameWindow.hpp"
#include "HazardClasses/GameWindowBase.hpp"
#include "HazardClasses/SceneClassCameraBase.hpp"
#include "HazardClasses/SceneClassMap.hpp"
#include "HazardClasses/SceneHandler.hpp"
#include "HazardClasses/Tilemap.hpp"
#include "HazardGlobals.hpp"
#include "HazardStructs/TileColorMaps.hpp"
#include "HazardStructs/TmpBackgroundSpriteInstance.hpp"
#include "HazardStructs/TmpObjectHuge.hpp"

__forceinline void SceneClassMap::InitializeObject_0x7d11(intptr_t param_2) {
  this->mainSceneHandler = (SceneHandler*)param_2;
  this->mainSceneHandler->primarySwitchSingleParam_AddObjectToScene_0x7d0f(this, 0x1);
}

__forceinline void SceneClassMap::DrawTilemap_0x7d3b() {
  Tilemap* currentTilemap;
  SceneClassCameraBase* currentCamera;
  TmpBackgroundSpriteInstance* currentSprite;
  int32_t cameraScrollX;
  uint32_t scrollRightOffset;
  uint32_t loopVariableForY;
  int32_t currentRowIndex;
  uint32_t cacheOffsetForScrollUpDown;

  currentTilemap = &this->tileLayout;
  currentCamera = this->mainSceneHandler->sceneCamera;

  int32_t cameraY = currentCamera->cameraCoordY;
  int32_t cameraX = currentCamera->cameraCoordX;
  int32_t cameraTileY = cameraY >> 4;
  int32_t cameraTileX = cameraX >> 4;
  currentTilemap->tileCacheIndex = (cameraY << 9) + cameraX - 0x200;

  int32_t firstColumn = (cameraTileX - currentTilemap->visibleWidthTiles) + -1;
  if (firstColumn < currentTilemap->currentRowIndex) {
    firstColumn = currentTilemap->currentRowIndex;
  }
  currentTilemap->currentRowIndex = firstColumn;
  while (currentTilemap->currentRowIndex < cameraTileX) {
    int32_t column = currentTilemap->visibleWidthTiles + currentTilemap->currentRowIndex;
    int32_t row = currentTilemap->currentColumnIndex;
    int32_t rowsLeft = currentTilemap->visibleHeightTiles;
    uint32_t cacheOffset = ((row * 0x200) + column) * 0x10;
    if (0 < rowsLeft) {
      do {
        currentTilemap->ScrollRight(cacheOffset & 0x3ffff, (uint8_t*)&currentTilemap->uniqueTilesArray[currentTilemap->tileMatrix[row++][column]]);
        cacheOffset = cacheOffset + 0x2000;
        rowsLeft = rowsLeft - 1;
      } while (rowsLeft != 0x0);
    }
    currentTilemap->currentRowIndex = currentTilemap->currentRowIndex + 1;
  }

  int32_t lastColumn = currentTilemap->visibleWidthTiles + cameraTileX;
  if (lastColumn > currentTilemap->currentRowIndex) {
    lastColumn = currentTilemap->currentRowIndex;
  }
  currentTilemap->currentRowIndex = lastColumn;
  while (currentTilemap->currentRowIndex > cameraTileX) {
    currentTilemap->ScrollLeft(currentTilemap->currentRowIndex + -1, currentTilemap->currentColumnIndex);
    currentTilemap->currentRowIndex = currentTilemap->currentRowIndex + -1;
  }

  int32_t firstRow = (cameraTileY - currentTilemap->visibleHeightTiles) + -1;
  if (firstRow < currentTilemap->currentColumnIndex) {
    firstRow = currentTilemap->currentColumnIndex;
  }
  currentTilemap->currentColumnIndex = firstRow;
  while (currentTilemap->currentColumnIndex < cameraTileY) {
    currentTilemap->ScrollUpDown(currentTilemap->currentRowIndex, currentTilemap->currentColumnIndex + currentTilemap->visibleHeightTiles);
    currentTilemap->currentColumnIndex = currentTilemap->currentColumnIndex + 1;
  }

  int32_t lastRow = currentTilemap->visibleHeightTiles + cameraTileY;
  if (lastRow > currentTilemap->currentColumnIndex) {
    lastRow = currentTilemap->currentColumnIndex;
  }
  currentTilemap->currentColumnIndex = lastRow;
  while (currentTilemap->currentColumnIndex > cameraTileY) {
    currentTilemap->ScrollUpDown(currentTilemap->currentRowIndex, currentTilemap->currentColumnIndex + -1);
    currentTilemap->currentColumnIndex = currentTilemap->currentColumnIndex + -1;
  }

  cacheOffsetForScrollUpDown = 0;
  do {
    scrollRightOffset = currentTilemap->tileCacheIndex + 0x200;
    currentTilemap->tileCacheIndex = scrollRightOffset;
    GameWindowRightSide->RenderClippedRectangle(0, cacheOffsetForScrollUpDown, currentTilemap->tileCacheData->start + (scrollRightOffset & 0x3ffff), 0x1ef, 1, 0);
    cacheOffsetForScrollUpDown = cacheOffsetForScrollUpDown + 1;
  } while ((int32_t)cacheOffsetForScrollUpDown < 0x1e0);

  currentCamera = this->mainSceneHandler->sceneCamera;
  cameraScrollX = currentCamera->cameraCoordX;
  currentRowIndex = currentCamera->cameraCoordY;
  scrollRightOffset = cameraScrollX - 0x100;
  scrollRightOffset = (((int32_t)scrollRightOffset <= 0) - 1) & scrollRightOffset;
  cacheOffsetForScrollUpDown = currentRowIndex - 0x100;
  cacheOffsetForScrollUpDown = (((int32_t)cacheOffsetForScrollUpDown <= 0) - 1) & cacheOffsetForScrollUpDown;
  if ((int32_t)cacheOffsetForScrollUpDown <= currentRowIndex + 0x360) {
    do {
      if ((int32_t)scrollRightOffset <= cameraScrollX + 0x36f) {
        loopVariableForY = scrollRightOffset;
        do {
          for (currentSprite = this->locationOfBackgroundSprites[(int32_t)cacheOffsetForScrollUpDown >> 8][(int32_t)loopVariableForY >> 8]; currentSprite != nullptr; currentSprite = currentSprite->overlayedObject) {
            currentCamera = this->mainSceneHandler->sceneCamera;

            currentCamera->DrawSprite(currentSprite->coordX, currentSprite->coordY, currentSprite->backgroundSprites, currentSprite->overlayIndex);
            if (currentSprite->backgroundShadowSprites != nullptr) {
              currentCamera = this->mainSceneHandler->sceneCamera;
              currentCamera->DrawSprite(currentSprite->coordX, currentSprite->coordY, currentSprite->backgroundShadowSprites, -currentSprite->coordY);
            }
          }
          loopVariableForY = loopVariableForY + 0x100;
          cameraScrollX = this->mainSceneHandler->sceneCamera->cameraCoordX;
        } while ((int32_t)loopVariableForY <= cameraScrollX + 0x36f);
      }
      cacheOffsetForScrollUpDown = cacheOffsetForScrollUpDown + 0x100;
    } while ((int32_t)cacheOffsetForScrollUpDown <= this->mainSceneHandler->sceneCamera->cameraCoordY + 0x360);
    return;
  }
}

void SceneClassMap::primarySwitchSingleParam(int32_t param_1, intptr_t param_2, intptr_t param_3) {

  (void)param_3;

  switch (param_1) {
  case 0x7d11:
    this->InitializeObject_0x7d11(param_2);
    break;
  case 0x7d3b:
    this->DrawTilemap_0x7d3b();
    break;
  }
}
