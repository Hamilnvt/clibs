#include <stdio.h>
#include <stdbool.h>
#include <unistd.h>

#define TEMP_BUFFER_SIZE 1024*8

#define TEMP_IMPLEMENTATION
#include "./temp.h"

int main(void)
{
    int x = 0;
    while (true) {
        char *s = temp_print("Daje Roma, x = %d", x++);

        for (int i = 0; i < 10; i++) {
            temp_alloc(64);
        }

        printf("%s\n", s);

        sleep(1);
    }

    return 0;
}
