#include "HazardGlobals.hpp"

LPDIRECTSOUNDBUFFER MusicObject::CreateMusicSoundBuffer(int32_t sampleRate, int32_t samplesPerSec, int32_t numChannels, int32_t bufferSizeBytes) {
  IDirectSound* directSoundObj;
  pcmwaveformat_tag waveformat;
  DSBUFFERDESC bufferDesc;
  LPDIRECTSOUNDBUFFER directSoundBuffer;

  memset(&waveformat, 0, sizeof(pcmwaveformat_tag));
  memset(&bufferDesc, 0, sizeof(DSBUFFERDESC));

  waveformat.wBitsPerSample = (uint16_t)sampleRate;
  waveformat.wf.nChannels = (uint16_t)numChannels;
  waveformat.wf.nBlockAlign = (waveformat.wBitsPerSample * waveformat.wf.nChannels) / 8;
  waveformat.wf.nAvgBytesPerSec = waveformat.wf.nBlockAlign * samplesPerSec;
  directSoundObj = this->DirectSoundObject;
  waveformat.wf.nSamplesPerSec = samplesPerSec;
  bufferDesc.lpwfxFormat = (LPWAVEFORMATEX)&waveformat;
  waveformat.wf.wFormatTag = 1;
  bufferDesc.dwSize = 20;
  bufferDesc.dwFlags = 65762;
  bufferDesc.dwBufferBytes = bufferSizeBytes;
  if (directSoundObj != nullptr) {
    if (directSoundObj->CreateSoundBuffer(&bufferDesc, &directSoundBuffer, nullptr) == 0) {
      return directSoundBuffer;
    }
  }
  return nullptr;
}
