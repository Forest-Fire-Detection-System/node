#ifndef TEST_FRAMEWORK_H
#define TEST_FRAMEWORK_H

#include <stdio.h>
#include "colours.h"

extern int g_tests_passed;
extern int g_tests_failed;

#define TEST_BEGIN(name)  printf("\n" ANSI_CYAN "[ RUN ]" ANSI_RESET " %s\n", name)

#define TEST_ASSERT(cond, fmt, ...) do {                                    \
    if (!(cond)) {                                                          \
        printf("  " ANSI_RED "[FAIL]" ANSI_RESET                            \
               " " fmt ANSI_DIM " (line %d)" ANSI_RESET "\n",               \
               ##__VA_ARGS__, __LINE__);                                    \
        g_tests_failed++;                                                   \
        return;                                                             \
    }                                                                       \
} while (0)

#define TEST_PASS(name)   do {                                              \
    printf(ANSI_GREEN "[ OK  ]" ANSI_RESET " %s\n", name);                  \
    g_tests_passed++;                                                       \
} while (0)

#define TEST_SUMMARY() do {                                                 \
    if (g_tests_failed == 0) {                                              \
        printf(ANSI_BOLD ANSI_GREEN                                         \
               "========== %d passed, %d failed ==========" ANSI_RESET "\n",\
               g_tests_passed, g_tests_failed);                             \
    } else {                                                                \
        printf(ANSI_BOLD ANSI_RED                                           \
               "========== %d passed, %d failed ==========" ANSI_RESET "\n",\
               g_tests_passed, g_tests_failed);                             \
    }                                                                       \
} while (0)

#endif
