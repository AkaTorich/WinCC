// The import libraries of MinGW-w64 (lib*.a): which DLL has a name (implib.c).
#pragma once

void implib_load(const char *dir);                  // all lib*.a of the folder, once
const char *implib_dll_of(const char *name, int len);   // "d3d11.dll", or 0
const unsigned char *implib_guid_of(const char *name, int len);     // IID_IUnknown: its 16 bytes, or 0
