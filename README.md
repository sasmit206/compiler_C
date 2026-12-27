# compiler_C

A small compiler design project in one C file. It reads a subset of C, builds
a symbol table and generates three-address code. The parser covers the
[Lab 8 grammar](https://github.com/AdityaSinha149/College/blob/main/Sem6/CD/Lab/Lab8/q1.c)
using recursive descent.

## Build and try it

```sh
gcc -std=c11 -Wall -Wextra compiler.c -o compiler
./compiler branching.txt
sh test.sh
```

[branching.txt](branching.txt) stores four marks in an array and counts how
many reach 40. The loop tests each mark, gives it a grade and advances to the
next element. Two marks pass.

```c
while (i < SIZE) {
    if (marks[i] >= 40) {
        grade = 'P';
        passed = passed + 1;
    } else {
        grade = 'F';
    }
    i = i + 1;
}
```

Read the generated code from `L1:` to see the loop. A false loop condition
jumps to `L2`. A failing mark jumps to `L3` for the else block. A passing mark
increments the counter and jumps to `L4`. Both paths increment `i` before
jumping back to `L1`.

The compiler prints intermediate code. It does not execute the program.

## Examples

| Command | What to check |
| --- | --- |
| `./compiler input.txt` | Multiplication happens before addition in `a + b * 2`. |
| `./compiler average.txt` | Parentheses group the additions. Compare with [output.txt](output.txt). |
| `./compiler lab8.txt` | The Lab 8 example with a declaration added for `y`. |
| `./compiler invalid.txt` | The compiler reports the line and column of undeclared `b`. |
| `./compiler --syntax-only invalid.txt` | The assignment has valid syntax. This mode skips name and array-use checks and prints no code. |

The [original Lab 8 input](https://github.com/AdityaSinha149/College/blob/main/Sem6/CD/Lab/Lab8/inp.txt)
initializes `x` in its declaration and uses `y` without declaring it.
Use `--syntax-only` to parse it unchanged. Normal compilation requires
every variable to be declared.

## Supported syntax

- Use `main()`, `int main()` or `void main()` with braces, or write a short
  sequence of declarations and statements without a wrapper.
- Declare `int` and `char` variables before the statements. Comma lists,
  scalar initializers and fixed one-dimensional arrays are supported.
  For example, `int i = 0, marks[4];` declares two names.
- Use assignments, indexed reads and writes, parentheses, numbers and
  simple character literals such as `'P'`. Names may contain letters,
  digits and underscores and cannot begin with a digit.
- Arithmetic operators are `+`, `-`, `*`, `/` and `%`. An expression may
  compare two arithmetic results using `<`, `<=`, `>`, `>=`, `==` or `!=`.
- Use `if`, `if-else` and `while` with braces. Blocks can nest.
- The scanner removes `//` and `/* ... */` comments, skips `#include` lines
  and replaces simple object-like `#define` names once.

## How it works

1. The scanner splits the source into tokens and records line and column numbers.
2. The parser records declarations in an array. Wrapped programs show the
   global entry for `main` and the local variables with their sizes.
3. The functions `factor`, `term`, `sum` and `expression` handle precedence.
   Each arithmetic or comparison operation produces a temporary such as `t1`.
4. The statement parser generates labels and jumps. The compiler prints
   the symbol table and instructions only after the entire input passes.

This teaching subset omits functions other than `main`, `return`, `for`,
logical operators, pointers and runtime bounds checks. It uses fixed arrays
for up to 1,000 tokens, 100 symbols, 100 macros and 2,000 instructions. Keep
tokens under 64 bytes and source lines under 511 bytes.
