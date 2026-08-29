#include "HazardGlobals.hpp"
#include "HazardStructs/FileHandleComponent.hpp"
#include "HazardStructs/HandleEntry.hpp"

#pragma optimize("s", on)

int32_t __cdecl SetStdHandle_(uint32_t handleId, HANDLE handle) {
  if ((handleId < uNumber) &&
      (FileHandleComponentAddresses[(int32_t)handleId >> 5]->entries[handleId & 0x1f].handle == INVALID_HANDLE_VALUE)) {
    if (WriteErrorLogConfig == 1) {
      switch (handleId) {
      case 0:
        SetStdHandle(STD_INPUT_HANDLE, handle);
        break;
      case 1:
        SetStdHandle(STD_OUTPUT_HANDLE, handle);
        break;
      case 2:
        SetStdHandle(STD_ERROR_HANDLE, handle);
        break;
      }
    }
    FileHandleComponentAddresses[(int32_t)handleId >> 5]->entries[handleId & 0x1f].handle = handle;
    return 0;
  }
  HandlesLowerValue = 0;
  HandlesUpperValue = 9;
  return -1;
}

#pragma optimize("s", off)
