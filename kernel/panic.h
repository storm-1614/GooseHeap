#ifndef PANIC_H
#define PANIC_H

__attribute__((noreturn)) void os_panic(const char *msg);

#define OS_ASSERT(cond, msg)                                                                                           \
    do                                                                                                                 \
    {                                                                                                                  \
        if (!(cond))                                                                                                   \
            os_panic(msg);                                                                                             \
    } while (0)

#endif // !PANIC_H
