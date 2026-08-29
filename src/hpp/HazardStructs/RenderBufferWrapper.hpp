#ifndef HAZARD_LINKEDWRAPPER_HPP
#define HAZARD_LINKEDWRAPPER_HPP

#include "HazardStructs/RenderNodeBlock.hpp"
#include "HazardTypedef.hpp"

struct RenderBufferWrapper {
  RenderNodeBlock* currentBlock;
  RenderNodeBlock* writeBlock;
  int32_t entryIndex;

  RenderBufferWrapper() {
    RenderNodeBlock* newBlock;

    newBlock = new RenderNodeBlock();
    newBlock->nextBlock = (RenderNodeBlock*)nullptr;
    this->currentBlock = newBlock;
    this->entryIndex = 0;
  }

  ~RenderBufferWrapper() {
    while (this->currentBlock != nullptr) {
      this->writeBlock = this->currentBlock;
      this->currentBlock = this->currentBlock->nextBlock;
      delete this->writeBlock;
    }
  }
};
typedef struct RenderBufferWrapper RenderBufferWrapper, *PRenderBufferWrapper;

#endif
