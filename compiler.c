#include <ctype.h>
#include <limits.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_TOKENS 1000
#define WORD 64
#define MAX_CODE 2000

// The extra empty token marks the end of the file.
static char tokens[MAX_TOKENS + 1][WORD];
int rows[MAX_TOKENS + 1], columns[MAX_TOKENS + 1];
int count, pos, syntaxOnly;

void error(const char *message) {
    fprintf(stderr, "Line %d, column %d: %s near '%s'\n",
            rows[pos], columns[pos], message, pos < count ? tokens[pos] : "end of file");
    exit(1);
}

void scanError(int row, int col, const char *message) {
    fprintf(stderr, "Line %d, column %d: %s\n", row, col, message);
    exit(1);
}

int isLetter(unsigned char c) {
    return isalpha(c) || c == '_';
}

int isDigit(unsigned char c) {
    return isdigit(c);
}

// Keep the original positions by replacing comments with spaces.
int commentLine;
void removeComments(char line[], int row) {
    for (int i = 0; line[i]; i++) {
        if (!commentLine && line[i] == '/' && line[i + 1] == '/') {
            line[i] = '\0';
            break;
        }
        if (!commentLine && line[i] == '/' && line[i + 1] == '*') {
            commentLine = row;
            line[i] = line[i + 1] = ' ';
            i++;
        } else if (commentLine) {
            if (line[i] == '*' && line[i + 1] == '/') {
                line[i + 1] = ' ';
                commentLine = 0;
            }
            line[i] = ' ';
        }
    }
}

static char macroNames[100][WORD], macroValues[100][512];
int macros;

void directive(char *text, int row) {
    if (strncmp(text, "#include", 8) == 0) return;
    if (strncmp(text, "#define", 7) != 0 || !isspace((unsigned char)text[7]))
        scanError(row, 1, "Unknown directive");

    char *name = text + 7;
    while (isspace((unsigned char)*name)) name++;
    int n = 0;
    while (isLetter(name[n]) || isDigit(name[n])) n++;
    if (!isLetter(*name) || n >= WORD || !isspace((unsigned char)name[n]))
        scanError(row, 1, "Expected a simple macro name");
    if (macros == 100) scanError(row, 1, "Too many macros");
    name[n] = '\0';
    strcpy(macroNames[macros], name);
    strcpy(macroValues[macros], name + n + 1);
    macros++;
}

// A nonzero column means we are scanning a macro's replacement text.
void tokenize(char line[], int row, int column) {
    int i = 0;
    while (line[i]) {
        if (isspace((unsigned char)line[i])) {
            i++;
            continue;
        }

        int start = i;
        int col = column ? column : i + 1;
        if (isLetter(line[i])) {
            while (isLetter(line[i]) || isDigit(line[i])) i++;
        } else if (isDigit(line[i])) {
            while (isDigit(line[i])) i++;
            if (line[i] == '.') {
                i++;
                while (isDigit(line[i])) i++;
            }
            if (line[i] == 'e' || line[i] == 'E') {
                i++;
                if (line[i] == '+' || line[i] == '-') i++;
                if (!isDigit(line[i])) scanError(row, col, "Invalid exponent");
                while (isDigit(line[i])) i++;
            }
        } else if (line[i] == '\'' && line[i+1] && line[i+2] == '\'') {
            i += 3;
        } else if (strchr("=<>!", line[i]) && line[i+1] == '=') {
            i += 2;
        } else if (strchr("=<>+-*/%();,{}[]", line[i])) {
            i++;
        } else {
            scanError(row, col, "Invalid character");
        }

        int length = i - start;
        if (length >= WORD || count == MAX_TOKENS)
            scanError(row, col, "Token limit exceeded");

        char word[WORD];
        memcpy(word, line + start, length);
        word[length] = '\0';
        int m = 0;
        if (!column) {
            while (m < macros && strcmp(macroNames[m], word) != 0) m++;
            if (m < macros) {
                tokenize(macroValues[m], row, col);
                continue;
            }
        }
        strcpy(tokens[count], word);
        rows[count] = row;
        columns[count] = col;
        count++;
    }
}

void readSource(FILE *fp) {
    char line[512];
    int row = 0;
    while (fgets(line, sizeof line, fp)) {
        row++;
        if (strlen(line) == sizeof line - 1 && !strchr(line, '\n'))
            scanError(row, 1, "Line too long");
        removeComments(line, row);
        char *start = line;
        while (isspace((unsigned char)*start)) start++;
        if (*start == '#') directive(start, row);
        else tokenize(line, row, 0);
    }
    if (ferror(fp)) scanError(row, 1, "File read failed");
    if (commentLine) scanError(commentLine, 1, "Unclosed comment");
    rows[count] = row + 1;
    columns[count] = 1;
}

int at(const char *word) {
    return strcmp(tokens[pos], word) == 0;
}

int accept(const char *word) {
    if (!at(word)) return 0;
    pos++;
    return 1;
}

void match(const char *word) {
    if (!accept(word)) {
        char message[80];
        snprintf(message, sizeof message, "Expected %s", word);
        error(message);
    }
}

// Symbol table for the variables in main.
typedef struct {
    char *name, *type;
    int length;
} Symbol;

Symbol symbols[100];
int total;

int lookup(const char *name) {
    for (int i = 0; i < total; i++)
        if (strcmp(symbols[i].name, name) == 0) return i;
    return -1;
}

int identifier(void) {
    const char *keywords[] = {
        "auto", "break", "case", "char", "const", "continue", "default", "do",
        "double", "else", "enum", "extern", "float", "for", "goto", "if",
        "int", "long", "register", "return", "short", "signed", "sizeof",
        "static", "struct", "switch", "typedef", "union", "unsigned", "void", "volatile", "while"
    };
    if (!isLetter(tokens[pos][0])) return 0;
    for (size_t i = 0; i < sizeof keywords / sizeof keywords[0]; i++)
        if (at(keywords[i])) return 0;
    return 1;
}

// Save the output until the entire program has passed the parser.
static char code[MAX_CODE][256], temp[MAX_TOKENS][16];
int lines, tempCount, labelCount;

void emit(const char *format, ...) {
    if (lines == MAX_CODE) error("Too many instructions");
    va_list args;
    va_start(args, format);
    int n = vsnprintf(code[lines], sizeof code[lines], format, args);
    va_end(args);
    if (n < 0 || n >= (int)sizeof code[lines]) error("Instruction too long");
    lines++;
}

// Avoid collisions with source names, including later declarations.
int inSource(char *name) {
    for (int i = 0; i < count; i++)
        if (!strcmp(tokens[i], name)) return 1;
    return 0;
}

char *newTemp(void) {
    char *name;
    do {
        if (tempCount == MAX_TOKENS) error("Too many temporaries");
        name = temp[tempCount++];
        snprintf(name, 16, "t%d", tempCount);
    } while (inSource(name));
    return name;
}

char *generate(char *left, char *op, char *right) {
    char *result = newTemp();
    emit("%s = %s %s %s", result, left, op, right);
    return result;
}

char *expression(void);

void declaration(void) {
    char *type = tokens[pos++];
    do {
        if (!identifier()) error("Expected a variable name");
        if (!syntaxOnly && lookup(tokens[pos]) != -1) error("Variable already declared");
        if (total == 100) error("Symbol table full");
        char *name = tokens[pos++];
        int length = 0;
        if (accept("[")) {
            char *end;
            long size = strtol(tokens[pos], &end, 10);
            if (*end || size < 1 || size > INT_MAX / (int)sizeof(int))
                error("Expected positive integer array size");
            length = (int)size;
            pos++;
            match("]");
        }
        symbols[total++] = (Symbol){name, type, length};
        if (!length && accept("=")) emit("%s = %s", name, expression());
    } while (accept(","));
    match(";");
}

// Read an identifier and an optional array index.
char *variable(char **index) {
    if (!identifier()) error("Expected a variable");
    int entry = lookup(tokens[pos]);
    if (entry < 0 && !syntaxOnly) error("Expected a declared variable");
    char *name = tokens[pos++];
    *index = NULL;
    if (accept("[")) {
        if (!syntaxOnly && entry >= 0 && !symbols[entry].length) error("Cannot index a scalar");
        *index = expression();
        match("]");
    } else if (entry >= 0 && symbols[entry].length && !syntaxOnly) {
        error("Array index required");
    }
    return name;
}

char *factor(void) {
    if (accept("(")) {
        char *result = expression();
        match(")");
        return result;
    }
    if (isDigit(tokens[pos][0]) || tokens[pos][0] == '\'') return tokens[pos++];
    char *index;
    char *name = variable(&index);
    if (!index) return name;
    char *result = newTemp();
    emit("%s = %s[%s]", result, name, index);
    return result;
}

char *term(void) {
    char *left = factor();
    while (at("*") || at("/") || at("%")) {
        char *op = tokens[pos++];
        left = generate(left, op, factor());
    }
    return left;
}

char *sum(void) {
    char *left = term();
    while (at("+") || at("-")) {
        char *op = tokens[pos++];
        left = generate(left, op, term());
    }
    return left;
}

// Relational operators have lower precedence than arithmetic.
char *expression(void) {
    char *left = sum();
    if (at("==") || at("!=") || at("<") || at(">") || at("<=") || at(">=")) {
        char *op = tokens[pos++];
        left = generate(left, op, sum());
    }
    return left;
}

void assignment(void) {
    char *index;
    char *name = variable(&index);
    match("=");
    char *result = expression();
    match(";");
    if (index) emit("%s[%s] = %s", name, index, result);
    else emit("%s = %s", name, result);
}

void statements(void);

void block(void) {
    match("{");
    statements();
    match("}");
}

void condition(int falseLabel) {
    match("(");
    char *value = expression();
    match(")");
    emit("ifFalse %s goto L%d", value, falseLabel);
}

void statements(void) {
    while (pos < count && !at("}")) {
        if (accept("if")) {
            int otherwise = ++labelCount;
            condition(otherwise);
            block();
            if (accept("else")) {
                int end = ++labelCount;
                emit("goto L%d", end);
                emit("L%d:", otherwise);
                block();
                emit("L%d:", end);
            } else {
                emit("L%d:", otherwise);
            }
        } else if (accept("while")) {
            int start = ++labelCount;
            int end = ++labelCount;
            emit("L%d:", start);
            condition(end);
            block();
            emit("goto L%d", start);
            emit("L%d:", end);
        } else {
            assignment();
        }
    }
}

void program(void) {
    // Also accept the original examples without a main wrapper.
    char *returnType = NULL;
    if ((at("main") && !strcmp(tokens[pos+1], "(")) ||
        ((at("int") || at("void")) && !strcmp(tokens[pos+1], "main") &&
         !strcmp(tokens[pos+2], "("))) {
        returnType = at("main") ? "void" : tokens[pos++];
        match("main");
        match("(");
        match(")");
        match("{");
    }
    while (at("int") || at("char")) declaration();
    statements();
    if (returnType) match("}");
    if (pos < count) error("Unexpected token");

    if (syntaxOnly) {
        puts("Syntax valid");
        return;
    }
    if (returnType)
        printf("Global symbol table\nmain\t%s()\n\nLocal symbol table\n", returnType);
    else
        puts("Symbol table");
    for (int i = 0; i < total; i++) {
        Symbol s = symbols[i];
        printf("%s\t%s", s.name, s.type);
        if (s.length) printf("[%d]", s.length);
        if (returnType) {
            size_t bytes = !strcmp(s.type, "int") ? sizeof(int) : sizeof(char);
            printf("\t%zu bytes", bytes * (s.length ? s.length : 1));
        }
        putchar('\n');
    }
    puts("\nThree-address code");
    for (int i = 0; i < lines; i++) puts(code[i]);
}

int main(int argc, char *argv[]) {
    syntaxOnly = argc == 3 && !strcmp(argv[1], "--syntax-only");
    if (argc != 2 && !syntaxOnly) {
        fprintf(stderr, "Usage: ./compiler [--syntax-only] input.txt\n");
        return 1;
    }
    FILE *fp = fopen(argv[argc - 1], "r");
    if (!fp) {
        perror(argv[argc - 1]);
        return 1;
    }
    readSource(fp);
    fclose(fp);
    program();
    return 0;
}
