#include <stdio.h>
#include "bzlib.h"

int main(void)
{
    const char * version = BZ2_bzlibVersion();
    printf("version: %s\n", version);
    return 0;
}
