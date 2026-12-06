#include <stdio.h>

int parser(const char * path);

int main(void) {
    char path[256] ;
    printf("Enter the path to your's formula -> ");
    if (scanf("%255s", path) != 1) {
        return 1;
    }
    return parser(path);
}
