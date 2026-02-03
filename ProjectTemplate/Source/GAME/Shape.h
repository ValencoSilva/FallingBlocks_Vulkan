#pragma once
#include "GameComponents.h"
#include "../DRAW/DrawComponents.h"
#include "../CCL.h"
#include "../UTIL/Utilities.h"
#include "../../gateware-main/Gateware.h"

#define SHAPE_SIZE 5

using namespace GW::MATH;

namespace ShapePos {

	GVECTORF up = { 0,0,22 };
	GVECTORF upTwice = { 0,0,24 };

	GVECTORF down = { 0,0,18 };
	GVECTORF downTwice = { 0,0,16 };

	GVECTORF left = { -2,0,20 };
	GVECTORF leftTwice = { -4,0,20 };

	GVECTORF right = { 2,0,20 };
	GVECTORF rightTwice = { 4,0,20 };

	GVECTORF upLeft = { -2,0,22 };
	GVECTORF upRight = { 2,0,22 };
	GVECTORF upTwiceRight = { 2,0,24 };
	GVECTORF upTwiceLeft = { -2,0,24 };

	GVECTORF downLeft = { -2,0,18 };
	GVECTORF downRight = { 2,0,18 };
	GVECTORF downTwiceRight = { 2,0,16 };
	GVECTORF downTwiceLeft = { -2,0,16 };

	GVECTORF rightTwiceUp = { 4,0,22 };
	GVECTORF rightTwiceUpTwice = { 4,0,24 };
	GVECTORF rightTwiceDown = { 4,0,18 };
	GVECTORF rightTwiceDownTwice = { 4,0,16 };

	GVECTORF leftTwiceUp = { -4,0,22 };
	GVECTORF leftTwiceUpTwice = { -4,0,24 };
	GVECTORF leftTwiceDown = { -4,0,18 };
	GVECTORF leftTwiceDownTwice = { -4,0,16 };

	GVECTORF center = { 0,0,20 };
};

namespace DisplayShapePos {

	GVECTORF Top2Left2 =  { -42,0,30 };
	GVECTORF Top2Left1 =  { -40,0,30 };
	GVECTORF Top2Mid =    { -38,0,30 };
	GVECTORF Top2Right1 = { -36,0,30 };
	GVECTORF Top2Right2 = { -34,0,30 };

	GVECTORF Top1Left2 =  { -42,0,28 };
	GVECTORF Top1Left1 =  { -40,0,28 };
	GVECTORF Top1Mid =    { -38,0,28 };
	GVECTORF Top1Right1 = { -36,0,28 };
	GVECTORF Top1Right2 = { -34,0,28 };

	GVECTORF MidLeft2 =  { -42,0,26 };
	GVECTORF MidLeft1 =  { -40,0,26 };
	GVECTORF MidMid =    { -38,0,26 };
	GVECTORF MidRight1 = { -36,0,26 };
	GVECTORF MidRight2 = { -34,0,26 };

	GVECTORF Bot1Left2 =  { -42,0,24 };
	GVECTORF Bot1Left1 =  { -40,0,24 };
	GVECTORF Bot1Mid =    { -38,0,24 };
	GVECTORF Bot1Right1 = { -36,0,24 };
	GVECTORF Bot1Right2 = { -34,0,24 };

	GVECTORF Bot2Left2 =  { -42,0,22 };
	GVECTORF Bot2Left1 =  { -40,0,22 };
	GVECTORF Bot2Mid =    { -38,0,22 };
	GVECTORF Bot2Right1 = { -36,0,22 };
	GVECTORF Bot2Right2 = { -34,0,22 };



};

namespace ShapeColors {
	using namespace GW::MATH;

	GVECTORF red = { 1.0f, 0.2f, 0.2f };
	GVECTORF green = { 0.2f, 1.0f, 0.2f };
	GVECTORF blue = { 0.2f, 0.2f, 1.0f };
	GVECTORF yellow = { 1.0f, 1.0f, 0.2f };
	GVECTORF purple = { 1.0f, 0.2f, 1.0f };
	GVECTORF cyan = { 0.2f, 1.0f, 1.0f };
	GVECTORF orange = { 1.0f, 0.6f, 0.2f };
	GVECTORF pink = { 1.0f, 0.7f, 0.8f };
	GVECTORF white = { 1.0f, 1.0f, 1.0f };
	GVECTORF gray = { 0.7f, 0.7f, 0.7f };
	GVECTORF darkBlue = { 0.1f, 0.1f, 0.8f };
	GVECTORF lime = { 0.7f, 1.0f, 0.0f };
}

enum ShapeType {
	I, J, L, P, S, T, U, V, W, X, Y, Z
};

namespace GAME {

	using namespace ShapePos;
	using namespace ShapeColors;
	using namespace DisplayShapePos;

	void createPlayer(entt::registry& registry, std::vector<GW::MATH::GVECTORF> blockOffset, GW::MATH::GVECTORF color, bool isPlayer = true) {
		for (size_t currentBlock = 0; currentBlock < SHAPE_SIZE; currentBlock++)
		{
			std::shared_ptr<const GameConfig> config = registry.ctx().get<UTIL::Config>().gameConfig;
			entt::entity Player = registry.create();
			registry.emplace<DRAW::MeshCollections>(Player);
			registry.emplace<GAME::Transform>(Player);
			registry.emplace<GAME::isCollidable>(Player);
			if (isPlayer)
				registry.emplace<GAME::Player>(Player);
			std::string PlayerModelFile = (*config).at("Player").at("model").as<std::string>();

			DRAW::ModelManager& models = registry.ctx().get<DRAW::ModelManager>();

			for (auto meshCollections : models.MeshMap[PlayerModelFile].entities) {
				entt::entity newEntity = registry.create();
				DRAW::GPUInstance GPUData = registry.get<DRAW::GPUInstance>(meshCollections);
				DRAW::GeometryData GeometryData = registry.get<DRAW::GeometryData>(meshCollections);

				GW::MATH::GMatrix::TranslateGlobalF(
					GW::MATH::GIdentityMatrixF,
					blockOffset[currentBlock],
					GPUData.transform
				);

				GPUData.matData.Kd.x = color.x;
				GPUData.matData.Kd.y = color.y;
				GPUData.matData.Kd.z = color.z;

				registry.emplace<DRAW::GPUInstance>(newEntity, GPUData);
				registry.emplace<DRAW::GeometryData>(newEntity, GeometryData);
				registry.get<DRAW::MeshCollections>(Player).modelName = PlayerModelFile;
				registry.get<DRAW::MeshCollections>(Player).entities.push_back(newEntity);
				registry.get<GAME::Transform>(Player).ObjectTransform = GPUData.transform;
				registry.get<DRAW::MeshCollections>(Player).collider = models.MeshMap[PlayerModelFile].collider;
				registry.get<GAME::Player>(Player).BlockOffsetX = blockOffset[currentBlock].x;
				registry.get<GAME::Player>(Player).BlockOffsetZ = (blockOffset[currentBlock].z - 20);
			}
		}
	}

	void createDisplay(entt::registry& registry, std::vector<GW::MATH::GVECTORF> blockOffset, GW::MATH::GVECTORF color)
	{
		for (size_t currentBlock = 0; currentBlock < SHAPE_SIZE; currentBlock++)
		{
			std::shared_ptr<const GameConfig> config = registry.ctx().get<UTIL::Config>().gameConfig;
			entt::entity displayEntity = registry.create();
			registry.emplace<DRAW::MeshCollections>(displayEntity);
			registry.emplace<GAME::Transform>(displayEntity);
			registry.emplace<DisplayTag>(displayEntity);
			std::string PlayerModelFile = (*config).at("Player").at("model").as<std::string>();

			DRAW::ModelManager& models = registry.ctx().get<DRAW::ModelManager>();

			for (auto meshCollections : models.MeshMap[PlayerModelFile].entities)
			{
				entt::entity newEntity = registry.create();
				DRAW::GPUInstance GPUData = registry.get<DRAW::GPUInstance>(meshCollections);
				DRAW::GeometryData GeometryData = registry.get<DRAW::GeometryData>(meshCollections);

				GW::MATH::GMatrix::TranslateGlobalF(
					GW::MATH::GIdentityMatrixF,
					blockOffset[currentBlock],
					GPUData.transform
				);

				GPUData.matData.Kd.x = color.x;
				GPUData.matData.Kd.y = color.y;
				GPUData.matData.Kd.z = color.z;

				registry.emplace<DRAW::GPUInstance>(newEntity, GPUData);
				registry.emplace<DRAW::GeometryData>(newEntity, GeometryData);
				registry.get<DRAW::MeshCollections>(displayEntity).modelName = PlayerModelFile;
				registry.get<DRAW::MeshCollections>(displayEntity).entities.push_back(newEntity);
				registry.get<GAME::Transform>(displayEntity).ObjectTransform = GPUData.transform;
				registry.get<DRAW::MeshCollections>(displayEntity).collider = models.MeshMap[PlayerModelFile].collider;
			}
		}
	}

	void CreateIShape(entt::registry& registry) {

		std::vector<GW::MATH::GVECTORF> blockOffsets;
		blockOffsets.push_back(left);
		blockOffsets.push_back(leftTwice);
		blockOffsets.push_back(right);
		blockOffsets.push_back(rightTwice);
		blockOffsets.push_back(center);

		createPlayer(registry, blockOffsets, pink);
	}

	void CreateJShape(entt::registry& registry, bool isInverted = false) {

		std::vector<GW::MATH::GVECTORF> blockOffsets;
		blockOffsets.push_back(left);
		blockOffsets.push_back(down);
		blockOffsets.push_back(right);
		blockOffsets.push_back(upLeft);
		blockOffsets.push_back(center);

		if (isInverted)
		{
			blockOffsets.clear();
			blockOffsets.push_back(left);
			blockOffsets.push_back(up);
			blockOffsets.push_back(right);
			blockOffsets.push_back(downLeft);
			blockOffsets.push_back(center);
		}
		createPlayer(registry, blockOffsets, orange);
	}

	void CreateLShape(entt::registry& registry, bool isInverted = false) {

		std::vector<GW::MATH::GVECTORF> blockOffsets;
		blockOffsets.push_back(leftTwice);
		blockOffsets.push_back(left);
		blockOffsets.push_back(center);
		blockOffsets.push_back(right);
		blockOffsets.push_back(downRight);

		if (isInverted)
		{
			blockOffsets.clear();
			blockOffsets.push_back(leftTwice);
			blockOffsets.push_back(left);
			blockOffsets.push_back(center);
			blockOffsets.push_back(right);
			blockOffsets.push_back(upRight);
		}
		createPlayer(registry, blockOffsets, yellow);
	}

	void CreatePShape(entt::registry& registry, bool isInverted = false) {

		std::vector<GW::MATH::GVECTORF> blockOffsets;
		blockOffsets.push_back(left);
		blockOffsets.push_back(down);
		blockOffsets.push_back(right);
		blockOffsets.push_back(downRight);
		blockOffsets.push_back(center);

		if (isInverted)
		{
			blockOffsets.clear();
			blockOffsets.push_back(left);
			blockOffsets.push_back(up);
			blockOffsets.push_back(right);
			blockOffsets.push_back(upRight);
			blockOffsets.push_back(center);
		}

		createPlayer(registry, blockOffsets, green);
	}

	void CreateSShape(entt::registry& registry, bool isInverted = false) {

		std::vector<GW::MATH::GVECTORF> blockOffsets;
		blockOffsets.push_back(left);
		blockOffsets.push_back(down);
		blockOffsets.push_back(downRight);
		blockOffsets.push_back(rightTwiceDown);
		blockOffsets.push_back(center);

		if (isInverted)
		{
			blockOffsets.clear();
			blockOffsets.push_back(right);
			blockOffsets.push_back(down);
			blockOffsets.push_back(downLeft);
			blockOffsets.push_back(leftTwiceDown);
			blockOffsets.push_back(center);
		}
		createPlayer(registry, blockOffsets, lime);
	}

	void CreateTShape(entt::registry& registry) {

		std::vector<GW::MATH::GVECTORF> blockOffsets;
		blockOffsets.push_back(upTwiceRight);
		blockOffsets.push_back(upTwiceLeft);
		blockOffsets.push_back(upTwice);
		blockOffsets.push_back(up);
		blockOffsets.push_back(center);

		createPlayer(registry, blockOffsets, cyan);
	}

	void CreateUShape(entt::registry& registry) {

		std::vector<GW::MATH::GVECTORF> blockOffsets;
		blockOffsets.push_back(upLeft);
		blockOffsets.push_back(left);
		blockOffsets.push_back(right);
		blockOffsets.push_back(upRight);
		blockOffsets.push_back(center);

		createPlayer(registry, blockOffsets, blue);
	}

	void CreateVShape(entt::registry& registry) {

		std::vector<GW::MATH::GVECTORF> blockOffsets;
		blockOffsets.push_back(left);
		blockOffsets.push_back(leftTwice);
		blockOffsets.push_back(center);
		blockOffsets.push_back(down);
		blockOffsets.push_back(downTwice);

		createPlayer(registry, blockOffsets, darkBlue);
	}

	void CreateWShape(entt::registry& registry) {

		std::vector<GW::MATH::GVECTORF> blockOffsets;
		blockOffsets.push_back(up);
		blockOffsets.push_back(upLeft);
		blockOffsets.push_back(center);
		blockOffsets.push_back(right);
		blockOffsets.push_back(downRight);

		createPlayer(registry, blockOffsets, purple);
	}

	void CreateXShape(entt::registry& registry) {

		std::vector<GW::MATH::GVECTORF> blockOffsets;
		blockOffsets.push_back(up);
		blockOffsets.push_back(left);
		blockOffsets.push_back(center);
		blockOffsets.push_back(right);
		blockOffsets.push_back(down);

		createPlayer(registry, blockOffsets, red);
	}

	void CreateYShape(entt::registry& registry, bool isInverted = false) {

		std::vector<GW::MATH::GVECTORF> blockOffsets;
		blockOffsets.push_back(left);
		blockOffsets.push_back(down);
		blockOffsets.push_back(center);
		blockOffsets.push_back(right);
		blockOffsets.push_back(rightTwice);

		if (isInverted)
		{
			blockOffsets.clear();
			blockOffsets.push_back(left);
			blockOffsets.push_back(up);
			blockOffsets.push_back(center);
			blockOffsets.push_back(right);
			blockOffsets.push_back(rightTwice);
		}

		createPlayer(registry, blockOffsets, gray);
	}

	void CreateZShape(entt::registry& registry, bool isInverted = false) {

		std::vector<GW::MATH::GVECTORF> blockOffsets;
		blockOffsets.push_back(left);
		blockOffsets.push_back(upLeft);
		blockOffsets.push_back(center);
		blockOffsets.push_back(right);
		blockOffsets.push_back(downRight);

		if (isInverted)
		{
			blockOffsets.clear();
			blockOffsets.push_back(left);
			blockOffsets.push_back(downLeft);
			blockOffsets.push_back(center);
			blockOffsets.push_back(right);
			blockOffsets.push_back(upRight);
		}

		createPlayer(registry, blockOffsets, white);
	}

	int CreateShape(entt::registry& registry)
	{
		srand(time(NULL));

		int shapeToCreate = static_cast<ShapeType>(rand() % 12);
		bool inverted = rand() % 2;
		int NextShape = rand() % 12;
		switch (shapeToCreate) {
		case I: CreateIShape(registry); break;
		case J: CreateJShape(registry, inverted); break;
		case L: CreateLShape(registry, inverted); break;
		case P: CreatePShape(registry, inverted); break;
		case S: CreateSShape(registry, inverted); break;
		case T: CreateTShape(registry); break;
		case U: CreateUShape(registry); break;
		case V: CreateVShape(registry); break;
		case W: CreateWShape(registry); break;
		case X: CreateXShape(registry); break;
		case Y: CreateYShape(registry, inverted); break;
		case Z: CreateZShape(registry, inverted); break;
		}
		return NextShape;
	}

	int CreateShape(entt::registry& registry, int shapeToCreate)
	{
		srand(time(NULL));

		int NextShape = static_cast<ShapeType>(rand() % 12);
		bool inverted = rand() % 2;
		switch (shapeToCreate) {
		case I: CreateIShape(registry); break;
		case J: CreateJShape(registry, inverted); break;
		case L: CreateLShape(registry, inverted); break;
		case P: CreatePShape(registry, inverted); break;
		case S: CreateSShape(registry, inverted); break;
		case T: CreateTShape(registry); break;
		case U: CreateUShape(registry); break;
		case V: CreateVShape(registry); break;
		case W: CreateWShape(registry); break;
		case X: CreateXShape(registry); break;
		case Y: CreateYShape(registry, inverted); break;
		case Z: CreateZShape(registry, inverted); break;
		}
		return NextShape;
	}



	// Display I shape
	void CreateDisplayIShape(entt::registry& registry) {
		std::vector<GW::MATH::GVECTORF> blockOffsets = {
			Top1Left2, Top1Left1, Top1Mid, Top1Right1, Top1Right2
		};
		createDisplay(registry, blockOffsets, pink);
	}

	// Display J shape
	void CreateDisplayJShape(entt::registry& registry) {
		std::vector<GW::MATH::GVECTORF> blockOffsets = {
			MidLeft1, Bot1Mid, MidRight1, Top1Left1, MidMid
		};
		createDisplay(registry, blockOffsets, orange);
	}

	// Display L shape
	void CreateDisplayLShape(entt::registry& registry) {
		std::vector<GW::MATH::GVECTORF> blockOffsets = {
			Top2Mid, Top1Mid, MidMid, Bot1Mid, Bot1Right1
		};
		createDisplay(registry, blockOffsets, yellow);
	}

	// Display P shape
	void CreateDisplayPShape(entt::registry& registry) {
		std::vector<GW::MATH::GVECTORF> blockOffsets = {
			MidLeft1, Bot1Mid, MidRight1, Bot1Right1, MidMid
		};
		createDisplay(registry, blockOffsets, green);
	}

	// Display S shape
	void CreateDisplaySShape(entt::registry& registry) {
		std::vector<GW::MATH::GVECTORF> blockOffsets = {
			MidMid,MidRight1,MidRight2,Top1Mid,Top1Left1
		};
		createDisplay(registry, blockOffsets, lime);
	}

	// Display T shape
	void CreateDisplayTShape(entt::registry& registry) {
		std::vector<GW::MATH::GVECTORF> blockOffsets = {
			Top1Mid, Top1Left1, MidMid, Top1Right1, Bot1Mid
		};
		createDisplay(registry, blockOffsets, cyan);
	}

	// Display U shape
	void CreateDisplayUShape(entt::registry& registry) {
		std::vector<GW::MATH::GVECTORF> blockOffsets = {
			MidLeft1, Top1Left1, Top1Right1, MidRight1, MidMid
		};
		createDisplay(registry, blockOffsets, blue);
	}

	// Display V shape
	void CreateDisplayVShape(entt::registry& registry) {
		std::vector<GW::MATH::GVECTORF> blockOffsets = {
			Top2Left2, Top2Left1, Top2Mid, Top1Mid, MidMid
		};
		createDisplay(registry, blockOffsets, darkBlue);
	}

	// Display W shape
	void CreateDisplayWShape(entt::registry& registry) {
		std::vector<GW::MATH::GVECTORF> blockOffsets = {
			Top1Mid, Top1Left1, MidMid, Bot1Right1, MidRight1
		};
		createDisplay(registry, blockOffsets, purple);
	}

	// Display X shape
	void CreateDisplayXShape(entt::registry& registry) {
		std::vector<GW::MATH::GVECTORF> blockOffsets = {
			Top1Mid, MidLeft1, MidMid, MidRight1, Bot1Mid
		};
		createDisplay(registry, blockOffsets, red);
	}

	// Display Y shape
	void CreateDisplayYShape(entt::registry& registry) {
		std::vector<GW::MATH::GVECTORF> blockOffsets = {
			MidLeft1, Bot1Mid, MidMid, MidRight1, MidRight2
		};
		createDisplay(registry, blockOffsets, gray);
	}

	// Display Z shape
	void CreateDisplayZShape(entt::registry& registry) {
		std::vector<GW::MATH::GVECTORF> blockOffsets = {
			Top1Left1, MidLeft1, MidMid, Bot1Right1, MidRight1
		};
		createDisplay(registry, blockOffsets, white);
	}


	int CreateDisplayShape(entt::registry& registry, int NextShape)
	{
		srand(time(NULL));

		int shapeToCreate = static_cast<ShapeType>(rand() % 12);
		bool inverted = rand() % 2;
		switch (NextShape) {
		case I: CreateDisplayIShape(registry); break;
		case J: CreateDisplayJShape(registry); break;
		case L: CreateDisplayLShape(registry); break;
		case P: CreateDisplayPShape(registry); break;
		case S: CreateDisplaySShape(registry); break;
		case T: CreateDisplayTShape(registry); break;
		case U: CreateDisplayUShape(registry); break;
		case V: CreateDisplayVShape(registry); break;
		case W: CreateDisplayWShape(registry); break;
		case X: CreateDisplayXShape(registry); break;
		case Y: CreateDisplayYShape(registry); break;
		case Z: CreateDisplayZShape(registry); break;
		}

		return shapeToCreate;
	}

}
