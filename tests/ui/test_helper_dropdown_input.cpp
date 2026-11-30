#include "stdafx.h"
#include <doctest.h>
#include "RmlLayoutFixture.h"
#include "UI/MuHelper/HelperAdvancedControls.h"
#include "UI/RmlBridge/RmlElementBox.h"

namespace
{
// Keep the shipped dropdown markup and live bindings; omit unrelated networked helper fields.
std::string DropdownMarkup(const std::string& theme)
{
    const auto source = UI::Tests::AssetMarkup(theme, "mu_helper_config", true);
    const auto headEnd = source.find("</head>");
    REQUIRE(headEnd != std::string::npos);
    std::string markup = source.substr(0, headEnd);
    markup += "<style>#panel { --slot-left: 0px; --slot-top: 0px; }</style></head>"
              "<body data-model=\"helper_input\"><div id=\"panel\" class=\"slot-placed helper-expanded\">"
              "<div id=\"helper_advanced\">";
    const std::string marker = "<div class=\"helper-dropdown\">";
    std::size_t cursor = 0;
    while ((cursor = source.find(marker, cursor)) != std::string::npos)
    {
        const auto start = cursor;
        int depth = 1;
        cursor += marker.size();
        while (depth > 0)
        {
            const auto open = source.find("<div", cursor);
            const auto close = source.find("</div>", cursor);
            REQUIRE(close != std::string::npos);
            if (open != std::string::npos && open < close)
            {
                ++depth;
                cursor = open + 4;
            }
            else
            {
                --depth;
                cursor = close + std::string("</div>").size();
            }
        }
        markup.append(source, start, cursor - start);
    }
    return markup + "</div></div></body></rml>";
}

bool Within(Rml::Element* hit, Rml::Element& expected)
{
    for (; hit != nullptr; hit = hit->GetParentNode())
        if (hit == &expected)
            return true;
    return false;
}

void Click(UI::Tests::RmlLayoutFixture& fixture, Rml::Element& element)
{
    element.ScrollIntoView();
    fixture.Refresh();
    Rml::Vector2f position, size;
    REQUIRE(UI::RmlBridge::DrawnBox(element, Rml::BoxArea::Border, position, size));
    const auto point = position + size * 0.5f;
    REQUIRE(Within(fixture.context->GetElementAtPoint(point), element));
    fixture.context->ProcessMouseMove(static_cast<int>(point.x), static_cast<int>(point.y), 0);
    fixture.context->ProcessMouseButtonDown(0, 0);
    fixture.context->ProcessMouseButtonUp(0, 0);
    fixture.Refresh();
}

void Select(UI::Tests::RmlLayoutFixture& fixture, Rml::Element& dropdown, int index)
{
    auto* value = dropdown.QuerySelector(".helper-dropdown-value");
    auto* list = dropdown.QuerySelector(".helper-dropdown-list");
    REQUIRE(value != nullptr);
    REQUIRE(list != nullptr);
    REQUIRE_FALSE(list->IsVisible());
    Click(fixture, *value);
    REQUIRE(list->IsVisible());
    Click(fixture, *value);
    REQUIRE_FALSE(list->IsVisible());
    Click(fixture, *value);
    Rml::ElementList options;
    list->QuerySelectorAll(options, ".helper-dropdown-option");
    REQUIRE(index >= 0);
    REQUIRE(index < static_cast<int>(options.size()));
    const auto expected = options[index]->GetInnerRML();
    Click(fixture, *options[index]);
    CHECK_FALSE(list->IsVisible());
    CHECK(value->GetInnerRML().find(expected) != std::string::npos);
}
} // namespace

TEST_CASE("Helper dropdowns open, select and close through real model callbacks in both themes [ui][helper]")
{
    for (const std::string theme : {"legacy", "modern"})
    {
        CAPTURE(theme);
        UI::Tests::RmlLayoutFixture fixture;
        fixture.Configure({1280, 720}, 100);
        UI::MuHelper::HelperAdvancedControls controls;
        auto constructor = fixture.context->CreateDataModel("helper_input");
        REQUIRE(constructor);
        auto handle = constructor.GetModelHandle();
        controls.Bind(
            constructor, [] { return true; }, [](const MUHelper::ConfigData&) {},
            [handle](const Rml::String& name) mutable { handle.DirtyVariable(name); });
        controls.Stage({});
        controls.Update();
        auto* document = fixture.LoadMarkup(DropdownMarkup(theme));
        Rml::ElementList dropdowns;
        document->QuerySelectorAll(dropdowns, ".helper-dropdown");
        REQUIRE(dropdowns.size() == 5);
        Select(fixture, *dropdowns[0], 0); // Item lookup / all matching items.
        for (int level = 0; level <= 15; ++level)
            Select(fixture, *dropdowns[1], level);
        for (const auto index : {0, 1, 2})
            for (const auto field : {2, 3, 4})
                Select(fixture, *dropdowns[field], index); // Luck, Excellent, Ancient.
        document->Close();
        fixture.Refresh();
        CHECK(fixture.context->RemoveDataModel("helper_input"));
    }
}
