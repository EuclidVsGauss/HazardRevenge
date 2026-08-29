#include <stdarg.h>
#include "HazardClasses/AnimationStatusSpell.hpp"
#include "HazardClasses/UnpackedFileBase.hpp"
#include "HazardGlobals.hpp"

void ReadInterpolatableString(UnpackedFileBase* param_1, char* formatString, ...) {
  int32_t* outputPtr;
  int32_t formatLen;
  int32_t readToken;
  int32_t counter;
  int32_t formatIndex;
  char tokenBuffer[16];
  float floatValue;
  int32_t lookedAhead;
  va_list argPtr;

  readToken = -1;
  formatLen = (int32_t)strlen(formatString);
  va_start(argPtr, formatString);

  for (formatIndex = 0; formatIndex < formatLen; formatIndex++) {
    if (formatString[formatIndex] == '%') {
      if (readToken == -1) {
        readToken = param_1->readByte();
      }
      while (readToken == '\n' || readToken == '\t' ||
             readToken == '\r' || readToken == ' ') {
        readToken = param_1->readByte();
      }

      switch (formatString[formatIndex + 1]) {
      case 'X':
      case 'x': {
        lookedAhead = 0;
        counter = 0;
        for (;;) {
          if (!(((readToken >= '0') && (readToken <= '9')) || ((readToken >= 'a') && (readToken <= 'f')) ||
                ((readToken >= 'A') && (readToken <= 'F')) || (!lookedAhead && (readToken == '-')))) {
            break;
          }
          if (readToken == '-') {
            lookedAhead |= 1;
          }
          else {
            if (readToken >= 'a') {
              readToken = readToken - 0x20;
            }
            if (readToken <= '9') {
              readToken -= '0';
            }
            else {
              readToken -= 'A' - 10;
            }
            counter = (counter * 16) + readToken;
          }
          readToken = param_1->readByte();
        }
        if (lookedAhead) {
          counter = -counter;
        }
        outputPtr = va_arg(argPtr, int32_t*);
        *outputPtr = counter;
        break;
      }

      case 'F':
      case 'G':
      case 'f':
      case 'g': {
        counter = 0;
        lookedAhead = 0;
        for (;;) {
          if (!(((readToken >= '0') && (readToken <= '9')) || ((counter == 0) && (readToken == '-')) ||
                (!lookedAhead && (readToken == '.')))) {
            break;
          }
          if (readToken == '.') {
            lookedAhead = 1;
          }
          tokenBuffer[counter] = (char)readToken;
          readToken = param_1->readByte();
          counter++;
        }
        tokenBuffer[counter] = '\0';
        floatValue = (float)atof(tokenBuffer);
        *va_arg(argPtr, int32_t*) = *(int32_t*)&floatValue;
        break;
      }

      case 'D':
      case 'U':
      case 'd':
      case 'u': {
        counter = 0;
        while ((readToken >= '0' && readToken <= '9') ||
               (counter == 0 && readToken == '-')) {
          tokenBuffer[counter] = (char)readToken;
          readToken = param_1->readByte();
          counter++;
        }
        tokenBuffer[counter] = '\0';
        outputPtr = va_arg(argPtr, int32_t*);
        *outputPtr = atoi(tokenBuffer);
        break;
      }

      case 'S':
      case 's': {
        char* dst = va_arg(argPtr, char*);
        counter = 0;
        while (readToken != '\n') {
          if (readToken == '\t' || readToken == '\r' ||
              readToken == ' ' || readToken == -1) {
            break;
          }
          dst[counter] = (char)readToken;
          readToken = param_1->readByte();
          counter++;
        }
        dst[counter] = 0;
        break;
      }

      default:
        break;
      }
    }
  }

  if (readToken != -1 && readToken != 13) {
    param_1->setFilePointer(-1, 1);
  }
  va_end(argPtr);
}
