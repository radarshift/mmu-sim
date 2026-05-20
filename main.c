#include <stdio.h>
#include <stdlib.h>
#include "mmu.h"


int main(void) {
    ssize_t returnlen;
    size_t len = 0;

    // argument
    char *arg = NULL;

    while (1) {
        // print the prompt/input indicator
        printf("mmu > ");
        // read the input from the user
        returnlen = getline(&arg, &len, stdin);
        if (returnlen == -1) break;

        // handle the input
        handle_input(arg);
    }

    free(arg);
    return 0;
}