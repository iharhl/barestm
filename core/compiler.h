#ifndef COMPILER_H
#define COMPILER_H

/**
 * @file
 * @brief GCC attribute shorthands and assembler string helpers.
 */

/** @name Attribute shorthands
 * @{
 */
#define ATTR_NORETURN         __attribute__((__noreturn__))
#define ATTR_INLINE           inline __attribute__((__always_inline__))
#define ATTR_NOINLINE         __attribute__((__noinline__))
#define ATTR_NAKED            __attribute__((__naked__))
#define ATTR_WEAK             __attribute__((__weak__))
#define ATTR_ALIAS(target)    __attribute__((__alias__(#target)))
#define ATTR_USED             __attribute__((__used__))
#define ATTR_UNUSED           __attribute__((__unused__))
#define ATTR_ALIGNED(n)       __attribute__((__aligned__(n)))
#define ATTR_SECTION(name)    __attribute__((__section__(name)))
#define ATTR_MAY_ALIAS        __attribute__((__may_alias__))
#define ATTR_NONSTRING        __attribute__((__nonstring__))
/** @} */

/**
 * @brief Expands a macro before converting it to an assembler string
 * literal.
 */
#define ASM_STRINGIFY_(value) #value
#define ASM_STRINGIFY(value)  ASM_STRINGIFY_(value)

#endif /* COMPILER_H */
