#include "HazardClasses/CoreGameClass.hpp"
#include "HazardClasses/CoreLoadSavedGames.hpp"
#include "HazardClasses/CoreMovieClass.hpp"
#include "HazardClasses/CoreStartMenu.hpp"
#include "HazardClasses/MusicObjectBase.hpp"
#include "HazardClasses/RunTickClass.hpp"
#include "HazardClasses/UnpackedFileBase.hpp"
#include "HazardGlobals.hpp"
#include "HazardPatches.hpp"
#include "HazardStructs/GameState.hpp"

void __dummy_function2() {
}

void CoreGameLoop() {
  UnpackedFileBase* sfxTxt;
  int32_t sfxId;
  int32_t sfxIndex;
  char sfxNameBuffer[20];

  switch (GameStateFlag) {
  case 0:
    sfxTxt = UnpackedFileBase::LoadFileFromArchive(s_sfx_txt, 0x20000);
    while (ReadInterpolatableString(sfxTxt, s__d__s__d, &sfxId, sfxNameBuffer, &sfxIndex), 0 < sfxId) {
      ListOfSfxBuffers[sfxId] = RunMenuSound(sfxNameBuffer, sfxIndex);
    }
    UnpackedFileBase::CloseUnpackedFile(sfxTxt);

#if PATCH_SKIP_ALL_INTROS == 0
    CurrentRunTickClass = new CoreMovieClass(5);
    GameStateFlag = 8;
#else
    CurrentRunTickClass = new CoreStartMenu();
    GameStateFlag = 5;
#endif
    return;

  case 8:
    if (CurrentRunTickClass->runTick() == 0) {
      if (CurrentRunTickClass != nullptr) {
        delete CurrentRunTickClass;
      }
      CurrentRunTickClass = new CoreMovieClass(4);
      GameStateFlag = 2;
      return;
    }
    break;

  case 2:
    if (CurrentRunTickClass->runTick() == 0) {
      if (CurrentRunTickClass != nullptr) {
        delete CurrentRunTickClass;
      }
      CurrentRunTickClass = new CoreMovieClass(0);
      GameStateFlag = 4;
      return;
    }
    break;

  case 4:
    if (CurrentRunTickClass->runTick() == 0) {
      if (CurrentRunTickClass != nullptr) {
        delete CurrentRunTickClass;
      }
      CurrentRunTickClass = new CoreStartMenu();
      GameStateFlag = 5;
      return;
    }
    break;

  case 5:
    switch (CurrentRunTickClass->runTick()) {
    case 1:
      if (CurrentRunTickClass != nullptr) {
        delete CurrentRunTickClass;
      }
      CurrentRunTickClass = new CoreGameClass((GameState*)nullptr);
      GameStateFlag = 6;
      break;
    case 2:
      if (CurrentRunTickClass != nullptr) {
        delete CurrentRunTickClass;
      }
      CurrentRunTickClass = new CoreLoadSavedGames();
      GameStateFlag = 3;
      return;
    case 3:
      GameStateFlag = 7;
      return;
    case 4:
      if (CurrentRunTickClass != nullptr) {
        delete CurrentRunTickClass;
      }
      CurrentRunTickClass = new CoreMovieClass(0);
      GameStateFlag = 4;
      return;
    }
    break;

  case 3:
    switch (CurrentRunTickClass->runTick()) {
    case 1:
      if (CurrentRunTickClass != nullptr) {
        delete CurrentRunTickClass;
      }
      CurrentRunTickClass = new CoreStartMenu();
      GameStateFlag = 5;
      return;
    case 0:
      if (CurrentRunTickClass != nullptr) {
        delete CurrentRunTickClass;
      }
      CurrentRunTickClass = new CoreGameClass(&GlobalHazGameState);
      GameStateFlag = 6;
      return;
    }
    break;

  case 6:
    switch (CurrentRunTickClass->runTick()) {
    case 1:
      if (CurrentRunTickClass != nullptr) {
        delete CurrentRunTickClass;
      }
      CurrentRunTickClass = new CoreStartMenu();
      GameStateFlag = 5;
      return;
    case 2:
      if (CurrentRunTickClass != nullptr) {
        delete CurrentRunTickClass;
      }
      CurrentRunTickClass = new CoreMovieClass(0);
      GameStateFlag = 4;
      break;
    case 3:
      if (CurrentRunTickClass != nullptr) {
        delete CurrentRunTickClass;
      }
      CurrentRunTickClass = new CoreMovieClass(1);
      GameStateFlag = 4;
      break;
    case 4:
      if (CurrentRunTickClass != nullptr) {
        delete CurrentRunTickClass;
      }
      CurrentRunTickClass = new CoreMovieClass(2);
      GameStateFlag = 4;
      break;
    case 5:
      if (CurrentRunTickClass != nullptr) {
        delete CurrentRunTickClass;
      }
      CurrentRunTickClass = new CoreMovieClass(3);
      GameStateFlag = 4;
      return;
    }
    break;

  case 7:
    if (CurrentRunTickClass != nullptr) {
      delete CurrentRunTickClass;
    }
    CurrentRunTickClass = nullptr;
    GameStateFlag = 0;
    FlagGameIsRunning = 0;
    break;
  }
}
