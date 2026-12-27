# compiler_C

A mini compiler design lab project in one C file. It reads integer declarations
and assignments, builds a symbol table and prints three-address code.

## Compile and run

```sh
gcc compiler.c -o compiler
./compiler input.txt
```

The last statement in [input.txt](input.txt) is `c = a + b * 2;`.
Multiplication comes first, so the compiler generates these steps.

```text
t1 = b * 2
t2 = a + t1
c = t2
```

The names `t1` and `t2` hold intermediate results. Each line contains at most
one arithmetic operation.

## Lab exercise

Run `./compiler average.txt` to compile a program for the average of three marks.
Compare the result with [output.txt](output.txt). The parentheses in
`average = (maths + physics + chemistry) / 3;` make both additions happen
before division. Remove them and see which operation moves up.

Run `./compiler invalid.txt` to see the error for an undeclared variable.
Try adding `int b;` directly below `int a;` and run it again.

## How it works

1. Read the file line by line and remove `//` comments.
2. Split each line into names, numbers and symbols.
3. Store declared names in a simple array and check for duplicates.
4. Check assignments using a recursive descent parser. The functions
   `expression()`, `term()` and `factor()` handle arithmetic precedence.
5. Generate a temporary variable for each operation and print the code.

## Scope

Declare one `int` variable per statement before any assignments. Use letters
only for names, whole numbers, parentheses and binary `+`, `-`, `*`, `/`.
End every statement with a semicolon.

The compiler stops at intermediate code. It does not execute the program or
check runtime values. The arrays allow 30 variables, 200 tokens and 31
characters per token. Keep each line under 255 characters.
