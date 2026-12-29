#define DOCTEST_CONFIG_IMPLEMENT_WITH_MAIN
#include <doctest/doctest.h>

#include "gea/backend.hpp"

TEST_CASE("every available backend name parses back to itself") {
    REQUIRE_FALSE(gea::availableWindowBackends().empty());
    for (auto backend : gea::availableWindowBackends())
        CHECK((gea::parseWindowBackend(toString(backend)) == backend));

    REQUIRE_FALSE(gea::availableGraphicsApis().empty());
    for (auto api : gea::availableGraphicsApis())
        CHECK((gea::parseGraphicsApi(toString(api)) == api));
}

TEST_CASE("unknown backend names are rejected") {
    CHECK_FALSE(gea::parseWindowBackend("").has_value());
    CHECK_FALSE(gea::parseWindowBackend("opengl").has_value());
    CHECK_FALSE(gea::parseGraphicsApi("directx").has_value());
}
