#include "stdafx.h"
#include "doctest.h"

#include "MUHelper/HelperProfiles.h"
#include "Core/Platform/UserFolder.h"
#include "Data/DataHandler/TextFile.h"

#include <SDL3/SDL_stdinc.h>
#include <filesystem>
#include <fstream>

TEST_CASE("Helper profiles survive a new store, isolate characters, and preserve damaged files [helper][storage]")
{
    const auto root =
        std::filesystem::temp_directory_path() /
        ("mu-helper-profile-test-" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    std::filesystem::create_directory(root);
    // UserFolder reads SDL's cached environment, not the process-only unsafe setter.
    const auto rootUtf8 = root.u8string();
    REQUIRE(SDL_SetEnvironmentVariable(SDL_GetEnvironment(), "MU_USER_FOLDER",
                                       reinterpret_cast<const char*>(rootUtf8.c_str()), true));
    // Never write the real user's preferences if another initializer resolved the folder early.
    REQUIRE(Core::Platform::UserFolder() == std::filesystem::absolute(root));
    MUHelper::ConfigData legacy;
    legacy.iHuntingRange = 6;
    legacy.iObtainingRange = 8;
    legacy.iPotionThreshold = 40;
    MUHelper::HelperProfiles first;
    REQUIRE(first.Open("test-server:44406", "test-account", "test-character", legacy));
    for (int index = 0; index < 3; ++index)
    {
        REQUIRE(first.Select(index));
        auto configuration = first.Current();
        configuration.iPotionThreshold = (index + 1) * 10;
        MUHelper::HelperLootRule rule;
        rule.type = 4114;
        rule.minimumLevel = index + 1;
        configuration.advanced.lootRules = {rule};
        REQUIRE(first.Save(configuration, "Profile " + std::to_string(index + 1)));
    }
    MUHelper::HelperProfiles reopened;
    REQUIRE(reopened.Open("test-server:44406", "test-account", "test-character", legacy));
    CHECK(reopened.Document().selected == 2);
    CHECK(reopened.Current().iPotionThreshold == 30);
    REQUIRE(reopened.Current().advanced.lootRules.size() == 1);
    CHECK(reopened.Current().advanced.lootRules[0].minimumLevel == 3);
    for (int index = 0; index < 3; ++index)
    {
        REQUIRE(reopened.Select(index));
        CHECK(reopened.Document().profiles[index].name == "Profile " + std::to_string(index + 1));
        CHECK(reopened.Current().iPotionThreshold == (index + 1) * 10);
    }
    for (const auto& scope : {std::array<std::string, 3>{"other-server", "test-account", "test-character"},
                              std::array<std::string, 3>{"test-server:44406", "other-account", "test-character"},
                              std::array<std::string, 3>{"test-server:44406", "test-account", "other-character"}})
    {
        MUHelper::HelperProfiles isolated;
        REQUIRE(isolated.Open(scope[0], scope[1], scope[2], legacy));
        CHECK(isolated.Document().selected == 0);
        CHECK(isolated.Current().iPotionThreshold == 40);
    }
    auto invalid = reopened.Current();
    invalid.aiSkill[0] = MAX_SKILLS;
    CHECK_FALSE(reopened.Save(invalid, "Invalid skill"));
    CHECK(reopened.Document().profiles[reopened.Document().selected].name != "Invalid skill");
    const auto file = std::filesystem::directory_iterator(root / "helper-profiles")->path();
    const std::string damaged = "{\"formatVersion\":999}";
    {
        std::ofstream output(file, std::ios::binary | std::ios::trunc);
        output << damaged;
    }
    MUHelper::HelperProfiles future;
    CHECK_FALSE(future.Open("test-server:44406", "test-account", "test-character", legacy));
    CHECK_FALSE(future.Save(legacy, "Must not overwrite"));
    CHECK(Data::ReadTextFile(file) == damaged);
    std::error_code ignored;
    std::filesystem::remove_all(root, ignored);
}
