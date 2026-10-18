#include <stdio.h>
#include <stdbool.h>
#include <unistd.h>

#define TEMP_BUFFER_SIZE 1024*8

#define TEMP_IMPLEMENTATION
#include "./temp.h"

void loop(void)
{
    int x = 0;
    while (true) {
        char *s = temp_print("x = %d", x++);

        for (int i = 0; i < 10; i++) {
            temp_alloc(64);
        }

        printf("%s\n", s);

        sleep(1);
    }
}

void failed_alloc(void)
{
    char *ptr = temp_alloc(TEMP_BUFFER_SIZE);
    printf("ptr = %p\n", ptr);
    if (ptr) {
        ptr[0] = 'x';
        ptr[TEMP_BUFFER_SIZE] = '\0';
        printf("ptr_value = \"%s\"\n", ptr);

        // this alloc triggers a reset
        temp_alloc(1);
    }
}

int main(void)
{
    //loop();

    failed_alloc();

    return 0;
}
