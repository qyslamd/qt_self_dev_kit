#include "common/common.h"

#include <cassert>
#include <string>

int main() {
    const std::string version = common::version_string();
    assert(!version.empty());
    return 0;
}
