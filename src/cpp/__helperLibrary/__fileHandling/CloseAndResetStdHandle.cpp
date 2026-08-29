#include "HazardGlobals.hpp"
#include "HazardStructs/FileHandleComponent.hpp"
#include "HazardStructs/HandleEntry.hpp"

#pragma optimize("s", on)

int32_t __cdecl CloseAndResetStdHandle(uint32_t file_id) {
  if ((file_id < uNumber) &&
      ((FileHandleComponentAddresses[(int32_t)file_id >> 5]->entries[file_id & 0x1f].flags & 1) != 0) &&
      (FileHandleComponentAddresses[(int32_t)file_id >> 5]->entries[file_id & 0x1f].handle != INVALID_HANDLE_VALUE)) {
    if (WriteErrorLogConfig == 1) {
      switch (file_id) {
      case 0:
        SetStdHandle(STD_INPUT_HANDLE, nullptr);
        break;
      case 1:
        SetStdHandle(STD_OUTPUT_HANDLE, nullptr);
        break;
      case 2:
        SetStdHandle(STD_ERROR_HANDLE, nullptr);
        break;
      }
    }
    FileHandleComponentAddresses[(int32_t)file_id >> 5]->entries[file_id & 0x1f].handle = INVALID_HANDLE_VALUE;
    return 0;
  }
  HandlesLowerValue = 0;
  HandlesUpperValue = 9;
  return -1;
}

#pragma optimize("s", off)
