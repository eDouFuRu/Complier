#!/bin/bash

# 创建目录
mkdir -p testcase/optimize/inline
cd testcase/optimize/inline

# 00_simple_inline
cat > 00_simple_inline.sy << 'EOF'
int add() {
    return 42;
}

int main() {
    int x = add();
    putint(x);
    putch(10);
    return 0;
}
EOF

cat > 00_simple_inline.out << 'EOF'
42
0
EOF

# 01_inline_with_args
cat > 01_inline_with_args.sy << 'EOF'
int add(int a, int b) {
    return a + b;
}

int main() {
    int x = add(10, 20);
    putint(x);
    putch(10);
    int y = add(100, 200);
    putint(y);
    putch(10);
    return 0;
}
EOF

cat > 01_inline_with_args.out << 'EOF'
30
300
0
EOF

# 02_inline_with_return
cat > 02_inline_with_return.sy << 'EOF'
int square(int x) {
    return x * x;
}

int cube(int x) {
    return x * x * x;
}

int main() {
    int a = square(5);
    int b = cube(3);
    int c = square(4) + cube(2);
    putint(a);
    putch(10);
    putint(b);
    putch(10);
    putint(c);
    putch(10);
    return 0;
}
EOF

cat > 02_inline_with_return.out << 'EOF'
25
27
24
0
EOF

# 03_multiple_calls
cat > 03_multiple_calls.sy << 'EOF'
int inc(int x) {
    return x + 1;
}

int main() {
    int a = 0;
    a = inc(a);
    a = inc(a);
    a = inc(a);
    a = inc(a);
    a = inc(a);
    putint(a);
    putch(10);
    return 0;
}
EOF

cat > 03_multiple_calls.out << 'EOF'
5
0
EOF

# 04_inline_with_input
cat > 04_inline_with_input.sy << 'EOF'
int double_val(int x) {
    return x * 2;
}

int main() {
    int n = getint();
    int result = double_val(n);
    putint(result);
    putch(10);
    return 0;
}
EOF

cat > 04_inline_with_input.in << 'EOF'
25
EOF

cat > 04_inline_with_input.out << 'EOF'
50
0
EOF

# 05_nested_inline
cat > 05_nested_inline.sy << 'EOF'
int add(int a, int b) {
    return a + b;
}

int add3(int a, int b, int c) {
    return add(add(a, b), c);
}

int add4(int a, int b, int c, int d) {
    return add(add3(a, b, c), d);
}

int main() {
    int result = add4(1, 2, 3, 4);
    putint(result);
    putch(10);
    return 0;
}
EOF

cat > 05_nested_inline.out << 'EOF'
10
0
EOF

# 06_inline_loop
cat > 06_inline_loop.sy << 'EOF'
int compute(int x) {
    return x * 2 + 1;
}

int main() {
    int sum = 0;
    int i = 0;
    while (i < 5) {
        sum = sum + compute(i);
        i = i + 1;
    }
    putint(sum);
    putch(10);
    return 0;
}
EOF

cat > 06_inline_loop.out << 'EOF'
25
0
EOF

# 07_inline_array
cat > 07_inline_array.sy << 'EOF'
int arr[10];

int sumArray(int n) {
    int sum = 0;
    int i = 0;
    while (i < n) {
        sum = sum + arr[i];
        i = i + 1;
    }
    return sum;
}

int main() {
    int i = 0;
    while (i < 5) {
        arr[i] = i * 2;
        i = i + 1;
    }
    int result = sumArray(5);
    putint(result);
    putch(10);
    return 0;
}
EOF

cat > 07_inline_array.out << 'EOF'
20
0
EOF

echo "Created all test files in testcase/optimize/inline/"
ls -la