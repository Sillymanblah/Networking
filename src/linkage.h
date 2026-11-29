#pragma once
#ifndef CORE_H
#define CORE_H

#ifdef _WIN32
#define EXPORT_LINKAGE __declspec(dllexport)
#define IMPORT_LINKAGE __declspec(dllimport)
#define STATIC_LINKAGE
#else
#define EXPORT_LINKAGE extern
#define IMPORT_LINKAGE extern
#define STATIC_LINKAGE extern
#endif

#define CALLING_CONVENTION cdecl

#endif // CORE_H