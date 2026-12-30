// SPDX-License-Identifier: AGPL-3.0-or-later
/** The few parts of the Unity test framework that the tests use, so they only need a C++ compiler. */

#pragma once

#include <math.h>
#include <stdio.h>
#include <string.h>

static int unityFailures = 0;
static int unityTests = 0;
void setUp();
void tearDown();

#define UNITY_BEGIN() (unityFailures = unityTests = 0)
#define UNITY_END() (printf("%d tests, %d failed\n", unityTests, unityFailures), unityFailures)
#define RUN_TEST(test)                                                       \
  do {                                                                       \
    const int before = unityFailures;                                        \
    unityTests++;                                                            \
    setUp();                                                                 \
    test();                                                                  \
    tearDown();                                                              \
    printf("%s %s\n", unityFailures == before ? "ok    " : "FAILED", #test); \
  } while (0)
#define UNITY_CHECK(condition, text)              \
  do {                                            \
    if (!(condition)) {                           \
      printf("line %d: %s\n", __LINE__, (text));  \
      unityFailures++;                            \
      return;                                     \
    }                                             \
  } while (0)

#define TEST_ASSERT_TRUE(value) UNITY_CHECK((value), #value)
#define TEST_ASSERT_FALSE(value) UNITY_CHECK(!(value), "not " #value)
#define TEST_ASSERT_NULL(value) UNITY_CHECK((value) == nullptr, #value " is not null")
#define TEST_ASSERT_EQUAL_INT(want, got) UNITY_CHECK((long long)(want) == (long long)(got), #want " == " #got)
#define TEST_ASSERT_LESS_THAN(limit, got) UNITY_CHECK((got) < (limit), #got " < " #limit)
#define TEST_ASSERT_EQUAL_STRING(want, got) UNITY_CHECK(strcmp((want), (got)) == 0, #want " == " #got)
