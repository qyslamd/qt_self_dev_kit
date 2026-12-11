#ifndef COMMON_COMMON_H_
#define COMMON_COMMON_H_

#include <string>

namespace common {

// 版本串，由 CMake 在编译期注入（PROJECT_VERSION）
std::string version_string();

}  // namespace common

#endif  // COMMON_COMMON_H_
