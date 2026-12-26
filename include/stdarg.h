#ifndef _STDARG_H
#define _STDARG_H

typedef struct argument_cursor {
    unsigned char integer_register;
    unsigned char floating_register;
    char *stack_arguments;
    char *saved_registers;
} va_list[1];

void *__va_arg(void *, int);

#define va_start(list, last) ((void)__builtin_next_arg(last), (void)__builtin_va_info(&(list)))
#define va_arg(list, type) (*(type *)__va_arg(list, __builtin_vargtype(type)))
#define va_end(list) ((void)0)
#define va_copy(dest, source) ((dest)[0] = (source)[0])

#endif
