#include "HazardClasses/AnimationStatusSpell.hpp"
#include "HazardClasses/UnpackedFile44.hpp"
#include "HazardClasses/UnpackedFile8248.hpp"
#include "HazardClasses/UnpackedFileBase.hpp"
#include "HazardGlobals.hpp"
#include "HazardStructs/UnpackedFilePakStruct.hpp"

int32_t UnpackedFile8248::setFilePointer(int32_t param_1, int32_t param_2) {
  int32_t newPosition;
  uint16_t controlBits;
  int32_t bitCount;
  int32_t literalByte;
  int32_t available;
  int32_t bytesGot;
  int32_t copySize;
  int32_t readPosition;
  int32_t bytesToRead;
  int32_t destPos;
  int32_t srcPos;
  uint16_t matchLength;

  switch (param_2) {
  case 0:
    newPosition = param_1;
    break;
  case 1:
    newPosition = this->currentFilePointer + param_1;
    break;
  case 2:
    newPosition = this->uncompressedDataLength + param_1;
    break;
  }
  if (newPosition > this->uncompressedDataLength) {
    newPosition = this->uncompressedDataLength;
  }
  newPosition = ((newPosition <= 0) - 1) & newPosition;
  if (newPosition < this->lastDecompressionPointer) {
    this->currentFilePointer = 0;
    this->decompressedByteCount = 0;
    UnpackedFile44::setFilePointer(0, 0);
  }
  if (this->decompressedByteCount < newPosition) {
    do {
      this->lastDecompressionPointer = this->decompressedByteCount;

      if (this->bufferReadOffset < this->bufferAllocationSize) {
      label_read_control_byte:
        literalByte = this->dataBufferMemory[this->bufferReadOffset];
        this->bufferReadOffset = this->bufferReadOffset + 1;
      }
      else if (this->sourceFileReadPosition >= this->compressedDataSize + this->archiveSegmentStartOffset) {
        literalByte = -1;
      }
      else {
        this->RefillCompressedBuffer();
        goto label_read_control_byte;
      }
      controlBits = (uint16_t)literalByte;

      bitCount = 8;
      do {
        if ((controlBits & 1) != 0) {
          available = ((((this->compressedDataSize - this->sourceFileReadPosition) + this->archiveSegmentStartOffset) - this->bufferReadOffset) + this->bufferAllocationSize);
          param_2 = 2;
          if (available <= 2) {
            param_2 = available;
          }
          bytesGot = 0;
          if (param_2 > 0) {
            do {
              if (this->bufferReadOffset >= this->bufferAllocationSize) {
                this->RefillCompressedBuffer();
              }
              copySize = param_2 - bytesGot;
              if (copySize > this->bufferAllocationSize - this->bufferReadOffset) {
                copySize = this->bufferAllocationSize - this->bufferReadOffset;
              }
              memcpy((byte*)&param_1 + bytesGot, this->dataBufferMemory + this->bufferReadOffset, copySize);
              this->bufferReadOffset = this->bufferReadOffset + copySize;
              bytesGot = bytesGot + copySize;
            } while (bytesGot < param_2);
          }
          matchLength = ((uint16_t)param_1 >> 12) + 2;
          param_1 = (uint16_t)((uint16_t)this->decompressedByteCount - (param_1 & 0xfff));

          while (matchLength > 0) {
            destPos = this->decompressedByteCount & 0x1fff;
            param_2 = matchLength;
            if (param_2 > 0x2000 - destPos) {
              param_2 = 0x2000 - destPos;
            }
            srcPos = param_1 & 0x1fff;
            if (param_2 > 0x2000 - srcPos) {
              param_2 = 0x2000 - srcPos;
            }
            memcpy(this->decompressedBuffer + destPos, this->decompressedBuffer + srcPos, (uint16_t)param_2);
            this->decompressedByteCount = this->decompressedByteCount + (uint16_t)param_2;
            param_1 = param_1 + param_2;
            matchLength = matchLength - param_2;
          }
        }
        else {
          if (this->bufferReadOffset < this->bufferAllocationSize) {
          label_read_literal_byte:
            literalByte = this->dataBufferMemory[this->bufferReadOffset];
            this->bufferReadOffset = this->bufferReadOffset + 1;
          }
          else {
            if (this->sourceFileReadPosition >= this->compressedDataSize + this->archiveSegmentStartOffset) {
              literalByte = -1;
            }
            else {
              if (this->sourceFileObject->filePointer != this->sourceFileReadPosition) {
                this->sourceFileObject->unpackedFileObject->setFilePointer(this->sourceFileReadPosition, 0);
              }
              readPosition = (this->compressedDataSize - this->sourceFileReadPosition) + this->archiveSegmentStartOffset;
              bytesToRead = (this->bufferAllocationSize > readPosition) ? readPosition : this->bufferAllocationSize;
              this->bufferReadOffset = this->bufferAllocationSize - bytesToRead;
              this->currentSegmentStartPointer = this->sourceFileReadPosition;
              this->sourceFileReadPosition += this->sourceFileObject->unpackedFileObject->readFile(this->dataBufferMemory + this->bufferReadOffset, bytesToRead);
              this->sourceFileObject->filePointer = this->sourceFileReadPosition;
              goto label_read_literal_byte;
            }
          }
          this->decompressedBuffer[this->decompressedByteCount & 0x1fff] = (byte)literalByte;
          this->decompressedByteCount = this->decompressedByteCount + 1;
        }
        controlBits = controlBits >> 1;
        bitCount = bitCount - 1;
      } while (bitCount != 0);
      if (this->decompressedByteCount > this->uncompressedDataLength) {
        this->decompressedByteCount = this->uncompressedDataLength;
      }
    } while (this->decompressedByteCount < newPosition);
  }
  this->currentFilePointer = newPosition;
  return this->decompressedByteCount;
}
