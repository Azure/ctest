// Copyright (c) Microsoft. All rights reserved.
// Licensed under the MIT license. See LICENSE file in the project root for full license information.

#ifndef ENUM_CLASS_DEFINE_TESTS_H
#define ENUM_CLASS_DEFINE_TESTS_H

#ifdef __cplusplus

#define TEST_ENUM_CLASS_VALUES \
    kFirst, \
    kSecond

namespace test_namespace
{
    enum class test_enum_class
    {
        TEST_ENUM_CLASS_VALUES
    };
}

using TEST_ENUM_CLASS = test_namespace::test_enum_class;

#endif /*__cplusplus*/

#endif /*ENUM_CLASS_DEFINE_TESTS_H*/
