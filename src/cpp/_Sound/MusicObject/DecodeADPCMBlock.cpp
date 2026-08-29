#include "HazardClasses/AnimationStatusSpell.hpp"
#include "HazardClasses/MusicObject.hpp"
#include "HazardClasses/UnpackedFileBase.hpp"
#include "HazardExterns/MusicObject.hpp"
#include "HazardGlobals.hpp"
#include "HazardInlineFunctions.hpp"

void MusicObject::DecodeADPCMBlock(int16_t* outputBuffer, int32_t numberSamples) {
  int32_t* channelState;
  byte adpcmNibble;
  int32_t byteValue;
  int32_t sampleIndex;
  int32_t decodedSample;

  for (sampleIndex = 0; sampleIndex < numberSamples; sampleIndex = sampleIndex + 2) {
    channelState = &this->prevSample + ((uint32_t)((this->channelCount & sampleIndex) != 0) * 2);
    if (this->nibbleToggle == 0) {
      byteValue = this->byteStream->readByte();
      this->currentByte = byteValue;
      adpcmNibble = byteValue & 0xf;
    }
    else {
      adpcmNibble = this->currentByte >> 4;
    }
    this->adpcmStepIndex = adpcmNibble;
    if ((adpcmNibble & 8) != 0) {
      channelState[1] = channelState[1] - ((AdpcmStepSizeTable[*channelState] * (((adpcmNibble & 7) * 2) + 1)) >> 3);
      decodedSample = -0x8000;
      if (channelState[1] < decodedSample) {
        channelState[1] = decodedSample;
      }
      else {
        decodedSample = channelState[1];
      }
    }
    else {
      channelState[1] = channelState[1] + ((AdpcmStepSizeTable[*channelState] * (((adpcmNibble & 7) * 2) + 1)) >> 3);
      decodedSample = 0x7fff;
      if (channelState[1] > decodedSample) {
        channelState[1] = decodedSample;
      }
      else {
        decodedSample = channelState[1];
      }
    }
    *outputBuffer = (int16_t)decodedSample;
    *channelState = *channelState + AdpcmIndexAdjustTable[this->adpcmStepIndex];
    if ((uint32_t)*channelState > 0x58) {
      *channelState = (*channelState < 0) ? 0 : 0x58;
    }
    outputBuffer = outputBuffer + 1;
    this->nibbleToggle = (this->nibbleToggle == 0);
  }
}
