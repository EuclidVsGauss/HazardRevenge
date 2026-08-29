#include "HazardClasses/AnimationStatusSpell.hpp"
#include "HazardClasses/UnpackedFile44.hpp"
#include "HazardClasses/UnpackedFileBase.hpp"
#include "HazardGlobals.hpp"
#include "HazardStructs/UnpackedFilePakStruct.hpp"

int32_t UnpackedFile44::readByte() {
  int32_t bytesRemainingToRead;
  int32_t bytesToRead;

  if (this->bufferReadOffset >= this->bufferAllocationSize) {
    if (this->sourceFileReadPosition >= this->archiveSegmentStartOffset + this->compressedDataSize) {
      return -1;
    }
    if (this->sourceFileObject->filePointer != this->sourceFileReadPosition) {
      this->sourceFileObject->unpackedFileObject->setFilePointer(this->sourceFileReadPosition, 0);
    }
    bytesRemainingToRead = (this->archiveSegmentStartOffset - this->sourceFileReadPosition) + this->compressedDataSize;
    bytesToRead = (this->bufferAllocationSize > bytesRemainingToRead) ? bytesRemainingToRead : this->bufferAllocationSize;
    this->bufferReadOffset = this->bufferAllocationSize - bytesToRead;
    this->currentSegmentStartPointer = this->sourceFileReadPosition;
    this->sourceFileReadPosition += this->sourceFileObject->unpackedFileObject->readFile(this->dataBufferMemory + this->bufferReadOffset, bytesToRead);
    this->sourceFileObject->filePointer = this->sourceFileReadPosition;
  }
  return this->dataBufferMemory[this->bufferReadOffset++];
}
