#include "HazardGlobals.hpp"
#include "HazardStructs/FileHandleComponent.hpp"
#include "HazardStructs/HandleEntry.hpp"

#pragma optimize("s", on)

__declspec(nothrow) int32_t __cdecl SetFilePointer(uint32_t fileHandleId, LONG distanceToMove, DWORD moveMethod) {
  HANDLE osHandle;
  DWORD newpos;
  DWORD dosretval;

  if ((fileHandleId >= uNumber) ||
      ((FileHandleComponentAddresses[(int32_t)fileHandleId >> 5]->entries[fileHandleId & 0x1f].flags & 1) == 0)) {
    HandlesUpperValue = 9;
    HandlesLowerValue = 0;
    return -1;
  }
  if ((osHandle = GetIndexedFileHandle(fileHandleId)) == INVALID_HANDLE_VALUE) {
    HandlesUpperValue = 9;
    return -1;
  }
  if ((newpos = SetFilePointer(osHandle, distanceToMove, nullptr, moveMethod)) == (DWORD)-1) {
    dosretval = GetLastError();
  }
  else {
    dosretval = 0;
  }
  if (dosretval) {
    MapErrorCode(dosretval);
    return -1;
  }
  FileHandleComponentAddresses[(int32_t)fileHandleId >> 5]->entries[fileHandleId & 0x1f].flags &= ~0x02;
  return newpos;
}

#pragma optimize("s", off)
