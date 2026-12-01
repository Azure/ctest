// Copyright (c) Microsoft. All rights reserved.
// Licensed under the MIT license. See LICENSE file in the project root for full license information.

#ifndef CTEST_H
#define CTEST_H

#ifdef __cplusplus
#include <cstddef>
#include <cstring>
#include <cstdio>
#include <csetjmp>
#include <setjmp.h> /* Some compilers do not want to play by the standard, specifically ARM CC */
#include <stdio.h> /* Some compilers do not want to play by the standard, specifically ARM CC */
#define C_LINKAGE "C"
#define C_LINKAGE_PREFIX extern "C"
#else
#include <stdbool.h>
#include <stddef.h>
#include <string.h>
#include <stdio.h>
#include <setjmp.h>
#include <wchar.h>
#define C_LINKAGE
#define C_LINKAGE_PREFIX
#endif

// The pragma on the next line tells iwyu (https://github.com/include-what-you-use/include-what-you-use) to count symbols from macro_utils.h
// as exported, so that when using the testrunnerswitcher APIs we do not get false positives
#include "macro_utils/macro_utils.h" // IWYU pragma: export
#include "c_logging/logger.h"

#if defined _MSC_VER
#include "ctest_windows.h"
#define CTEST_USE_STDINT
#if _MSC_VER < 1900
/*https://docs.microsoft.com/en-us/cpp/c-runtime-library/reference/snprintf-snprintf-snprintf-l-snwprintf-snwprintf-l?view=vs-2019 says snprintf is C99 compliant since VS 2015*/
/*https://docs.microsoft.com/en-us/cpp/preprocessor/predefined-macros?view=vs-2019 says VS 2015 is 1900*/
/*so for all the "old" VSes use _snprintf*/
#define snprintf _snprintf
#endif
#elif defined __cplusplus
#define CTEST_USE_STDINT
#elif defined __STDC_VERSION__
#if (__STDC_VERSION__ >= 199901L)
#define CTEST_USE_STDINT
#else
C_LINKAGE_PREFIX int snprintf(char * s, size_t n, const char * format, ...);
#endif
#endif

#if defined _MSC_VER && _MSC_VER <= 1700
#pragma warning(disable: 4054 4127 4510 4512 4610) /* MSC 1500 (VS2008) incorrectly fires this */
#endif

#if defined CTEST_USE_STDINT
#include <stdint.h>
#endif

#ifdef __cplusplus
extern "C" {
#endif

#ifdef USE_COLORING
#define CTEST_ANSI_COLOR_RED     "\x1b[31m"
#define CTEST_ANSI_COLOR_GREEN   "\x1b[32m"
#define CTEST_ANSI_COLOR_YELLOW  "\x1b[33m"
#define CTEST_ANSI_COLOR_RESET   "\x1b[0m"
#else
#define CTEST_ANSI_COLOR_RED     ""
#define CTEST_ANSI_COLOR_GREEN   ""
#define CTEST_ANSI_COLOR_YELLOW  ""
#define CTEST_ANSI_COLOR_RESET   ""
#endif

typedef void(*TEST_FUNC)(void);

#define CTEST_FUNCTION_TYPE_VALUES \
    CTEST_BEGIN_SUITE, \
    CTEST_END_SUITE, \
    CTEST_TEST_FUNCTION, \
    CTEST_TEST_SUITE_INITIALIZE, \
    CTEST_TEST_SUITE_CLEANUP, \
    CTEST_TEST_FUNCTION_INITIALIZE, \
    CTEST_TEST_FUNCTION_CLEANUP

MU_DEFINE_ENUM(CTEST_FUNCTION_TYPE, CTEST_FUNCTION_TYPE_VALUES)

#define TEST_RESULT_VALUES \
    TEST_SUCCESS, \
    TEST_FAILED, \
    TEST_NOT_EXECUTED, \
    TEST_SKIPPED_FILTER

MU_DEFINE_ENUM(TEST_RESULT, TEST_RESULT_VALUES)

typedef struct TEST_FUNCTION_DATA_TAG
{
    const TEST_FUNC TestFunction;
    const char* TestFunctionName;
    const void* const NextTestFunctionData;
    TEST_RESULT* const TestResult;
    const CTEST_FUNCTION_TYPE FunctionType;
} TEST_FUNCTION_DATA;

#define EXPAND_1(A) A

extern const TEST_FUNCTION_DATA* g_CurrentTestFunction;
extern jmp_buf g_ExceptionJump;

#ifndef CTEST_CUSTOM_TEST_SUITE_INITIALIZE_CODE
#define CTEST_CUSTOM_TEST_SUITE_INITIALIZE_CODE(funcName)
#endif

#ifndef CTEST_CUSTOM_TEST_SUITE_CLEANUP_CODE
#define CTEST_CUSTOM_TEST_SUITE_CLEANUP_CODE(funcName)
#endif

#ifndef CTEST_CUSTOM_TEST_FUNCTION_INITIALIZE_CODE
#define CTEST_CUSTOM_TEST_FUNCTION_INITIALIZE_CODE(funcName)
#endif

#ifndef CTEST_CUSTOM_TEST_FUNCTION_CLEANUP_CODE
#define CTEST_CUSTOM_TEST_FUNCTION_CLEANUP_CODE(funcName)
#endif

#ifndef CTEST_CUSTOM_TEST_FUNCTION_CODE
#define CTEST_CUSTOM_TEST_FUNCTION_CODE(funcName)
#endif

#define CTEST_BEGIN_TEST_SUITE(testSuiteName) \
    C_LINKAGE_PREFIX const int TestListHead_Begin_##testSuiteName = 0; \
    static const TEST_FUNCTION_DATA MU_C2(TestFunctionData, __COUNTER__) = { NULL, NULL, NULL, NULL, CTEST_BEGIN_SUITE }; \

#define CTEST_FUNCTION(funcName) \
    static void funcName(void); \
    static TEST_RESULT funcName##_TestResult; \
    static const TEST_FUNCTION_DATA MU_C2(TestFunctionData, MU_INC(__COUNTER__)) = \
{ funcName, #funcName, &MU_C2(TestFunctionData, MU_DEC(MU_DEC(__COUNTER__))), &funcName##_TestResult, CTEST_TEST_FUNCTION }; \
    CTEST_CUSTOM_TEST_FUNCTION_CODE(funcName) \
    static void funcName(void)

/*
 * CTEST_PARAMETERIZED_TEST_FUNCTION - A macro for defining parameterized test functions
 *
 * Usage:
 *   CTEST_PARAMETERIZED_TEST_FUNCTION(base_name,
 *       ARGS(type1, param1, type2, param2),
 *       CASE((value1, value2), suffix1),
 *       CASE((value3, value4), suffix2))
 *   {
 *       // test code using param1, param2
 *   }
 *
 * This expands to:
 *   - A static function declaration
 *   - Multiple CTEST_FUNCTION wrappers that call the static function with the specified arguments
 *   - The static function definition with the test body
 *
 * Example:
 *   CTEST_PARAMETERIZED_TEST_FUNCTION(test_addition,
 *       ARGS(int, a, int, b, int, expected),
 *       CASE((1, 2, 3), when_adding_1_and_2),
 *       CASE((0, 0, 0), when_adding_zeros))
 *   {
 *       CTEST_ASSERT_ARE_EQUAL(int, expected, a + b);
 *   }
 */

/* Strip parentheses: CTEST_PARAMETERIZED_TEST_STRIP_PARENS (a, b) => a, b */
#define CTEST_PARAMETERIZED_TEST_STRIP_PARENS(...) __VA_ARGS__

/* Token-paste trick: ARGS(type1, name1, ...) => type1, name1, ... without defining ARGS as a macro */
#define CTEST_PARAMETERIZED_TEST_EXPAND_ARGS_ARGS(...) __VA_ARGS__

/* Emit ", type name" for each pair after the first */
#define CTEST_PARAMETERIZED_TEST_ARGS_COMMA(type, name) , type name

/* Convert a flat type, name, ... list into parameter declarations: type1 name1, type2 name2, ... */
#define CTEST_PARAMETERIZED_TEST_ARGS_DECL_IMPL(t1, n1, ...) t1 n1 __VA_OPT__(MU_FOR_EACH_2(CTEST_PARAMETERIZED_TEST_ARGS_COMMA, __VA_ARGS__))

/* Expand ARGS(...) via token paste then forward to IMPL */
#define CTEST_PARAMETERIZED_TEST_ARGS_DECL_EXPAND(...) CTEST_PARAMETERIZED_TEST_ARGS_DECL_IMPL(__VA_ARGS__)
#define CTEST_PARAMETERIZED_TEST_ARGS_DECL(args) CTEST_PARAMETERIZED_TEST_ARGS_DECL_EXPAND(MU_C2B(CTEST_PARAMETERIZED_TEST_EXPAND_ARGS_, args))

/* Indirection to force full expansion of funcName before CTEST_FUNCTION applies ## */
#define CTEST_PARAMETERIZED_TEST_CALL_CTEST_FUNCTION(funcName) CTEST_FUNCTION(funcName)

/* Generate a single CTEST_FUNCTION wrapper for one CASE */
#define CTEST_PARAMETERIZED_TEST_WRAPPER_IMPL(base_name, values, suffix) \
    CTEST_PARAMETERIZED_TEST_CALL_CTEST_FUNCTION(MU_C3(base_name, _, suffix)) \
    { \
        MU_C2(base_name, _impl)(CTEST_PARAMETERIZED_TEST_STRIP_PARENS values); \
    }

/* Force argument re-parsing after CASE expansion */
#define CTEST_PARAMETERIZED_TEST_WRAPPER_CALL(base_name, ...) CTEST_PARAMETERIZED_TEST_WRAPPER_IMPL(base_name, __VA_ARGS__)

/* Token-paste trick: CASE(values, suffix) becomes values, suffix without defining CASE as a macro */
#define CTEST_PARAMETERIZED_TEST_EXPAND_CASE_CASE(values, suffix) values, suffix

/* Called by MU_FOR_EACH_1_KEEP_1 with (base_name, CASE((vals), suffix)) */
#define CTEST_PARAMETERIZED_TEST_WRAPPER(base_name, case_item) CTEST_PARAMETERIZED_TEST_WRAPPER_CALL(base_name, MU_C2B(CTEST_PARAMETERIZED_TEST_EXPAND_CASE_, case_item))

/* Main macro: declares impl, generates CTEST_FUNCTION wrappers for each CASE, then defines impl */
#define CTEST_PARAMETERIZED_TEST_FUNCTION(base_name, args, ...) \
    static void MU_C2(base_name, _impl)(CTEST_PARAMETERIZED_TEST_ARGS_DECL(args)); \
    MU_FOR_EACH_1_KEEP_1(CTEST_PARAMETERIZED_TEST_WRAPPER, base_name, __VA_ARGS__) \
    static void MU_C2(base_name, _impl)(CTEST_PARAMETERIZED_TEST_ARGS_DECL(args))

#define CTEST_CALL_FIXTURE(A) \
    A();

#define CTEST_SUITE_INITIALIZE(funcName, ...)                                                                                                           \
    static void TestSuiteInitialize(void);                                                                                                              \
    static const TEST_FUNCTION_DATA MU_C2(TestFunctionData, MU_INC(__COUNTER__)) =                                                               \
{ TestSuiteInitialize, "TestSuiteInitialize", &MU_C2(TestFunctionData, MU_DEC(MU_DEC(__COUNTER__))), NULL, CTEST_TEST_SUITE_INITIALIZE };        \
    CTEST_CUSTOM_TEST_SUITE_INITIALIZE_CODE(funcName)                                                                                                   \
    static void TestSuiteInitialize_user(void);                                                                                                         \
    static void TestSuiteInitialize(void)                                                                                                               \
    {                                                                                                                                                   \
        MU_IF(MU_COUNT_ARG(__VA_ARGS__),MU_FOR_EACH_1(CTEST_CALL_FIXTURE, __VA_ARGS__),)                                                                \
        TestSuiteInitialize_user();                                                                                                                     \
    }                                                                                                                                                   \
    static void TestSuiteInitialize_user(void)

#define CTEST_SUITE_CLEANUP(funcName, ...)                                                                                                              \
    static void TestSuiteCleanup(void);                                                                                                                 \
    static const TEST_FUNCTION_DATA MU_C2(TestFunctionData, MU_INC(__COUNTER__)) =                                                               \
{ &TestSuiteCleanup, "TestSuiteCleanup", &MU_C2(TestFunctionData, MU_DEC(MU_DEC(__COUNTER__))), NULL, CTEST_TEST_SUITE_CLEANUP };                \
    CTEST_CUSTOM_TEST_SUITE_CLEANUP_CODE(funcName)                                                                                                      \
    static void TestSuiteCleanup_user(void);                                                                                                            \
    static void TestSuiteCleanup(void)                                                                                                                  \
    {                                                                                                                                                   \
        TestSuiteCleanup_user();                                                                                                                        \
        MU_IF(MU_COUNT_ARG(__VA_ARGS__),MU_FOR_EACH_1(CTEST_CALL_FIXTURE, __VA_ARGS__),)                                                                \
    }                                                                                                                                                   \
    static void TestSuiteCleanup_user(void)

#define CTEST_FUNCTION_INITIALIZE(funcName, ...)                                                                                                            \
    static void TestFunctionInitialize(void);                                                                                                               \
    static const TEST_FUNCTION_DATA MU_C2(TestFunctionData, MU_INC(__COUNTER__)) =                                                                   \
{ TestFunctionInitialize, "TestFunctionInitialize", &MU_C2(TestFunctionData, MU_DEC(MU_DEC(__COUNTER__))), NULL, CTEST_TEST_FUNCTION_INITIALIZE };   \
    CTEST_CUSTOM_TEST_FUNCTION_INITIALIZE_CODE(funcName)                                                                                                    \
    static void TestFunctionInitialize_user(void);                                                                                                          \
    static void TestFunctionInitialize(void)                                                                                                                \
    {                                                                                                                                                       \
        MU_IF(MU_COUNT_ARG(__VA_ARGS__),MU_FOR_EACH_1(CTEST_CALL_FIXTURE, __VA_ARGS__),)                                                                    \
        TestFunctionInitialize_user();                                                                                                                      \
    }                                                                                                                                                       \
    static void TestFunctionInitialize_user(void)

#define CTEST_FUNCTION_CLEANUP(funcName, ...)                                                                                                               \
    static void TestFunctionCleanup(void);                                                                                                                  \
    static const TEST_FUNCTION_DATA MU_C2(TestFunctionData, MU_INC(__COUNTER__)) =                                                                   \
{ &TestFunctionCleanup, "TestFunctionCleanup", &MU_C2(TestFunctionData, MU_DEC(MU_DEC(__COUNTER__))), NULL, CTEST_TEST_FUNCTION_CLEANUP };           \
    CTEST_CUSTOM_TEST_FUNCTION_CLEANUP_CODE(funcName)                                                                                                       \
    static void TestFunctionCleanup_user(void);                                                                                                             \
    static void TestFunctionCleanup(void)                                                                                                                   \
    {                                                                                                                                                       \
        TestFunctionCleanup_user();                                                                                                                         \
        MU_IF(MU_COUNT_ARG(__VA_ARGS__),MU_FOR_EACH_1(CTEST_CALL_FIXTURE, __VA_ARGS__),)                                                                    \
    }                                                                                                                                                       \
    static void TestFunctionCleanup_user(void)

#define CTEST_END_TEST_SUITE(testSuiteName) \
    C_LINKAGE_PREFIX const TEST_FUNCTION_DATA TestListHead_##testSuiteName = { NULL, NULL, &MU_C2(TestFunctionData, MU_DEC(__COUNTER__)), NULL, CTEST_END_SUITE }; \

/* PRINT_MY_ARG macros for accumulating failed test count
   The counting goes in reverse order (last arg is 1, second to last is 2, etc.)
   For 1 arg: suite name only - MU_DIV2(1)=0 so FOR_EACH doesn't run
   For 2 args: failedCount is arg 2 (count 1), suite name is arg 1 (count 2)
             -> PRINT_MY_ARG_1 should accumulate (failedCount), PRINT_MY_ARG_2 should do nothing (suite name)
   For 3 args: filter is arg 3 (count 1), failedCount is arg 2 (count 2), suite name is arg 1 (count 3)
             -> PRINT_MY_ARG_1 should do nothing (filter), PRINT_MY_ARG_2 should accumulate (failedCount), PRINT_MY_ARG_3 should do nothing (suite name)
   The problem: we can't have PRINT_MY_ARG_1 and PRINT_MY_ARG_2 behave differently based on total arg count.
   Solution: Separate macro paths for 2-arg vs 3-arg cases
*/

#define PRINT_MY_ARG_2(A)

#define PRINT_MY_ARG_1(A) \
    A +=

/* PRINT_MY_ARG_3 handles the suite name when there are 3 arguments */
#define PRINT_MY_ARG_3(A)

#if defined(_MSC_VER) && defined(_MSVC_TRADITIONAL) && _MSVC_TRADITIONAL
#define PRINT_SECOND_ARG(argCount, B) \
    MU_C2(PRINT_MY_ARG_,argCount) MU_LPAREN B )
#else
#define PRINT_SECOND_ARG(argCount, B) \
    MU_C2(PRINT_MY_ARG_,argCount) (B)
#endif

#define FIRST_ARG(A, ...) A
#define SECOND_ARG(A, B, ...) B

/* Helper macros to extract the third argument (test name filter) if provided */
#define CTEST_GET_THIRD_ARG_0(...) NULL
#define CTEST_GET_THIRD_ARG_1(A, B, C, ...) C
#define CTEST_GET_THIRD_ARG_IMPL(N, ...) MU_C2(CTEST_GET_THIRD_ARG_, N)(__VA_ARGS__, NULL, NULL)

/* Check if we have 3 or more args: count >= 3 means we have a filter */
#define CTEST_HAS_THIRD_ARG(...) MU_IF(MU_COUNT_ARG(__VA_ARGS__), MU_IF(MU_DIV2(MU_COUNT_ARG(__VA_ARGS__)), MU_IF(MU_DIV2(MU_DEC(MU_COUNT_ARG(__VA_ARGS__))), 1, 0), 0), 0)
#define CTEST_GET_THIRD_ARG(...) CTEST_GET_THIRD_ARG_IMPL(CTEST_HAS_THIRD_ARG(__VA_ARGS__), __VA_ARGS__)

/* Macro to accumulate failed tests: for 2 args use the existing FOR_EACH, for 3 args extract the second arg directly */
#define CTEST_ACCUMULATE_FAILED_2(...) MU_FOR_EACH_1_COUNTED(PRINT_SECOND_ARG, __VA_ARGS__)
#define CTEST_ACCUMULATE_FAILED_3(...) SECOND_ARG(__VA_ARGS__, dummy) +=
#define CTEST_ACCUMULATE_FAILED_IMPL(argCount, ...) MU_C2(CTEST_ACCUMULATE_FAILED_, argCount)(__VA_ARGS__)
#define CTEST_ACCUMULATE_FAILED(...) CTEST_ACCUMULATE_FAILED_IMPL(MU_COUNT_ARG(__VA_ARGS__), __VA_ARGS__)

#define CTEST_RUN_TEST_SUITE(...) \
do \
{ \
    extern C_LINKAGE const TEST_FUNCTION_DATA MU_C2(TestListHead_,FIRST_ARG(__VA_ARGS__)); \
    MU_IF(MU_DIV2(MU_COUNT_ARG(__VA_ARGS__)),CTEST_ACCUMULATE_FAILED(__VA_ARGS__),) RunTests(&MU_C2(TestListHead_, FIRST_ARG(__VA_ARGS__)), MU_TOSTRING(FIRST_ARG(__VA_ARGS__)), CTEST_GET_THIRD_ARG(__VA_ARGS__)); \
} while ((void)0,0)

typedef char* char_ptr;
typedef wchar_t* wchar_ptr;
typedef void* void_ptr;
typedef long double long_double;
typedef unsigned long unsigned_long;


extern C_LINKAGE char* ctest_sprintf_char(const char* format, ...);
extern C_LINKAGE void ctest_sprintf_free(char* string);

#define CTEST_DECLARE_EQUALITY_ASSERTION_FUNCTIONS_FOR_TYPE(type) \
extern C_LINKAGE void MU_C2(type,_AssertAreEqual)(type left, type right, char* ctest_message, int line_no); \
extern C_LINKAGE void MU_C2(type,_AssertAreNotEqual)(type left, type right, char* ctest_message, int line_no);

#define CTEST_EQUALITY_ASSERT_IMPL_FOR_TYPE(type, check_for_is_equal, line_no) \
    char expectedString[1024]; \
    char actualString[1024]; \
    MU_C2(type,_ToString)(expectedString, sizeof(expectedString), left); \
    MU_C2(type,_ToString)(actualString, sizeof(actualString), right); \
    if (!!MU_C2(type,_Compare)(left, right) == check_for_is_equal) \
    { \
        LogError("  Assert failed in line %d %s Expected: %s, Actual: %s\n", line_no, (ctest_message == NULL) ? "" : ctest_message, expectedString, actualString); \
        ctest_sprintf_free(ctest_message); \
        if (g_CurrentTestFunction != NULL) *g_CurrentTestFunction->TestResult = TEST_FAILED; \
        do_jump(&g_ExceptionJump, expectedString, actualString); \
    } \
    ctest_sprintf_free(ctest_message);

#define CTEST_DEFINE_EQUALITY_ASSERTION_FUNCTIONS_FOR_TYPE(type, qualifier) \
MU_SUPPRESS_WARNING(4505) /* warning C4505: 'xxx_AssertAreNotEqual': unreferenced local function has been removed */ \
qualifier void MU_C2(type,_AssertAreEqual)(type left, type right, char* ctest_message, int line_no) \
{ \
    CTEST_EQUALITY_ASSERT_IMPL_FOR_TYPE(type, true, line_no) \
} \
qualifier void MU_C2(type,_AssertAreNotEqual)(type left, type right, char* ctest_message, int line_no) \
{ \
    CTEST_EQUALITY_ASSERT_IMPL_FOR_TYPE(type, false, line_no) \
}

// This macro expands the function signature for the user type's
// custom Compare function. It also defines the AssertAreEqual
// and AssertAreNotEqual functions for this type to avoid requiring
// the user to manually call CTEST_DEFINE_EQUALITY_ASSERTION_FUNCTIONS_FOR_TYPE.
// Forward declarations for the Compare and ToString functions are
// added because the assertion function calls them and their declarations
// need to exist.
#define CTEST_COMPARE(toStringType, cType) \
    typedef cType toStringType; \
    static int MU_C2(toStringType,_Compare)(toStringType left, toStringType right); \
    static void MU_C2(toStringType,_ToString)(char* string, size_t bufferSize, cType value); \
    CTEST_DEFINE_EQUALITY_ASSERTION_FUNCTIONS_FOR_TYPE(toStringType, static) \
    static int MU_C2(toStringType,_Compare)(toStringType left, toStringType right)

#define CTEST_TO_STRING(toStringType, cType, string, bufferSize, value) \
static void MU_C2(toStringType,_ToString)(char* string, size_t bufferSize, cType value)

// these are generic macros for formatting the optional message
// they can be used in all the ASSERT macros without repeating the code over and over again
#define GET_MESSAGE_FORMATTED(format, ...) \
    MU_IF(MU_COUNT_ARG(__VA_ARGS__), ctest_sprintf_char(format, __VA_ARGS__);(void)(0 && printf(format, __VA_ARGS__)), ctest_sprintf_char(format));

#define GET_MESSAGE_FORMATTED_EMPTY(...) \
    NULL

#define GET_MESSAGE(...) \
    MU_IF(MU_COUNT_ARG(__VA_ARGS__), GET_MESSAGE_FORMATTED, GET_MESSAGE_FORMATTED_EMPTY)(__VA_ARGS__)

void do_jump(jmp_buf *exceptionJump, const volatile void* expected, const volatile void* actual);

/*CTEST_ASSERT_ARE_EQUAL do a cast to (type) to remove type qualifiers from the arguments.*/
/*all nice except structs. Structs cannot be cast (at all). See C23's chapter 6.5.5 (basically needs to be scalar or void type).*/
/*structs are obviously not scalars or void, so the cast needs to be remove from the casts (type)(A)*/

/*following macro CTEST_TYPE_CAST(type) expands to :
    - nothing if the macro CTEST_TYPE_IS_CASTABLE_{type} expands to 0
    - (type) otherwise (when it doesn't exist or expands to 42)
Note: C++ as opposed to C, supports casting a struct to its own type*/

#define CTEST_TYPE_CAST(type) MU_IF(MU_C2(CTEST_TYPE_IS_CASTABLE_,type), (type) , )

#define CTEST_ASSERT_ARE_EQUAL(type, A, B, ...) \
do \
{ \
    char* ctest_message = GET_MESSAGE(__VA_ARGS__); \
    MU_C2(type,_AssertAreEqual)(CTEST_TYPE_CAST(type)(A), CTEST_TYPE_CAST(type)(B), ctest_message, __LINE__); \
} while (0)

#define CTEST_ASSERT_ARE_NOT_EQUAL(type, A, B, ...) \
do \
{ \
    char* ctest_message = GET_MESSAGE(__VA_ARGS__); \
    MU_C2(type,_AssertAreNotEqual)(CTEST_TYPE_CAST(type)(A), CTEST_TYPE_CAST(type)(B), ctest_message, __LINE__); \
} while (0)

#define CTEST_ASSERT_IS_NULL(value, ...) \
do \
{ \
    const void* copy_of_value = (void*)(value); \
    if (copy_of_value != NULL) \
    { \
        char* ctest_message = GET_MESSAGE(__VA_ARGS__); \
        LogError("  Assert failed in line %d: NULL expected, actual: 0x%p. %s\n", __LINE__, copy_of_value, (ctest_message == NULL) ? "" : ctest_message); \
        ctest_sprintf_free(ctest_message); \
        if (g_CurrentTestFunction != NULL) *g_CurrentTestFunction->TestResult = TEST_FAILED; \
        do_jump(&g_ExceptionJump, "expected it to be NULL (actual is the value)", copy_of_value); \
    } \
} \
while(0)

#define CTEST_ASSERT_IS_NOT_NULL(value, ...) \
do \
{ \
    const void* copy_of_value = (void*)(value); \
    if (copy_of_value == NULL) \
    { \
        char* ctest_message = GET_MESSAGE(__VA_ARGS__); \
        LogError("  Assert failed in line %d: non-NULL expected. %s\n", __LINE__, (ctest_message == NULL) ? "" : ctest_message); \
        ctest_sprintf_free(ctest_message); \
        if (g_CurrentTestFunction != NULL) *g_CurrentTestFunction->TestResult = TEST_FAILED; \
        do_jump(&g_ExceptionJump, "expected it not to be NULL (actual is value)", copy_of_value); \
    } \
}while(0)

#define CTEST_ASSERT_IS_TRUE(expression, ...) \
do { \
    int expression_is_false = ((expression)==0);/*one evaluation per argument*/ \
    if (expression_is_false) \
    { \
        char* ctest_message = GET_MESSAGE(__VA_ARGS__); \
        LogError("  Assert failed in line %d: Expression should be true: %s. %s\n", __LINE__, #expression, (ctest_message == NULL) ? "" : ctest_message); \
        ctest_sprintf_free(ctest_message); \
        if (g_CurrentTestFunction != NULL) *g_CurrentTestFunction->TestResult = TEST_FAILED; \
        do_jump(&g_ExceptionJump, "expected it to be true", "but it wasn't"); \
    } \
}while(0)

#define CTEST_ASSERT_IS_FALSE(expression, ...) \
do { \
    int expression_is_true = ((expression)!=0);/*one evaluation per argument*/ \
    if (expression_is_true) \
    { \
        char* ctest_message = GET_MESSAGE(__VA_ARGS__); \
        LogError("  Assert failed in line %d: Expression should be false: %s. %s\n", __LINE__, #expression, (ctest_message == NULL) ? "" : ctest_message); \
        ctest_sprintf_free(ctest_message); \
        if (g_CurrentTestFunction != NULL) *g_CurrentTestFunction->TestResult = TEST_FAILED; \
        do_jump(&g_ExceptionJump, "expected it to be false", "but it was true"); \
    } \
}while(0)

#define CTEST_ASSERT_FAIL(...) \
do \
{ \
    char* ctest_message = GET_MESSAGE(__VA_ARGS__); \
    LogError("  Assert failed in line %d: %s \n" , __LINE__, (ctest_message == NULL) ? "" : ctest_message); \
    ctest_sprintf_free(ctest_message); \
    if (g_CurrentTestFunction != NULL) *g_CurrentTestFunction->TestResult = TEST_FAILED; \
    do_jump(&g_ExceptionJump, (void*)"nothing expected, 100% fail", (void*)"nothing actual, 100% fail"); \
} \
while(0)

extern C_LINKAGE void bool_AssertAreEqual(int left, int right, char* ctest_message, int line_no);
extern C_LINKAGE void _Bool_AssertAreEqual(int left, int right, char* ctest_message, int line_no);
extern C_LINKAGE void bool_AssertAreNotEqual(int left, int right, char* ctest_message, int line_no);
extern C_LINKAGE void _Bool_AssertAreNotEqual(int left, int right, char* ctest_message, int line_no);

CTEST_DECLARE_EQUALITY_ASSERTION_FUNCTIONS_FOR_TYPE(int)
CTEST_DECLARE_EQUALITY_ASSERTION_FUNCTIONS_FOR_TYPE(char)
CTEST_DECLARE_EQUALITY_ASSERTION_FUNCTIONS_FOR_TYPE(short)
CTEST_DECLARE_EQUALITY_ASSERTION_FUNCTIONS_FOR_TYPE(long)
CTEST_DECLARE_EQUALITY_ASSERTION_FUNCTIONS_FOR_TYPE(size_t)
CTEST_DECLARE_EQUALITY_ASSERTION_FUNCTIONS_FOR_TYPE(float)
CTEST_DECLARE_EQUALITY_ASSERTION_FUNCTIONS_FOR_TYPE(double)
CTEST_DECLARE_EQUALITY_ASSERTION_FUNCTIONS_FOR_TYPE(long_double)
CTEST_DECLARE_EQUALITY_ASSERTION_FUNCTIONS_FOR_TYPE(char_ptr)
CTEST_DECLARE_EQUALITY_ASSERTION_FUNCTIONS_FOR_TYPE(wchar_ptr)
CTEST_DECLARE_EQUALITY_ASSERTION_FUNCTIONS_FOR_TYPE(void_ptr)
CTEST_DECLARE_EQUALITY_ASSERTION_FUNCTIONS_FOR_TYPE(unsigned_long)

#if defined CTEST_USE_STDINT
CTEST_DECLARE_EQUALITY_ASSERTION_FUNCTIONS_FOR_TYPE(uint8_t)
CTEST_DECLARE_EQUALITY_ASSERTION_FUNCTIONS_FOR_TYPE(int8_t)
CTEST_DECLARE_EQUALITY_ASSERTION_FUNCTIONS_FOR_TYPE(uint16_t)
CTEST_DECLARE_EQUALITY_ASSERTION_FUNCTIONS_FOR_TYPE(int16_t)
CTEST_DECLARE_EQUALITY_ASSERTION_FUNCTIONS_FOR_TYPE(uint32_t)
CTEST_DECLARE_EQUALITY_ASSERTION_FUNCTIONS_FOR_TYPE(int32_t)
CTEST_DECLARE_EQUALITY_ASSERTION_FUNCTIONS_FOR_TYPE(uint64_t)
CTEST_DECLARE_EQUALITY_ASSERTION_FUNCTIONS_FOR_TYPE(int64_t)
#endif

#define CTEST_DEFINE_ENUM_TYPE_COMMON(enum_name, ...) \
static void MU_C2(enum_name, _ToString)(char* dest, size_t bufferSize, enum_name enumValue) \
{ \
    (void)snprintf(dest, bufferSize, "%s", MU_ENUM_TO_STRING(MU_C2(enum_name,_for_ctest), enumValue)); \
} \
static int MU_C2(enum_name, _Compare)(enum_name left, enum_name right) \
{ \
    return left != right; \
} \
CTEST_DEFINE_EQUALITY_ASSERTION_FUNCTIONS_FOR_TYPE(enum_name, static)

// this macro expands to the needed _ToString and _Compare functions for an enum,
// while using the macro utils ENUM_TO_STRING
#define CTEST_DEFINE_ENUM_TYPE(enum_name, ...) \
    typedef enum_name MU_C2(enum_name,_for_ctest); \
    MU_DEFINE_ENUM_STRINGS(MU_C2(enum_name,_for_ctest), __VA_ARGS__); \
    CTEST_DEFINE_ENUM_TYPE_COMMON(enum_name, __VA_ARGS__)

// this macro expands to the needed _ToString and _Compare functions for an enum without INVALID entry,
// while using the macro utils ENUM_TO_STRING
#define CTEST_DEFINE_ENUM_TYPE_WITHOUT_INVALID(enum_name, ...) \
    typedef enum_name MU_C2(enum_name,_for_ctest); \
    MU_DEFINE_ENUM_STRINGS_WITHOUT_INVALID(MU_C2(enum_name,_for_ctest), __VA_ARGS__); \
    CTEST_DEFINE_ENUM_TYPE_COMMON(enum_name, __VA_ARGS__)

#ifdef __cplusplus
// this macro expands to the needed _ToString and _Compare functions for a C++ enum (such as an enum class),
// while using the macro utils MU_DEFINE_ENUM_CLASS_STRINGS; enum_name is an identifier (e.g. a "using" alias) and the values are the bare enumerator names
// the strings are generated in an unnamed namespace so that several .cpp files linked together can each define the same enum_name,
// and inside ctest_enum_class so that they do not clash with a MU_<enum_name>_ToString declared by the code under test
#define CTEST_DEFINE_ENUM_CLASS_TYPE(enum_name, ...) \
    namespace { namespace ctest_enum_class { MU_DEFINE_ENUM_CLASS_STRINGS(enum_name, __VA_ARGS__) } } \
    static void MU_C2(enum_name, _ToString)(char* dest, size_t bufferSize, enum_name enumValue) \
    { \
        (void)snprintf(dest, bufferSize, "%s", ctest_enum_class::MU_ENUM_TO_STRING(enum_name, enumValue)); \
    } \
    static int MU_C2(enum_name, _Compare)(enum_name left, enum_name right) \
    { \
        return left != right; \
    } \
    CTEST_DEFINE_EQUALITY_ASSERTION_FUNCTIONS_FOR_TYPE(enum_name, [[maybe_unused]] static)
#endif

extern C_LINKAGE size_t RunTests(const TEST_FUNCTION_DATA* testListHead, const char* testSuiteName, const char* testNameFilter);

/* Special return code when zero tests were executed (all filtered out or no tests exist).
   Distinct from normal failure counts and VLD leak negative counts. */
#define CTEST_RETURN_CODE_NO_TESTS_RAN ((size_t)0xFFFFFFFE)

#ifdef __cplusplus
}
#endif

#endif
