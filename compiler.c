#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

char tokens[201][32];
int count = 0;

void error(const char *message) {
    printf("Error: %s\n", message);
    exit(1);
}

void tokenize(char line[]) {
    int i = 0;

    while (line[i] != '\0') {
        if (isspace((unsigned char)line[i])) {
            i++;
            continue;
        }

        int start = i;
        if (isalpha((unsigned char)line[i])) {
            while (isalpha((unsigned char)line[i]))
                i++;
        } else if (isdigit((unsigned char)line[i])) {
            while (isdigit((unsigned char)line[i]))
                i++;
        } else if (strchr("=+-*/();", line[i])) {
            i++;
        } else {
            error("Invalid character");
        }

        int length = i - start;
        if (length > 31 || count == 200)
            error("Token limit exceeded");

        strncpy(tokens[count], line + start, length);
        tokens[count][length] = '\0';
        count++;
    }
}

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

        tokenize(line);
    }

    fclose(fp);
    for (int i = 0; i < count; i++)
        printf("%s ", tokens[i]);
    printf("\n");
    return 0;
}
