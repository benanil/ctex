// CTEX_STATIC with logging compiled out: no unused function or parameter warnings
#define CTEX_STATIC
#define CTEX_IMPLEMENTATION
#define CTEX_FFC_IMPLEMENTATION
#define CTEX_WARN(...) ((void)0)
#include "ctex.h"

int main(void)
{
    CTexReader r;
    CTexReaderFromText(&r, "a 1\n");
    return !(CTexReadLine(&r, "a") && CTexReadInt(&r) == 1);
}
