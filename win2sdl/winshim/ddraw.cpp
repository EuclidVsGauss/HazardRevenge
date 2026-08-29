

#include <cstdlib>
#include <cstring>
#include "winshim.h"

class CImpIDirectDrawSurface : public IDirectDrawSurface {

private:
  PlatTexture* m_texture;
  uint8_t* m_pixels;
  int m_pitch;
  int m_width;
  int m_height;
  RECT m_lockRect;
  bool m_lockActive;

public:
  CImpIDirectDrawSurface(PlatWindow* window, int width, int height)
      : m_texture(nullptr), m_pixels(nullptr), m_pitch(0), m_width(width), m_height(height), m_lockActive(false) {
    m_texture = plat_texture_create(window, width, height);
    m_pitch = (width * 2 + 3) & ~3;
    m_pixels = (uint8_t*)calloc((size_t)m_pitch * height, 1);
  }

  ~CImpIDirectDrawSurface() {
    plat_texture_destroy(m_texture);
    free(m_pixels);
  }

  HRESULT QueryInterface(const GUID&, void**) override { return E_FAIL; }

  ULONG AddRef() override { return 1; }

  ULONG Release() override {
    delete this;
    return 0;
  }

  HRESULT GetSurfaceDesc(DDSURFACEDESC* p) override {
    if (p) {
      memset(p, 0, sizeof(DDSURFACEDESC));
      p->dwSize = sizeof(DDSURFACEDESC);
      p->dwWidth = m_width;
      p->dwHeight = m_height;
      p->ddpfPixelFormat.dwSize = sizeof(DDPIXELFORMAT);
      p->ddpfPixelFormat.dwRGBBitCount = 16;
      p->ddpfPixelFormat.dwRBitMask = 0xf800;
      p->ddpfPixelFormat.dwGBitMask = 0x07e0;
      p->ddpfPixelFormat.dwBBitMask = 0x001f;
    }
    return S_OK;
  }

  HRESULT IsLost() override { return S_OK; }

  HRESULT Restore() override { return S_OK; }

  HRESULT Lock(LPRECT rect, LPDDSURFACEDESC desc, DWORD flags,
               HANDLE event) override {

    if (desc) {
      desc->dwSize = sizeof(DDSURFACEDESC);
      desc->dwFlags = DDSD_CAPS | DDSD_HEIGHT | DDSD_WIDTH;
      desc->dwHeight = m_height;
      desc->dwWidth = m_width;
      desc->lPitch = m_pitch;

      if (rect) {
        m_lockRect = *rect;
        m_lockActive = true;
      }
      else {
        m_lockRect = {0, 0, m_width, m_height};
        m_lockActive = false;
      }

      if (rect && m_pixels) {
        uint8_t* pixelPtr = m_pixels + (rect->top * m_pitch) + (rect->left * 2);
        desc->lpSurface = pixelPtr;

        desc->dwHeight = rect->bottom - rect->top;
        desc->dwWidth = rect->right - rect->left;
      }
      else {
        desc->lpSurface = m_pixels;
      }

      desc->ddpfPixelFormat.dwSize = sizeof(DDPIXELFORMAT);
      desc->ddpfPixelFormat.dwRGBBitCount = 16;
      desc->ddpfPixelFormat.dwRBitMask = 0xf800;
      desc->ddpfPixelFormat.dwGBitMask = 0x07e0;
      desc->ddpfPixelFormat.dwBBitMask = 0x001f;
    }

    return S_OK;
  }

  HRESULT Unlock(LPRECT rect) override {
    m_lockActive = false;
    if (m_pixels && m_texture) {
      plat_present(m_texture, m_pixels, m_pitch);
    }
    return S_OK;
  }

  HRESULT Blt(LPRECT, IDirectDrawSurface*, LPRECT, DWORD, void*) override {
    return S_OK;
  }
};

class CImpIDirectDraw : public IDirectDraw {

private:
  PlatWindow* m_window;

public:
  explicit CImpIDirectDraw(PlatWindow* window) : m_window(window) {}

  HRESULT QueryInterface(const GUID&, void**) override { return E_FAIL; }

  ULONG AddRef() override { return 1; }

  ULONG Release() override {
    delete this;
    return 0;
  }

  HRESULT SetCooperativeLevel(HWND, DWORD) override { return S_OK; }

  HRESULT SetDisplayMode(DWORD width, DWORD height, DWORD bpp) override {
    if (m_window && !plat_window_is_fullscreen(m_window)) {
      plat_window_set_size(m_window, width, height);
    }
    return S_OK;
  }

  HRESULT RestoreDisplayMode() override { return S_OK; }

  HRESULT CreateSurface(DDSURFACEDESC* desc, IDirectDrawSurface** surf,
                        IUnknown* unk) override {

    int width = 0;
    int height = 0;

    if (desc->dwFlags & DDSD_CAPS &&
        desc->ddsCaps.dwCaps & DDSCAPS_PRIMARYSURFACE) {
      width = logicalWidth;
      height = logicalHeight;
    }
    else {
      width = (desc->dwFlags & DDSD_WIDTH) && desc->dwWidth ? desc->dwWidth : logicalWidth;
      height = (desc->dwFlags & DDSD_HEIGHT) && desc->dwHeight ? desc->dwHeight : logicalHeight;
    }

    *surf = new CImpIDirectDrawSurface(m_window, width, height);
    return S_OK;
  }
};

HRESULT DirectDrawCreate(LPGUID lpGUID, IDirectDraw** lplpDD,
                         LPUNKNOWN pUnkOuter) {
  WinShimInit();

  if (!lplpDD) {
    return E_FAIL;
  }

  HWND hwnd = WinShimFirstWindow();
  if (!hwnd) {
    hwnd = CreateWindowExA(0, _lpClassName, _lpWindowName, WS_VISIBLE,
                           CW_USEDEFAULT, CW_USEDEFAULT, 640, 480,
                           NULL, NULL, NULL, NULL);
    if (!hwnd) {
      return E_FAIL;
    }
  }

  *lplpDD = new CImpIDirectDraw(WinShimWindow(hwnd));
  return DD_OK;
}
