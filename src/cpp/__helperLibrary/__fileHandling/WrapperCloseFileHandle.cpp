#include "HazardGlobals.hpp"
#include "HazardStructs/FileHandleComponent.hpp"
#include "HazardStructs/HandleEntry.hpp"

#pragma optimize("s", on)

int32_t __cdecl WrapperCloseFileHandle(uint32_t handleIndex) {

  DWORD dosretval;

  if ((handleIndex < uNumber) &&
      ((FileHandleComponentAddresses[(int32_t)handleIndex >> 5]->entries[handleIndex & 0x1f].flags & 1) != 0)) {
    if (GetIndexedFileHandle(handleIndex) != INVALID_HANDLE_VALUE) {
      if (((handleIndex == 1) || (handleIndex == 2)) && (GetIndexedFileHandle(1) == GetIndexedFileHandle(2))) {
        dosretval = 0;
      }
      else if (CloseHandle(GetIndexedFileHandle(handleIndex))) {
        dosretval = 0;
      }
      else {
        dosretval = GetLastError();
      }
    }
    else {
      dosretval = 0;
    }
    CloseAndResetStdHandle(handleIndex);
    FileHandleComponentAddresses[(int32_t)handleIndex >> 5]->entries[handleIndex & 0x1f].flags = 0;
    if (dosretval) {
      MapErrorCode(dosretval);
      return -1;
    }
    return 0;
  }
  HandlesLowerValue = 0;
  HandlesUpperValue = 9;
  return -1;
}

#pragma optimize("s", off)
