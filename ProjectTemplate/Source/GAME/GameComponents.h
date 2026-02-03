#ifndef GAME_COMPONENTS_H_
#define GAME_COMPONENTS_H_

namespace GAME
{
	///*** Enums ***///
	struct AudioLevel {
		float value;
	};

	enum class GameState
	{
		MAIN_MENU,
		PLAYING,
		PAUSED,
		GAME_OVER,
		CREDIT,
		QUIT,
		OPTIONS,
		SOUNDSETTINGS,
		RESTART,
		HIGHSCORES
	};


	enum class Color {
		RED,
		GREEN,
		BLUE,
		YELLOW,
		PURPLE,
		ORANGE,
		PINK,
		GREEN_LIGHT,
		BLUE_LIGHT,
		BLUE_DARK,
		CYAN,
		WHITE
	};

	///*** Tags ***///
	struct Player {
		bool horizontalHeld;
		bool verticalHeld;
		bool escHeld;
		float timeToNextFall = 2.0f;

		bool againstLeftWall = false;
		bool againstRightWall = false;
		bool againstFloor = false;
		float color;
		int FlipCount = 0;
		float BlockOffsetX;
		float BlockOffsetZ;
		Color shapeColor;
	};

	struct Transform {
		GW::MATH::GMATRIXF ObjectTransform;
	};
	struct isCollidable {

	};

	struct obstacle {

	};
	struct toDestroy{

	};
	struct DisplayTag {
	
	};

	struct gameOver {

	};
	struct blockPlaced {

	};
	struct lockDelay {
		float time = 0.5f;
		bool active = true;
	};
	///*** Components ***///
	struct GameManager {
		std::vector<std::vector<entt::entity*>> GameMap;
		std::vector<entt::entity> BlockVector;
	};

	struct SoundBank
	{
		GW::AUDIO::GSound moveSound;
		GW::AUDIO::GSound invalidMoveSound;
		GW::AUDIO::GSound landSound;
		GW::AUDIO::GSound clearLineSound;
		GW::AUDIO::GSound victorySound;
		GW::AUDIO::GSound loseGameSound;
		GW::AUDIO::GSound powerPickupSound;
	};

	struct FrenzyMode
	{
		float frenzyMeterRemaining = 10.5f;
	};

	struct BlockGameMusic
	{
		char* currentMusic;

	};

	struct flipHeld {

	};

	struct Score { int points = 0; std::vector<int> high; int total = 0; };
	struct Level { int current = 1; };
	struct RequestLevelChange { int to = 0; };;

	struct SceneColors {
		float clear[4] = { 0.12f, 0.12f, 0.16f, 1.0f }; 
		float tint[4] = { 1.00f, 1.00f, 1.00f, 1.0f }; 
	};


	struct FallSpeed {
		
		float interval = 0.60f; 
	};


}// namespace GAME
#endif // !GAME_COMPONENTS_H_