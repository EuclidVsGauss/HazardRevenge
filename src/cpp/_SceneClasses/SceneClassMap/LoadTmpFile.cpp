#include "HazardClasses/AnimationStatusSpell.hpp"
#include "HazardClasses/GameWindowBase.hpp"
#include "HazardClasses/GridHandler.hpp"
#include "HazardClasses/SceneClassMap.hpp"
#include "HazardClasses/SceneHandler.hpp"
#include "HazardClasses/Tilemap.hpp"
#include "HazardClasses/UnpackedFileBase.hpp"
#include "HazardExterns/SceneClassMap.hpp"
#include "HazardGlobals.hpp"
#include "HazardStructs/ImageVectorWithHeader.hpp"
#include "HazardStructs/LargeTmpObject.hpp"
#include "HazardStructs/TileColorMaps.hpp"
#include "HazardStructs/TmpBackgroundSpriteInstance.hpp"

void SceneClassMap::LoadTmpFile(char* filename) {

  UnpackedFileBase* loadedTmp;
  TileColorMaps* tmpTiles;
  TmpBackgroundSpriteInstance* tmpBackground;
  ImageVectorWithHeader* shadowSprite;
  ImageVectorWithHeader* solidSprite;
  SceneHandler* scene;
  TmpBackgroundSpriteInstance* instance;
  byte* imageStart;
  int32_t colorIndex;
  int32_t bmpY;
  int32_t x;
  int16_t spriteWidth;
  int16_t spriteHeight;
  int32_t readCount;
  int32_t rowCounter;
  int32_t centerX;
  int16_t centerY;
  int32_t mapHeightTiles;
  int32_t loadedTileColor;
  int16_t shortLoadedTileColor;
  int32_t mapWidthTiles;
  byte overlay;
  int16_t colorPalette[256];

  mapWidthTiles = 0;
  mapHeightTiles = 0;
  readCount = 0;
  loadedTmp = UnpackedFileBase::LoadFileFromArchive(filename, 0x20000);
  loadedTmp->readFile(&readCount, 2);
  loadedTmp->readFile((&mapWidthTiles), 2);
  loadedTmp->readFile((&mapHeightTiles), 2);
  this->mainSceneHandler->mapWidth = (mapWidthTiles + 2) * 16;
  this->mainSceneHandler->mapHeight = (mapHeightTiles + 2) * 16;
  tmpTiles = new TileColorMaps[readCount];
  this->uniqueTileColorMaps = tmpTiles;
  loadedTmp->readFile(tmpTiles, readCount * sizeof(TileColorMaps));

  for (colorIndex = 0; colorIndex < readCount * 256; colorIndex = colorIndex + 1) {
    loadedTileColor = this->uniqueTileColorMaps->colorMap[colorIndex];
    this->uniqueTileColorMaps->colorMap[colorIndex] = (((((loadedTileColor & 31) << 3) >> InvBlueOffset) << BlueOffset1) + (((loadedTileColor >> 3 & 0xfc) >> InvGreenOffset) << GreenOffset1) + (((loadedTileColor >> 8 & 0xf8) >> InvRedOffset) << RedOffset1));
  }

  colorIndex = 0;
  this->tileLayout.InitialiseTilemap(mapWidthTiles + 8, mapHeightTiles + 8);
  this->tileLayout.uniqueTilesArray = this->uniqueTileColorMaps;

  rowCounter = 0;
  if (0 < mapHeightTiles) {
    x = 1;

    do {
      loadedTmp->readFile(&shortLoadedTileColor, 2);
      colorIndex = colorIndex + 1;

      this->tileLayout.tileMatrix[x][colorIndex] = shortLoadedTileColor;
      if (colorIndex >= mapWidthTiles) {
        x = x + 1;
        rowCounter = rowCounter + 1;
        colorIndex = 0;
      }
    } while (rowCounter < mapHeightTiles);
  }

  this->tileLayout.BuildTileCache(495, 480);
  this->mainSceneHandler->InitializeGridMaps(mapWidthTiles + 4, mapHeightTiles + 4);
  colorIndex = 0;
  if (0 < mapHeightTiles) {
    centerX = 1;
    rowCounter = 1;
    do {
      x = rowCounter;
      loadedTileColor = loadedTmp->readByte();
      scene = this->mainSceneHandler;
      colorIndex = colorIndex + 1;
      scene->__InlineSetTileAttribute(x, colorIndex, (byte)loadedTileColor);
      scene->__InlineSetCollision(rowCounter, colorIndex, ((((byte)loadedTileColor & 3) != 1) ? -2 : -1));
      if ((loadedTileColor & 3U) != 0) {
        this->mainSceneHandler->PaddedGridMap_LineOfSight[centerX >> 1][colorIndex >> 1] = 1;
      }
      if ((loadedTileColor & 0xcU) != 0) {
        this->mainSceneHandler->PaddedGridMap_LineOfSight[centerX >> 1][colorIndex >> 1] = 0;
      }
      if (colorIndex >= mapWidthTiles) {
        rowCounter = rowCounter + 1;
        centerX = centerX + 1;
        colorIndex = 0;
      }
    } while (centerX + -1 < mapHeightTiles);
  }

  loadedTmp->readFile(&readCount, 2);
  this->loadedBackgroundSprites = new ImageVectorWithHeader*[readCount + 1];
  this->loadedBackgroundShadowSprites = new ImageVectorWithHeader*[readCount];
  rowCounter = 0;
  if (0 < readCount) {
    while (rowCounter < readCount) {
      loadedTmp->readFile(&spriteWidth, 2);
      loadedTmp->readFile(&spriteHeight, 2);
      loadedTmp->readFile((&centerX), 2);
      loadedTmp->readFile(&centerY, 2);
      loadedTmp->readFile(&overlay, 1);

      if (BackgroundSpriteObject.size < (int32_t)spriteHeight * (int32_t)spriteWidth) {
        if (BackgroundSpriteImageAddress != nullptr) {
          delete BackgroundSpriteImageAddress;
        }
        BackgroundSpriteObject.size = (int32_t)spriteHeight * (int32_t)spriteWidth;
        BackgroundSpriteImageAddress = new byte[BackgroundSpriteObject.size + 1];
      }

      loadedTmp->readFile(BackgroundSpriteImageAddress, (int32_t)spriteHeight * (int32_t)spriteWidth);
      loadedTmp->readFile(colorPalette, 512);
      colorIndex = rowCounter;

      for (int32_t paletteIndex = 0; paletteIndex < 256; paletteIndex++) {
        loadedTileColor = colorPalette[paletteIndex];
        colorPalette[paletteIndex] = (int16_t)(((int32_t)(loadedTileColor >> 8 & 0xf8) >> InvRedOffset) << RedOffset1) + (int16_t)(((int32_t)(loadedTileColor >> 3 & 0xfc) >> InvGreenOffset) << GreenOffset1) + (int16_t)(((int32_t)((loadedTileColor & 31) << 3) >> InvBlueOffset) << BlueOffset1);
      }

      bmpY = 0;
      this->loadedBackgroundShadowSprites[rowCounter] = nullptr;

      x = spriteWidth * spriteHeight;
      if (0 < x) {
        while (bmpY < x) {
          if (BackgroundSpriteImageAddress[bmpY] == 1) {
            shadowSprite = DecodeShadowSprite(BackgroundSpriteImageAddress, spriteWidth, spriteHeight, 1, 0, (int32_t)(int16_t)centerX, (int32_t)centerY);
            this->loadedBackgroundShadowSprites[colorIndex] = shadowSprite;
            break;
          }
          bmpY = bmpY + 1;
        }
      }
      imageStart = BackgroundSpriteImageAddress;
      if (bmpY < spriteHeight * spriteWidth) {
        do {
          if (imageStart[bmpY] == 1) {
            imageStart[bmpY] = 0;
            imageStart = BackgroundSpriteImageAddress;
          }
          bmpY = bmpY + 1;
        } while (bmpY < spriteHeight * spriteWidth);
      }
      solidSprite = DecodeSolidSprite(imageStart, spriteWidth, spriteHeight, 0, colorPalette, centerX, centerY);
      rowCounter = colorIndex + 1;
      this->loadedBackgroundSprites[colorIndex] = solidSprite;
    }
  }
  this->loadedBackgroundSprites[rowCounter] = nullptr;

  this->locationOfBackgroundSprites = (TmpBackgroundSpriteInstance***)new byte[((this->mainSceneHandler->mapHeight >> 8) + 5) * sizeof(int32_t*)];
  scene = this->mainSceneHandler;
  for (x = 0; x < (scene->mapHeight >> 8) + 4; x = x + 1) {
    this->locationOfBackgroundSprites[x] = (TmpBackgroundSpriteInstance**)new byte[((scene->mapWidth >> 8) + 4) * sizeof(int32_t*)];
    for (colorIndex = 0; colorIndex < (this->mainSceneHandler->mapWidth >> 8) + 4; colorIndex = colorIndex + 1) {
      this->locationOfBackgroundSprites[x][colorIndex] = nullptr;
    }
    scene = this->mainSceneHandler;
  }
  this->locationOfBackgroundSprites[x] = nullptr;

  loadedTmp->readFile(&readCount, 2);
  this->instancesOfBackgroundSprites = new TmpBackgroundSpriteInstance[readCount];

  for (rowCounter = 0; rowCounter < readCount; rowCounter = rowCounter + 1) {
    loadedTmp->readFile(&centerY, 2);
    loadedTmp->readFile(&spriteWidth, 2);
    loadedTmp->readFile(&spriteHeight, 2);
    loadedTmp->readFile(&centerX, 2);
    this->instancesOfBackgroundSprites[rowCounter].coordX = centerY + 16;
    this->instancesOfBackgroundSprites[rowCounter].coordY = spriteWidth + 16;
    if (spriteHeight == 0) {
      x = spriteWidth;
    }
    else if (spriteHeight > 1) {
      x = spriteWidth + 960;
    }
    else {
      x = spriteWidth + 496;
    }
    this->instancesOfBackgroundSprites[rowCounter].overlayIndex = x;
    this->instancesOfBackgroundSprites[rowCounter].backgroundSprites = this->loadedBackgroundSprites[centerX];
    this->instancesOfBackgroundSprites[rowCounter].backgroundShadowSprites = this->loadedBackgroundShadowSprites[centerX];
    instance = this->instancesOfBackgroundSprites;
    instance[rowCounter].overlayedObject = this->locationOfBackgroundSprites[instance[rowCounter].coordY >> 8][instance[rowCounter].coordX >> 8];
    tmpBackground = this->instancesOfBackgroundSprites + rowCounter;
    this->locationOfBackgroundSprites[tmpBackground->coordY >> 8][tmpBackground->coordX >> 8] = tmpBackground;
  }
  if (loadedTmp != nullptr) {
    delete loadedTmp;
  }
}
