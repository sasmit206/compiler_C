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

// Each operator creates one temporary. Each assignment adds one line.
// Each output line needs at least two input tokens (200 tokens maximum).
char temp[100][10];
char code[100][128];
int tempCount = 0;
int lines = 0;

char *generate(char *left, char op, char *right) {
    char *name = temp[tempCount];
    tempCount++;
    snprintf(name, 10, "t%d", tempCount);
    snprintf(code[lines], 128, "%s = %s %c %s", name, left, op, right);
    lines++;
    return name;
}

char *variable(void) {
    if (lookup(tokens[pos]) == -1)
        error("Expected a declared variable");
    return tokens[pos++];
}

char *expression(void);

// factor -> number | variable | ( expression )
char *factor(void) {
    if (tokens[pos][0] == '(') {
        match("(");
        char *result = expression();
        match(")");
        return result;
    }
    if (isdigit((unsigned char)tokens[pos][0]))
        return tokens[pos++];
    return variable();
}

// term -> factor { (* or /) factor }
char *term(void) {
    char *left = factor();
    while (tokens[pos][0] == '*' || tokens[pos][0] == '/') {
        char op = tokens[pos++][0];
        char *right = factor();
        left = generate(left, op, right);
    }
    return left;
}

// expression -> term { (+ or -) term }
char *expression(void) {
    char *left = term();
    while (tokens[pos][0] == '+' || tokens[pos][0] == '-') {
        char op = tokens[pos++][0];
        char *right = term();
        left = generate(left, op, right);
    }
    return left;
}

void assignment(void) {
    char *name = variable();
    match("=");
    char *result = expression();
    match(";");
    snprintf(code[lines], 128, "%s = %s", name, result);
    lines++;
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
    printf("\nThree-address code\n");
    for (int i = 0; i < lines; i++)
        printf("%s\n", code[i]);

    return 0;
}
