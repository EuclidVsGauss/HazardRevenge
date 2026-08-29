#include "HazardGlobals.hpp"
#include "HazardStructs/FileHandleComponent.hpp"
#include "HazardStructs/HandleEntry.hpp"

#pragma optimize("s", on)

int32_t __cdecl SetFileTextModeFlag(uint32_t file_id, int32_t text_mode_flag) {
  int32_t old_mode;

  if ((file_id < uNumber) &&
      ((FileHandleComponentAddresses[(int32_t)file_id >> 5]->entries[file_id & 0x1f].flags & 1) != 0)) {
    old_mode = FileHandleComponentAddresses[(int32_t)file_id >> 5]->entries[file_id & 0x1f].flags & 0x80;

    if (text_mode_flag == 0x8000) {
      FileHandleComponentAddresses[(int32_t)file_id >> 5]->entries[file_id & 0x1f].flags &= ~0x80;
    }
    else if (text_mode_flag == 0x4000) {
      FileHandleComponentAddresses[(int32_t)file_id >> 5]->entries[file_id & 0x1f].flags |= 0x80;
    }
    else {
      HandlesUpperValue = 0x16;
      return -1;
    }
    return old_mode ? 0x4000 : 0x8000;
  }
  HandlesUpperValue = 9;
  return -1;
}

#pragma optimize("s", off)
