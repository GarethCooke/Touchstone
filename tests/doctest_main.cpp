// The test executable's entry point: doctest's, and one request beside it.
//
//   touchstone_tests --write-fit-record=<path>
//
// fits the generated market, writes the record of the fit to <path> and runs no
// test. The JSON reader and writer stay in the test executable, so the record is
// written here; an ordinary run never writes it.

#define DOCTEST_CONFIG_IMPLEMENT
#include <doctest/doctest.h>

#include "json_file.hpp"
#include "svi_fit_record.hpp"

#include <cstdio>
#include <exception>
#include <string>
#include <string_view>

int main(int argc, char** argv)
{
    constexpr std::string_view request = "--write-fit-record=";
    if (argc == 2 && std::string_view(argv[1]).starts_with(request)) {
        const std::string path(std::string_view(argv[1]).substr(request.size()));
        try {
            touchstone::testing::write_json(path, touchstone::testing::fit_record());
        } catch (const std::exception& error) {
            std::fprintf(stderr, "touchstone_tests: the fit record was not written: %s\n", error.what());
            return 1;
        }
        return 0;
    }
    return doctest::Context(argc, argv).run();
}
