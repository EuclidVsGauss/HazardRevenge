#include <fstream>
#include <iostream>
#include <string>
#include <windows.h>
#include "HazardPlatform.hpp"

#ifdef HAZARD_WEB
bool ARGV_PLAY_IN_FULLSCREEN = false;
#else
bool ARGV_PLAY_IN_FULLSCREEN = true;
#endif
const char* requiredFiles[] = {"hazard.pak", "visual.pak", "music.pak"};

HMODULE handle;
UINT tagMsgWParam;

UINT WINAPI MainFunction(HINSTANCE, HINSTANCE, LPSTR, int);
void InitPakPaths();
bool CheckRequiredFileMissing();
void ParseCommandLine(int argc, char* argv[]);

#ifdef HAZARD_SDL

int HazardMain(int argc, char* argv[]) {
#else
int main(int argc, char* argv[]) {
#endif
#if !defined(HAZARD_IOS)
  if (CheckRequiredFileMissing()) {
    return 1;
  }
#endif
  ParseCommandLine(argc, argv);
  handle = GetModuleHandleA(nullptr);
  tagMsgWParam = MainFunction(handle, nullptr, nullptr, 0);
  return 0;
}

bool CheckRequiredFileMissing() {
  for (const char* file : requiredFiles) {
    if (!std::ifstream(file).is_open()) {
      std::cerr << "File is missing: " << file << std::endl;
      return true;
    }
  }
  return false;
}

void ParseCommandLine(int argc, char* argv[]) {
  for (int i = 1; i < argc; i++) {
    if (strcmp(argv[i], "--fullscreen") == 0 ||
        strcmp(argv[i], "--full-screen") == 0) {
      ARGV_PLAY_IN_FULLSCREEN = true;
    }
    else if (strcmp(argv[i], "--window") == 0 ||
             strcmp(argv[i], "--windowed") == 0) {
      ARGV_PLAY_IN_FULLSCREEN = false;
    }
  }
}
