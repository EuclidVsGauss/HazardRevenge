#include <windows.h>
#include "HazardClasses/UnpackedFileBase.hpp"
#include "HazardClasses/UnpackedFileTiny.hpp"
#include "HazardGlobals.hpp"

void __fastcall ProcessPakFile(char* pakFilename) {
  int32_t fileHandle;
  UnpackedFileBase* pakFileLarge;

  fileHandle = ReadFileFixedSize(pakFilename, 0x8000, 0);
  if (fileHandle != -1) {
    UnpackedFileBase::LoadAndClosePak(new UnpackedFileTiny(fileHandle));
    return;
  }
  pakFileLarge = UnpackedFileBase::LoadFileFromArchive(pakFilename, 0x20000);
  if (pakFileLarge != nullptr) {
    UnpackedFileBase::LoadAndClosePak(pakFileLarge);
  }
}
