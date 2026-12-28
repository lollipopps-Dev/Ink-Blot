#ifndef INKBLOT_TEST_H
#define INKBLOT_TEST_H

#include <stdio.h>

extern int test_checks, test_failures;

#define CHECK(cond)                                                     \
    do {                                                                \
        test_checks++;                                                  \
        if (!(cond)) {                                                  \
            test_failures++;                                            \
            printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond);      \
        }                                                               \
    } while (0)

void test_canvas(void);

#endif
