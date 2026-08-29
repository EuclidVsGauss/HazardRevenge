#include "HazardGlobals.hpp"
#include "HazardInlineFunctions.hpp"

void MusicObject::UpdateSoundBuffer() {
  IDirectSoundBuffer* soundBuffer;
  int32_t decodedAudioDelta;
  int32_t bytesToDecode;
  int32_t lockStart;
  int32_t lockEnd;
  DWORD progress;
  DWORD available;
  DWORD count;
  DWORD currentPlayCursor;

  if ((this->flagRanPlayWithoutError != 0) && (soundBuffer = this->lpDirectSoundBuffer, soundBuffer != nullptr)) {
    soundBuffer->GetCurrentPosition(&currentPlayCursor, (LPDWORD) nullptr);
    if (currentPlayCursor >= this->usedForGetCurrentPosition) {
      decodedAudioDelta = currentPlayCursor - this->usedForGetCurrentPosition;
    }
    else {
      decodedAudioDelta = (currentPlayCursor - this->usedForGetCurrentPosition) + 0x80000;
    }
    this->usedForGetCurrentPosition = currentPlayCursor;
    this->totalDecodedBytes = decodedAudioDelta + this->totalDecodedBytes;
    bytesToDecode = (this->totalDecodedBytes - this->numeratorComparator) + 0x80000;
    if (bytesToDecode > 0x8000) {
      lockStart = this->numeratorComparator & 0x7ffff;
      lockEnd = ((bytesToDecode & 0xffff8000) + this->numeratorComparator) & 0x7ffff;
      soundBuffer = this->lpDirectSoundBuffer;

      if (lockStart < lockEnd) {
        LPVOID lpAudioPtr1;
        DWORD dwAudioBytes1;
        LPVOID lpAudioPtr2;
        DWORD dwAudioBytes2;
        soundBuffer->Lock(lockStart, lockEnd - lockStart, &lpAudioPtr1, &dwAudioBytes1, &lpAudioPtr2, &dwAudioBytes2, 0);
        progress = 0;
        while (progress < dwAudioBytes1) {
          if (this->usedAsNumerator <= this->numeratorComparator) {
            if (this->isLooping == 0) {
              memset((byte*)lpAudioPtr1 + progress, 0x80, dwAudioBytes1 - progress);
              break;
            }
            this->ResetMusicFilePointer();
            this->usedAsNumerator = this->usedAsNumerator + this->usedForNumerator;
          }
          available = this->usedAsNumerator - this->numeratorComparator;
          count = dwAudioBytes1 - progress;
          if (available < count) {
            count = available;
          }
          this->DecodeADPCMBlock((int16_t*)((byte*)lpAudioPtr1 + progress), count);
          this->numeratorComparator = this->numeratorComparator + count;
          progress = progress + count;
        }

        progress = 0;
        while (progress < dwAudioBytes2) {
          if (this->usedAsNumerator <= this->numeratorComparator) {
            if (this->isLooping == 0) {
              memset((byte*)lpAudioPtr1 + progress, 0x80, dwAudioBytes1 - progress);
              break;
            }
            this->ResetMusicFilePointer();
            this->usedAsNumerator = this->usedAsNumerator + this->usedForNumerator;
          }
          available = this->usedAsNumerator - this->numeratorComparator;
          count = dwAudioBytes2 - progress;
          if (available < count) {
            count = available;
          }
          this->DecodeADPCMBlock((int16_t*)((byte*)lpAudioPtr1 + progress), count);
          this->numeratorComparator = this->numeratorComparator + count;
          progress = progress + count;
        }

        this->lpDirectSoundBuffer->Unlock(lpAudioPtr1, dwAudioBytes1, lpAudioPtr2, dwAudioBytes2);
      }
      else {
        LPVOID secondLpAudioPtr1;
        DWORD secondDwAudioBytes1;
        LPVOID lpAudioPtr2;
        DWORD dwAudioBytes2;
        soundBuffer->Lock(lockStart, 0x80000 - lockStart, &secondLpAudioPtr1, &secondDwAudioBytes1, &lpAudioPtr2, &dwAudioBytes2, 0);
        progress = 0;
        while (progress < secondDwAudioBytes1) {
          if (this->usedAsNumerator <= this->numeratorComparator) {
            if (this->isLooping == 0) {
              memset((byte*)secondLpAudioPtr1 + progress, 0x80, secondDwAudioBytes1 - progress);
              break;
            }
            this->ResetMusicFilePointer();
            this->usedAsNumerator = this->usedAsNumerator + this->usedForNumerator;
          }
          available = this->usedAsNumerator - this->numeratorComparator;
          count = secondDwAudioBytes1 - progress;
          if (available < count) {
            count = available;
          }
          this->DecodeADPCMBlock((int16_t*)((byte*)secondLpAudioPtr1 + progress), count);
          this->numeratorComparator = this->numeratorComparator + count;
          progress = progress + count;
        }

        progress = 0;
        while (progress < dwAudioBytes2) {
          if (this->usedAsNumerator <= this->numeratorComparator) {
            if (this->isLooping == 0) {
              memset((byte*)secondLpAudioPtr1 + progress, 0x80, secondDwAudioBytes1 - progress);
              break;
            }
            this->ResetMusicFilePointer();
            this->usedAsNumerator = this->usedAsNumerator + this->usedForNumerator;
          }
          available = this->usedAsNumerator - this->numeratorComparator;
          count = dwAudioBytes2 - progress;
          if (available < count) {
            count = available;
          }
          this->DecodeADPCMBlock((int16_t*)((byte*)secondLpAudioPtr1 + progress), count);
          this->numeratorComparator = this->numeratorComparator + count;
          progress = progress + count;
        }

        this->lpDirectSoundBuffer->Unlock(secondLpAudioPtr1, secondDwAudioBytes1, lpAudioPtr2, dwAudioBytes2);
        if (lockEnd != 0) {
          this->WriteDecodedAudioToBuffer(0, lockEnd);
        }
      }
    }
    if ((this->totalDecodedBytes >= this->usedAsNumerator) && (this->isLooping == 0)) {
      this->ReleaseMusicBuffer();
    }
  }
}
