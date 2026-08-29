#include "HazardGlobals.hpp"
#include "HazardStructs/FileHandleComponent.hpp"
#include "HazardStructs/HandleEntry.hpp"

#pragma optimize("s", on)

int32_t AllocateFileHandleSlot(void) {
  int32_t fh = -1;
  int32_t i;
  HandleEntry* pio;

  for (i = 0; i < 64; i++) {
    if (FileHandleComponentAddresses[i] != nullptr) {
      for (pio = FileHandleComponentAddresses[i]->entries; pio < FileHandleComponentAddresses[i]->entries + 32; pio++) {
        if ((pio->flags & 1) == 0) {
          pio->handle = INVALID_HANDLE_VALUE;
          fh = i * 32 + (int32_t)(pio - FileHandleComponentAddresses[i]->entries);
          break;
        }
      }
      if (fh != -1) {
        break;
      }
    }
    else {
      if ((pio = (HandleEntry*)malloc(sizeof(FileHandleComponent))) != nullptr) {
        uNumber += 32;
        FileHandleComponentAddresses[i] = (FileHandleComponent*)pio;
        for (; pio < FileHandleComponentAddresses[i]->entries + 32; pio++) {
          pio->flags = 0;
          pio->handle = INVALID_HANDLE_VALUE;
          pio->stored_char = 10;
        }
        fh = i * 32;
      }
      break;
    }
  }
  return fh;
}

#pragma optimize("s", off)
