#include <stddef.h>
#include "HazardClasses/AnimationStatusSpell.hpp"
#include "HazardGlobals.hpp"
#include <stddef.h>
#include "HazardStructs/ImageVectorWithHeader.hpp"

ImageVectorWithHeader* __fastcall DecodeShadowSprite(byte* imageVector, int32_t width, int32_t height, int32_t transparentColor, int32_t fillColor, int32_t centerX, int32_t centerY) {
  int32_t topTrimRows;
  int32_t bottomTrimBytes;
  int32_t imageSize;
  int32_t dataOffset;
  int32_t currentY;
  int32_t xPosition;
  int32_t pixelCount;
  int32_t transparentCount;
  int32_t fillIndex;
  byte* rowPtr;
  byte* tailPtr;
  int16_t* dataStart;
  ImageVectorWithHeader* shadowSprite;

  for (topTrimRows = 0; (imageVector[topTrimRows] != (byte)transparentColor) && (topTrimRows < width * height); topTrimRows = topTrimRows + 1) {
  }
  topTrimRows = topTrimRows / width;
  height = height - topTrimRows;
  centerY = centerY - topTrimRows;
  imageVector = imageVector + (topTrimRows * width);
  rowPtr = imageVector;
  imageSize = width * height;

  tailPtr = imageVector + imageSize - 1;
  bottomTrimBytes = 0;
  while ((*tailPtr != (byte)transparentColor) && (bottomTrimBytes < imageSize)) {
    bottomTrimBytes = bottomTrimBytes + 1;
    tailPtr = tailPtr - 1;
  }
  height = height - (bottomTrimBytes / width);

  dataOffset = 0;
  for (currentY = 0; currentY < height; currentY = currentY + 1) {
    for (xPosition = 0; xPosition < width;) {
      byte currentPixel = rowPtr[xPosition];
      for (; (currentPixel != (byte)transparentColor) && (xPosition < width); xPosition = xPosition + 1) {
        currentPixel = rowPtr[xPosition + 1];
      }
      transparentCount = 0;
      while ((rowPtr[xPosition] == (byte)transparentColor) && (xPosition < width)) {
        xPosition = xPosition + 1;
        transparentCount = transparentCount + 1;
      }
      dataOffset = dataOffset + 2 + transparentCount;
    }
    rowPtr = rowPtr + width;
  }

  shadowSprite = (ImageVectorWithHeader*)new int16_t[dataOffset + height * (int32_t)(sizeof(int16_t*) / sizeof(int16_t)) + (int32_t)(offsetof(ImageVectorWithHeader, varibleArray) / sizeof(int16_t))];
  shadowSprite->spriteCoordX = centerX;
  shadowSprite->spriteCoordY = centerY;
  shadowSprite->startOfImageAddress = (int16_t**)shadowSprite->varibleArray;
  shadowSprite->spriteWidth1 = width;
  shadowSprite->spriteWidth2 = height;
  dataStart = (int16_t*)((int16_t**)shadowSprite->varibleArray + height);

  dataOffset = 0;
  for (currentY = 0; currentY < height; currentY = currentY + 1) {
    shadowSprite->startOfImageAddress[currentY] = dataStart + dataOffset;
    for (xPosition = 0; xPosition < width;) {
      pixelCount = 0;
      while ((imageVector[xPosition] != (byte)transparentColor) && (xPosition < width)) {
        xPosition = xPosition + 1;
        pixelCount = pixelCount + 1;
      }
      transparentCount = 0;
      while ((imageVector[xPosition] == (byte)transparentColor) && (xPosition < width)) {
        xPosition = xPosition + 1;
        transparentCount = transparentCount + 1;
      }
      dataStart[dataOffset] = (int16_t)pixelCount;
      dataStart[dataOffset + 1] = (int16_t)transparentCount;
      for (fillIndex = 0; fillIndex < transparentCount; fillIndex = fillIndex + 1) {
        dataStart[dataOffset + 2 + fillIndex] = (int16_t)fillColor;
      }
      dataOffset = dataOffset + 2 + transparentCount;
    }
    imageVector = imageVector + width;
  }
  return shadowSprite;
}
