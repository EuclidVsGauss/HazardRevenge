#include "HazardClasses/UnpackedFile44.hpp"
#include "HazardClasses/UnpackedFileBase.hpp"
#include "HazardGlobals.hpp"
#include "HazardStructs/UnpackedFilePakStruct.hpp"

int32_t UnpackedFile44::setFilePointer(int32_t newPosition, int32_t origin) {
  UnpackedFileBase* segmentPointer;
  int32_t allocatedBufferSize;
  int32_t readChunkSize;
  int32_t segmentEndPosition;
  int32_t segmentStart;
  int32_t readPosition;

  switch (origin) {
  case 0:
    newPosition = this->archiveSegmentStartOffset + newPosition;
    break;
  case 1:
    newPosition = ((this->sourceFileReadPosition - this->bufferAllocationSize) + this->bufferReadOffset) + newPosition;
    break;
  case 2:
    newPosition = (this->compressedDataSize + this->archiveSegmentStartOffset) + newPosition;
    break;
  }

  segmentStart = this->archiveSegmentStartOffset;
  segmentEndPosition = this->compressedDataSize + segmentStart;
  if (newPosition > segmentEndPosition) {
    newPosition = segmentEndPosition;
  }
  if (segmentStart >= newPosition) {
    newPosition = segmentStart;
  }
  if ((newPosition >= this->currentSegmentStartPointer) && (newPosition < this->sourceFileReadPosition)) {
    this->bufferReadOffset = (this->bufferAllocationSize - this->sourceFileReadPosition) + newPosition;
    return newPosition;
  }
  this->sourceFileReadPosition = newPosition;
  this->currentSegmentStartPointer = newPosition;
  if (newPosition < segmentEndPosition) {
    if (this->sourceFileObject->filePointer != newPosition) {
      segmentPointer = this->sourceFileObject->unpackedFileObject;
      segmentPointer->setFilePointer(newPosition, 0);
    }
    allocatedBufferSize = (this->compressedDataSize - this->sourceFileReadPosition) + this->archiveSegmentStartOffset;
    readChunkSize = (this->bufferAllocationSize > allocatedBufferSize) ? allocatedBufferSize : this->bufferAllocationSize;
    this->bufferReadOffset = this->bufferAllocationSize - readChunkSize;
    this->currentSegmentStartPointer = this->sourceFileReadPosition;
    readPosition = this->sourceFileReadPosition + this->sourceFileObject->unpackedFileObject->readFile(this->dataBufferMemory + this->bufferReadOffset, readChunkSize);
    this->sourceFileReadPosition = readPosition;
    this->sourceFileObject->filePointer = readPosition;
    return readPosition;
  }
  this->bufferReadOffset = this->bufferAllocationSize;
  return newPosition;
}
