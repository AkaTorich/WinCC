// guiddef.h with --sdk: MinGW's, then DEFINE_GUID always defines its GUID (selectany) -- the
// GUIDs of WinRT and many others are only in the headers, in no library. Those the program does
// not reach are left out of it (strip.c). INITGUID is left as it is: headers look at it.
#include "../../mingw/include/guiddef.h"

#undef DEFINE_GUID
#define DEFINE_GUID(name, l, w1, w2, b1, b2, b3, b4, b5, b6, b7, b8) \
    const GUID DECLSPEC_SELECTANY name = { l, w1, w2, { b1, b2, b3, b4, b5, b6, b7, b8 } }
