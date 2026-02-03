
#include "UserInterface.h"


int WindowWidth = 100;

int WindowHeight = 100;

 bool drawn = false;

UserInterface::UserInterface()
{
	buttons = {
		{"Start Game", true},
		{"Quit", false}
	};
}

void UserInterface::MoveUp()
{
	buttons[selectedButtonIndex].selected = false;
	selectedButtonIndex = (selectedButtonIndex - 1 + buttons.size()) % buttons.size();
	buttons[selectedButtonIndex].selected = true;
}

void UserInterface::MoveDown()
{
	buttons[selectedButtonIndex].selected = false;
	selectedButtonIndex = (selectedButtonIndex + 1) % buttons.size();
	buttons[selectedButtonIndex].selected = true;
}

void UserInterface::ActivateSelected(entt::registry& registry)
{
	std::cout << "Activated: " << buttons[selectedButtonIndex].label << std::endl;
	if (buttons[selectedButtonIndex].label == "Start Game") {
		if (registry.ctx().contains<GAME::GameState>())
			registry.ctx().erase<GAME::GameState>();
		registry.ctx().emplace<GAME::GameState>(GAME::GameState::PLAYING);
	}

}


void UserInterface::ToggleDraw(bool draw) {

	drawn == draw;

}

void eraseLastNLines(int n) {
	for (int i = 0; i < n; ++i) {
		std::cout << "\033[F\033[K"; // Move cursor up a line and clear it
	}
}

void UserInterface::Draw(entt::registry& registry)
{
	//if (state == GameState::MAIN_MENU) {
	//	ImGui::Begin("Main Menu");

	//	for (size_t i = 0; i < buttons.size(); ++i) {
	//		if (ImGui::Button(buttons[i].label.c_str(), ImVec2(200, 40))) {
	//			selectedButtonIndex = static_cast<int>(i);
	//			
	//			ActivateSelected(registry); 
	//		}
	//	}

	//	ImGui::End();
	//}
}

void UserInterface::Update(entt::registry& registry)
{

	UTIL::Input input = registry.ctx().get<UTIL::Input>();

	float upState = 0, downState = 0, enterState = 0;
	input.immediateInput.GetState(G_KEY_W, upState);
	input.immediateInput.GetState(G_KEY_S, downState);
	input.immediateInput.GetState(G_KEY_ENTER, enterState);

	// Only call on key press (nonzero state value)
	if (upState != 0) {
		MoveUp();
		drawn = false;
	}
	if (downState != 0) {
		MoveDown();
		drawn = false;
	}
	if (enterState != 0) {
		ActivateSelected(registry);
	}


	

}

UIButton& UserInterface::GetSelectedButton()
{
	// TODO: insert return statement here
	return buttons[selectedButtonIndex];
}

void UserInterface:: SetWindowDeminsions(int Width, int Height) {

	WindowWidth = Width;

	WindowHeight = Height;

}



