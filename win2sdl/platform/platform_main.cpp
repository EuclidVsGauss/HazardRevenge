

#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>

#ifdef SDL_PLATFORM_ANDROID
#include <cstdio>
#include <unistd.h>

namespace {

bool CopyAssetIfNeeded(const char* name, const char* dir, bool onlyIfMissing) {
  SDL_IOStream* in = SDL_IOFromFile(name, "rb");
  if (!in) {
    return false;
  }
  Sint64 size = SDL_GetIOSize(in);
  char dest[1024];
  SDL_snprintf(dest, sizeof(dest), "%s/%s", dir, name);

  SDL_PathInfo info;
  if (SDL_GetPathInfo(dest, &info) && (onlyIfMissing || (Sint64)info.size == size)) {
    SDL_CloseIO(in);
    return true;
  }

  SDL_Log("Copying %s (%lld bytes) to %s", name, (long long)size, dir);
  char temp[1040];
  SDL_snprintf(temp, sizeof(temp), "%s.part", dest);
  SDL_IOStream* out = SDL_IOFromFile(temp, "wb");
  if (!out) {
    SDL_Log("Cannot write %s: %s", temp, SDL_GetError());
    SDL_CloseIO(in);
    return false;
  }
  static char buffer[1 << 20];
  bool ok = true;
  for (;;) {
    size_t got = SDL_ReadIO(in, buffer, sizeof(buffer));
    if (got == 0) {
      ok = SDL_GetIOStatus(in) == SDL_IO_STATUS_EOF;
      break;
    }
    if (SDL_WriteIO(out, buffer, got) != got) {
      ok = false;
      break;
    }
  }
  SDL_CloseIO(in);
  ok = SDL_CloseIO(out) && ok;
  if (!ok || !SDL_RenamePath(temp, dest)) {
    SDL_Log("Copying %s failed: %s", name, SDL_GetError());
    SDL_RemovePath(temp);
    return false;
  }
  return true;
}

void PrepareAndroidData() {
  const char* dir = SDL_GetAndroidInternalStoragePath();
  if (!dir) {
    SDL_Log("No internal storage path: %s", SDL_GetError());
    return;
  }
  const char* files[] = {"hazard.pak", "visual.pak", "music.pak", "hpatch.001", "hpatch.002"};
  for (const char* name : files) {
    CopyAssetIfNeeded(name, dir, false);
  }
  CopyAssetIfNeeded("hazard.sav", dir, true);
  if (chdir(dir) != 0) {
    SDL_Log("chdir(%s) failed", dir);
  }

  if (freopen("debug.log", "w", stdout)) {
    dup2(fileno(stdout), STDERR_FILENO);
    setvbuf(stdout, nullptr, _IOLBF, 0);
  }
}

} // namespace
#endif

#ifdef SDL_PLATFORM_MACOS
#include <cstdio>
#include <cstring>
#include <sys/stat.h>
#include <unistd.h>

namespace {

void PrepareBundleData() {
  const char* base = SDL_GetBasePath();
  if (!base || !strstr(base, ".app/")) {
    return;
  }
  char path[2048];
  SDL_snprintf(path, sizeof(path), "%shazard.pak", base);
  struct stat st;
  if (stat(path, &st) != 0) {
    return;
  }
  char* pref = SDL_GetPrefPath("yourorg", "hazardrevenge");
  if (!pref) {
    return;
  }
  const char* files[] = {"hazard.pak", "visual.pak", "music.pak", "hpatch.001", "hpatch.002"};
  for (const char* name : files) {
    char source[2048];
    char link[2048];
    SDL_snprintf(source, sizeof(source), "%s%s", base, name);
    SDL_snprintf(link, sizeof(link), "%s%s", pref, name);
    if (stat(source, &st) != 0) {
      continue;
    }
    struct stat linkStat;
    if (lstat(link, &linkStat) == 0) {
      if (!S_ISLNK(linkStat.st_mode)) {
        continue;
      }
      unlink(link);
    }
    symlink(source, link);
  }

  char bundledSave[2048];
  char save[2048];
  SDL_snprintf(bundledSave, sizeof(bundledSave), "%shazard.sav", base);
  SDL_snprintf(save, sizeof(save), "%shazard.sav", pref);
  struct stat saveStat;
  if (stat(bundledSave, &st) == 0 && lstat(save, &saveStat) != 0) {
    SDL_CopyFile(bundledSave, save);
  }
  if (chdir(pref) == 0) {

    if (freopen("debug.log", "w", stdout)) {
      dup2(fileno(stdout), STDERR_FILENO);
      setvbuf(stdout, nullptr, _IOLBF, 0);
    }
  }
  SDL_free(pref);
}

} // namespace
#endif

int HazardMain(int argc, char* argv[]);

int main(int argc, char* argv[]) {
#ifdef SDL_PLATFORM_ANDROID
  PrepareAndroidData();
#endif
#ifdef SDL_PLATFORM_MACOS
  PrepareBundleData();
#endif
  return HazardMain(argc, argv);
}
