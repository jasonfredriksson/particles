#include "TestFramework.h"

#include "CliParse.h"

#include <limits>
#include <string>

void testCli() {
    unsigned int value = 0;

    CHECK(parseUnsigned("0", value));
    CHECK(value == 0);
    CHECK(parseUnsigned("42", value));
    CHECK(value == 42);
    CHECK(parseUnsigned("1280", value));
    CHECK(value == 1280);

    CHECK(!parseUnsigned(nullptr, value));
    CHECK(!parseUnsigned("", value));
    CHECK(!parseUnsigned("-1", value));
    CHECK(!parseUnsigned("+7", value));
    CHECK(!parseUnsigned("12px", value));
    CHECK(!parseUnsigned(" 8", value));
    CHECK(!parseUnsigned("8 ", value));
    CHECK(!parseUnsigned("3.5", value));

    const std::string tooBig = std::to_string(
        static_cast<unsigned long long>(std::numeric_limits<unsigned int>::max()) + 1ull);
    CHECK(!parseUnsigned(tooBig.c_str(), value));
    CHECK(!parseUnsigned("999999999999999999999", value));
}
