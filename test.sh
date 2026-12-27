#!/bin/sh
# Run from the project directory with sh test.sh.
set -eu
dir=$(mktemp -d)
trap 'rm -rf "$dir"' EXIT
cc -std=c11 -Wall -Wextra -pedantic compiler.c -o "$dir/compiler"

compile() {
    "$dir/compiler" "$@" > "$dir/out"
}

check() {
    printf '%s\n' "$1" > "$dir/input"
    compile "$dir/input"
    grep -Fqx "$2" "$dir/out"
}

reject() {
    printf '%s\n' "$1" > "$dir/input"
    if compile "$dir/input" 2> "$dir/error"; then
        echo "Unexpectedly accepted $1" >&2
        exit 1
    fi
    test ! -s "$dir/out"
    grep -Fq "$2" "$dir/error"
}

compile average.txt
diff -u output.txt "$dir/out"
compile lab8.txt
grep -Fxq 'ifFalse t3 goto L1' "$dir/out"
grep -Fxq 'goto L3' "$dir/out"

# Check the complete control flow, including jumps over else and back to while.
compile branching.txt
sed '1,/^Three-address code$/d' "$dir/out" > "$dir/actual"
cat > "$dir/expected" <<'END'
marks[0] = 32
marks[1] = 60
marks[2] = 40
marks[3] = 28
i = 0
passed = 0
L1:
t1 = i < 4
ifFalse t1 goto L2
t2 = marks[i]
t3 = t2 >= 40
ifFalse t3 goto L3
grade = 'P'
t4 = passed + 1
passed = t4
goto L4
L3:
grade = 'F'
L4:
t5 = i + 1
i = t5
goto L1
L2:
END
diff -u "$dir/expected" "$dir/actual"

for op in '==' '!=' '<' '>' '<=' '>='; do
    check "void main(){int x; x=3+5%2 $op 4;}" "t3 = t2 $op 4"
done

check 'int a, b; if(a){b=2;} b=1;' 'ifFalse a goto L1'
check 'main(){int i; while(i){while(i){i=i-1;}}}' 'goto L3'
check 'int v[3], i; v[i+1] = v[i];' 'v[t1] = t2'
check 'int x = 1+2, t1; t1 = x;' 't2 = 1 + 2'
check '#include <stdio.h>
#define POINTS (4 + 2)
int _x2; /* comment
on two lines */ _x2 = POINTS * 3; // end' 't2 = t1 * 3'
check 'int x; x = 2.5e+2;' 'x = 2.5e+2'

compile --syntax-only invalid.txt
grep -Fxq 'Syntax valid' "$dir/out"
reject 'int a; b=3;' 'declared variable'
reject 'int a, a;' 'already declared'
reject 'int a[0];' 'array size'
reject 'int a; a[1]=0;' 'index a scalar'
reject 'int a[3]; a=1;' 'index required'
reject 'int if;' 'variable name'
reject 'int a; if(a){a=1;else{}' 'Expected a variable'
reject 'int a; while(a){' 'Expected }'
reject 'int x; if(x) x=1;' 'Expected {'
reject 'main(){} main(){}' 'Unexpected token'
reject '/* unfinished' 'Unclosed comment'
reject 'int x;
x = 1 + ;' 'Line 2, column 9'
echo 'All tests passed.'
