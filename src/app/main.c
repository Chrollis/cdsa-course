#include <stdio.h>

int main(void) {
    char c;
    printf("\033[?1049h\033[2J\033[H");
    while ((c = (char)getchar()) != EOF) {
        if (c == ':') {
            printf("\033[?1049l");
            return 0;
        }
    }
    return 0;
}