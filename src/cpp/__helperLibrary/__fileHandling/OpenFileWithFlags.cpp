#include <stdarg.h>
#include "HazardClasses/AnimationStatusSpell.hpp"
#include "HazardGlobals.hpp"
#include "HazardStructs/FileHandleComponent.hpp"
#include "HazardStructs/HandleEntry.hpp"

#pragma optimize("s", on)

int32_t __cdecl OpenFileWithFlags(char* filename, int32_t largeSize, int32_t size64, ...) {
  int32_t zero;
  va_list ap;
  int32_t fh;
  HANDLE osfh;
  DWORD fileaccess;
  DWORD fileshare;
  DWORD filecreate;
  DWORD fileattrib;
  DWORD isdev;
  SECURITY_ATTRIBUTES SecurityAttributes;
  char fileflags;
  int32_t filepos;
  char ch;

  va_start(ap, size64);
  zero = va_arg(ap, int32_t);
  va_end(ap);

  SecurityAttributes.nLength = sizeof(SecurityAttributes);
  SecurityAttributes.lpSecurityDescriptor = nullptr;

  if (largeSize & 0x80) {
    SecurityAttributes.bInheritHandle = FALSE;
    fileflags = 0x10;
  }
  else {
    SecurityAttributes.bInheritHandle = TRUE;
    fileflags = 0;
  }

  if ((largeSize & 0x8000) == 0) {
    if (largeSize & 0x4000) {
      fileflags |= 0x80;
    }
    else if (ReadFileFlag != 0x8000) {
      fileflags |= 0x80;
    }
  }

  switch (largeSize & 3) {
  case 0:
    fileaccess = GENERIC_READ;
    break;
  case 1:
    fileaccess = GENERIC_WRITE;
    break;
  case 2:
    fileaccess = GENERIC_READ | GENERIC_WRITE;
    break;
  default:
    HandlesUpperValue = 0x16;
    HandlesLowerValue = 0;
    return -1;
  }

  switch (size64) {
  case 0x10:
    fileshare = 0;
    break;
  case 0x20:
    fileshare = FILE_SHARE_READ;
    break;
  case 0x30:
    fileshare = FILE_SHARE_WRITE;
    break;
  case 0x40:
    fileshare = FILE_SHARE_READ | FILE_SHARE_WRITE;
    break;
  default:
    HandlesUpperValue = 0x16;
    HandlesLowerValue = 0;
    return -1;
  }

  switch (largeSize & 0x700) {
  case 0:
  case 0x400:
    filecreate = OPEN_EXISTING;
    break;
  case 0x100:
    filecreate = OPEN_ALWAYS;
    break;
  case 0x500:
  case 0x700:
    filecreate = CREATE_NEW;
    break;
  case 0x200:
  case 0x600:
    filecreate = TRUNCATE_EXISTING;
    break;
  case 0x300:
    filecreate = CREATE_ALWAYS;
    break;
  default:
    HandlesUpperValue = 0x16;
    HandlesLowerValue = 0;
    return -1;
  }

  fileattrib = FILE_ATTRIBUTE_NORMAL;

  if (largeSize & 0x100) {
    if (!((zero & ~ReadFileRelated) & 0x80)) {
      fileattrib = FILE_ATTRIBUTE_READONLY;
    }
  }

  if (largeSize & 0x40) {
    fileattrib |= FILE_FLAG_DELETE_ON_CLOSE;
    fileaccess |= DELETE;
  }

  if (largeSize & 0x1000) {
    fileattrib |= FILE_ATTRIBUTE_TEMPORARY;
  }

  if (largeSize & 0x20) {
    fileattrib |= FILE_FLAG_SEQUENTIAL_SCAN;
  }
  else if (largeSize & 0x10) {
    fileattrib |= FILE_FLAG_RANDOM_ACCESS;
  }

  if ((fh = AllocateFileHandleSlot()) == -1) {
    HandlesUpperValue = 0x18;
    HandlesLowerValue = 0;
    return -1;
  }

  if ((osfh = CreateFileA(filename, fileaccess, fileshare, &SecurityAttributes, filecreate, fileattrib, nullptr)) == INVALID_HANDLE_VALUE) {
    MapErrorCode(GetLastError());
    return -1;
  }

  if ((isdev = GetFileType(osfh)) == FILE_TYPE_UNKNOWN) {
    CloseHandle(osfh);
    MapErrorCode(GetLastError());
    return -1;
  }

  if (isdev == FILE_TYPE_CHAR) {
    fileflags |= 0x40;
  }
  else if (isdev == FILE_TYPE_PIPE) {
    fileflags |= 0x08;
  }

  SetStdHandle_(fh, osfh);

  fileflags |= 0x01;
  FileHandleComponentAddresses[fh >> 5]->entries[fh & 0x1f].flags = fileflags;

  if (!(fileflags & 0x48) && (fileflags & 0x80) && (largeSize & 2)) {
    if ((filepos = SetFilePointer(fh, -1, 2)) == -1) {
      if (HandlesLowerValue != 0x83) {
        WrapperCloseFileHandle(fh);
        return -1;
      }
    }
    else {
      ch = 0;
      if ((ReadFileWithTranslation(fh, (byte*)&ch, 1) == 0) && (ch == 26)) {
        if (SetFilePointerAndPadZeros(fh, filepos) == -1) {
          WrapperCloseFileHandle(fh);
          return -1;
        }
      }
      if ((filepos = SetFilePointer(fh, 0, 0)) == -1) {
        WrapperCloseFileHandle(fh);
        return -1;
      }
    }
  }

  if (!(fileflags & 0x48) && (largeSize & 8)) {
    FileHandleComponentAddresses[fh >> 5]->entries[fh & 0x1f].flags |= 0x20;
  }

  return fh;
}

#pragma optimize("s", off)
