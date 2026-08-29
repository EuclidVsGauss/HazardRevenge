#include "HazardClasses/AnimationStatusSpell.hpp"
#include "HazardClasses/CoreActClass.hpp"
#include "HazardClasses/UnpackedFileBase.hpp"
#include "HazardExterns/CoreActClass.hpp"
#include "HazardGlobals.hpp"
#include "HazardStructs/ImageVectorWithHeader.hpp"
#include "HazardStructs/SpriteMapPair.hpp"

void CoreActClass::LoadActSpriteData(char* sprFilename, int32_t dimension1, int32_t dimension2) {

  byte readByte;
  byte byteToDuplicate;
  UnpackedFileBase* sprFile;
  uint32_t bytesToCopy;
  ImageVectorWithHeader* shadowSprite;
  ImageVectorWithHeader* solidSprite;
  SpriteMapPair* currentEntry;
  byte* packedPixelBuffer;
  uint16_t* colorPixel;
  int32_t colorsCounter;
  int16_t spriteWidth;
  int16_t spriteHeight;
  int16_t numberSprFrames;
  CoreActClass* actObject;
  int16_t tempOffsetX;
  int16_t tempOffsetY;
  int16_t numberColors;
  SpriteMapPair* searchPtr;
  int32_t frameIndex;
  int32_t pixelCount;
  int32_t totalPixels;
  int16_t colorArray[256];

  searchPtr = LoadActHelperSpriteMapPair;
  while (searchPtr != nullptr) {
    if (strcmp(searchPtr->sprName, sprFilename) == 0) {
      break;
    }
    searchPtr = searchPtr->previous;
  }
  if ((searchPtr != nullptr) && (searchPtr->scalar > 0)) {
    this->solidSpriteMap = searchPtr->imageVectors;
    this->shadowSpriteMap = searchPtr->sprImageArray;
    searchPtr->scalar++;
    return;
  }
  actObject = this;
  sprFile = UnpackedFileBase::LoadFileFromArchive(sprFilename, 0x20000);
  sprFile->readFile(&numberSprFrames, 2);
  this->solidSpriteMap = (ImageVectorWithHeader**)new byte[((numberSprFrames * sizeof(int32_t*)) + sizeof(int32_t*))];
  this->shadowSpriteMap = (ImageVectorWithHeader**)new byte[(numberSprFrames * sizeof(int32_t*))];
  for (frameIndex = 0; frameIndex < numberSprFrames; frameIndex++) {

    sprFile->readFile(&numberColors, 2);
    if (numberColors != 0) {
      sprFile->readFile(colorArray, numberColors << 1);
      for (colorsCounter = 0; colorsCounter < numberColors; colorsCounter++) {
        int32_t color = colorArray[colorsCounter];
        colorArray[colorsCounter] = (int16_t)(((((color & 0x1f) << 3) >> InvBlueOffset) << BlueOffset1) +
                                              ((((color >> 3) & 0xfc) >> InvGreenOffset) << GreenOffset1) +
                                              ((((color >> 8) & 0xf8) >> InvRedOffset) << RedOffset1));
      }
    }
    sprFile->readFile(&tempOffsetX, 2);
    sprFile->readFile(&tempOffsetY, 2);
    sprFile->readFile(&spriteWidth, 2);
    sprFile->readFile(&spriteHeight, 2);
    if ((int32_t)SizeInMemory_ActString < spriteHeight * spriteWidth) {
      if (NestedLoadActHelperConstant != nullptr) {
#ifdef _MSC_VER
        delete NestedLoadActHelperConstant;
#else
        delete[] NestedLoadActHelperConstant;
#endif
      }
      SizeInMemory_ActString = spriteHeight * spriteWidth;
#ifdef _MSC_VER
      NestedLoadActHelperConstant = new byte[SizeInMemory_ActString];
#else
      NestedLoadActHelperConstant = new byte[SizeInMemory_ActString + 4]();
#endif
    }
    totalPixels = spriteHeight * spriteWidth;
    pixelCount = 0;

    packedPixelBuffer = NestedLoadActHelperConstant;
    if (0 < totalPixels) {
      while (pixelCount < totalPixels) {
        readByte = sprFile->readByte();

        if (readByte > 128) {
          bytesToCopy = readByte & 127;
          byteToDuplicate = sprFile->readByte();
          memset(packedPixelBuffer + pixelCount, byteToDuplicate, bytesToCopy);
        }
        else {
          bytesToCopy = (uint32_t)readByte;
          sprFile->readFile((packedPixelBuffer + pixelCount), bytesToCopy);
        }
        pixelCount = pixelCount + bytesToCopy;
      };
    }
    shadowSprite = DecodeShadowSprite(NestedLoadActHelperConstant, spriteWidth, spriteHeight, 1, 0, tempOffsetX - dimension1, tempOffsetY - dimension2);
    actObject->shadowSpriteMap[frameIndex] = shadowSprite;
    pixelCount = 0;
    packedPixelBuffer = NestedLoadActHelperConstant;
    if (0 < spriteHeight * spriteWidth) {
      do {
        if (packedPixelBuffer[pixelCount] == 1) {
          packedPixelBuffer[pixelCount] = 0;
          packedPixelBuffer = NestedLoadActHelperConstant;
        }
        pixelCount = pixelCount + 1;

      } while (pixelCount < spriteHeight * spriteWidth);
    }
    solidSprite = DecodeSolidSprite(packedPixelBuffer, spriteWidth, spriteHeight, 0, (int16_t*)colorArray, tempOffsetX - dimension1, tempOffsetY - dimension2);

    actObject->solidSpriteMap[frameIndex] = solidSprite;
  }
  this->solidSpriteMap[frameIndex] = nullptr;
  if (sprFile != nullptr) {
    delete sprFile;
  }
  if (searchPtr != nullptr) {
    searchPtr->imageVectors = this->solidSpriteMap;
    searchPtr->sprImageArray = this->shadowSpriteMap;
    searchPtr->scalar = 1;
    return;
  }
  currentEntry = new SpriteMapPair;
  strcpy(currentEntry->sprName, sprFilename);
  currentEntry->imageVectors = actObject->solidSpriteMap;
  currentEntry->sprImageArray = actObject->shadowSpriteMap;
  currentEntry->scalar = 1;
  currentEntry->previous = LoadActHelperSpriteMapPair;
  LoadActHelperSpriteMapPair = currentEntry;
}
