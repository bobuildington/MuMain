#include <doctest.h>
#include "Render/Renderer/OptionalPipelineBuild.h"

TEST_CASE("Unused optional graphics pipelines do no work until requested [render][startup]")
{
    Render::Renderer::OptionalPipelineBuild build;
    int attempts = 0;
    const auto create = [&]
    {
        ++attempts;
        return true;
    };
    for (int frame = 0; frame < 60; ++frame)
        CHECK(build.Ensure(false, create));
    CHECK(attempts == 0);
    CHECK(build.Ensure(true, create));
    CHECK(attempts == 1);
    CHECK(build.Ensure(false, create));
    CHECK(build.Ensure(true, create));
    CHECK(attempts == 1);
}

TEST_CASE("A failed optional graphics build falls back without retrying every frame [render][startup]")
{
    Render::Renderer::OptionalPipelineBuild build;
    int attempts = 0;
    const auto fail = [&]
    {
        ++attempts;
        return false;
    };
    for (int frame = 0; frame < 60; ++frame)
        CHECK_FALSE(build.Ensure(true, fail));
    CHECK(build.Ensure(false, fail));
    CHECK(attempts == 1);
    build.Reset();
    CHECK(build.Ensure(true, [] { return true; }));
}

TEST_CASE("A new pipeline generation prepares optional formats once again [render][startup]")
{
    Render::Renderer::OptionalPipelineBuild build;
    int attempts = 0;
    const auto create = [&]
    {
        ++attempts;
        return true;
    };
    CHECK(build.Ensure(true, create));
    build.Reset();
    CHECK(build.Ensure(false, create));
    CHECK(attempts == 1);
    CHECK(build.Ensure(true, create));
    CHECK(build.Ensure(true, create));
    CHECK(attempts == 2);
}

TEST_CASE("Optional graphics preparation cannot recursively start a second build [render][startup]")
{
    Render::Renderer::OptionalPipelineBuild build;
    int attempts = 0;
    CHECK(build.Ensure(true,
                       [&]
                       {
                           ++attempts;
                           CHECK_FALSE(build.Ensure(true,
                                                    [&]
                                                    {
                                                        ++attempts;
                                                        return true;
                                                    }));
                           return true;
                       }));
    CHECK(attempts == 1);
}
