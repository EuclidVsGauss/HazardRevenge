#include "HazardClasses/EventHandler.hpp"
#include "HazardClasses/GameWindowBase.hpp"
#include "HazardClasses/SceneClassCameraBase.hpp"
#include "HazardClasses/SceneHandler.hpp"
#include "HazardClasses/SceneInstance.hpp"
#include "HazardEnums/MapType.hpp"
#include "HazardExterns/SceneInstance.hpp"
#include "HazardGlobals.hpp"
#include "HazardStructs/QueueEventContainer.hpp"

SceneInstance::~SceneInstance() {
  int32_t switchParam;
  intptr_t arg1;
  intptr_t arg2;

  while ((switchParam = this->__InlinePopEvent()) != 0) {
    arg1 = this->__InlinePopEvent();
    arg2 = this->__InlinePopEvent();
    this->large65736->primarySwitchSingleParam(switchParam, arg1, arg2);
  }

  if (this->large65736->mapType == MapType::World) {
    this->large65736->primarySwitchSingleParam_0x7d07((intptr_t)nullptr, 0x0);
  }

  if (strcmp(this->sceneName, s_macro) == 0) {
    this->large65736->sceneCamera->primarySwitchSingleParam_SetCameraPosition_0x7d21(0x10, 0x10);
  }

  if (this->latestUnitToMoveToNewScene != nullptr) {
    this->latestUnitToMoveToNewScene->primarySwitchSingleParam_0x7d06(0, 0);
  }
}
