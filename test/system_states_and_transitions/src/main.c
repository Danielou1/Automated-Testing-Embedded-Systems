#include "default.h"

int main(int argc, char **argv) {
    printf("testing\n");
    for (int i = 0; i < 42; i++) {
        printf("finally: %d\n", i);
    }
    printf("done\n");
    return 0;
}