#pragma once

// The headers of the C++ and C library (and Microsoft's own beside them), for the two checks that put
// something in front of a file which these headers would not survive: only_standard.h (tools/portable_names.py)
// and compiler_words.h (tools/portable_abi.py --extensions). Not for a build.

#include <algorithm>
#include <array>
#include <atomic>
#include <bit>
#include <cctype>
#include <cerrno>
#include <chrono>
#include <clocale>
#include <cmath>
#include <condition_variable>
#include <csetjmp>
#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <cwchar>
#include <deque>
#include <exception>
#include <filesystem>
#include <fstream>
#include <functional>
#include <limits>
#include <map>
#include <memory>
#include <mutex>
#include <optional>
#include <random>
#include <set>
#include <string>
#include <string_view>
#include <thread>
#include <typeinfo>
#include <unordered_set>
#include <vector>

#include <eh.h>
#include <excpt.h>
#include <fcntl.h>
#include <intrin.h>
#include <sys/stat.h>
