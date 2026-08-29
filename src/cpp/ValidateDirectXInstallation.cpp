#include "HazardClasses/AnimationStatusSpell.hpp"
#include "HazardGlobals.hpp"

void ValidateDirectXInstallation(void) {
  HRESULT hr;
  DDSURFACEDESC surfaceDescriptor;

  ShowWindow(GameFullscreenWindow, 9);
  if (DirectDrawCreate(nullptr, &DirectDrawObject, nullptr) != 0) {
    WrapperMessageBoxA(s_Direct_X_isn_t_installed, s_Time_to_Stop);
    PostQuitMessage(1);
    return;
  }
  DirectDrawObject->SetCooperativeLevel(GameFullscreenWindow, 0x13);
  hr = DirectDrawObject->SetDisplayMode(640, 480, 16);
  if (hr != 0) {
    WrapperMessageBoxA(s_Your_direct_draw_device_doesn_t_i, s_Time_to_Stop);
    PostQuitMessage(1);
    return;
  }

  memset(&surfaceDescriptor, 0, sizeof(DDSURFACEDESC));

  surfaceDescriptor.dwSize = 108;
  surfaceDescriptor.dwFlags = 33;
  surfaceDescriptor.ddsCaps.dwCaps = 536;
  surfaceDescriptor.dwBackBufferCount = 1;
  hr = DirectDrawObject->CreateSurface(&surfaceDescriptor, &DirectDrawSurface, nullptr);
  if (hr != 0) {
    MessageBoxA(GameFullscreenWindow, s_Your_DirectDraw_Device_doesn_t_c, s_Time_to_error, 0);
    PostQuitMessage(1);
    return;
  }
  surfaceDescriptor.dwSize = 108;
  surfaceDescriptor.dwFlags = 0x1000;
  hr = DirectDrawSurface->GetSurfaceDesc(&surfaceDescriptor);
  if (hr != 0) {
    MessageBoxA(GameFullscreenWindow, s_Fail_to_get_pixel_format, s_Time_to_error, 0);
    PostQuitMessage(0);
    return;
  }
  RedOffset1 = 0;
  while ((surfaceDescriptor.ddpfPixelFormat.dwRBitMask & (1 << RedOffset1)) == 0) {
    RedOffset1 = RedOffset1 + 1;
  }
  RedOffset2 = 0;
  while (((surfaceDescriptor.ddpfPixelFormat.dwRBitMask >> RedOffset1) & (1 << RedOffset2)) != 0) {
    RedOffset2 = RedOffset2 + 1;
  }
  GreenOffset1 = 0;
  while ((surfaceDescriptor.ddpfPixelFormat.dwGBitMask & (1 << GreenOffset1)) == 0) {
    GreenOffset1 = GreenOffset1 + 1;
  }
  GreenOffset2 = 0;
  while (((surfaceDescriptor.ddpfPixelFormat.dwGBitMask >> GreenOffset1) & (1 << GreenOffset2)) != 0) {
    GreenOffset2 = GreenOffset2 + 1;
  }
  BlueOffset1 = 0;
  while ((surfaceDescriptor.ddpfPixelFormat.dwBBitMask & (1 << BlueOffset1)) == 0) {
    BlueOffset1 = BlueOffset1 + 1;
  }
  BlueOffset2 = 0;
  while (((surfaceDescriptor.ddpfPixelFormat.dwBBitMask >> BlueOffset1) & (1 << BlueOffset2)) != 0) {
    BlueOffset2 = BlueOffset2 + 1;
  }
  InvBlueOffset = 8 - BlueOffset2;
  InvRedOffset = 8 - RedOffset2;
  InvGreenOffset = 8 - GreenOffset2;
  RgbMask = (uint16_t)((((0xff >> InvBlueOffset) - 1) << BlueOffset1) |
                                (((0xff >> InvGreenOffset) - 1) << GreenOffset1) |
                                (((0xff >> InvRedOffset) - 1) << RedOffset1));
  SetCursor((HCURSOR) nullptr);
}
