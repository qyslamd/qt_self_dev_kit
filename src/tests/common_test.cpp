#include "common/common.h"

#include <gtest/gtest.h>
#include <string>

TEST(Common, VersionStringNotEmpty) {
    const std::string version = common::version_string();
    EXPECT_FALSE(version.empty());
}
