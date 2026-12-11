#include "common/common.h"

#ifndef APP_VERSION
#define APP_VERSION "0.0.0"
#endif

namespace common {

std::string version_string() {
    return APP_VERSION;
}

}  // namespace common
