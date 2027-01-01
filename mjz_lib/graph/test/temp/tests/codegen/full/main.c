// the mcc C backend draft ( the codegen component ) 
#include <stdio.h>
// the type decls ( the builtin universe 's types ) : 
typedef signed char i8; typedef short i16; typedef int i32; typedef long long i64;
typedef unsigned u32; typedef unsigned long long u64; typedef float f32; typedef double f64;
typedef const char* str;
// the io builtin helper : 
static int __mcc_input(void) { int x = 0; if (scanf("%d", &x) != 1) { x = 0; } return x; }

i32 foo(i32 x, int y);
void bar();
int a = 1;i32 foo(i32 x, int y) { return (x + y); }
void bar() { (void)(foo(a, a)); }
i32 rec(i32 n) { return ((n <= 1)) ? (1) : ((n * rec((n - 1)))); }
int main(int argc, char** argv) { (void)argc; (void)argv; printf("%d\n", (int)(foo(1, 2)));printf("%d\n", (int)(rec(3)));printf("%s\n", "done"); return 0; }
