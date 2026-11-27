#ifndef PADA_TEST_H
#define PADA_TEST_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "pada.h"

#define CHECK(condition)                                                          \
    do {                                                                          \
        if (!(condition)) {                                                       \
            fprintf(stderr, "%s:%d: check failed: %s\n", __FILE__, __LINE__, #condition); \
            exit(1);                                                              \
        }                                                                         \
    } while (0)

static inline void temporary_path(char *buffer, size_t size, const char *name)
{
    snprintf(buffer, size, "pada-test-%s-%ld", name, (long)getpid());
    unlink(buffer);
}

#endif
