/* The EE jmp_buf in the game's debug types occupies 13 quadwords. */
typedef unsigned int __jmp_buf_elt __attribute__((mode(TI)));
typedef __jmp_buf_elt jmp_buf[13];
int setjmp(jmp_buf);
void longjmp(jmp_buf, int) __attribute__((noreturn));
