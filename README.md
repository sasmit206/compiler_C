# compiler_C

A small compiler design lab exercise in C. The scanner reads the source
file, removes single-line comments and splits the code into tokens.

```sh
gcc compiler.c -o compiler
./compiler input.txt
```

Declarations such as `int a;` are entered into a symbol table.
Assignments can use a number or a declared variable.
Arithmetic expressions support `+`, `-`, `*`, `/` and parentheses.
Generate intermediate code for each assignment.
