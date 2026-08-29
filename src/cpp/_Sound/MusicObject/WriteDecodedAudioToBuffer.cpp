#include "HazardClasses/AnimationStatusSpell.hpp"
#include "HazardClasses/MusicObject.hpp"
#include "HazardClasses/UnpackedFileBase.hpp"
#include "HazardExterns/MusicObject.hpp"
#include "HazardGlobals.hpp"
#include "HazardInlineFunctions.hpp"

void MusicObject::WriteDecodedAudioToBuffer(uint32_t lockOffset, DWORD bytesToLock) {
  int32_t* sampleDeltaPtr;
  byte indexShifted;
  uint32_t availableBytes;
  uint32_t stepValue;
  int32_t sampleCalc;
  uint16_t* outputPtr;
  uint32_t channelOffset;
  uint32_t dwAudioBytes1;
  LPVOID lpAudioPtr1;
  uint32_t dwAudioBytes2;
  LPVOID lpAudioPtr2;
  uint32_t offset;

  this->lpDirectSoundBuffer->Lock(lockOffset, bytesToLock, &lpAudioPtr1, (LPDWORD)&dwAudioBytes1, &lpAudioPtr2, (LPDWORD)&dwAudioBytes2, 0);

  offset = 0;
  while (offset < dwAudioBytes1) {
    if (this->usedAsNumerator <= this->numeratorComparator) {
      if (this->isLooping == 0) {
        memset((void*)(offset + (intptr_t)lpAudioPtr1), 0x80, dwAudioBytes1 - offset);
        break;
      }
      this->ResetMusicFilePointer();
      this->usedAsNumerator = this->usedAsNumerator + this->usedForNumerator;
    }

    if (this->usedAsNumerator - this->numeratorComparator >= dwAudioBytes1 - offset) {
      availableBytes = dwAudioBytes1 - offset;
    }
    else {
      availableBytes = this->usedAsNumerator - this->numeratorComparator;
    }

    outputPtr = (uint16_t*)(offset + (intptr_t)lpAudioPtr1);
    for (channelOffset = 0; (int32_t)channelOffset < (int32_t)availableBytes; channelOffset = channelOffset + 2) {
      sampleDeltaPtr = &this->prevSample + ((uint32_t)((this->channelCount & channelOffset) != 0) * 2);
      if (this->nibbleToggle == 0) {
        stepValue = this->byteStream->readByte();
        this->currentByte = (byte)stepValue;
        this->adpcmStepIndex = (byte)stepValue & 0xf;
      }
      else {
        this->adpcmStepIndex = this->currentByte >> 4;
      }
      indexShifted = this->adpcmStepIndex;
      if ((indexShifted & 8) != 0) {
        sampleDeltaPtr[1] = sampleDeltaPtr[1] - ((int32_t)((((indexShifted & 7) * 2) + 1) * AdpcmStepSizeTable[*sampleDeltaPtr]) >> 3);
        if (sampleDeltaPtr[1] < -0x8000) {
          sampleDeltaPtr[1] = -0x8000;
          *outputPtr = (uint16_t)-0x8000;
        }
        else {
          *outputPtr = (uint16_t)sampleDeltaPtr[1];
        }
      }
      else {
        sampleCalc = sampleDeltaPtr[1] + ((int32_t)((((indexShifted & 7) * 2) + 1) * AdpcmStepSizeTable[*sampleDeltaPtr]) >> 3);
        sampleDeltaPtr[1] = sampleCalc;
        if (sampleCalc > 0x7fff) {
          sampleDeltaPtr[1] = 0x7fff;
          *outputPtr = 0x7fff;
        }
        else {
          *outputPtr = (uint16_t)sampleDeltaPtr[1];
        }
      }
      *sampleDeltaPtr = *sampleDeltaPtr + AdpcmIndexAdjustTable[this->adpcmStepIndex];
      if ((uint32_t)*sampleDeltaPtr > 0x58) {
        *sampleDeltaPtr = (*sampleDeltaPtr < 0) ? 0 : 0x58;
      }
      outputPtr = outputPtr + 1;
      this->nibbleToggle = (uint32_t)(this->nibbleToggle == 0);
    }

    offset = offset + availableBytes;
    this->numeratorComparator = this->numeratorComparator + availableBytes;
  }

  offset = 0;
  while (offset < dwAudioBytes2) {
    if (this->usedAsNumerator <= this->numeratorComparator) {
      if (this->isLooping == 0) {
        memset((void*)(offset + (intptr_t)lpAudioPtr2), 0x80, dwAudioBytes2 - offset);
        break;
      }
      this->ResetMusicFilePointer();
      this->usedAsNumerator = this->usedAsNumerator + this->usedForNumerator;
    }

    if (this->usedAsNumerator - this->numeratorComparator >= dwAudioBytes2 - offset) {
      availableBytes = dwAudioBytes2 - offset;
    }
    else {
      availableBytes = this->usedAsNumerator - this->numeratorComparator;
    }

    outputPtr = (uint16_t*)(offset + (intptr_t)lpAudioPtr2);
    for (channelOffset = 0; (int32_t)channelOffset < (int32_t)availableBytes; channelOffset = channelOffset + 2) {
      sampleDeltaPtr = &this->prevSample + ((uint32_t)((this->channelCount & channelOffset) != 0) * 2);
      if (this->nibbleToggle == 0) {
        stepValue = this->byteStream->readByte();
        this->currentByte = (byte)stepValue;
        this->adpcmStepIndex = (byte)stepValue & 0xf;
      }
      else {
        this->adpcmStepIndex = this->currentByte >> 4;
      }
      indexShifted = this->adpcmStepIndex;
      if ((indexShifted & 8) != 0) {
        sampleDeltaPtr[1] = sampleDeltaPtr[1] - ((int32_t)((((indexShifted & 7) * 2) + 1) * AdpcmStepSizeTable[*sampleDeltaPtr]) >> 3);
        if (sampleDeltaPtr[1] < -0x8000) {
          sampleDeltaPtr[1] = -0x8000;
          *outputPtr = (uint16_t)-0x8000;
        }
        else {
          *outputPtr = (uint16_t)sampleDeltaPtr[1];
        }
      }
      else {
        sampleCalc = sampleDeltaPtr[1] + ((int32_t)((((indexShifted & 7) * 2) + 1) * AdpcmStepSizeTable[*sampleDeltaPtr]) >> 3);
        sampleDeltaPtr[1] = sampleCalc;
        if (sampleCalc > 0x7fff) {
          sampleDeltaPtr[1] = 0x7fff;
          *outputPtr = 0x7fff;
        }
        else {
          *outputPtr = (uint16_t)sampleDeltaPtr[1];
        }
      }
      *sampleDeltaPtr = *sampleDeltaPtr + AdpcmIndexAdjustTable[this->adpcmStepIndex];
      if ((uint32_t)*sampleDeltaPtr > 0x58) {
        *sampleDeltaPtr = (*sampleDeltaPtr < 0) ? 0 : 0x58;
      }
      outputPtr = outputPtr + 1;
      this->nibbleToggle = (uint32_t)(this->nibbleToggle == 0);
    }

    offset = offset + availableBytes;
    this->numeratorComparator = this->numeratorComparator + availableBytes;
  }

  this->lpDirectSoundBuffer->Unlock(lpAudioPtr1, dwAudioBytes1, lpAudioPtr2, dwAudioBytes2);
}
