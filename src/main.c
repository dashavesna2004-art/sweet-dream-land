#include <stdio.h>
#include <limits.h>
#include <stdint.h>

int main(void)
{
    printf("Sweet Dream Land\n");
    printf("Platform initialization successful\n");
    printf("Pointer width: %zu bits\n", sizeof(void *) * CHAR_BIT);
    printf("Integer width: %zu bits\n", sizeof(int32_t) * CHAR_BIT);

    return 0;
}
