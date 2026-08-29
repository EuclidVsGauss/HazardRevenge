#include "HazardClasses/UnpackedFile44.hpp"
#include "HazardClasses/UnpackedFile8248.hpp"
#include "HazardClasses/UnpackedFileBase.hpp"
#include "HazardGlobals.hpp"
#include "HazardStructs/UnpackedFilePakStruct.hpp"

void UnpackedFile8248::RefillCompressedBuffer() {
  int32_t bytesRemainingToRead;
  int32_t bytesToRead;

  if (this->sourceFileReadPosition < this->compressedDataSize + this->archiveSegmentStartOffset) {
    if (this->sourceFileObject->filePointer != this->sourceFileReadPosition) {
      this->sourceFileObject->unpackedFileObject->setFilePointer(this->sourceFileReadPosition, 0);
    }
    bytesRemainingToRead = (this->compressedDataSize - this->sourceFileReadPosition) + this->archiveSegmentStartOffset;
    bytesToRead = (this->bufferAllocationSize > bytesRemainingToRead) ? bytesRemainingToRead : this->bufferAllocationSize;
    this->bufferReadOffset = this->bufferAllocationSize - bytesToRead;
    this->currentSegmentStartPointer = this->sourceFileReadPosition;
    this->sourceFileReadPosition += this->sourceFileObject->unpackedFileObject->readFile(this->dataBufferMemory + this->bufferReadOffset, bytesToRead);
    this->sourceFileObject->filePointer = this->sourceFileReadPosition;
    return;
  }
  this->bufferReadOffset = this->bufferAllocationSize;
}
