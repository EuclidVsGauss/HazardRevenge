#ifndef HAZARD_PLATFORM_HPP
#define HAZARD_PLATFORM_HPP

#if defined(_MSC_VER) && _MSC_VER <= 1200
#define HAZARD_MATCHING 1
#endif

#if !defined(_WIN32) && !defined(HAZARD_SDL)
#define HAZARD_SDL 1
#endif

#if defined(__APPLE__)
#include <TargetConditionals.h>
#if TARGET_OS_IPHONE
#define HAZARD_IOS 1
#endif
#endif

#if defined(__ANDROID__)
#define HAZARD_ANDROID 1
#endif

#if defined(HAZARD_IOS) || defined(HAZARD_ANDROID)
#define HAZARD_TOUCH 1
#endif

#if defined(__EMSCRIPTEN__)
#define HAZARD_WEB 1
#endif

#ifdef HAZARD_MATCHING
#define HAZARD_READ_PADDING 0
#else
#define HAZARD_READ_PADDING 4
#endif

#if defined(HAZARD_MATCHING) && defined(HAZARD_SDL)
#error "HAZARD_SDL cannot be combined with the MSVC6 matching build"
#endif

#endif
