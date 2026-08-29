#include "HazardClasses/AnimationStatusSpell.hpp"
#include "HazardGlobals.hpp"

int16_t* __fastcall Create16BitImageFromPalette(byte* startingAddress, int32_t length1, int32_t length2, int16_t* colorMap) {
  int16_t* imageBuffer;
  int32_t pixelIndex;

  imageBuffer = new int16_t[length1 * length2];

  for (pixelIndex = 0; pixelIndex < length1 * length2; pixelIndex++) {
    imageBuffer[pixelIndex] = colorMap[startingAddress[pixelIndex]];
  }
  return imageBuffer;
}
