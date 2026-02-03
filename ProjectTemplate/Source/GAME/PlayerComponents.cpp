#include "GameComponents.h"
#include "../UTIL/Utilities.h"
#include "../DRAW/DrawComponents.h"
#include "../CCL.h"

namespace GAME {

	void Update_Player(entt::registry& registry, entt::entity entity) {

		auto& deltaTime = registry.ctx().get<UTIL::DeltaTime>();
		UTIL::Input input = registry.ctx().get<UTIL::Input>();
		std::shared_ptr<const GameConfig> config = registry.ctx().get<UTIL::Config>().gameConfig;
		GAME::Transform& PlayerTransform = registry.get<GAME::Transform>(entity);
		GAME::Player& player = registry.get<GAME::Player>(entity);

		if (!registry.ctx().contains<GAME::FallSpeed>())
			registry.ctx().emplace<GAME::FallSpeed>();
		const auto& fs = registry.ctx().get<GAME::FallSpeed>();
		if (player.timeToNextFall <= 0.0f)
			player.timeToNextFall = fs.interval;

		player.escHeld = false;
		float movementStates[4] = { 0, 0, 0, 0 };
		input.immediateInput.GetState(G_KEY_W, movementStates[0] = 0);
		input.immediateInput.GetState(G_KEY_S, movementStates[1] = 0);
		input.immediateInput.GetState(G_KEY_D, movementStates[2] = 0);
		input.immediateInput.GetState(G_KEY_A, movementStates[3] = 0);
		float shift;
		input.immediateInput.GetState(G_KEY_LEFTSHIFT, shift);

		float esch;
		float TAB;
		input.immediateInput.GetState(G_KEY_ESCAPE, esch);
		input.immediateInput.GetState(G_KEY_TAB, TAB);

		if (esch == 1 || TAB == 1) {
			player.escHeld = true;
		}
		else
			player.escHeld = false;

		float Z_Change = movementStates[0] - movementStates[1];
		float X_Change = movementStates[2] - movementStates[3];

		GW::MATH::GVECTORF Normal;
		GW::MATH::GVector::NormalizeF(GW::MATH::GVECTORF{ X_Change, 0, Z_Change, 0 }, Normal);

		Z_Change = Normal.z;
		X_Change = Normal.x;

		//Test code for player colliding with walls. Players cannot phase through walls when this is enabled.
		if (player.againstLeftWall && X_Change < 0)
		{
			X_Change = 0;
			//Invalid Move Sound Plays
			if (registry.ctx().contains<GAME::SoundBank>() && player.horizontalHeld == false)
			{
				auto& sound = registry.ctx().get<GAME::SoundBank>().invalidMoveSound;
				sound.Play();
			}
		}
		else if (player.againstLeftWall && X_Change > 0) player.againstLeftWall = false;
		if (player.againstRightWall && X_Change > 0)
		{
			X_Change = 0;
			//Invalid Move Sound Plays
			if (registry.ctx().contains<GAME::SoundBank>() && player.horizontalHeld == false)
			{
				auto& sound = registry.ctx().get<GAME::SoundBank>().invalidMoveSound;
				sound.Play();
			}
		}
		else if (player.againstRightWall && X_Change < 0) player.againstRightWall = false;

		//Play moveSound if valid move
		if (((X_Change < 0 && !player.againstLeftWall) || (X_Change > 0 && !player.againstRightWall)) && (player.horizontalHeld == false))
		{
			if (registry.ctx().contains<GAME::SoundBank>())
			{
				auto& moveSound = registry.ctx().get<GAME::SoundBank>().moveSound;
				moveSound.Play();
			}
		}

		float distanceToMove = 2.0f;
		GW::MATH::GVECTORF ChangesX = { X_Change * distanceToMove, 0, 0, 1 };
		GW::MATH::GVECTORF ChangesZ = { 0, 0, 0, 1 };

		//FrenzyMode
		if (1 == shift)
		{
			float frenzyTimeRemaining = registry.ctx().get<GAME::FrenzyMode>().frenzyMeterRemaining;
			if (frenzyTimeRemaining >= 0.5) //the time is offset by 0.5 to avoid floating point error
			{
				player.timeToNextFall -= (deltaTime.dtSec / 2);
				frenzyTimeRemaining -= deltaTime.dtSec;
				registry.ctx().erase<GAME::FrenzyMode>();
				registry.ctx().emplace<GAME::FrenzyMode>(frenzyTimeRemaining);
			}
			else
			{
				player.timeToNextFall -= deltaTime.dtSec;
			}

		}
		else
		{
			//Impacts the vertical movement
			player.timeToNextFall -= deltaTime.dtSec;
		}
		
		bool softDrop = (Z_Change < 0 && player.verticalHeld == false);

		if (player.timeToNextFall <= 0.0f || softDrop) {
			player.verticalHeld = false;
			ChangesZ.z = -2.0f;
			if (!player.againstFloor && registry.try_get<lockDelay>(entity) == nullptr) {
				GW::MATH::GMatrix::TranslateGlobalF(PlayerTransform.ObjectTransform, ChangesZ, PlayerTransform.ObjectTransform);
			}
			//Play move sound on pressing down
			if (true == softDrop)
			{
				if (registry.ctx().contains<GAME::SoundBank>())
				{
					auto& moveSound = registry.ctx().get<GAME::SoundBank>().moveSound;
					moveSound.Play();
				}
			}

			player.timeToNextFall = fs.interval;


		}
		else {

			if (player.timeToNextFall > fs.interval)
				player.timeToNextFall = fs.interval;
		}
		//Impacts the horizontal movement
		if (player.horizontalHeld == false && player.verticalHeld == false) {
			if (!player.againstFloor) {
				GW::MATH::GMatrix::TranslateGlobalF(PlayerTransform.ObjectTransform, ChangesX, PlayerTransform.ObjectTransform);
			}
		}

		if (X_Change > 0 || X_Change < 0) {
			player.horizontalHeld = true;
		}
		else {
			player.horizontalHeld = false;
		}

		if (Z_Change < 0) {
			player.verticalHeld = true;
		}
		else {
			player.verticalHeld = false;
		}
		////This is all of the modified movement to act more block like. 


		if (player.escHeld) {
			if (registry.ctx().contains<GAME::GameState>())
				registry.ctx().erase<GAME::GameState>();
			registry.ctx().emplace<GAME::GameState>(GAME::GameState::PAUSED);
			player.escHeld = false;
		}



		float FlipState = 0;
		input.immediateInput.GetState(G_KEY_SPACE, FlipState);

		if (FlipState > 0 && registry.view<flipHeld>().size() == 0) {
			//Need to handle the flipping of the cube
			registry.emplace<flipHeld>(entity);
			auto PlayerView = registry.view<Player>();
			for (auto& entity : PlayerView) {
				auto& transform = registry.get<Transform>(entity).ObjectTransform;
				auto& player = registry.get<Player>(entity);
				int& FlipCount = player.FlipCount;
				GW::MATH::GVECTORF Flip;
				if (FlipCount == 0) { //Tilt Right
					Flip = { -player.BlockOffsetX, 0, player.BlockOffsetX };
					GW::MATH::GMatrix::TranslateGlobalF(transform, Flip, transform);
					Flip = { player.BlockOffsetZ, 0, -player.BlockOffsetZ };
					GW::MATH::GMatrix::TranslateGlobalF(transform, Flip, transform);
				}
				else if (FlipCount == 1) { //Upside Down
					Flip = { -player.BlockOffsetX, 0, -player.BlockOffsetX };
					GW::MATH::GMatrix::TranslateGlobalF(transform, Flip, transform);
					Flip = { -player.BlockOffsetZ, 0, -player.BlockOffsetZ };
					GW::MATH::GMatrix::TranslateGlobalF(transform, Flip, transform);
				}
				else if (FlipCount == 2) { //Upside Down
					Flip = { player.BlockOffsetX, 0, -player.BlockOffsetX };
					GW::MATH::GMatrix::TranslateGlobalF(transform, Flip, transform);
					Flip = { -player.BlockOffsetZ, 0, player.BlockOffsetZ };
					GW::MATH::GMatrix::TranslateGlobalF(transform, Flip, transform);
				}
				else { //Back to upright
					Flip = { player.BlockOffsetX, 0, player.BlockOffsetX };
					GW::MATH::GMatrix::TranslateGlobalF(transform, Flip, transform);
					Flip = { player.BlockOffsetZ, 0, player.BlockOffsetZ };
					GW::MATH::GMatrix::TranslateGlobalF(transform, Flip, transform);
				}

				FlipCount++;
				if (FlipCount == 4) FlipCount = 0;
			}
		}
		if (FlipState == 0 && registry.view<flipHeld>().size() > 0) {
			registry.remove<flipHeld>(entity);
		}
	}
	CONNECT_COMPONENT_LOGIC() {
		registry.on_update<Player>().connect<Update_Player>();
	}
}