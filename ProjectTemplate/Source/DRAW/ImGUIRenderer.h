#include "../IMGUI/imgui.h"
#include "../IMGUI/imgui_impl_vulkan.h"
#include "../IMGUI/imgui_impl_glfw.h"
#include "../DRAW/DrawComponents.h"
#include "../GAME/GameComponents.h"
#include "../UTIL/Utilities.h"
#include "../CCL.h"


//#include "GameInput.h"
#include <vector>



class ImGUIRendere {
public:

	ImGUIRendere();
	~ImGUIRendere();

	void Init(VkDevice device);
	void Destroy();

	void InitImGUI(VkInstance instance,
		VkPhysicalDevice physicalDevice,
		VkDevice device,
		uint32_t queueFamily,
		VkQueue queue,
		VkRenderPass renderPass,
		int minImageCount,
		int imageCount,
		VkCommandBuffer fontUploadCmdBuffer);

	int GetWindowWidth();
	int GetWindowHeight();

	void MenuInputs(entt::registry& registry);
	void Destory(VkDevice device);
private:

	void CreateDescriptorPool(VkDevice device);




	

	int m_framebufferWidth = 100;
	int m_framebufferHeight = 100;

	std::vector<VkCommandBuffer>m_cmdBufs;
	VkDescriptorPool m_descriptorPool = NULL;
};