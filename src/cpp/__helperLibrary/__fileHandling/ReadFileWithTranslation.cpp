#include "HazardClasses/AnimationStatusSpell.hpp"
#include "HazardGlobals.hpp"
#include "HazardStructs/FileHandleComponent.hpp"
#include "HazardStructs/HandleEntry.hpp"

#pragma optimize("s", on)

__declspec(nothrow) int32_t __cdecl ReadFileWithTranslation(uint32_t file_id, byte* buffer, int32_t nBytesToRead) {
  int32_t bytes_read;
  byte* buf;
  DWORD os_read;
  byte* p;
  byte* q;
  byte peekchr;
  DWORD dosretval;

  if ((file_id < uNumber) &&
      ((FileHandleComponentAddresses[(int32_t)file_id >> 5]->entries[file_id & 0x1f].flags & 1) != 0)) {
    bytes_read = 0;
    buf = buffer;

    if ((nBytesToRead == 0) || ((FileHandleComponentAddresses[(int32_t)file_id >> 5]->entries[file_id & 0x1f].flags & 2) != 0)) {
      return 0;
    }

    if (((FileHandleComponentAddresses[(int32_t)file_id >> 5]->entries[file_id & 0x1f].flags & 0x48) != 0) &&
        (FileHandleComponentAddresses[(int32_t)file_id >> 5]->entries[file_id & 0x1f].stored_char != 10)) {
      *buf++ = FileHandleComponentAddresses[(int32_t)file_id >> 5]->entries[file_id & 0x1f].stored_char;
      ++bytes_read;
      --nBytesToRead;
      FileHandleComponentAddresses[(int32_t)file_id >> 5]->entries[file_id & 0x1f].stored_char = 10;
    }

    if (!ReadFile(FileHandleComponentAddresses[(int32_t)file_id >> 5]->entries[file_id & 0x1f].handle, buf, nBytesToRead, &os_read, nullptr)) {
      if ((dosretval = GetLastError()) == ERROR_ACCESS_DENIED) {
        HandlesUpperValue = 9;
        HandlesLowerValue = dosretval;
        return -1;
      }
      else if (dosretval == ERROR_BROKEN_PIPE) {
        return 0;
      }
      else {
        MapErrorCode(dosretval);
        return -1;
      }
    }

    bytes_read += os_read;

    if (FileHandleComponentAddresses[(int32_t)file_id >> 5]->entries[file_id & 0x1f].flags & 0x80) {
      if ((os_read != 0) && (*buffer == 10)) {
        FileHandleComponentAddresses[(int32_t)file_id >> 5]->entries[file_id & 0x1f].flags |= 4;
      }
      else {
        FileHandleComponentAddresses[(int32_t)file_id >> 5]->entries[file_id & 0x1f].flags &= ~4;
      }

      p = q = buffer;
      while (p < buffer + bytes_read) {
        if (*p == 0x1a) {
          if (!(FileHandleComponentAddresses[(int32_t)file_id >> 5]->entries[file_id & 0x1f].flags & 0x40)) {
            FileHandleComponentAddresses[(int32_t)file_id >> 5]->entries[file_id & 0x1f].flags |= 2;
          }
          break;
        }
        else if (*p != 0x0d) {
          *q++ = *p++;
        }
        else {
          if (p < buffer + bytes_read - 1) {
            if (*(p + 1) == 0x0a) {
              p += 2;
              *q++ = 0x0a;
            }
            else {
              *q++ = *p++;
            }
          }
          else {
            ++p;
            dosretval = 0;
            if (!ReadFile(FileHandleComponentAddresses[(int32_t)file_id >> 5]->entries[file_id & 0x1f].handle, &peekchr, 1, &os_read, nullptr)) {
              dosretval = GetLastError();
            }
            if ((dosretval != 0) || (os_read == 0)) {
              *q++ = 0x0d;
            }
            else {
              if (FileHandleComponentAddresses[(int32_t)file_id >> 5]->entries[file_id & 0x1f].flags & 0x48) {
                if (peekchr == 0x0a) {
                  *q++ = 0x0a;
                }
                else {
                  *q++ = 0x0d;
                  FileHandleComponentAddresses[(int32_t)file_id >> 5]->entries[file_id & 0x1f].stored_char = peekchr;
                }
              }
              else {
                if ((q == buffer) && (peekchr == 0x0a)) {
                  *q++ = 0x0a;
                }
                else {
                  SetFilePointer(file_id, -1, 1);
                  if (peekchr != 0x0a) {
                    *q++ = 0x0d;
                  }
                }
              }
            }
          }
        }
      }
      bytes_read = (int32_t)(q - buffer);
    }
    return bytes_read;
  }
  HandlesLowerValue = 0;
  HandlesUpperValue = 9;
  return -1;
}

#pragma optimize("s", off)
