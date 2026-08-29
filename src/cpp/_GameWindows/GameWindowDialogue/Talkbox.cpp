#include "HazardClasses/GameWindowDialogue.hpp"
#include "HazardClasses/MusicObjectBase.hpp"
#include "HazardExterns/GameWindowDialogue.hpp"
#include "HazardGlobals.hpp"
#include "HazardStructs/TextBuffer.hpp"

void GameWindowDialogue::Talkbox(char* textString, char flagColorScale) {
  TextBuffer* buffer;
  int32_t rows;
  int32_t y;
  int32_t x;
  volatile int32_t sourceY;
  int32_t sourceX;
  int32_t fy;
  int32_t fx;
  int32_t topLeft;
  int32_t intensity;
  char* screen;
  int32_t dst;

  memset(this->screen_480x640x2, 0, 7680 * 4);
  rows = TalkboxTextFontRelated(this->screen_480x640x2, 480, textString, strlen(textString));
  buffer = this->struct94kb_1;
  if (this->initZero_posPtr == buffer) {
    buffer = this->struct94kb_2;
  }
  this->initZero_posPtr = buffer;
  memcpy(buffer, TalkboxImageVector, sizeof(TextBuffer));
  rows = rows * 15;
  for (y = 0; y < rows; y++) {
    sourceY = y * 0x1000 / 15;
    dst = ((y + 17) * 495) + 80;
    for (x = 0; x < 390 * 0x8000; x += 0x8000) {
      sourceX = x / 12 / 13;
      fy = sourceY & 0xff;
      fx = sourceX & 0xff;
      topLeft = ((sourceY / 256) * 480) + (sourceX / 256);
      screen = this->screen_480x640x2;
      intensity = ((screen[topLeft] * (255 - fy) * (255 - (sourceX & 0xff))) +
                   (screen[topLeft + 1] * (255 - fy) * (sourceX & 0xff)) +
                   (screen[topLeft + 480] * fy * (255 - fx)) +
                   (screen[topLeft + 481] * fy * (sourceX & 0xff))) >>
                  16;
      if (0 < intensity) {
        if (flagColorScale == 0) {
          this->initZero_posPtr->textWideBytes[dst] = this->grayScale[intensity];
        }
        if (flagColorScale == 1) {
          this->initZero_posPtr->textWideBytes[dst] = this->coloredScale[intensity];
        }
      }
      dst++;
    }
  }
}
