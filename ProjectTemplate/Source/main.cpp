// main entry point for the application
// enables components to define their behaviors locally in an .hpp file
#include "CCL.h"
#include "UTIL/Utilities.h"
// include all components, tags, and systems used by this program
#include "DRAW/DrawComponents.h"
#include "GAME/GameComponents.h"
#include "APP/Window.hpp"
//#include "UTIL/UserInterface.h"
#include "DRAW/ImGUIRenderer.h"
#include <fstream>
#include <filesystem>

#define IMGUI_DEFINE_MATH_OPERATORS





// Local routines for specific application behavior
void GraphicsBehavior(entt::registry& registry);
void GameplayBehavior(entt::registry& registry);
void MainLoopBehavior(entt::registry& registry);

// Architecture is based on components/entities pushing updates to other components/entities (via "patch" function)
int main()
{
	std::string highscoreFile = "highscore.txt";




	const char* debugLayers[] = {
  "VK_LAYER_KHRONOS_validation", // standard validation layer
	};
	const char* setting_debug_action[] = { // debug actions for the validation layer
	  "VK_DBG_LAYER_ACTION_LOG_MSG",
	  "VK_DBG_LAYER_ACTION_DEBUG_OUTPUT",
	  "VK_DBG_LAYER_ACTION_BREAK"
	};
	const VkLayerSettingEXT lyr_sett = { // extended settings for the validation layer
		debugLayers[0], "debug_action", VK_LAYER_SETTING_TYPE_STRING_EXT,
		static_cast<uint32_t>(std::size(setting_debug_action)), setting_debug_action
	};
	
	

	// All components, tags, and systems are stored in a single registry
	entt::registry registry;	

	// initialize the ECS Component Logic
	CCL::InitializeComponentLogic(registry);

	// Seed the rand
	unsigned int time = std::chrono::steady_clock::now().time_since_epoch().count();
	srand(time);

	std::ifstream getAudio;
	getAudio.open("../Audio/SavedAudioLevel.txt");
	float audioLevel = 0;
	getAudio >> audioLevel;
	getAudio.close();

	if (audioLevel == 0) {
		audioLevel = 0.1f;
	}

	registry.ctx().emplace<UTIL::Config>();
	registry.ctx().emplace<DRAW::ModelManager>();
	registry.ctx().emplace<GAME::GameState>(GAME::GameState::MAIN_MENU);
	registry.ctx().emplace<GAME::AudioLevel>(audioLevel);
	registry.ctx().emplace<GAME::Score>();
	registry.ctx().emplace<GAME::FrenzyMode>();

	std::vector<int>& scores = registry.ctx().get<GAME::Score>().high;

	// Check if file exists, if not, create it and write 5 zeros
	if (!std::filesystem::exists(highscoreFile)) {
		std::ofstream ofs(highscoreFile);
		for (int i = 0; i < 5; i++) {
			ofs << 0 << '\n';
			scores.push_back(0);
		}
	}
	else {
		std::ifstream ifs(highscoreFile);
		int value;
		while (ifs >> value && scores.size() < 5) {
			scores.push_back(value);
		}

		// In case the file had fewer than 5 entries, pad with zeros
		while (scores.size() < 5) {
			scores.push_back(0);
		}
	}





	GraphicsBehavior(registry); // create windows, surfaces, and renderers
	GameplayBehavior(registry); // create entities and components for gameplay
	MainLoopBehavior(registry); // update windows and input

	// clear all entities and components from the registry
	// invokes on_destroy() for all components that have it
	// registry will still be intact while this is happening
	 // Find the entity/entities with VulkanRenderer
	auto view = registry.view<DRAW::VulkanRenderer>();
	for (auto entity : view) {
		// Manually run cleanup in correct order
		registry.remove<DRAW::VulkanRenderer>(entity);
	}

	registry.clear(); 

	return 0; // now destructors will be called for all components
}



// This function will be called by the main loop to update the graphics
// It will be responsible for loading the Level, creating the VulkanRenderer, and all VulkanInstances
void GraphicsBehavior(entt::registry& registry)
{
	std::shared_ptr<const GameConfig> config = registry.ctx().get<UTIL::Config>().gameConfig;

	// Add an entity to handle all the graphics data
	auto display = registry.create();

	std::string levelFile = (*config).at("Level1").at("levelFile").as<std::string>();
	std::string modelPath = (*config).at("Level1").at("modelPath").as<std::string>();
	// TODO: Emplace CPULevel. Placing here to reduce occurrence of a json race condition crash
	registry.emplace<DRAW::CPULevel>(display, DRAW::CPULevel{ levelFile, modelPath });

	// Emplace and initialize Window component
	int windowWidth = (*config).at("Window").at("width").as<int>();
	int windowHeight = (*config).at("Window").at("height").as<int>();
	int startX = (*config).at("Window").at("xstart").as<int>();
	int startY = (*config).at("Window").at("ystart").as<int>();

	registry.emplace<APP::Window>(display,
		APP::Window{ startX, startY, windowWidth, windowHeight, GW::SYSTEM::GWindowStyle::WINDOWEDBORDERED, "Fallin' Blocks"});

	// Create the input
	auto& input =  registry.ctx().emplace<UTIL::Input>();
	auto& window = registry.get<GW::SYSTEM::GWindow>(display);
	input.bufferedInput.Create(window);
	input.immediateInput.Create(window);
	input.gamePads.Create();
	auto& pressEvents = registry.ctx().emplace<GW::CORE::GEventCache>();
	pressEvents.Create(32);
	input.bufferedInput.Register(pressEvents);
	input.gamePads.Register(pressEvents);

	// Create a transient component to initialize the Renderer
	std::string vertShader = (*config).at("Shaders").at("vertex").as<std::string>();
	std::string pixelShader = (*config).at("Shaders").at("pixel").as<std::string>();
	registry.emplace<DRAW::VulkanRendererInitialization>(display,
		DRAW::VulkanRendererInitialization{ 
			vertShader, pixelShader,
			{ {0.2f, 0.2f, 0.25f, 1} } , { 1.0f, 0u }, 75.f, 0.1f, 100.0f });
	registry.emplace<DRAW::VulkanRenderer>(display);
	
	// TODO : Emplace GPULevel
	registry.emplace<DRAW::GPULevel>(display);

	// Register for Vulkan clean up
	GW::CORE::GEventResponder shutdown;
	shutdown.Create([&](const GW::GEvent& e) {
		GW::GRAPHICS::GVulkanSurface::Events event;
		GW::GRAPHICS::GVulkanSurface::EVENT_DATA data;
		if (+e.Read(event, data) && event == GW::GRAPHICS::GVulkanSurface::Events::RELEASE_RESOURCES) {
			registry.clear<DRAW::VulkanRenderer>();
		}
		});
	registry.get<DRAW::VulkanRenderer>(display).vlkSurface.Register(shutdown);
	registry.emplace<GW::CORE::GEventResponder>(display, shutdown.Relinquish());

	// Create a camera and emplace it
	GW::MATH::GMATRIXF initialCamera;
	GW::MATH::GVECTORF translate = { 0.0f, 45.0f, 0.0f }; // move camera directly above
	GW::MATH::GVECTORF lookat = { 0.0f, 0.0f, 0.0f }; // look at the origin
	GW::MATH::GVECTORF up = { 0.0f, 0.0f, 1.0f }; // Z axis as up
	GW::MATH::GMatrix::TranslateGlobalF(initialCamera, translate, initialCamera);
	GW::MATH::GMatrix::LookAtLHF(translate, lookat, up, initialCamera);
	// Inverse to turn it into a camera matrix, not a view matrix. This will let us do
	// camera manipulation in the component easier
	GW::MATH::GMatrix::InverseF(initialCamera, initialCamera);
	registry.emplace<DRAW::Camera>(display,
		DRAW::Camera{ initialCamera });

	// 5. --- ImGui Vulkan integration ---
   // After your Vulkan renderer is fully initialized and you have access to these Vulkan handles:
   // (These are just example variable names, adapt as needed)
	auto& vulkanRenderer = registry.get<DRAW::VulkanRenderer>(display);

	VkDevice device = vulkanRenderer.device;
	VkPhysicalDevice physDevice = vulkanRenderer.physicalDevice;
	VkRenderPass renderPass = vulkanRenderer.renderPass;
	VkInstance instance = vulkanRenderer.instance;
	VkQueue queue = vulkanRenderer.graphicsQueue;
	uint32_t queueFamily = vulkanRenderer.graphicsQueueFamily;

	unsigned int imageCount = vulkanRenderer.imageCount;
	int minImageCount = vulkanRenderer.minImageCount;

	// Allocate a one-time command buffer for ImGui font upload
	VkCommandBufferAllocateInfo allocInfo{};
	allocInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
	allocInfo.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
	allocInfo.commandPool = vulkanRenderer.commandPool;
	allocInfo.commandBufferCount = 1;

	VkCommandBuffer fontUploadCmdBuffer;
	vkAllocateCommandBuffers(device, &allocInfo, &fontUploadCmdBuffer);

	// Begin recording
	VkCommandBufferBeginInfo beginInfo{};
	beginInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
	beginInfo.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
	vkBeginCommandBuffer(fontUploadCmdBuffer, &beginInfo);

	// Now pass everything to ImGui's init
	auto& imguiRenderer = registry.ctx().emplace<ImGUIRendere>();
	imguiRenderer.Init(device);
	imguiRenderer.InitImGUI(
		instance,
		physDevice,
		device,
		queueFamily,
		queue,
		renderPass,
		minImageCount,
		imageCount,
		fontUploadCmdBuffer
	);
}

void GameplayBehavior(entt::registry& registry)
{
	entt::entity GameplayManager = registry.create();
	registry.emplace<GAME::GameManager>(GameplayManager);

	//Sets up the audio system
	using namespace GW::AUDIO;
	GAudio& gameAudio = registry.ctx().emplace<GAudio>();
	float& audio = registry.ctx().get<GAME::AudioLevel>().value;
	if (gameAudio.Create() != GW::GReturn::SUCCESS)
	{
		std::cerr << "Failed to initialize audio system." << std::endl;
	}

	//Test the volume and set to appropriate levels during testing

	gameAudio.SetMasterVolume(audio);

	//Sets up the music system //currently the level music
	GMusic& music = registry.ctx().emplace<GMusic>();

	GW::GReturn capture = music.Create("../Audio/MainMenuMusic.wav", gameAudio);
	if (capture != GW::GReturn::SUCCESS)
	{
		std::cerr << "Failed to initialize music system." << std::endl;

		if (capture == GW::GReturn::FAILURE)
		{
			std::cerr << "GReturn == Failed." << std::endl;
		}
		else if (capture == GW::GReturn::FILE_NOT_FOUND)
		{
			std::cerr << "File not found." << std::endl;
		}
	}

	//This is a tool to ensure that music will not loop over itself when checking game states
	char* currentMusicFile = "../Audio/MainMenuMusic.wav";
	registry.ctx().emplace<GAME::BlockGameMusic>(currentMusicFile).currentMusic;

	//Currently plays on startup //Move to Game start when fixed
	//Starts the music on a loop
	if (music.Play(true) != GW::GReturn::SUCCESS)
	{
		std::cerr << "Failed to play music." << std::endl;
	}

	auto& sounds = registry.ctx().emplace<GAME::SoundBank>();
	sounds.moveSound.Create("../Audio/MoveSound.wav", gameAudio);
	sounds.invalidMoveSound.Create("../Audio/badMove.wav", gameAudio);
	sounds.landSound.Create("../Audio/LandSound.wav", gameAudio);
	sounds.clearLineSound.Create("../Audio/ClearLineSound.wav", gameAudio);
	sounds.victorySound.Create("../Audio/VictorySound.wav", gameAudio);
	sounds.loseGameSound.Create("../Audio/LoseGameSound.wav", gameAudio);
	sounds.powerPickupSound.Create("../Audio/PowerPickupSound.wav", gameAudio);

	GSound& moveSound = registry.ctx().emplace<GSound>();
	if (moveSound.Create("../Audio/MoveSound.wav", gameAudio) != GW::GReturn::SUCCESS) 
	{
		std::cerr << "Failed to load move sound." << std::endl;
	}

	music.Play(true);

}



// This function will be called by the main loop to update the main loop
// It will be responsible for updating any created windows and handling any input
void MainLoopBehavior(entt::registry& registry)
{	
	// main loop
	int closedCount; // count of closed windows
	auto winView = registry.view<APP::Window>(); // for updating all windows
	auto& deltaTime = registry.ctx().emplace<UTIL::DeltaTime>().dtSec;
	bool shouldQuit = false;

	GW::AUDIO::GAudio& gameAudio = registry.ctx().emplace< GW::AUDIO::GAudio>();

	// for updating all windows
	do {
		gameAudio.SetMasterVolume(registry.ctx().get<GAME::AudioLevel>().value);
		auto& gameState = registry.ctx().get<GAME::GameState>();
		// Set the delta time
		static auto start = std::chrono::steady_clock::now();
		double elapsed = std::chrono::duration<double>(
			std::chrono::steady_clock::now() - start).count();
		start = std::chrono::steady_clock::now();
		// Cap delta time to min 30 fps. This will prevent too much time from simulating when dragging the window
		if(elapsed > 1.0 / 30.0)
		{
			elapsed = 1.0 / 30.0;
		}
		deltaTime = elapsed;

		// TODO : Update Game

		if (gameState == GAME::GameState::MAIN_MENU) {
			
		}
		else if (gameState == GAME::GameState::PLAYING || gameState == GAME::GameState::GAME_OVER) {
			// Normal gameplay update
			auto& manager = registry.view<GAME::GameManager>();
			for (auto ent : manager) {
				registry.patch<GAME::GameManager>(ent);
			}
		}
		else if (gameState == GAME::GameState::GAME_OVER) {
		
		}
		else if (gameState == GAME::GameState::QUIT) {
			 shouldQuit = true;
		}


		closedCount = 0;
		// find all Windows that are not closed and call "patch" to update them
		for (auto entity : winView) {
			if (registry.any_of<APP::WindowClosed>(entity))
				++closedCount;
			else
				registry.patch<APP::Window>(entity); // calls on_update()
		}
	} while (!shouldQuit && winView.size() != closedCount); // exit when all windows are closed
}
