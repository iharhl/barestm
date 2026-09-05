#ifndef COMPILER_H
#define COMPILER_H

/*
 * Empty under HOST_TESTS so host Unity can continue after the halt
 * stub returns.
 */
#if defined(HOST_TESTS)
#define NORETURN
#else
#define NORETURN __attribute__((__noreturn__))
#endif

/* Expands a macro before converting it to an assembler string literal. */
#define ASM_STRINGIFY_(value) #value
#define ASM_STRINGIFY(value)  ASM_STRINGIFY_(value)

#endif /* COMPILER_H */
