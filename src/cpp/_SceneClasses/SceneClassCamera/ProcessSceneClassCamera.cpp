#include "HazardClasses/AnimationStatusSpell.hpp"
#include "HazardClasses/GameWindowBase.hpp"
#include "HazardClasses/SceneClassCamera.hpp"
#include "HazardClasses/SceneClassCameraBase.hpp"
#include "HazardClasses/SceneHandler.hpp"
#include "HazardGlobals.hpp"

__forceinline void SceneClassCamera::InitializeObject_0x7d11(intptr_t param_2) {
  this->mainSceneHandler = (SceneHandler*)param_2;
  this->mainSceneHandler->primarySwitchSingleParam_AddObjectToScene_0x7d0f(this, 0x1);
  this->mainSceneHandler->primarySwitchSingleParam(0x7d29, 0x2, (intptr_t)this);
}

__forceinline void SceneClassCamera::RunTick_0x7d3c() {
  int32_t delta;
  int32_t speed;
  int32_t step;

  if ((this->cameraOffsetX != this->cameraCoordX) || (this->cameraOffsetY != this->cameraCoordY)) {
    delta = this->cameraOffsetX - this->cameraCoordX;
    speed = delta;
    if (delta < 0) {
      speed = -delta;
    }
    speed = (speed / 10) + 1;
    if (0x10 <= speed) {
      speed = 0x10;
    }
    step = (delta > speed) ? speed : delta;
    if (delta < 0) {
      delta = -delta;
    }
    delta = (delta / 10) + 1;
    if (0x10 <= delta) {
      delta = 0x10;
    }
    speed = -delta;
    if (-delta < step) {
      speed = step;
    }
    this->cameraCoordX += speed;

    delta = this->cameraOffsetY - this->cameraCoordY;
    speed = delta;
    if (delta < 0) {
      speed = -delta;
    }
    speed = (speed / 10) + 1;
    if (0x10 <= speed) {
      speed = 0x10;
    }
    step = (delta > speed) ? speed : delta;
    if (delta < 0) {
      delta = -delta;
    }
    delta = (delta / 10) + 1;
    if (0x10 <= delta) {
      delta = 0x10;
    }
    speed = -delta;
    if (-delta < step) {
      speed = step;
    }
    this->cameraCoordY += speed;
    return;
  }
}

__forceinline void SceneClassCamera::ScrollCamera_0x7d00(int32_t param2AsInt, int32_t param3AsInt) {
  SceneHandler* mainSceneHandlerCopy;
  int32_t xClamped;
  int32_t yClamped;

  mainSceneHandlerCopy = this->mainSceneHandler;
  yClamped = mainSceneHandlerCopy->mapWidth + -0x1ff;
  xClamped = this->cameraOffsetX + param2AsInt;
  if (xClamped <= yClamped) {
    yClamped = xClamped;
  }
  if (yClamped <= 0x10) {
    yClamped = 0x10;
  }
  this->cameraOffsetX = yClamped;
  yClamped = mainSceneHandlerCopy->mapHeight + -0x1f0;
  xClamped = this->cameraOffsetY + param3AsInt;
  if (xClamped <= yClamped) {
    yClamped = xClamped;
  }
  if (yClamped <= 0x10) {
    yClamped = 0x10;
  }
  this->cameraOffsetY = yClamped;
}

__forceinline void SceneClassCamera::SetCameraPosition_0x7d21(int32_t param2AsInt, int32_t param3AsInt) {
  SceneHandler* mainSceneHandlerCopy;
  int32_t xClamped;
  int32_t yClamped;
  int32_t limit;

  mainSceneHandlerCopy = this->mainSceneHandler;
  limit = (mainSceneHandlerCopy->mapWidth + -0x1ff);
  if (param2AsInt + -0xf7 <= limit) {
    limit = param2AsInt + -0xf7;
  }
  xClamped = (limit > 0x10) ? limit : 0x10;
  this->cameraOffsetX = xClamped;
  limit = mainSceneHandlerCopy->mapHeight + -0x1f0;
  if (param3AsInt + -0xf0 <= limit) {
    limit = param3AsInt + -0xf0;
  }
  yClamped = (limit > 0x10) ? limit : 0x10;
  this->cameraOffsetY = yClamped;
  if (this->status == 0) {
    this->cameraCoordX = xClamped;
    this->cameraCoordY = yClamped;
    this->status = 1;
  }
}

void SceneClassCamera::primarySwitchSingleParam(int32_t switchParam, intptr_t param_2, intptr_t param_3) {
  switch (switchParam) {
  case 0x7d11:
    this->InitializeObject_0x7d11(param_2);
    return;

  case 0x7d3c:
    this->RunTick_0x7d3c();
    break;

  case 0x7d00:
    this->ScrollCamera_0x7d00(param_2, param_3);
    return;

  case 0x7d21:
    this->SetCameraPosition_0x7d21(param_2, param_3);
    break;
  }
}
