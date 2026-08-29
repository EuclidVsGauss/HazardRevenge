#include <stddef.h>
#include "HazardClasses/AnimationStatusSpell.hpp"
#include "HazardGlobals.hpp"
#include "HazardStructs/ImageVectorWithHeader.hpp"
#ifndef _MSC_VER
#include <vector>
#endif

ImageVectorWithHeader* __fastcall DecodeSolidSprite(byte* startOfImage, int32_t length1, int32_t length2, int32_t null, int16_t* shortColorMapAddress, int32_t halfLength1, int32_t halfLength2) {
  byte currentByte;
  int32_t topRows;
  int32_t bottomBytes;
  int32_t imageSize;
  int32_t rowCount;
  int32_t rowIndex;
  int32_t position;
  int32_t skipCount;
  int32_t pixelCount;
  int32_t pixelIndex;
  byte* rowPointer;
  byte* tailPointer;
  int16_t* dataStart;
  ImageVectorWithHeader* result;

#ifndef _MSC_VER
  static std::vector<byte> paddedImage;
  size_t imageBytes = (length1 > 0 && length2 > 0) ? (size_t)length1 * (size_t)length2 : 0;
  paddedImage.assign(startOfImage, startOfImage + imageBytes);
  paddedImage.resize(imageBytes + 4, 0);
  startOfImage = paddedImage.data();
#endif
  currentByte = *startOfImage;
  for (topRows = 0; (currentByte == (byte)null) && (topRows < length1 * length2); topRows = topRows + 1) {
    currentByte = startOfImage[topRows + 1];
  }
  topRows = topRows / length1;
  length2 = length2 - topRows;
  halfLength2 = halfLength2 - topRows;
  startOfImage = startOfImage + (topRows * length1);
  imageSize = length1 * length2;

  tailPointer = startOfImage + imageSize - 1;
  bottomBytes = 0;
  while ((*tailPointer == (byte)null) && (bottomBytes < imageSize)) {
    bottomBytes = bottomBytes + 1;
    tailPointer = tailPointer - 1;
  }
  length2 = length2 - (bottomBytes / length1);

  rowCount = 0;
  rowPointer = startOfImage;
  for (rowIndex = 0; rowIndex < length2; rowIndex = rowIndex + 1) {
    for (position = 0; position < length1;) {
      currentByte = rowPointer[position];
      for (; (currentByte == (byte)null) && (position < length1); position = position + 1) {
        currentByte = rowPointer[position + 1];
      }
      pixelCount = 0;
      while ((rowPointer[position] != (byte)null) && (position < length1)) {
        position = position + 1;
        pixelCount = pixelCount + 1;
      }
      rowCount = rowCount + 2 + pixelCount;
    }
    rowPointer = rowPointer + length1;
  }

#ifdef _MSC_VER
  result = (ImageVectorWithHeader*)new int16_t[rowCount + length2 * 2 + 10];
#else
  result = (ImageVectorWithHeader*)new int16_t[rowCount + (((length2 * sizeof(int16_t*)) + offsetof(ImageVectorWithHeader, varibleArray)) / sizeof(int16_t))];
#endif
  result->spriteCoordX = halfLength1;
  result->spriteCoordY = halfLength2;
  result->startOfImageAddress = (int16_t**)result->varibleArray;
  result->spriteWidth1 = length1;
  result->spriteWidth2 = length2;
  dataStart = (int16_t*)((int16_t**)result->varibleArray + length2);

  rowCount = 0;
  for (rowIndex = 0; rowIndex < length2; rowIndex = rowIndex + 1) {
    result->startOfImageAddress[rowIndex] = dataStart + rowCount;
    for (position = 0; position < length1;) {
      currentByte = startOfImage[position];
      for (skipCount = 0; (currentByte == (byte)null) && (position < length1); position = position + 1) {
        currentByte = startOfImage[position + 1];
        skipCount = skipCount + 1;
      }
      currentByte = startOfImage[position];
      for (pixelCount = 0; (currentByte != (byte)null) && (position < length1); position = position + 1) {
        currentByte = startOfImage[position + 1];
        pixelCount = pixelCount + 1;
      }
      dataStart[rowCount] = (int16_t)skipCount;
      dataStart[rowCount + 1] = (int16_t)pixelCount;
      for (pixelIndex = 0; pixelIndex < pixelCount; pixelIndex = pixelIndex + 1) {
        dataStart[rowCount + 2 + pixelIndex] = shortColorMapAddress[startOfImage[(pixelIndex - pixelCount) + position]];
      }
      rowCount = rowCount + 2 + pixelCount;
    }
    startOfImage = startOfImage + length1;
  }
  return result;
}
