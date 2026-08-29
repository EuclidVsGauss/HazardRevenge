#include "HazardClasses/UnpackedFileBase.hpp"
#include "HazardExterns/MusicObject.hpp"
#include "HazardGlobals.hpp"
#include "HazardInlineFunctions.hpp"

void MusicObject::LoadAndPlayNewTrack(uint32_t trackIndex) {
  int32_t loadResult;
  LPDIRECTSOUNDBUFFER lpDirectSoundBuffer;
  int32_t* sampleDeltaPtr;
  byte indexShifted;
  uint32_t availableBytes;
  uint32_t stepValue;
  int32_t sampleCalc;
  uint16_t* outputPtr;
  uint32_t channelOffset;
  uint32_t offset;
  DWORD available;
  DWORD count;
  LPVOID lpvAudioPtr2;
  DWORD dwAudioBytes1;
  LPVOID lpvAudioPtr1;
  DWORD dwAudioBytes2;

  if (this->flagRanPlayWithoutError != 0) {
    this->ReleaseMusicBuffer();
  }
  this->flagRanPlayWithoutError = 0;
  loadResult = this->LoadTrackPcm(trackIndex);
  this->usedForNumerator = loadResult;

  if (loadResult != 0) {
    lpDirectSoundBuffer = this->CreateMusicSoundBuffer(this->sampleRate, this->audioFrequency, this->channelCount, 0x80000);
    this->lpDirectSoundBuffer = lpDirectSoundBuffer;
    if (lpDirectSoundBuffer == nullptr) {
      this->CloseMusicFile();
      return;
    }
    this->usedAsNumerator = this->usedForNumerator;
    this->isLooping = 0;
    this->usedForGetCurrentPosition = 0;
    this->numeratorComparator = 0;
    this->totalDecodedBytes = 0;

    lpDirectSoundBuffer->Lock(0, 0x80000, &lpvAudioPtr1, &dwAudioBytes1, &lpvAudioPtr2, &dwAudioBytes2, 0);

    offset = 0;
    while (offset < dwAudioBytes1) {
      if (this->usedAsNumerator <= this->numeratorComparator) {
        if (this->isLooping == 0) {
          memset((void*)(offset + (intptr_t)lpvAudioPtr1), 0x80, dwAudioBytes1 - offset);
          break;
        }
        this->ResetMusicFilePointer();
        this->usedAsNumerator = this->usedAsNumerator + this->usedForNumerator;
      }

      if (this->usedAsNumerator - this->numeratorComparator < dwAudioBytes1 - offset) {
        availableBytes = this->usedAsNumerator - this->numeratorComparator;
      }
      else {
        availableBytes = dwAudioBytes1 - offset;
      }

      outputPtr = (uint16_t*)(offset + (intptr_t)lpvAudioPtr1);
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
          }
          *outputPtr = (uint16_t)sampleDeltaPtr[1];
        }
        else {
          sampleCalc = sampleDeltaPtr[1] + ((int32_t)((((indexShifted & 7) * 2) + 1) * AdpcmStepSizeTable[*sampleDeltaPtr]) >> 3);
          sampleDeltaPtr[1] = sampleCalc;
          if (sampleCalc > 0x7fff) {
            sampleDeltaPtr[1] = 0x7fff;
          }
          *outputPtr = (uint16_t)sampleDeltaPtr[1];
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
          memset((byte*)lpvAudioPtr1 + offset, 0x80, dwAudioBytes1 - offset);
          break;
        }
        this->ResetMusicFilePointer();
        this->usedAsNumerator = this->usedAsNumerator + this->usedForNumerator;
      }
      available = this->usedAsNumerator - this->numeratorComparator;
      count = dwAudioBytes2 - offset;
      if (available < count) {
        count = available;
      }
      this->DecodeADPCMBlock((int16_t*)((byte*)lpvAudioPtr1 + offset), count);
      this->numeratorComparator = this->numeratorComparator + count;
      offset = offset + count;
    }

    this->lpDirectSoundBuffer->Unlock(lpvAudioPtr1, dwAudioBytes1, lpvAudioPtr2, dwAudioBytes2);
    this->lpDirectSoundBuffer->GetCurrentPosition((LPDWORD) & this->usedForGetCurrentPosition, nullptr);
    this->lpDirectSoundBuffer->SetVolume(-10000);
    if (this->lpDirectSoundBuffer->Play(0, 0, 1) == 0) {
      this->flagRanPlayWithoutError = 1;
      this->lpDirectSoundBuffer->SetVolume(this->soundVolume);
    }
  }
}
