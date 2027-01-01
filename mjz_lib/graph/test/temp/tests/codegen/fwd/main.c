// the mcc C backend draft ( the codegen component ) 
#include <stdio.h>
// the type decls ( the builtin universe 's types ) : 
typedef signed char i8; typedef short i16; typedef int i32; typedef long long i64;
typedef unsigned u32; typedef unsigned long long u64; typedef float f32; typedef double f64;
typedef const char* str;
// the io builtin helper : 
static int __mcc_input(void) { int x = 0; if (scanf("%d", &x) != 1) { x = 0; } return x; }

void print();
int main(int argc, char** argv) { (void)argc; (void)argv; printf("%s\n", "hello"); return 0; }
