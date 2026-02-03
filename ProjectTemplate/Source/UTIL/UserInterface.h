#pragma once
#include <vector>
#include <string>
#include "../IMGUI/imgui.h"
#include "../UTIL/Utilities.h"
#include "../DRAW/DrawComponents.h"
#include "../CCL.h"
#include "../GAME/GameComponents.h"

struct UIButton {
    std::string label;
    bool selected = false;
    // position, size, etc. can be added later
};



class UserInterface
{
public:
    GAME::GameState state;
    std::vector<UIButton> buttons;
    int selectedButtonIndex = 0;

    UserInterface();

    // Navigation logic
    void MoveUp();
    void MoveDown();
    void ActivateSelected(entt::registry& registry);

    void ToggleDraw(bool draw);

    // Rendering (stub for now)
    void Draw(entt::registry& registry);

    // Update logic
    void Update(entt::registry& registry);

    // Utility
    UIButton& GetSelectedButton();
    void SetWindowDeminsions(int Width, int Height);
};

