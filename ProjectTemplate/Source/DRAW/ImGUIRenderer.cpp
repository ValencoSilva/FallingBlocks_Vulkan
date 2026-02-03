#include "ImGUIRenderer.h"


ImGUIRendere::ImGUIRendere(){};
ImGUIRendere::~ImGUIRendere(){};





bool isMouseControlledByImGUI() {

    ImGuiIO& io = ImGui::GetIO();

    bool ret = io.WantCaptureMouse;

    return ret;
}


 void ImGUIRendere::Init(VkDevice device) {
	
     
	 CreateDescriptorPool(device);



 }

 void ImGUIRendere::CreateDescriptorPool(VkDevice device){

     // Pool sizes for ImGui's needs (based on their example)
     VkDescriptorPoolSize pool_sizes[] = {
         { VK_DESCRIPTOR_TYPE_SAMPLER, 1000 },
         { VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1000 },
         { VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE, 1000 },
         { VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 1000 },
         { VK_DESCRIPTOR_TYPE_UNIFORM_TEXEL_BUFFER, 1000 },
         { VK_DESCRIPTOR_TYPE_STORAGE_TEXEL_BUFFER, 1000 },
         { VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, 1000 },
         { VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1000 },
         { VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC, 1000 },
         { VK_DESCRIPTOR_TYPE_STORAGE_BUFFER_DYNAMIC, 1000 },
         { VK_DESCRIPTOR_TYPE_INPUT_ATTACHMENT, 1000 }
     };

     VkDescriptorPoolCreateInfo pool_info = {};
     pool_info.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO;
     pool_info.flags = VK_DESCRIPTOR_POOL_CREATE_FREE_DESCRIPTOR_SET_BIT;
     pool_info.maxSets = 1000 * IM_ARRAYSIZE(pool_sizes); // IM_ARRAYSIZE defined as (int)(sizeof(pool_sizes)/sizeof(pool_sizes[0]))
     pool_info.poolSizeCount = static_cast<uint32_t>(sizeof(pool_sizes) / sizeof(pool_sizes[0]));
     pool_info.pPoolSizes = pool_sizes;

   
     if (vkCreateDescriptorPool(device, &pool_info, nullptr, &m_descriptorPool) != VK_SUCCESS) {
         throw std::runtime_error("Failed to create ImGui descriptor pool!");
     }
     else 
         printf("vkCreateDescriptorPool: %p, result: %d\n", (void*)m_descriptorPool);
     
 }


 void ImGUIRendere::InitImGUI(
     VkInstance instance,
     VkPhysicalDevice physicalDevice,
     VkDevice device,
     uint32_t queueFamily,
     VkQueue queue,
     VkRenderPass renderPass,
     int minImageCount,
     int imageCount,
     VkCommandBuffer fontUploadCmdBuffer
 ) {
     ImGui::CreateContext();
     ImGuiIO& IO = ImGui::GetIO();
     IO.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
     IO.ConfigFlags |= ImGuiConfigFlags_NavEnableSetMousePos;
     ImGui::StyleColorsClassic();

     ImGui_ImplVulkan_InitInfo init_info = {};
     init_info.Instance = instance;
     init_info.PhysicalDevice = physicalDevice;
     init_info.Device = device;
     init_info.QueueFamily = queueFamily;
     init_info.Queue = queue;
     init_info.PipelineCache = VK_NULL_HANDLE;
     init_info.DescriptorPool = m_descriptorPool;
     init_info.Allocator = nullptr;
     init_info.MinImageCount = minImageCount;
     init_info.ImageCount = imageCount;
     init_info.RenderPass = renderPass;

     ImGuiStyle& style = ImGui::GetStyle();
     style.WindowRounding = 10.0f;
     style.FramePadding = ImVec2(10, 6);
     style.Colors[ImGuiCol_WindowBg] = ImVec4(0.1f, 0.1f, 0.2f, 1.0f);

     ImGui_ImplVulkan_Init(&init_info);
 }

 void ImGUIRendere::Destory(VkDevice device) {
    
     ImGui_ImplVulkan_Shutdown();

     if (m_descriptorPool != VK_NULL_HANDLE) {
         vkDestroyDescriptorPool(device, m_descriptorPool, nullptr);
         printf("vkDestroyDescriptorPool: %p\n", (void*)m_descriptorPool);
         m_descriptorPool = VK_NULL_HANDLE;
     }
    
     ImGui::DestroyContext();


 }
 void ImGUIRendere::MenuInputs(entt::registry& registry)
 {
     ImGuiIO& io = ImGui::GetIO();
     UTIL::Input input = registry.ctx().get<UTIL::Input>();

     // Mouse position
     float mouseX = 0, mouseY = 0;
     input.immediateInput.GetMousePosition(mouseX, mouseY);
     io.AddMousePosEvent(mouseX, mouseY);

     // Mouse buttons
     float leftDown = 0, rightDown = 0, middleDown = 0;
     ENABLE_MOUSE_INPUT;
     input.immediateInput.GetState(G_BUTTON_LEFT, leftDown);
     input.immediateInput.GetState(G_BUTTON_RIGHT, rightDown);
   
     io.AddMouseButtonEvent(0, leftDown != 0.0f);
     io.AddMouseButtonEvent(1, rightDown != 0.0f);
     io.AddMouseButtonEvent(2, middleDown != 0.0f);

     // Mouse wheel (using button-like events)
     float wheelUp = 0, wheelDown = 0;
     input.immediateInput.GetState(G_MOUSE_SCROLL_UP, wheelUp);
     input.immediateInput.GetState(G_MOUSE_SCROLL_DOWN, wheelDown);
     float wheelDelta = (wheelUp != 0.0f ? 1.0f : 0.0f) - (wheelDown != 0.0f ? 1.0f : 0.0f);
     io.AddMouseWheelEvent(0.0f, wheelDelta);

     // Keyboard (A-Z example)
     for (int key = G_KEY_A; key <= G_KEY_Z; ++key) {
         float down = 0;
         input.immediateInput.GetState(key, down);
         ImGuiKey imguiKey = static_cast<ImGuiKey>(ImGuiKey_A + (key - G_KEY_A));
         io.AddKeyEvent(imguiKey, down != 0.0f);
     }

     // Modifiers
     float ctrl = 0, shift = 0, alt = 0;
     input.immediateInput.GetState(G_KEY_LEFTCONTROL, ctrl);
     input.immediateInput.GetState(G_KEY_LEFTSHIFT, shift);
     input.immediateInput.GetState(G_KEY_LEFTALT, alt);
     io.AddKeyEvent(ImGuiKey_ModCtrl, ctrl != 0.0f);
     io.AddKeyEvent(ImGuiKey_ModShift, shift != 0.0f);
     io.AddKeyEvent(ImGuiKey_ModAlt, alt != 0.0f);
 }