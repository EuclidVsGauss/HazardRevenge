#include "HazardGlobals.hpp"
#include "HazardStructs/FileHandleComponent.hpp"
#include "HazardStructs/HandleEntry.hpp"

#pragma optimize("s", on)

int32_t __cdecl WriteFileWithTranslation(DWORD file_id, char* buffer, uint32_t nBytesToWrite) {
  int32_t lfcount;
  int32_t charcount;
  char lfbuf[1025];
  DWORD written;
  char* p;
  char* q;
  char ch;
  DWORD dosretval;

  if ((file_id >= uNumber) ||
      ((FileHandleComponentAddresses[(int32_t)file_id >> 5]->entries[file_id & 0x1f].flags & 1) == 0)) {
    HandlesUpperValue = 9;
    HandlesLowerValue = 0;
    return -1;
  }
  lfcount = charcount = 0;

  if (nBytesToWrite == 0) {
    return 0;
  }

  if (FileHandleComponentAddresses[(int32_t)file_id >> 5]->entries[file_id & 0x1f].flags & 0x20) {
    SetFilePointer(file_id, 0, 2);
  }

  if (FileHandleComponentAddresses[(int32_t)file_id >> 5]->entries[file_id & 0x1f].flags & 0x80) {
    p = buffer;
    dosretval = 0;
    while ((uint32_t)(p - buffer) < nBytesToWrite) {
      q = lfbuf;
      while ((q - lfbuf < (int32_t)sizeof(lfbuf) - 1) && ((uint32_t)(p - buffer) < nBytesToWrite)) {
        ch = *p++;
        if (ch == '\n') {
          ++lfcount;
          *q++ = '\r';
        }
        *q++ = ch;
      }
      if (WriteFile(FileHandleComponentAddresses[(int32_t)file_id >> 5]->entries[file_id & 0x1f].handle, lfbuf, q - lfbuf, &written, nullptr)) {
        charcount += written;
        if ((int32_t)written < q - lfbuf) {
          break;
        }
      }
      else {
        dosretval = GetLastError();
        break;
      }
    }
  }
  else {
    if (WriteFile(FileHandleComponentAddresses[(int32_t)file_id >> 5]->entries[file_id & 0x1f].handle, buffer, nBytesToWrite, &written, nullptr)) {
      dosretval = 0;
      charcount = written;
    }
    else {
      dosretval = GetLastError();
    }
  }

  if (charcount == 0) {
    if (dosretval != 0) {
      if (dosretval == ERROR_ACCESS_DENIED) {
        HandlesUpperValue = 9;
        HandlesLowerValue = dosretval;
      }
      else {
        MapErrorCode(dosretval);
      }
      return -1;
    }
    else if ((FileHandleComponentAddresses[(int32_t)file_id >> 5]->entries[file_id & 0x1f].flags & 0x40) && (*buffer == 0x1a)) {
      return 0;
    }
    else {
      HandlesUpperValue = 28;
      HandlesLowerValue = 0;
      return -1;
    }
  }
  else {
    return charcount - lfcount;
  }
}

#pragma optimize("s", off)
