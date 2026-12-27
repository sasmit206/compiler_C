#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

int main(int argc, char *argv[]) {
    char line[256];

    if (argc != 2) {
        printf("Usage: ./compiler input.txt\n");
        return 1;
    }

    FILE *fp = fopen(argv[1], "r");
    if (fp == NULL) {
        perror(argv[1]);
        return 1;
    }

    while (fgets(line, sizeof(line), fp)) {
        if (strlen(line) == sizeof(line) - 1 && !strchr(line, '\n')) {
            printf("Line too long\n");
            return 1;
        }
        char *comment = strstr(line, "//");
        if (comment != NULL)
            *comment = '\0';

        printf("%s", line);
        if (comment != NULL)
            printf("\n");
    }

    fclose(fp);
    return 0;
}
