// ctex.h compiles as C++ and works with the default stdio io
#define CTEX_IMPLEMENTATION
#define CTEX_FFC_IMPLEMENTATION
#include "ctex.h"

// CTexHashKey is constexpr in C++11, keys can be switch labels
static int Dispatch(const CTexReader* r)
{
    switch (r->keyHash)
    {
        case CTexHashKey("gravity"): return 1;
        case CTexHashKey("sleep"):   return 2;
        default:                     return 0;
    }
}
static_assert(CTexHashKey("a") == 0xE40C292Cu, "FNV-1a reference value");

int main()
{
    CTexReader keys;
    CTexReaderFromText(&keys, "sleep 1\ngravity 0\nother 2\n");
    int order = 0;
    while (CTexNextLine(&keys)) order = order * 10 + Dispatch(&keys);
    if (order != 210) return 5;

    CTexWriter w;
    if (!CTexWriterBegin(&w, "ctex_cpp.txt", "cpp", 1)) return 1;
    CTexPushKey(&w, "v");
    CTexPushF32(&w, 0.1f);
    CTexPushStr(&w, "hi");
    if (!CTexWriterEnd(&w)) return 2;

    CTexReader r;
    if (!CTexReaderOpen(&r, "ctex_cpp.txt", "cpp", 1)) return 3;
    char s[8];
    bool ok = CTexReadLine(&r, "v") && CTexReadF32(&r) == 0.1f && CTexReadStr(&r, s, sizeof(s)) == 2;
    CTexReaderClose(&r);
    remove("ctex_cpp.txt");
    return ok ? 0 : 4;
}
