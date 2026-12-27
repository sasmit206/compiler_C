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

int pos = 0;
char symbols[30][32];
int total = 0;

int lookup(char name[]) {
    for (int i = 0; i < total; i++) {
        if (strcmp(symbols[i], name) == 0)
            return i;
    }
    return -1;
}

void match(char expected[]) {
    if (strcmp(tokens[pos], expected) != 0) {
        printf("Expected %s at token %d\n", expected, pos + 1);
        exit(1);
    }
    pos++;
}

void declaration(void) {
    match("int");
    char *name = tokens[pos];
    if (!isalpha((unsigned char)name[0]) || strcmp(name, "int") == 0)
        error("Expected a variable name");
    if (lookup(name) != -1)
        error("Variable already declared");
    if (total == 30)
        error("Symbol table full");

    strcpy(symbols[total], name);
    total++;
    pos++;
    match(";");
}

void variable(void) {
    if (lookup(tokens[pos]) == -1)
        error("Expected a declared variable");
    pos++;
}

void expression(void);

// factor -> number | variable | ( expression )
void factor(void) {
    if (tokens[pos][0] == '(') {
        match("(");
        expression();
        match(")");
    } else if (isdigit((unsigned char)tokens[pos][0])) {
        pos++;
    } else {
        variable();
    }
}

// term -> factor { (* or /) factor }
void term(void) {
    factor();
    while (tokens[pos][0] == '*' || tokens[pos][0] == '/') {
        pos++;
        factor();
    }
}

// expression -> term { (+ or -) term }
void expression(void) {
    term();
    while (tokens[pos][0] == '+' || tokens[pos][0] == '-') {
        pos++;
        term();
    }
}

void assignment(void) {
    variable();
    match("=");
    expression();
    match(";");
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
    while (strcmp(tokens[pos], "int") == 0)
        declaration();
    while (pos < count)
        assignment();

    printf("Symbol table\n");
    for (int i = 0; i < total; i++)
        printf("%s\tint\n", symbols[i]);
    return 0;
}
