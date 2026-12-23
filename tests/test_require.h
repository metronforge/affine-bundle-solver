#ifndef ABS_TEST_REQUIRE_H
#define ABS_TEST_REQUIRE_H

#include <stdio.h>
#include <stdlib.h>

/* Test expressions, including API calls, must execute in Release builds. */
#define REQUIRE(expr) do {                                              \
    if (!(expr)) {                                                      \
        fprintf(stderr, "%s:%d: check failed: %s\n",                    \
                __FILE__, __LINE__, #expr);                             \
        exit(EXIT_FAILURE);                                             \
    }                                                                   \
} while (0)

#endif
