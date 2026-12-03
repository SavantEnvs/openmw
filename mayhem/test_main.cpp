// gtest main for the subset of apps/components_tests built by mayhem/build.sh (upstream's
// apps/components_tests/main.cpp also initialises Settings, which this subset does not use).
#include <gtest/gtest.h>

int main(int argc, char** argv)
{
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
