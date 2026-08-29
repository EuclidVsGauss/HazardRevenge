#ifndef HAZARD_TYPEDEF_HPP
#define HAZARD_TYPEDEF_HPP

#include "HazardPlatform.hpp"
#ifndef HAZARD_MATCHING
#include <stddef.h>
#include <stdint.h>
#endif
#include <windows.h>

#ifdef HAZARD_MATCHING
typedef signed __int8 int8_t;
typedef signed __int16 int16_t;
typedef signed __int32 int32_t;
typedef signed __int64 int64_t;
typedef unsigned __int8 uint8_t;
typedef unsigned __int16 uint16_t;
typedef unsigned __int32 uint32_t;

typedef signed __int32 intptr_t;
typedef signed __int32 uintptr_t;
typedef unsigned __int32 ssize_t;
#define nullptr 0
#define override
#endif

#if !defined(_MSC_VER) && !defined(__forceinline)
#define __forceinline inline
#endif

#ifndef VK_1
#define VK_1 0x31
#endif
#ifndef VK_2
#define VK_2 0x32
#endif
#ifndef VK_3
#define VK_3 0x33
#endif
#ifndef VK_4
#define VK_4 0x34
#endif
#ifndef VK_5
#define VK_5 0x35
#endif
#ifndef VK_C
#define VK_C 0x43
#endif
#ifndef VK_F
#define VK_F 0x46
#endif
#ifndef VK_I
#define VK_I 0x49
#endif
#ifndef VK_K
#define VK_K 0x4b
#endif
#ifndef VK_M
#define VK_M 0x4d
#endif
#ifndef VK_P
#define VK_P 0x50
#endif
#ifndef VK_U
#define VK_U 0x55
#endif
#ifndef VK_W
#define VK_W 0x57
#endif

typedef unsigned char byte;
typedef LONGLONG longlong;
typedef ULONGLONG ulonglong;
typedef uint16_t uint16_t;

#endif
