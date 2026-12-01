// Copyright (c) Microsoft. All rights reserved.
// Licensed under the MIT license. See LICENSE file in the project root for full license information.

#include "ctest.h"

#define TEST_ENUM_CLASS_VALUES \
    TEST_ENUM_CLASS_VALUE_A, \
    TEST_ENUM_CLASS_VALUE_B

namespace test_namespace
{
    enum class test_enum_class
    {
        TEST_ENUM_CLASS_VALUES
    };
}

using TEST_ENUM_CLASS = test_namespace::test_enum_class;

CTEST_DEFINE_ENUM_CLASS_TYPE(TEST_ENUM_CLASS, TEST_ENUM_CLASS_VALUES)

/*the test ending in _fails is expected to fail; ctestunittests.c checks the failure count*/
CTEST_BEGIN_TEST_SUITE(enum_class_define_tests)

CTEST_FUNCTION(CTEST_DEFINE_ENUM_CLASS_TYPE_ToString_writes_the_enumerator_name)
{
    char value_as_string[64];

    TEST_ENUM_CLASS_ToString(value_as_string, sizeof(value_as_string), TEST_ENUM_CLASS::TEST_ENUM_CLASS_VALUE_B);

    CTEST_ASSERT_ARE_EQUAL(char_ptr, "TEST_ENUM_CLASS::TEST_ENUM_CLASS_VALUE_B", value_as_string);
}

CTEST_FUNCTION(CTEST_ASSERT_ARE_EQUAL_with_equal_enum_class_values_succeeds)
{
    CTEST_ASSERT_ARE_EQUAL(TEST_ENUM_CLASS, TEST_ENUM_CLASS::TEST_ENUM_CLASS_VALUE_A, test_namespace::test_enum_class::TEST_ENUM_CLASS_VALUE_A);
}

CTEST_FUNCTION(CTEST_ASSERT_ARE_EQUAL_with_different_enum_class_values_fails)
{
    CTEST_ASSERT_ARE_EQUAL(TEST_ENUM_CLASS, TEST_ENUM_CLASS::TEST_ENUM_CLASS_VALUE_A, TEST_ENUM_CLASS::TEST_ENUM_CLASS_VALUE_B);
}

CTEST_END_TEST_SUITE(enum_class_define_tests)
