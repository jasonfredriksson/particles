#include "CliParse.h"

#include <cerrno>
#include <climits>
#include <cstdlib>
#include <limits>

bool parseUnsigned(const char* text, unsigned int& out) {
    if (!text || !*text) return false;

    for (const char* p = text; *p; ++p) {
        if (*p < '0' || *p > '9') return false;
    }

    errno = 0;
    char* end = nullptr;
    const unsigned long value = std::strtoul(text, &end, 10);
    if (errno == ERANGE || end == text || *end != '\0') return false;
    if (value > std::numeric_limits<unsigned int>::max()) return false;

    out = static_cast<unsigned int>(value);
    return true;
}
