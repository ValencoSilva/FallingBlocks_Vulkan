#include "Shape.h"
#include <algorithm>

namespace GAME {

	using namespace GW::MATH;
	bool firstShape = true;
	int nextShape;
	void setupGameMap(std::vector<std::vector<entt::entity*>>& gameMap) {
		if (gameMap.size() == 0) {
			while (gameMap.size() != 25) {
				std::vector<entt::entity*> temp;
				for (int i = 0; i < 25; i++) {
					temp.push_back(nullptr);
				}
				gameMap.push_back(temp);
			}
		}
	}

	bool checkForNull(std::vector<std::vector<entt::entity*>>& gameMap, int position) {
		for (int i = 0; i < gameMap[position].size(); i++) {
			auto test = gameMap[position].capacity();
			if (gameMap[position][i] == nullptr) {
				return false;
			}
		}
		return true;
	}

	bool checkForSingleNull(std::vector<std::vector<entt::entity*>>& gameMap, int position) {
		for (int i = 0; i < gameMap[position].size(); i++) {
			auto test = gameMap[position].capacity();
			if (gameMap[position][i] != nullptr) {
				return true;
			}
		}
		return false;
	}

	void updateGameMap(entt::registry& registry, entt::entity entity) {
		std::vector<int>& score = registry.ctx().get<GAME::Score>().high;
		int CurrebtScore = registry.ctx().get<GAME::Score>().points;
		auto& gameMap = registry.get<GameManager>(entity).GameMap;
		gameMap.clear();
		if (gameMap.size() == 0) {
			setupGameMap(gameMap);
		}

		auto PlacedBlockView = registry.view<blockPlaced>();
		auto& BlockVector = registry.get<GameManager>(entity).BlockVector;
		bool ignore = false;
		for (int i = 0; i < PlacedBlockView.size(); i++) {
			for (int j = 0; j < BlockVector.size(); j++) {
				if (BlockVector[j] == PlacedBlockView[i]) {
					ignore = true;
				}
			}
			if (ignore == false) BlockVector.push_back(PlacedBlockView[i]);
		}
		for (int i = 0; i < BlockVector.size(); i++) {
			auto transform = registry.try_get<Transform>(BlockVector[i]);
			if (transform != nullptr) {
				int CorrectRowX = (transform->ObjectTransform.row4.x + 24) / 2;
				if (CorrectRowX < 0) CorrectRowX = 0;
				if (CorrectRowX > gameMap.size() - 1) CorrectRowX = gameMap.size() - 1;
				int CorrectRowZ = (transform->ObjectTransform.row4.z + 24) / 2;
				if (CorrectRowZ < 0) CorrectRowZ = 0;
				if (CorrectRowZ > gameMap.size() - 1) CorrectRowZ = gameMap.size() - 1;
				gameMap[CorrectRowZ][CorrectRowX] = &BlockVector[i];
			}
		}

		for (int i = 0; i < gameMap.size(); i++) {
			if (checkForNull(gameMap, i)) {
				for (int j = 0; j < gameMap[i].size(); j++) {
					registry.emplace_or_replace<toDestroy>(*gameMap[i][j]);
				}
				//Increase frenzy timer
				float newfrenzyTimeRemaining = (5.0f + registry.ctx().get<GAME::FrenzyMode>().frenzyMeterRemaining);
				registry.ctx().erase<GAME::FrenzyMode>();
				registry.ctx().emplace<GAME::FrenzyMode>(newfrenzyTimeRemaining);

				//Play ClearLine sound
				if (registry.ctx().contains<GAME::SoundBank>())
				{
					auto& sound = registry.ctx().get<GAME::SoundBank>().clearLineSound;
					sound.Play();
				}

				auto PlacedBlockView = registry.view<blockPlaced>();
				for (auto& placedBlock : PlacedBlockView) {
					auto& blockTransform = registry.get<Transform>(placedBlock).ObjectTransform;
					GW::MATH::GVECTORF ChangesZ = { 0, 0, -2, 1 };
					GW::MATH::GMatrix::TranslateGlobalF(blockTransform, ChangesZ, blockTransform);
				}
				auto sv = registry.view<GAME::Score>();
				if (sv.size() > 0) {
					for (auto score : sv) {
						registry.get<Score>(score).points += 1000;
					}
				}
			}
		}


		if (checkForSingleNull(gameMap, gameMap.size() - 4) || registry.ctx().get<GAME::GameState>() == GAME::GameState::GAME_OVER) {

			auto PlayerView = registry.view<Player>();
			for (auto CurrentPlayer : PlayerView) {

				registry.emplace<toDestroy>(CurrentPlayer);

			}

			for (int i = 0; i < gameMap.size(); i++) {
				for (int j = 0; j < gameMap[i].size(); j++) {
					if (gameMap[i][j] != nullptr) {
						registry.emplace_or_replace<toDestroy>(*gameMap[i][j]);
					}
				}
			}
			//Check to see if LoseGameMusic is already playing if not then start
			if ("../Audio/LoseGameMusic.wav" != registry.ctx().get<GAME::BlockGameMusic>().currentMusic)
			{
				using namespace GW::AUDIO;
				GMusic& music = registry.ctx().get<GMusic>();
				GAudio& gameAudio = registry.ctx().get<GAudio>();
				music.Create("../Audio/LoseGameMusic.wav", gameAudio);
				music.Play(true);
				registry.ctx().erase<GAME::BlockGameMusic>();
				registry.ctx().emplace<GAME::BlockGameMusic>();
				registry.ctx().get<GAME::BlockGameMusic>().currentMusic = "../Audio/LoseGameMusic.wav";
			}

			for (int j = 0; j < gameMap[gameMap, gameMap.size() - 4].size(); j++) {
				registry.ctx().insert_or_assign<GAME::GameState>(GAME::GameState::GAME_OVER);

			}

			score.push_back(CurrebtScore);

			// Write highscore to file
			
			std::ofstream ofs("highscore.txt");
			std::sort(score.begin(), score.end(), std::greater<int>());

			while (score.size() > 5) {
				score.pop_back();
			}

			for (int i = 0; i < score.size(); i++) {
				ofs << score[i] << std::endl;
			}
			score.resize(5, 0);
			ofs.close();
		}
	}

	void Update_GameManager(entt::registry& registry, entt::entity entity) {

		auto& GameOverCheck = registry.view<gameOver>();
		if (GameOverCheck.size() == 0) {
			if (registry.view<Player>().size() == 0) {
				//If the game isn't over, I will update the game manager.
				if (firstShape == true) {
					firstShape = false;
					nextShape = CreateShape(registry);
					CreateDisplayShape(registry, nextShape);
				}
				else {
					auto view = registry.view<DisplayTag>();
					for (auto entity : view)
					{
						registry.destroy(entity);
					}
					nextShape = CreateShape(registry, nextShape);
					CreateDisplayShape(registry, nextShape);
				}

			}

			auto& view = registry.view<Transform, DRAW::MeshCollections>();
			auto& deltaTime = registry.ctx().get<UTIL::DeltaTime>();
			std::shared_ptr<const GameConfig> config = registry.ctx().get<UTIL::Config>().gameConfig;
			std::string PlayerModelFile = (*config).at("Player").at("model").as<std::string>();
			for (auto ent : view) {
				auto& objectTransform = view.get<Transform>(ent).ObjectTransform;
				//Need to find the player so I can patch it.
				auto& modelName = view.get<DRAW::MeshCollections>(ent).modelName;
				//std::cout << modelName << "\n";
				if (modelName == PlayerModelFile) {
					if (registry.try_get<Player>(ent)) {
						registry.patch<Player>(ent);
					}
				}
				for (auto mesh : view.get<DRAW::MeshCollections>(ent).entities) {
					registry.get<DRAW::GPUInstance>(mesh).transform = objectTransform;
				}
			}

			updateGameMap(registry, entity);

			//Handling objects colliding with walls
			auto& collisons = registry.view<Transform, DRAW::MeshCollections, isCollidable>();
			//For everything capable of colliding, I get the first collider and the second collider and see if it has collided.
			//If it has collided, I need to see if it is important enough to be affected.
			//Walls are always colliding, so they need to be checked every frame for collision.
			for (auto a = collisons.begin(); a != collisons.end(); a++) {
				using namespace GW::MATH;
				auto colliderA = registry.get<DRAW::MeshCollections>(*a).collider;
				auto& transA = registry.get<Transform>(*a).ObjectTransform;

				GVECTORF scaleVecA;
				GMatrix::GetScaleF(transA, scaleVecA);
				colliderA.extent.x *= scaleVecA.x;
				colliderA.extent.y *= scaleVecA.y;
				colliderA.extent.z *= scaleVecA.z;

				GMatrix::VectorXMatrixF(transA, colliderA.center, colliderA.center);

				GQUATERNIONF qA;
				GQuaternion::SetByMatrixF(transA, qA);
				GQuaternion::MultiplyQuaternionF(colliderA.rotation, qA, colliderA.rotation);

				auto b = a;
				for (b++; b != collisons.end(); b++) {
					auto colliderB = registry.get<DRAW::MeshCollections>(*b).collider;
					auto& transB = registry.get<Transform>(*b).ObjectTransform;

					GVECTORF scaleVecB;
					GMatrix::GetScaleF(transB, scaleVecB);
					colliderB.extent.x *= scaleVecB.x;
					colliderB.extent.y *= scaleVecB.y;
					colliderB.extent.z *= scaleVecB.z;

					GMatrix::VectorXMatrixF(transB, colliderB.center, colliderB.center);

					GQUATERNIONF qB;
					GQuaternion::SetByMatrixF(transB, qB);
					GQuaternion::MultiplyQuaternionF(colliderB.rotation, qB, colliderB.rotation);

					GCollision::GCollisionCheck result;
					GCollision::TestOBBToOBBF(colliderA, colliderB, result);

					if (result == GCollision::GCollisionCheck::COLLISION) {

						if (registry.all_of<Player>(*a) && registry.all_of<Player>(*b)) {
							continue;
						}
						else if (registry.all_of<obstacle>(*a) && registry.all_of<obstacle>(*b)) {
							continue;
						}
						else if (registry.all_of<blockPlaced>(*a) && registry.all_of<obstacle>(*b)) {
							continue;
						}
						else if (registry.all_of<obstacle>(*a) && registry.all_of<blockPlaced>(*b)) {
							continue;
						}
						else if (registry.all_of<blockPlaced>(*a) && registry.all_of<blockPlaced>(*b)) {
							continue;
						}

						//Player to Wall
						else if (registry.all_of<Player>(*a) && registry.all_of<obstacle>(*b)) {
							//Need to check which wall the player is interacting with.
							auto WallMesh = registry.get<DRAW::MeshCollections>(*b);
							std::string wallName = WallMesh.modelName;
							//if the player is interacting with the floor wall, 
							// The bottom wall is Wall.003
							if (wallName == "Wall.003") {
								//it means the player should stop all movement and will no longer accept left and right inputs.
								// 
								//A Player has touched the floor. So for every player, we need to 
								// 1. remove the player tag, 
								// 2. emplace or replace a block placed tag
								// 3. then, outside of our loop, create a single new shape.

								auto PlayerView = registry.view<Player>();
								for (auto CurrentPlayer : PlayerView) {
									if (!registry.all_of<lockDelay>(CurrentPlayer)) {
										registry.emplace<lockDelay>(CurrentPlayer, lockDelay{ 0.5f, true });
									}
								}
							}
							//else if the player is interacting with the side walls,
							// The player will never be able to touch the top wall, so any other wall collision should only be the side walls. No else if needed, just else.
							else {
								//Still need to know which wall was being touched since we need to know what direction the player cannot move.
								if (wallName == "Wall") { //Left wall
									//it means the game should play a sound effect signaling to the player that the player cannot move past the wall.
									//Also need to make a bool in the player component to signal they can no longer move left
									auto PlayerView = registry.view<Player>(); //A view with every player.
									for (int i = 0; i < PlayerView.size(); i++) {
										auto CurrentPlayerEntity = PlayerView[i];
										registry.get<Player>(CurrentPlayerEntity).againstLeftWall = true;
									}
								}
								else if (wallName == "Wall.001") { //Right wall
									//it means the game should play a sound effect signaling to the player that the player cannot move past the wall.
									//Also need to make a bool in the player component to signal they can no longer move Right
									auto PlayerView = registry.view<Player>(); //A view with every player.
									for (int i = 0; i < PlayerView.size(); i++) {
										auto CurrentPlayerEntity = PlayerView[i];
										registry.get<Player>(CurrentPlayerEntity).againstRightWall = true;
									}
								}
							}
						}
						else if (registry.all_of<Player>(*b) && registry.all_of<obstacle>(*a)) {
							//Need to check which wall the player is interacting with.
							auto WallMesh = registry.get<DRAW::MeshCollections>(*a);
							std::string wallName = WallMesh.modelName;
							//if the player is interacting with the floor wall, 
							// The bottom wall is Wall.003
							if (wallName == "Wall.003") {
								//it means the player should stop all movement and will no longer accept left and right inputs.

								//A Player has touched the floor. So for every player, we need to 
								// 1. remove the player tag, 
								// 2. emplace or replace a block placed tag
								// 3. then, outside of our loop, create a single new shape.

								auto PlayerView = registry.view<Player>();
								for (auto CurrentPlayer : PlayerView) {
									if (!registry.all_of<lockDelay>(CurrentPlayer)) {
										registry.emplace<lockDelay>(CurrentPlayer, lockDelay{ 0.5f, true });
									}
								}
							}
							//else if the player is interacting with the side walls,
							// The player will never be able to touch the top wall, so any other wall collision should only be the side walls. No else if needed, just else.
							else {
								//Still need to know which wall was being touched since we need to know what direction the player cannot move.
								if (wallName == "Wall") { //Left wall
									//it means the game should play a sound effect signaling to the player that the player cannot move past the wall.
									//Also need to make a bool in the player component to signal they can no longer move left
									auto PlayerView = registry.view<Player>(); //A view with every player.
									for (int i = 0; i < PlayerView.size(); i++) {
										auto CurrentPlayerEntity = PlayerView[i];
										registry.get<Player>(CurrentPlayerEntity).againstLeftWall = true;
									}
								}
								else if (wallName == "Wall.001") { //Right wall
									//it means the game should play a sound effect signaling to the player that the player cannot move past the wall.
									//Also need to make a bool in the player component to signal they can no longer move Right
									auto PlayerView = registry.view<Player>(); //A view with every player.
									for (int i = 0; i < PlayerView.size(); i++) {
										auto CurrentPlayerEntity = PlayerView[i];
										registry.get<Player>(CurrentPlayerEntity).againstRightWall = true;
									}
								}
							}
						}
						else if (registry.all_of<blockPlaced>(*a) && registry.all_of<Player>(*b)) {
							//Player collided with a placed block.
							//Need to make sure it is only a collision from beneath. If it is a collision from the side, we shouldnt be spawning a new player.

							auto PlacedBlockTransform = registry.get<Transform>(*a).ObjectTransform.row4;
							auto CurrentBlockTransform = registry.get<Transform>(*b).ObjectTransform.row4;

							if (CurrentBlockTransform.x < PlacedBlockTransform.x && CurrentBlockTransform.z == PlacedBlockTransform.z) {
								auto PlayerView = registry.view<Player>();
								for (auto player : PlayerView) {
									registry.get<Player>(player).againstLeftWall = true;
								}
							}
							else if (CurrentBlockTransform.x > PlacedBlockTransform.x && CurrentBlockTransform.z == PlacedBlockTransform.z) {
								auto PlayerView = registry.view<Player>();
								for (auto player : PlayerView) {
									registry.get<Player>(player).againstRightWall = true;
								}
							}
							if (CurrentBlockTransform.x == PlacedBlockTransform.x && CurrentBlockTransform.z > PlacedBlockTransform.z) {
								auto PlayerView = registry.view<Player>();
								for (auto CurrentPlayer : PlayerView) {
									if (!registry.all_of<lockDelay>(CurrentPlayer)) {
										registry.emplace<lockDelay>(CurrentPlayer, lockDelay{ 0.5f, true });
									}
								}
							}
						}
						else if (registry.all_of<blockPlaced>(*b) && registry.all_of<Player>(*a)) {
							//Player collided with a placed block.
							//Need to make sure it is only a collision from beneath. If it is a collision from the side, we shouldnt be spawning a new player.
							auto PlacedBlockTransform = registry.get<Transform>(*a).ObjectTransform.row4;
							auto CurrentBlockTransform = registry.get<Transform>(*b).ObjectTransform.row4;

							if (CurrentBlockTransform.x < PlacedBlockTransform.x && CurrentBlockTransform.z == PlacedBlockTransform.z) {
								auto PlayerView = registry.view<Player>();
								for (auto player : PlayerView) {
									registry.get<Player>(player).againstLeftWall = true;
								}
							}
							else if (CurrentBlockTransform.x > PlacedBlockTransform.x && CurrentBlockTransform.z == PlacedBlockTransform.z) {
								auto PlayerView = registry.view<Player>();
								for (auto player : PlayerView) {
									registry.get<Player>(player).againstRightWall = true;
								}
							}
							if (CurrentBlockTransform.x == PlacedBlockTransform.x && CurrentBlockTransform.z < PlacedBlockTransform.z) {
								auto PlayerView = registry.view<Player>();
								for (auto CurrentPlayer : PlayerView) {
									if (!registry.all_of<lockDelay>(CurrentPlayer)) {
										registry.emplace<lockDelay>(CurrentPlayer, lockDelay{ 0.5f, true });
									}
								}
							}
						}
					}
				}
			}

			auto& ToDestroy = registry.view<toDestroy>();
			for (auto ent : ToDestroy) {
				registry.remove<blockPlaced>(ent);
				Player* playerCheck = registry.try_get<Player>(ent);
				if (playerCheck != nullptr) registry.remove<Player>(ent);
				registry.remove<DRAW::MeshCollections>(ent);
				registry.destroy(ent);
			}

			constexpr int   LEVEL_2_SCORE = 2000;
			constexpr int   LEVEL_3_SCORE = 5000;

			constexpr float L1_INTERVAL = 0.60f;
			constexpr float L2_INTERVAL = 0.35f;
			constexpr float L3_INTERVAL = 0.20f;


			if (!registry.ctx().contains<GAME::Score>())      registry.ctx().emplace<GAME::Score>();
			if (!registry.ctx().contains<GAME::Level>())      registry.ctx().emplace<GAME::Level>();
			if (!registry.ctx().contains<GAME::FallSpeed>())  registry.ctx().emplace<GAME::FallSpeed>(GAME::FallSpeed{ L1_INTERVAL });
			if (!registry.ctx().contains<GAME::SceneColors>()) {
				auto& sc0 = registry.ctx().emplace<GAME::SceneColors>();

				sc0.clear[0] = 0.10f; sc0.clear[1] = 0.14f; sc0.clear[2] = 0.35f; sc0.clear[3] = 1.0f;
				sc0.tint[0] = 0.90f; sc0.tint[1] = 0.95f; sc0.tint[2] = 1.00f; sc0.tint[3] = 1.0f;
			}

			auto& fs = registry.ctx().get<GAME::FallSpeed>();
			auto& scene = registry.ctx().get<GAME::SceneColors>();

			auto sv = registry.view<GAME::Score>();
			auto lvView = registry.view<GAME::Level>();

			entt::entity scoreEnt;
			if (sv.size() == 0) {
				scoreEnt = registry.create();
				registry.emplace<GAME::Score>(scoreEnt);
			}
			else {
				scoreEnt = sv.front();
			}

			entt::entity levelEnt;
			if (lvView.size() == 0) {
				levelEnt = registry.create();
				registry.emplace<GAME::Level>(levelEnt);
			}
			else {
				levelEnt = lvView.front();
			}

			auto& sc = registry.get<GAME::Score>(scoreEnt);
			auto& lc = registry.get<GAME::Level>(levelEnt);

			if (lc.current == 1) {
				scene.clear[0] = 0.10f; scene.clear[1] = 0.14f; scene.clear[2] = 0.35f; scene.clear[3] = 1.0f;
				scene.tint[0] = 0.90f; scene.tint[1] = 0.95f; scene.tint[2] = 1.00f; scene.tint[3] = 1.0f;
			}

			if (lc.current == 1 && sc.points >= LEVEL_2_SCORE) {
				lc.current = 2;
				sc.total += sc.points;

				fs.interval = L2_INTERVAL;

				auto pv = registry.view<GAME::Player>();
				for (auto e : pv) {
					auto& p = pv.get<GAME::Player>(e);
					p.timeToNextFall = (std::min)(p.timeToNextFall, fs.interval);
				}


				scene.clear[0] = 0.95f; scene.clear[1] = 0.55f; scene.clear[2] = 0.12f; scene.clear[3] = 1.0f;
				scene.tint[0] = 1.05f; scene.tint[1] = 0.95f; scene.tint[2] = 0.85f; scene.tint[3] = 1.0f;

				registry.emplace_or_replace<GAME::RequestLevelChange>(levelEnt, GAME::RequestLevelChange{ 2 });
				std::cout << "[LEVEL] -> 2 (fall interval " << fs.interval << "s)\n";
			}

			else if (lc.current == 2 && sc.points >= LEVEL_3_SCORE) {
				lc.current = 3;
				sc.total += sc.points;

				fs.interval = L3_INTERVAL;

				auto pv = registry.view<GAME::Player>();
				for (auto e : pv) {
					auto& p = pv.get<GAME::Player>(e);
					p.timeToNextFall = (std::min)(p.timeToNextFall, fs.interval);
				}


				scene.clear[0] = 0.35f; scene.clear[1] = 0.08f; scene.clear[2] = 0.07f; scene.clear[3] = 1.0f;
				scene.tint[0] = 1.05f; scene.tint[1] = 0.85f; scene.tint[2] = 0.85f; scene.tint[3] = 1.0f;

				registry.emplace_or_replace<GAME::RequestLevelChange>(levelEnt, GAME::RequestLevelChange{ 3 });
				std::cout << "[LEVEL] -> 3 (fall interval " << fs.interval << "s)\n";
			}

			auto LockingPieces = registry.view<Player, lockDelay>();
			for (auto ent : LockingPieces) {
				auto& lock = registry.get<lockDelay>(ent);
				lock.time -= deltaTime.dtSec;

				if (lock.time <= 0.0f) {
					registry.remove<Player>(ent);
					registry.remove<lockDelay>(ent);
					registry.emplace<blockPlaced>(ent);

					if (registry.view<flipHeld>().size() > 0) {
						auto toDie = registry.view<flipHeld>();
						registry.remove<flipHeld>(toDie.front());
					}
				}
			}
		}
	}

	CONNECT_COMPONENT_LOGIC() {
		registry.on_update<GameManager>().connect<Update_GameManager>();
	}
}