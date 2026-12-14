// ctex.h compiles as C++ and works with the default stdio io
#define CTEX_IMPLEMENTATION
#define CTEX_FFC_IMPLEMENTATION
#include "ctex.h"

int main()
{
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
