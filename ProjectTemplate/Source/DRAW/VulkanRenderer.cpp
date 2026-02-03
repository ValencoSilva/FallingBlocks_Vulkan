#include "DrawComponents.h"
#include "../CCL.h"
#include <cstdlib>
// component dependencies
#include "./Utility/FileIntoString.h"
// IMGUI includes
#define IMGUI_DEFINE_MATH_OPERATORS
#include "../IMGUI/imgui.h"
#include "../IMGUI/imgui_impl_vulkan.h"
#include "../IMGUI/imgui_impl_glfw.h"
#include "../UTIL/UserInterface.h"
#include "ImGUIRenderer.h"
#include "../GAME/GameComponents.h"
//[*]
#include "../UTIL/Utilities.h"

#define STB_IMAGE_IMPLEMENTATION
#include "../IMGUI/stb_image.h"


#include "shaderc/shaderc.h" // needed for compiling shaders at runtime
#ifdef _WIN32 // must use MT platform DLL libraries on windows
#pragma comment(lib, "shaderc_combined.lib") 
#endif



namespace DRAW
{
	//*** HELPER METHODS ***//


	UserInterface ui;

	int WindowWidth = 100;
	int WindowHeight = 100;

	const char* clockArt =
		"  .--. \n"
		" /12 /\\\n"
		"| o / |\n"
		"|  /  |\n"
		" \\_/--'\n"
		"   |   \n"
		"   v   \n";
	
	bool MenuCleared = false;
	bool StartShutDown = false;
	//ImGUIRendere myRenderer;
	ImTextureID mainMenuTexture = NULL;

	int menuImgWidth = 0, menuImgHeight = 0;

	// Texture resources for the menu background
	static VkImage bgImage = VK_NULL_HANDLE;
	static VkDeviceMemory bgImageMemory = VK_NULL_HANDLE;
	static VkImageView bgImageView = VK_NULL_HANDLE;
	static VkSampler bgSampler = VK_NULL_HANDLE;
	
	GAME::GameState LastState;



	const char* Titlepath = "../Menus/Falling blocks Title card.png";
	const char* Icon = "../Menus/slowed icon.png";

	static int currentLevel = 1;
	static const int LEVEL_2_SCORE = 5000;
	static const int LEVEL_3_SCORE = 10000;

	VkViewport CreateViewportFromWindowDimensions(unsigned int windowWidth, unsigned int windowHeight)
	{
		VkViewport retval = {};
		retval.x = 0;
		retval.y = 0;
		retval.width = static_cast<float>(windowWidth);
		retval.height = static_cast<float>(windowHeight);
		retval.minDepth = 0;
		retval.maxDepth = 1;
		return retval;
	}

	VkRect2D CreateScissorFromWindowDimensions(unsigned int windowWidth, unsigned int windowHeight)
	{
		VkRect2D retval = {};
		retval.offset.x = 0;
		retval.offset.y = 0;
		retval.extent.width = windowWidth;
		retval.extent.height = windowHeight;
		return retval;
	}

	void InitializeDescriptors(entt::registry& registry, entt::entity entity)
	{
		auto& vulkanRenderer = registry.get<VulkanRenderer>(entity);

		unsigned int frameCount;
		vulkanRenderer.vlkSurface.GetSwapchainImageCount(frameCount);
		vulkanRenderer.descriptorSets.resize(frameCount);

#pragma region Descriptor Layout
		VkDescriptorSetLayoutBinding layoutBinding[2] = {};
		layoutBinding[0].descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
		layoutBinding[0].descriptorCount = 1;
		layoutBinding[0].stageFlags = VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT;
		layoutBinding[0].binding = 0;
		layoutBinding[0].pImmutableSamplers = nullptr;
		
		layoutBinding[1].descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;
		layoutBinding[1].descriptorCount = 1;
		layoutBinding[1].stageFlags = VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT;
		layoutBinding[1].binding = 1;
		layoutBinding[1].pImmutableSamplers = nullptr;

		VkDescriptorSetLayoutCreateInfo setCreateInfo = {};
		setCreateInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO;
		setCreateInfo.bindingCount = 2;
		setCreateInfo.pBindings = layoutBinding;
		setCreateInfo.flags = 0;
		setCreateInfo.pNext = nullptr;
		vkCreateDescriptorSetLayout(vulkanRenderer.device, &setCreateInfo, nullptr, &vulkanRenderer.descriptorLayout);
#pragma endregion

#pragma region Descriptor Pool
		VkDescriptorPoolCreateInfo descriptorpool_create_info = {};
		descriptorpool_create_info.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO;
		VkDescriptorPoolSize descriptorpool_size[2] = {
			{ VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, frameCount },
			{ VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, frameCount }
		};
		descriptorpool_create_info.poolSizeCount = 2;
		descriptorpool_create_info.pPoolSizes = descriptorpool_size;
		descriptorpool_create_info.maxSets = frameCount;
		descriptorpool_create_info.flags = 0;
		descriptorpool_create_info.pNext = nullptr;
		vkCreateDescriptorPool(vulkanRenderer.device, &descriptorpool_create_info, nullptr, &vulkanRenderer.descriptorPool);
#pragma endregion

		

#pragma region Allocate Descriptor Sets
		VkDescriptorSetAllocateInfo allocateInfo = {};
		allocateInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO;
		allocateInfo.descriptorSetCount = 1;
		allocateInfo.descriptorPool = vulkanRenderer.descriptorPool;
		allocateInfo.pSetLayouts = &vulkanRenderer.descriptorLayout;
		allocateInfo.pNext = nullptr;
		for (int i = 0; i < frameCount; i++)
		{
			vkAllocateDescriptorSets(vulkanRenderer.device, &allocateInfo, &vulkanRenderer.descriptorSets[i]);
		}
#pragma endregion

		// Add the 2 buffers, this will create the initial buffers so we can finish building our descriptor set
		auto& storageBuffer = registry.emplace<VulkanGPUInstanceBuffer>(entity,
			VulkanGPUInstanceBuffer{16}); // Start with a reasonable size of elements. The Buffer will grow if it needs to later
		auto& uniformBuffer = registry.emplace<VulkanUniformBuffer>(entity);

		 
		for (int i = 0; i < frameCount; i++)
		{
			
			VkDescriptorBufferInfo uniformBufferInfo = { uniformBuffer.buffer[i], 0, VK_WHOLE_SIZE};
			VkWriteDescriptorSet uniformWrite = {};
			uniformWrite.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
			uniformWrite.dstSet = vulkanRenderer.descriptorSets[i];
			uniformWrite.dstBinding = 0; // 0 For the uniform buffer
			uniformWrite.descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
			uniformWrite.descriptorCount = 1;
			uniformWrite.pBufferInfo = &uniformBufferInfo;

			VkDescriptorBufferInfo storageBufferInfo = { storageBuffer.buffer[i], 0, VK_WHOLE_SIZE };
			VkWriteDescriptorSet storageWrite = {};
			storageWrite.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
			storageWrite.dstSet = vulkanRenderer.descriptorSets[i];
			storageWrite.dstBinding = 1; // 1 For the storage buffer
			storageWrite.descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;
			storageWrite.descriptorCount = 1;
			storageWrite.pBufferInfo = &storageBufferInfo;

			VkWriteDescriptorSet descriptorWrites[] = { uniformWrite, storageWrite };
			vkUpdateDescriptorSets(vulkanRenderer.device, 2, descriptorWrites, 0, nullptr);
		}

	}

	// Helper: Begin a single-use command buffer (record, submit, free).
	 VkCommandBuffer BeginSingleUseCommandBuffer(VkDevice device, VkCommandPool commandPool) {
		VkCommandBufferAllocateInfo allocInfo{ VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO };
		allocInfo.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
		allocInfo.commandPool = commandPool;
		allocInfo.commandBufferCount = 1;

		VkCommandBuffer cmd;
		vkAllocateCommandBuffers(device, &allocInfo, &cmd);

		VkCommandBufferBeginInfo beginInfo{ VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO };
		beginInfo.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
		vkBeginCommandBuffer(cmd, &beginInfo);
		return cmd;
	}

	 void EndSingleUseCommandBuffer(VkDevice device, VkCommandPool commandPool, VkQueue queue, VkCommandBuffer cmd) {
		vkEndCommandBuffer(cmd);
		VkSubmitInfo submitInfo{ VK_STRUCTURE_TYPE_SUBMIT_INFO };
		submitInfo.commandBufferCount = 1;
		submitInfo.pCommandBuffers = &cmd;
		vkQueueSubmit(queue, 1, &submitInfo, VK_NULL_HANDLE);
		vkQueueWaitIdle(queue);
		vkFreeCommandBuffers(device, commandPool, 1, &cmd);
	}

	// Helper: Find a memory type
	 uint32_t FindMemoryType(VkPhysicalDevice physicalDevice, uint32_t typeFilter, VkMemoryPropertyFlags properties) {
		VkPhysicalDeviceMemoryProperties memProperties;
		vkGetPhysicalDeviceMemoryProperties(physicalDevice, &memProperties);
		for (uint32_t i = 0; i < memProperties.memoryTypeCount; i++)
			if ((typeFilter & (1 << i)) && (memProperties.memoryTypes[i].propertyFlags & properties) == properties)
				return i;
		throw std::runtime_error("Failed to find suitable memory type!");
	}

	// Main upload function
	 ImTextureID UploadImGuiBackgroundTexture(
		 VkDevice device,
		 VkPhysicalDevice physicalDevice,
		 VkCommandPool commandPool,
		 VkQueue queue,
		 VkFormat format,
		 const char* path,
		 VkImage& outImage,
		 VkDeviceMemory& outImageMemory,
		 VkImageView& outImageView,
		 VkSampler& outSampler,
		 int& outWidth,
		 int& outHeight
	 ) {
		 int width, height, channels;
		 stbi_uc* pixels = stbi_load(path, &width, &height, &channels, STBI_rgb_alpha);
		 if (!pixels)
			 return NULL;
		 VkDeviceSize imageSize = width * height * 4;

		 // 1. Create staging buffer
		 VkBuffer stagingBuffer;
		 VkDeviceMemory stagingBufferMemory;
		 {
			 VkBufferCreateInfo bufferInfo{ VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO };
			 bufferInfo.size = imageSize;
			 bufferInfo.usage = VK_BUFFER_USAGE_TRANSFER_SRC_BIT;
			 bufferInfo.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
			 vkCreateBuffer(device, &bufferInfo, nullptr, &stagingBuffer);

			 VkMemoryRequirements memReq;
			 vkGetBufferMemoryRequirements(device, stagingBuffer, &memReq);

			 VkMemoryAllocateInfo allocInfo{ VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO };
			 allocInfo.allocationSize = memReq.size;
			 allocInfo.memoryTypeIndex = FindMemoryType(physicalDevice, memReq.memoryTypeBits, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);
			 vkAllocateMemory(device, &allocInfo, nullptr, &stagingBufferMemory);
			 vkBindBufferMemory(device, stagingBuffer, stagingBufferMemory, 0);

			 // Copy pixels
			 void* data;
			 vkMapMemory(device, stagingBufferMemory, 0, imageSize, 0, &data);
			 memcpy(data, pixels, (size_t)imageSize);
			 vkUnmapMemory(device, stagingBufferMemory);
		 }
		 stbi_image_free(pixels);

		 // 2. Create the image
		 VkImage textureImage;
		 VkDeviceMemory textureImageMemory;
		 {
			 VkImageCreateInfo imageInfo{ VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO };
			 imageInfo.imageType = VK_IMAGE_TYPE_2D;
			 imageInfo.extent.width = width;
			 imageInfo.extent.height = height;
			 imageInfo.extent.depth = 1;
			 imageInfo.mipLevels = 1;
			 imageInfo.arrayLayers = 1;
			 imageInfo.format = format;
			 imageInfo.tiling = VK_IMAGE_TILING_OPTIMAL;
			 imageInfo.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
			 imageInfo.usage = VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_SAMPLED_BIT;
			 imageInfo.samples = VK_SAMPLE_COUNT_1_BIT;
			 imageInfo.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
			 vkCreateImage(device, &imageInfo, nullptr, &textureImage);

			 VkMemoryRequirements memReq;
			 vkGetImageMemoryRequirements(device, textureImage, &memReq);
			 VkMemoryAllocateInfo allocInfo{ VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO };
			 allocInfo.allocationSize = memReq.size;
			 allocInfo.memoryTypeIndex = FindMemoryType(physicalDevice, memReq.memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
			 vkAllocateMemory(device, &allocInfo, nullptr, &textureImageMemory);
			 vkBindImageMemory(device, textureImage, textureImageMemory, 0);
		 }

		 // 3. Transition, copy, transition
		 {
			 VkCommandBuffer cmd = BeginSingleUseCommandBuffer(device, commandPool);

			 // a) UNDEFINED -> TRANSFER_DST_OPTIMAL
			 VkImageMemoryBarrier barrier{ VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER };
			 barrier.oldLayout = VK_IMAGE_LAYOUT_UNDEFINED;
			 barrier.newLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
			 barrier.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
			 barrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
			 barrier.image = textureImage;
			 barrier.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
			 barrier.subresourceRange.baseMipLevel = 0;
			 barrier.subresourceRange.levelCount = 1;
			 barrier.subresourceRange.baseArrayLayer = 0;
			 barrier.subresourceRange.layerCount = 1;
			 barrier.srcAccessMask = 0;
			 barrier.dstAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
			 vkCmdPipelineBarrier(
				 cmd,
				 VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT,
				 0, 0, nullptr, 0, nullptr, 1, &barrier);

			 // b) Copy buffer to image
			 VkBufferImageCopy region{};
			 region.bufferOffset = 0;
			 region.bufferRowLength = 0;
			 region.bufferImageHeight = 0;
			 region.imageSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
			 region.imageSubresource.mipLevel = 0;
			 region.imageSubresource.baseArrayLayer = 0;
			 region.imageSubresource.layerCount = 1;
			 region.imageOffset = { 0, 0, 0 };
			 region.imageExtent = { (uint32_t)width, (uint32_t)height, 1 };
			 vkCmdCopyBufferToImage(cmd, stagingBuffer, textureImage, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &region);

			 // c) TRANSFER_DST_OPTIMAL -> SHADER_READ_ONLY_OPTIMAL
			 barrier.oldLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
			 barrier.newLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
			 barrier.srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
			 barrier.dstAccessMask = VK_ACCESS_SHADER_READ_BIT;
			 vkCmdPipelineBarrier(
				 cmd,
				 VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT,
				 0, 0, nullptr, 0, nullptr, 1, &barrier);

			 EndSingleUseCommandBuffer(device, commandPool, queue, cmd);
		 }

		 // 4. Create image view
		 VkImageView textureImageView;
		 {
			 VkImageViewCreateInfo viewInfo{ VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO };
			 viewInfo.image = textureImage;
			 viewInfo.viewType = VK_IMAGE_VIEW_TYPE_2D;
			 viewInfo.format = format;
			 viewInfo.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
			 viewInfo.subresourceRange.baseMipLevel = 0;
			 viewInfo.subresourceRange.levelCount = 1;
			 viewInfo.subresourceRange.baseArrayLayer = 0;
			 viewInfo.subresourceRange.layerCount = 1;
			 vkCreateImageView(device, &viewInfo, nullptr, &textureImageView);
		 }

		 // 5. Create sampler
		 VkSampler textureSampler;
		 {
			 VkSamplerCreateInfo samplerInfo{ VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO };
			 samplerInfo.magFilter = VK_FILTER_LINEAR;
			 samplerInfo.minFilter = VK_FILTER_LINEAR;
			 samplerInfo.addressModeU = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
			 samplerInfo.addressModeV = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
			 samplerInfo.addressModeW = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
			 samplerInfo.anisotropyEnable = VK_FALSE;
			 samplerInfo.maxAnisotropy = 1.0f;
			 samplerInfo.borderColor = VK_BORDER_COLOR_INT_OPAQUE_BLACK;
			 samplerInfo.unnormalizedCoordinates = VK_FALSE;
			 samplerInfo.compareEnable = VK_FALSE;
			 samplerInfo.compareOp = VK_COMPARE_OP_ALWAYS;
			 samplerInfo.mipmapMode = VK_SAMPLER_MIPMAP_MODE_LINEAR;
			 samplerInfo.mipLodBias = 0.0f;
			 samplerInfo.minLod = 0.0f;
			 samplerInfo.maxLod = 0.0f;
			 vkCreateSampler(device, &samplerInfo, nullptr, &textureSampler);
		 }

		 // 6. Register with ImGui
		 ImTextureID texId = (ImTextureID)ImGui_ImplVulkan_AddTexture(textureSampler, textureImageView, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);

		 // 7. Cleanup staging
		 vkDestroyBuffer(device, stagingBuffer, nullptr);
		 vkFreeMemory(device, stagingBufferMemory, nullptr);

		 // 8. Return
		 outImage = textureImage;
		 outImageMemory = textureImageMemory;
		 outImageView = textureImageView;
		 outSampler = textureSampler;
		 outWidth = width;
		 outHeight = height;
		 return texId;
	 }

	ImTextureID LoadMenuBackground(
		VkDevice device, VkPhysicalDevice physicalDevice,
		VkCommandPool commandPool, VkQueue queue, const char* m_path)
	{
	
		static int bgWidth = 0, bgHeight = 0;

		// Only load once!
		static bool triedLoading = false;
		if (mainMenuTexture != NULL) return mainMenuTexture;
		if (triedLoading) return NULL;
		triedLoading = true;

		mainMenuTexture = UploadImGuiBackgroundTexture(
			device, physicalDevice, commandPool, queue,
			VK_FORMAT_R8G8B8A8_UNORM, m_path,
			bgImage, bgImageMemory, bgImageView, bgSampler, bgWidth, bgHeight
		);
		menuImgWidth = bgWidth;
		menuImgHeight = bgHeight;

		if (!mainMenuTexture) {
			printf("Failed to upload Vulkan texture for menu background\n");
		}

		return mainMenuTexture;
	}

	void CleanupMenuBackground(entt::registry& registry, entt::entity entity)
	{
		auto& vulkanRenderer = registry.get<VulkanRenderer>(entity);


		if (mainMenuTexture != NULL) {
			ImGui_ImplVulkan_RemoveTexture((VkDescriptorSet)mainMenuTexture);
			mainMenuTexture = NULL;
		}

		if (bgSampler != VK_NULL_HANDLE) {
			vkDestroySampler(vulkanRenderer.device, bgSampler, nullptr);
			bgSampler = VK_NULL_HANDLE;
		}

		if (bgImageView != VK_NULL_HANDLE) {
			vkDestroyImageView(vulkanRenderer.device, bgImageView, nullptr);
			bgImageView = VK_NULL_HANDLE;
		}

		if (bgImage != VK_NULL_HANDLE) {
			vkDestroyImage(vulkanRenderer.device, bgImage, nullptr);
			bgImage = VK_NULL_HANDLE;
		}

		if (bgImageMemory != VK_NULL_HANDLE) {
			vkFreeMemory(vulkanRenderer.device, bgImageMemory, nullptr);
			bgImageMemory = VK_NULL_HANDLE;
		}
			
	}

	void InitializeGraphicsPipeline(entt::registry& registry, entt::entity entity)
	{
		auto& vulkanRenderer = registry.get<VulkanRenderer>(entity);

		GW::SYSTEM::GWindow win = registry.get<GW::SYSTEM::GWindow>(entity);

		// Create Pipeline & Layout (Thanks Tiny!)
		VkPipelineShaderStageCreateInfo stage_create_info[2] = {};
		// Create Stage Info for Vertex Shader
		stage_create_info[0].sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
		stage_create_info[0].stage = VK_SHADER_STAGE_VERTEX_BIT;
		stage_create_info[0].module = vulkanRenderer.vertexShader;
		stage_create_info[0].pName = "main";

		// Create Stage Info for Fragment Shader
		stage_create_info[1].sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
		stage_create_info[1].stage = VK_SHADER_STAGE_FRAGMENT_BIT;
		stage_create_info[1].module = vulkanRenderer.fragmentShader;
		stage_create_info[1].pName = "main";

		VkPipelineInputAssemblyStateCreateInfo assembly_create_info = {};
		assembly_create_info.sType = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO;
		assembly_create_info.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
		assembly_create_info.primitiveRestartEnable = false;

		VkVertexInputBindingDescription vertex_binding_description = {};
		vertex_binding_description.binding = 0;
		vertex_binding_description.stride = sizeof(H2B::VERTEX);
		vertex_binding_description.inputRate = VK_VERTEX_INPUT_RATE_VERTEX;

		VkVertexInputAttributeDescription vertex_attribute_description[3];
		vertex_attribute_description[0].binding = 0;
		vertex_attribute_description[0].location = 0;
		vertex_attribute_description[0].format = VK_FORMAT_R32G32B32_SFLOAT;
		vertex_attribute_description[0].offset = offsetof(H2B::VERTEX, pos);

		vertex_attribute_description[1].binding = 0;
		vertex_attribute_description[1].location = 1;
		vertex_attribute_description[1].format = VK_FORMAT_R32G32B32_SFLOAT;
		vertex_attribute_description[1].offset = offsetof(H2B::VERTEX, uvw);

		vertex_attribute_description[2].binding = 0;
		vertex_attribute_description[2].location = 2;
		vertex_attribute_description[2].format = VK_FORMAT_R32G32B32_SFLOAT;
		vertex_attribute_description[2].offset = offsetof(H2B::VERTEX, nrm);

		VkPipelineVertexInputStateCreateInfo input_vertex_info = {};
		input_vertex_info.sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO;
		input_vertex_info.vertexBindingDescriptionCount = 1;
		input_vertex_info.pVertexBindingDescriptions = &vertex_binding_description;
		input_vertex_info.vertexAttributeDescriptionCount = 3;
		input_vertex_info.pVertexAttributeDescriptions = vertex_attribute_description;

		unsigned int windowWidth, windowHeight;
		win.GetClientWidth(windowWidth);
		win.GetClientHeight(windowHeight);
		VkViewport viewport = CreateViewportFromWindowDimensions(windowWidth, windowHeight);

		VkRect2D scissor = CreateScissorFromWindowDimensions(windowWidth, windowHeight);

		VkPipelineViewportStateCreateInfo viewport_create_info = {};
		viewport_create_info.sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO;
		viewport_create_info.viewportCount = 1;
		viewport_create_info.pViewports = &viewport;
		viewport_create_info.scissorCount = 1;
		viewport_create_info.pScissors = &scissor;

		VkPipelineRasterizationStateCreateInfo rasterization_create_info = {};
		rasterization_create_info.sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO;
		rasterization_create_info.rasterizerDiscardEnable = VK_FALSE;
		rasterization_create_info.polygonMode = VK_POLYGON_MODE_FILL;
		rasterization_create_info.lineWidth = 1.0f;
		rasterization_create_info.cullMode = VK_CULL_MODE_BACK_BIT;
		rasterization_create_info.frontFace = VK_FRONT_FACE_CLOCKWISE;
		rasterization_create_info.depthClampEnable = VK_FALSE;
		rasterization_create_info.depthBiasEnable = VK_FALSE;
		rasterization_create_info.depthBiasClamp = 0.0f;
		rasterization_create_info.depthBiasConstantFactor = 0.0f;
		rasterization_create_info.depthBiasSlopeFactor = 0.0f;

		VkPipelineMultisampleStateCreateInfo multisample_create_info = {};
		multisample_create_info.sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO;
		multisample_create_info.sampleShadingEnable = VK_FALSE;
		multisample_create_info.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;
		multisample_create_info.minSampleShading = 1.0f;
		multisample_create_info.pSampleMask = VK_NULL_HANDLE;
		multisample_create_info.alphaToCoverageEnable = VK_FALSE;
		multisample_create_info.alphaToOneEnable = VK_FALSE;

		VkPipelineDepthStencilStateCreateInfo depth_stencil_create_info = {};
		depth_stencil_create_info.sType = VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO;
		depth_stencil_create_info.depthTestEnable = VK_TRUE;
		depth_stencil_create_info.depthWriteEnable = VK_TRUE;
		depth_stencil_create_info.depthCompareOp = VK_COMPARE_OP_LESS;
		depth_stencil_create_info.depthBoundsTestEnable = VK_FALSE;
		depth_stencil_create_info.minDepthBounds = 0.0f;
		depth_stencil_create_info.maxDepthBounds = 1.0f;
		depth_stencil_create_info.stencilTestEnable = VK_FALSE;

		VkPipelineColorBlendAttachmentState color_blend_attachment_state = {};
		color_blend_attachment_state.colorWriteMask = 0xF;
		color_blend_attachment_state.blendEnable = VK_FALSE;
		color_blend_attachment_state.srcColorBlendFactor = VK_BLEND_FACTOR_SRC_COLOR;
		color_blend_attachment_state.dstColorBlendFactor = VK_BLEND_FACTOR_DST_COLOR;
		color_blend_attachment_state.colorBlendOp = VK_BLEND_OP_ADD;
		color_blend_attachment_state.srcAlphaBlendFactor = VK_BLEND_FACTOR_SRC_ALPHA;
		color_blend_attachment_state.dstAlphaBlendFactor = VK_BLEND_FACTOR_DST_ALPHA;
		color_blend_attachment_state.alphaBlendOp = VK_BLEND_OP_ADD;

		VkPipelineColorBlendStateCreateInfo color_blend_create_info = {};
		color_blend_create_info.sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO;
		color_blend_create_info.logicOpEnable = VK_FALSE;
		color_blend_create_info.logicOp = VK_LOGIC_OP_COPY;
		color_blend_create_info.attachmentCount = 1;
		color_blend_create_info.pAttachments = &color_blend_attachment_state;
		color_blend_create_info.blendConstants[0] = 0.0f;
		color_blend_create_info.blendConstants[1] = 0.0f;
		color_blend_create_info.blendConstants[2] = 0.0f;
		color_blend_create_info.blendConstants[3] = 0.0f;

		// Dynamic State 
		VkDynamicState dynamic_states[2] =
		{
			// By setting these we do not need to re-create the pipeline on Resize
			VK_DYNAMIC_STATE_VIEWPORT,
			VK_DYNAMIC_STATE_SCISSOR
		};
		VkPipelineDynamicStateCreateInfo dynamic_create_info = {};
		dynamic_create_info.sType = VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO;
		dynamic_create_info.dynamicStateCount = 2;
		dynamic_create_info.pDynamicStates = dynamic_states;

		InitializeDescriptors(registry, entity);

		VkPipelineLayoutCreateInfo pipeline_layout_create_info = {};
		pipeline_layout_create_info.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
		pipeline_layout_create_info.setLayoutCount = 1;
		pipeline_layout_create_info.pSetLayouts = &vulkanRenderer.descriptorLayout;
		pipeline_layout_create_info.pushConstantRangeCount = 0;
		pipeline_layout_create_info.pPushConstantRanges = nullptr;

		vkCreatePipelineLayout(vulkanRenderer.device, &pipeline_layout_create_info, nullptr, &vulkanRenderer.pipelineLayout);

		// Pipeline State... (FINALLY) 
		VkGraphicsPipelineCreateInfo pipeline_create_info = {};
		pipeline_create_info.sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO;
		pipeline_create_info.stageCount = 2;
		pipeline_create_info.pStages = stage_create_info;
		pipeline_create_info.pInputAssemblyState = &assembly_create_info;
		pipeline_create_info.pVertexInputState = &input_vertex_info;
		pipeline_create_info.pViewportState = &viewport_create_info;
		pipeline_create_info.pRasterizationState = &rasterization_create_info;
		pipeline_create_info.pMultisampleState = &multisample_create_info;
		pipeline_create_info.pDepthStencilState = &depth_stencil_create_info;
		pipeline_create_info.pColorBlendState = &color_blend_create_info;
		pipeline_create_info.pDynamicState = &dynamic_create_info;
		pipeline_create_info.layout = vulkanRenderer.pipelineLayout;
		pipeline_create_info.renderPass = vulkanRenderer.renderPass;
		pipeline_create_info.subpass = 0;
		pipeline_create_info.basePipelineHandle = VK_NULL_HANDLE;

		vkCreateGraphicsPipelines(vulkanRenderer.device, VK_NULL_HANDLE, 1, &pipeline_create_info, nullptr, &vulkanRenderer.pipeline);
	}

	//*** SYSTEMS ***//

	// run this code when a VulkanRenderer component is connected
	void Construct_VulkanRenderer(entt::registry& registry, entt::entity entity)
	{
		

		
		if (!registry.all_of<GW::SYSTEM::GWindow>(entity))
		{
			std::cout << "Window not added to the registry yet!" << std::endl;
			abort();
			return;
		}

		if (!registry.all_of<VulkanRendererInitialization>(entity))
		{
			std::cout << "Initialization Data not added to the registry yet!" << std::endl;
			abort();
			return;
		}

		
		auto& vulkanRenderer = registry.get<VulkanRenderer>(entity);
		auto& initializationData = registry.get<VulkanRendererInitialization>(entity);

		GW::SYSTEM::GWindow win = registry.get<GW::SYSTEM::GWindow>(entity);		
#ifndef NDEBUG
		const char* debugLayers[] = {
			"VK_LAYER_KHRONOS_validation", // standard validation layer
		};
		if (-vulkanRenderer.vlkSurface.Create(win, GW::GRAPHICS::DEPTH_BUFFER_SUPPORT,
			sizeof(debugLayers) / sizeof(debugLayers[0]),
			debugLayers, 0, nullptr, 0, nullptr, false))
#else
		if (-vulkanRenderer.vlkSurface.Create(win, GW::GRAPHICS::DEPTH_BUFFER_SUPPORT))
#endif
		{
			std::cout << "Failed to create Vulkan Surface!" << std::endl;
			abort();
			return;
		}

		vulkanRenderer.clrAndDepth[0].color = initializationData.clearColor;
		vulkanRenderer.clrAndDepth[1].depthStencil = initializationData.depthStencil;

		// Create Projection matrix
		float aspectRatio;
		vulkanRenderer.vlkSurface.GetAspectRatio(aspectRatio);
		GW::MATH::GMatrix::ProjectionVulkanLHF(G2D_DEGREE_TO_RADIAN_F(initializationData.fovDegrees), aspectRatio, initializationData.nearPlane, initializationData.farPlane, vulkanRenderer.projMatrix);

		
		vulkanRenderer.vlkSurface.GetDevice((void**)&vulkanRenderer.device);
		vulkanRenderer.vlkSurface.GetPhysicalDevice((void**)&vulkanRenderer.physicalDevice);
		vulkanRenderer.vlkSurface.GetRenderPass((void**)&vulkanRenderer.renderPass);


		// *** NEW: Get the Vulkan instance handle ***
		vulkanRenderer.vlkSurface.GetInstance((void**)&vulkanRenderer.instance);

		// *** NEW: Find and store graphics queue family index ***
		uint32_t queueFamilyCount = 0;
		vkGetPhysicalDeviceQueueFamilyProperties(vulkanRenderer.physicalDevice, &queueFamilyCount, nullptr);
		std::vector<VkQueueFamilyProperties> queueFamilies(queueFamilyCount);
		vkGetPhysicalDeviceQueueFamilyProperties(vulkanRenderer.physicalDevice, &queueFamilyCount, queueFamilies.data());
		for (uint32_t i = 0; i < queueFamilyCount; ++i) {
			if (queueFamilies[i].queueFlags & VK_QUEUE_GRAPHICS_BIT) {
				vulkanRenderer.graphicsQueueFamily = i;
				break;
			}
		}

		VkCommandPoolCreateInfo poolInfo{};
		poolInfo.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO;
		poolInfo.queueFamilyIndex = vulkanRenderer.graphicsQueueFamily;
		poolInfo.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT; // or 0

		if (vkCreateCommandPool(vulkanRenderer.device, &poolInfo, nullptr, &vulkanRenderer.commandPool) != VK_SUCCESS) {
			std::cout << "Failed to create command pool!" << std::endl;
			abort();
		}

		// *** NEW: Store the graphics queue handle ***
		vkGetDeviceQueue(vulkanRenderer.device, vulkanRenderer.graphicsQueueFamily, 0, &vulkanRenderer.graphicsQueue);

		// *** NEW: Get swapchain image count for ImGui ***
		unsigned int swapImageCount = 2;
		vulkanRenderer.vlkSurface.GetSwapchainImageCount(swapImageCount);
		vulkanRenderer.imageCount = swapImageCount;
		vulkanRenderer.minImageCount = swapImageCount;



		// Intialize runtime shader compiler HLSL -> SPIRV
		shaderc_compiler_t compiler = shaderc_compiler_initialize();
		shaderc_compile_options_t options = shaderc_compile_options_initialize();
		shaderc_compile_options_set_source_language(options, shaderc_source_language_hlsl);
		shaderc_compile_options_set_invert_y(options, false);
#ifndef NDEBUG
		shaderc_compile_options_set_generate_debug_info(options);
#endif


		// Vertex Shader
		std::string vertexShaderSource = ReadFileIntoString(initializationData.vertexShaderName.c_str());

		shaderc_compilation_result_t result = shaderc_compile_into_spv( // compile
			compiler, vertexShaderSource.c_str(), vertexShaderSource.length(),
			shaderc_vertex_shader, "main.vert", "main", options);

		if (shaderc_result_get_compilation_status(result) != shaderc_compilation_status_success) // errors?
		{
			std::cout << "Vertex Shader Errors : \n" << shaderc_result_get_error_message(result) << std::endl;
			abort();
			return;
		}

		GvkHelper::create_shader_module(vulkanRenderer.device, shaderc_result_get_length(result), // load into Vulkan
			(char*)shaderc_result_get_bytes(result), &vulkanRenderer.vertexShader);

		shaderc_result_release(result); // done

		// Fragment Shader
		std::string fragmentShaderSource = ReadFileIntoString(initializationData.fragmentShaderName.c_str());

		result = shaderc_compile_into_spv( // compile
			compiler, fragmentShaderSource.c_str(), fragmentShaderSource.length(),
			shaderc_fragment_shader, "main.frag", "main", options);

		if (shaderc_result_get_compilation_status(result) != shaderc_compilation_status_success) // errors?
		{
			std::cout << "Fragment Shader Errors : \n" << shaderc_result_get_error_message(result) << std::endl;
			abort();
			return;
		}

		GvkHelper::create_shader_module(vulkanRenderer.device, shaderc_result_get_length(result), // load into Vulkan
			(char*)shaderc_result_get_bytes(result), &vulkanRenderer.fragmentShader);

		shaderc_result_release(result); // done

		// Free runtime shader compiler resources
		shaderc_compile_options_release(options);
		shaderc_compiler_release(compiler);

		InitializeGraphicsPipeline(registry, entity);

		// Remove the initializtion data as we no longer need it
		registry.remove<VulkanRendererInitialization>(entity);

	}

	void IMGUI_Update(entt::registry& registry, entt::entity entity, ImGuiIO& io) {

#pragma region VARIABLES

		//[*]
		using namespace GW::AUDIO;
		GAudio& gameAudio = registry.ctx().get<GAudio>();
		float& audio = registry.ctx().get<GAME::AudioLevel>().value;


		auto& vulkanRenderer = registry.get<VulkanRenderer>(entity);
		registry.patch<VulkanUniformBuffer>(entity);
		ImVec2 winSize = ImGui::GetIO().DisplaySize;
		ImGui::SetNextWindowPos(ImVec2(0, 0));
		ImGui::SetNextWindowSize(winSize);
		auto win = registry.get<GW::SYSTEM::GWindow>(entity);
		unsigned int windowWidth, windowHeight;
		win.GetClientWidth(windowWidth);
		win.GetClientHeight(windowHeight);
		io.DisplaySize = ImVec2(float(windowWidth), (float)windowHeight);
		int& currentScore = registry.ctx().get<GAME::Score>().points;
		std::vector<int>& highScore = registry.ctx().get<GAME::Score>().high;

#pragma endregion

#pragma region FRAME_UPDATE



		ImGui_ImplVulkan_NewFrame();
		auto& imguiRenderer = registry.ctx().get<ImGUIRendere>();
		imguiRenderer.MenuInputs(registry);
		ImGui::NewFrame();

#pragma endregion

		ImGui::SetNextWindowPos(ImVec2(
			(ImGui::GetIO().DisplaySize.x - windowWidth) * 0.5f,
			10.0f
		));
		ImGui::SetNextWindowSize(ImVec2(windowWidth, windowHeight));


		auto& gameState = registry.ctx().get<GAME::GameState>();
	    auto& Audio = registry.ctx().get<GAME::AudioLevel>();

#pragma region    FONTS



		ImFontConfig config;
		config.SizePixels = 64.0f; // Set your desired font size here

		ImFont* bigFont = io.Fonts->AddFontDefault(&config);

		config.SizePixels = 24.0f;
		ImFont* midFont = io.Fonts->AddFontDefault(&config);

#pragma endregion
#pragma region MENUS



		if (gameState == GAME::GameState::PLAYING) {
			MenuCleared = true;


			ImGui::Begin("ScoresTopBar", nullptr,
				ImGuiWindowFlags_NoTitleBar
				| ImGuiWindowFlags_NoResize
				| ImGuiWindowFlags_NoMove
				| ImGuiWindowFlags_NoScrollbar
				| ImGuiWindowFlags_NoCollapse
				| ImGuiWindowFlags_NoSavedSettings
				| ImGuiWindowFlags_NoBackground
			);


			// Store bigFont somewhere accessible if you want to us
			io.Fonts->Build();
			//Draw menu buttons
			int numButtons = 3;
			float buttonWidth = winSize.x * 0.18f;      // 18% of window width
			float buttonHeight = winSize.y * 0.08f;     // 8% of window height
			float spacing = winSize.y * 0.02f;
			ImVec2 center(winSize.x * 0.5f, winSize.y * 0.5f); // Center of window


			float totalHeight = buttonHeight * numButtons + spacing * (numButtons - 1);
			float firstButtonY = center.y - totalHeight * 0.5f;
	
			ImVec2 textSize = ImGui::CalcTextSize("Paused");
			float textX = center.x - buttonWidth * 0.876f + (buttonWidth - textSize.x) * 0.5f;
			float textY = center.y - totalHeight * 0.5f - (buttonHeight + spacing);

			if (currentScore >= highScore[0]) {
				highScore.push_back(highScore[0]);
				highScore[0] = currentScore;
			}

			std::string CurrentScore = "Score :" + std::to_string(currentScore);
			std::string CurrentHighScore = "HighScore :" + std::to_string(highScore[0]);

			//Set Color
			ImGui::PushFont(midFont);
			ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.90f, 0.2f, 0.9f, 0.9f));
			// Set position so "Paused" is centered over the button row:
			float hsLabelWidth = ImGui::CalcTextSize(CurrentHighScore.c_str()).x;
			ImGui::SetCursorPosX((windowWidth - hsLabelWidth) * 0.5f);
			// ImGui::SetCursorScreenPos(ImVec2(textX, textY));
			ImGui::Text("%s", CurrentHighScore.c_str());


			float hsValueWidth = ImGui::CalcTextSize(CurrentScore.c_str()).x;
			ImGui::SetCursorPosX((windowWidth - hsLabelWidth) * 0.5f);
			ImGui::Text("%s", CurrentScore.c_str());

			ImGui::PopFont();
			
			//// Center the button
			const char* buttonLabel = "Click Me";

			
			const float btnWidth =
				ImGui::CalcTextSize(buttonLabel).x + ImGui::GetStyle().FramePadding.x * 2.0f;

			/*ImGui::SetCursorPosX((windowWidth - btnWidth) * 0.5f);
			if (ImGui::Button(buttonLabel)) {
			
				currentScore++;
				if (currentScore > highScore[0]) highScore[0] = currentScore;
				std::cout << currentScore;

				
				auto sv = registry.view<GAME::Score>();

				entt::entity se;
				if (sv.size() == 0) {
					se = registry.create();
					registry.emplace<GAME::Score>(se);
				}
				else {
					se = sv.front();
				}

				auto& sc = registry.get<GAME::Score>(se);
				sc.points = currentScore;
				sc.high = highScore;
			}*/
		
			int uiLevel = 1;
			{
				auto lv = registry.view<GAME::Level>();
				if (lv.size() > 0) uiLevel = lv.get<GAME::Level>(lv.front()).current;
			}

			{
				auto sv2 = registry.view<GAME::Score>();
				if (sv2.size() > 0) {
					const auto& s2 = sv2.get<GAME::Score>(sv2.front());
					currentScore = s2.points;         
					if (s2.high > highScore) highScore = s2.high;
				}
			}

			

			





			ImGui::PushFont(bigFont); 
			ImGui::Dummy(ImVec2(0, 5));
			float lvlW = ImGui::CalcTextSize("Level: 00").x;
			ImGui::SetCursorPosX((windowWidth - lvlW) * 0.5f);
			ImGui::SetCursorPosY(windowHeight * 0.9f);
			ImGui::Text("Level: %d", uiLevel);
			ImGui::PopFont();        
			ImGui::PopStyleColor(1);
			ImGui::End();


			float panelWidth = windowWidth * 0.175f;   // 25% of window width
			float panelHeight = windowHeight * 0.20f; // 20% of window height
			float paddingX = 15.0f; 
			float paddingY = 15.0f; 

			ImGui::SetNextWindowPos(ImVec2(paddingX, paddingY));
			ImGui::SetNextWindowSize(ImVec2(panelWidth, panelHeight));

			ImGui::PushStyleColor(ImGuiCol_WindowBg, ImVec4(0.2f, 0.2f, 0.2f, 0.25f));
			ImGui::Begin("NextBlockPanel", nullptr,
				ImGuiWindowFlags_NoTitleBar |
				ImGuiWindowFlags_NoResize |
				ImGuiWindowFlags_NoMove |
				ImGuiWindowFlags_AlwaysAutoResize |
				ImGuiWindowFlags_NoCollapse |
				ImGuiWindowFlags_NoSavedSettings
			
			);
			ImGui::PopStyleColor();
			ImGui::Text("Next Block:");
		

			// For now, just a placeholder space:
			ImGui::Dummy(ImVec2(140, 110));


			ImGui::End();


			// Panel dimensions (tweak as needed)
			float powerUpWidth = windowWidth * 0.08f;   // 10% of window width
			float powerUpHeight = windowHeight * 0.16f; // 8% of window height

			// Padding from the left and top edges
			float leftPadding = windowWidth * 0.02f;    // 23% of width from left
			float topPadding = windowHeight * 0.25f;    // 25% of height from top

			// Cooldown logic
			float cooldownTime = 5.0f;        // Total duration
			float cooldownRemaining = 5;     // Update per frame

			//Wating for jack
			//float drainProgress = 1.0f - (cooldownRemaining / cooldownTime);
			//drainProgress = std::clamp(drainProgress, 0.0f, 1.0f); // keep in [0,1]

			float drainProgress = 0.1;

			// Colors
			ImVec4 inactiveColor = ImVec4(0.01f, 0.2f, 0.2f, 0.9999f); // dark teal
			ImVec4 activeColor = ImVec4(0.8f, 0.4f, 0.1f, 0.9999f);  // orange

			// Interpolate color
			ImVec4 panelColor;
			panelColor.x = inactiveColor.x + (activeColor.x - inactiveColor.x) * drainProgress;
			panelColor.y = inactiveColor.y + (activeColor.y - inactiveColor.y) * drainProgress;
			panelColor.z = inactiveColor.z + (activeColor.z - inactiveColor.z) * drainProgress;
			panelColor.w = inactiveColor.w + (activeColor.w - inactiveColor.w) * drainProgress;

			// Set position and size
			ImGui::SetNextWindowPos(ImVec2(leftPadding, topPadding));
			ImGui::SetNextWindowSize(ImVec2(powerUpWidth, powerUpHeight));

			// Push draining color
			ImGui::PushStyleColor(ImGuiCol_WindowBg, panelColor);

			ImGui::Begin("PowerUP", nullptr,
				ImGuiWindowFlags_NoTitleBar |
				ImGuiWindowFlags_NoResize |
				ImGuiWindowFlags_NoMove |
				ImGuiWindowFlags_AlwaysAutoResize |
				ImGuiWindowFlags_NoCollapse |
				ImGuiWindowFlags_NoSavedSettings |
				ImGuiWindowFlags_NoScrollbar |           // <--- Disable scrollbar
				ImGuiWindowFlags_NoScrollWithMouse       // <--- Disable mouse wheel scrolling
			);


			// Get panel size
			ImVec2 panelSize = ImGui::GetWindowSize();
			// Get text size
			 textSize = ImGui::CalcTextSize(clockArt);
			// Calculate centered position
			ImVec2 centeredPos = ImVec2(
				(panelSize.x - textSize.x) * 0.5f,
				(panelSize.y - textSize.y) * 0.5f
			);
			// Set cursor position
			ImGui::SetCursorPos(centeredPos);
			// Display the clock art
			ImGui::TextUnformatted(clockArt);
	

			ImGui::End();

			ImGui::PopStyleColor();
		}

		else if (gameState == GAME::GameState::MAIN_MENU) {

			if (MenuCleared == false) {
				MenuCleared = true;
			}
			//[*]
			if ("../Audio/MainMenuMusic.wav" != registry.ctx().get<GAME::BlockGameMusic>().currentMusic)
			{
				using namespace GW::AUDIO;
				GMusic& music = registry.ctx().get<GMusic>();
				GAudio& gameAudio = registry.ctx().get<GAudio>();
				music.Create("../Audio/MainMenuMusic.wav", gameAudio);
				music.Play(true);
				registry.ctx().erase<GAME::BlockGameMusic>();
				registry.ctx().emplace<GAME::BlockGameMusic>();
				registry.ctx().get<GAME::BlockGameMusic>().currentMusic = "../Audio/MainMenuMusic.wav";
			}

			//  Load menu background once, if not loaded
			if (mainMenuTexture == NULL) {
				mainMenuTexture = LoadMenuBackground(
					vulkanRenderer.device, vulkanRenderer.physicalDevice,
					vulkanRenderer.commandPool, vulkanRenderer.graphicsQueue, Titlepath);
			}


			ImGui::Begin("BG", nullptr, ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize |
				ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoScrollbar |
				ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoBringToFrontOnFocus |
				ImGuiWindowFlags_NoBackground);


			if (mainMenuTexture) {
				ImGui::Image(mainMenuTexture, winSize);
			}

			//Draw menu buttons
			float buttonWidth = 200.0f, buttonHeight = 50.0f, spacing = 20.0f;
			float totalHeight = buttonHeight * 3 + spacing * 2;
			ImVec2 center = ImVec2(winSize.x * 0.5f, winSize.y * 0.85f);



			ImGui::SetCursorScreenPos(ImVec2(center.x - buttonWidth * 0.5f, center.y - totalHeight * 0.5f));
			if (ImGui::Button("Start Game", ImVec2(buttonWidth, buttonHeight))) {
				gameState = GAME::GameState::PLAYING;
				//[*]
				registry.ctx().erase<GAME::FrenzyMode>();
				registry.ctx().emplace<GAME::FrenzyMode>();
				//[*]
				if ("../Audio/GameplayMusic.wav" != registry.ctx().get<GAME::BlockGameMusic>().currentMusic)
				{
					using namespace GW::AUDIO;
					GMusic& music = registry.ctx().get<GMusic>();
					GAudio& gameAudio = registry.ctx().get<GAudio>();
					music.Create("../Audio/GameplayMusic.wav", gameAudio);
					music.Play(true);
					registry.ctx().erase<GAME::BlockGameMusic>();
					registry.ctx().emplace<GAME::BlockGameMusic>();
					registry.ctx().get<GAME::BlockGameMusic>().currentMusic = "../Audio/GameplayMusic.wav";
				}
			}
			ImGui::SetCursorScreenPos(ImVec2(center.x - buttonWidth * 0.5f, center.y - totalHeight * 0.5f + buttonHeight + spacing));
			if (ImGui::Button("Options", ImVec2(buttonWidth, buttonHeight))) {
				// Options logic
				LastState = gameState;
				gameState = GAME::GameState::OPTIONS;
				//_*_
			}
			ImGui::SetCursorScreenPos(ImVec2(center.x - buttonWidth * 0.5f, center.y - totalHeight * 0.5f + (buttonHeight + spacing) * 2));
			if (ImGui::Button("Quit", ImVec2(buttonWidth, buttonHeight))) {
				// Quit logic
				gameState = GAME::GameState::QUIT;
			
			}
			ImGui::End();
		}

		else if (gameState == GAME::GameState::GAME_OVER) {

			if (MenuCleared == true) {
				MenuCleared = false;
			}

			ImGui::PushStyleColor(ImGuiCol_WindowBg, ImVec4(0.01f, 0.2f, 0.2f, 0.9999f));
			ImGui::Begin("GameOver", nullptr, ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize |
				ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoScrollbar |
				ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoBringToFrontOnFocus);

			ImGui::PopStyleColor();



			// Store bigFont somewhere accessible if you want to us
			io.Fonts->Build();
			//Draw menu buttons
			float buttonWidth = 200.0f, buttonHeight = 50.0f, spacing = 20.0f;
			float totalHeight = buttonHeight * 3 + spacing * 2;
			ImVec2 center = ImVec2(winSize.x * 0.5f, winSize.y * 0.3f);
			ImVec2 textSize = ImGui::CalcTextSize("Paused");
			float textX = center.x - buttonWidth * 0.876f + (buttonWidth - textSize.x) * 0.5f;
			float textY = center.y - totalHeight * 0.5f - (buttonHeight + spacing);

			float titleX = center.x - buttonWidth * 1.85f + (buttonWidth - textSize.x) * 0.5f;
			float titleY = textY;
			//Set Color
			ImGui::PushFont(bigFont);
			ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.71f, 0.2f, 0.2f, 0.9999f));
			// Set position so "Paused" is centered over the button row:
			ImGui::SetCursorScreenPos(ImVec2(center.x - buttonWidth * 1.85 + (buttonWidth - textSize.x) * 0.5f, textY));
			ImGui::Text("G A M E  O V E R");

			std::string HighscoreDisplay = "HighScore: " + std::to_string(highScore[0]);
			std::string CurrentscoreDisplay = "Current Score: " + std::to_string( currentScore);

			ImGui::SetCursorScreenPos(ImVec2(titleX, titleY + ImGui::GetTextLineHeightWithSpacing()));
			ImGui::Text("%s", HighscoreDisplay.c_str());

			ImGui::SetCursorScreenPos(ImVec2(titleX, titleY + ImGui::GetTextLineHeightWithSpacing() * 2));
			ImGui::Text("%s", CurrentscoreDisplay.c_str());

			ImGui::PopStyleColor();
			ImGui::PopFont();

			ImGui::SetCursorScreenPos(ImVec2(center.x - buttonWidth * 0.5f, center.y - totalHeight * 0.5f + (buttonHeight + spacing) * 2));
			if (ImGui::Button("Main Menu", ImVec2(buttonWidth, buttonHeight))) {
				currentScore = 0;
				gameState = GAME::GameState::MAIN_MENU;
				////[*]
				//if ("../Audio/MainMenuMusic.wav" != registry.ctx().get<GAME::BlockGameMusic>().currentMusic)
				//{
				//	using namespace GW::AUDIO;
				//	GMusic& music = registry.ctx().get<GMusic>();
				//	GAudio& gameAudio = registry.ctx().get<GAudio>();
				//	music.Create("../Audio/MainMenuMusic.wav", gameAudio);
				//	music.Play(true);
				//	registry.ctx().erase<GAME::BlockGameMusic>();
				//	registry.ctx().emplace<GAME::BlockGameMusic>();
				//	registry.ctx().get<GAME::BlockGameMusic>().currentMusic = "../Audio/MainMenuMusic.wav";
				//}
			}
			ImGui::SetCursorScreenPos(ImVec2(center.x - buttonWidth * 0.5f, center.y - totalHeight * 0.5f + (buttonHeight + spacing) * 3));
			if (ImGui::Button("Play Again", ImVec2(buttonWidth, buttonHeight))) {
				currentScore = 0;
				gameState = GAME::GameState::PLAYING;
				//[*]
				registry.ctx().erase<GAME::FrenzyMode>();
				registry.ctx().emplace<GAME::FrenzyMode>();
				//[*]
				if ("../Audio/GameplayMusic.wav" != registry.ctx().get<GAME::BlockGameMusic>().currentMusic)
				{
					using namespace GW::AUDIO;
					GMusic& music = registry.ctx().get<GMusic>();
					GAudio& gameAudio = registry.ctx().get<GAudio>();
					music.Create("../Audio/GameplayMusic.wav", gameAudio);
					music.Play(true);
					registry.ctx().erase<GAME::BlockGameMusic>();
					registry.ctx().emplace<GAME::BlockGameMusic>();
					registry.ctx().get<GAME::BlockGameMusic>().currentMusic = "../Audio/GameplayMusic.wav";
				}
			}
			ImGui::SetCursorScreenPos(ImVec2(center.x - buttonWidth * 0.5f, center.y - totalHeight * 0.5f + (buttonHeight + spacing) * 4));
			if (ImGui::Button("Options", ImVec2(buttonWidth, buttonHeight))) {
				// Options logic
				LastState = gameState;
				gameState = GAME::GameState::OPTIONS;
			}
			ImGui::SetCursorScreenPos(ImVec2(center.x - buttonWidth * 0.5f, center.y - totalHeight * 0.5f + (buttonHeight + spacing) * 5));
			if (ImGui::Button("Quit", ImVec2(buttonWidth, buttonHeight))) {
				// Quit logic
				currentScore = 0;
				gameState = GAME::GameState::QUIT;
			}
			ImGui::End();



		}

		else if (gameState == GAME::GameState::PAUSED) {

			if (MenuCleared == false) {
				CleanupMenuBackground(registry, entity);
				MenuCleared = true;
				
			}

			//Reduce/muffle the music in pause menu
			gameAudio.SetMasterVolume((audio/2));



			ImGui::PushStyleColor(ImGuiCol_WindowBg, ImVec4(0.2f, 0.2f, 0.2f, 0.7f)); // 70% transparent grey
			ImGui::Begin("PauseMenu", nullptr, ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize |
				ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoScrollbar |
				ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoBringToFrontOnFocus);

			ImGui::PopStyleColor();



			// Store bigFont somewhere accessible if you want to us
			io.Fonts->Build();
			//Draw menu buttons
			float buttonWidth = 200.0f, buttonHeight = 50.0f, spacing = 20.0f;
			float totalHeight = buttonHeight * 3 + spacing * 2;
			ImVec2 center = ImVec2(winSize.x * 0.5f, winSize.y * 0.3f);
			ImVec2 textSize = ImGui::CalcTextSize("Paused");
			float textX = center.x - buttonWidth * 0.876f + (buttonWidth - textSize.x) * 0.5f;
			float textY = center.y - totalHeight * 0.5f - (buttonHeight + spacing);

			//Set Color
			ImGui::PushFont(bigFont);
			ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.90f, 0.2f, 0.9f, 0.9f));
			// Set position so "Paused" is centered over the button row:
			ImGui::SetCursorScreenPos(ImVec2(textX, textY));
			ImGui::Text("Paused");
			ImGui::PopStyleColor();
			ImGui::PopFont();


			ImGui::SetCursorScreenPos(ImVec2(center.x - buttonWidth * 0.5f, center.y - totalHeight * 0.5f));
			if (ImGui::Button("Start Game", ImVec2(buttonWidth, buttonHeight))) {
				gameState = GAME::GameState::PLAYING;
				//Set volume to normal for gameplay
				gameAudio.SetMasterVolume((audio * 2));

				//[*]
				if ("../Audio/GameplayMusic.wav" != registry.ctx().get<GAME::BlockGameMusic>().currentMusic)
				{
					using namespace GW::AUDIO;
					GMusic& music = registry.ctx().get<GMusic>();
					GAudio& gameAudio = registry.ctx().get<GAudio>();
					music.Create("../Audio/GameplayMusic.wav", gameAudio);
					music.Play(true);
					registry.ctx().erase<GAME::BlockGameMusic>();
					registry.ctx().emplace<GAME::BlockGameMusic>();
					registry.ctx().get<GAME::BlockGameMusic>().currentMusic = "../Audio/GameplayMusic.wav";
				}

			}
			ImGui::SetCursorScreenPos(ImVec2(center.x - buttonWidth * 0.5f, center.y - totalHeight * 0.5f + (buttonHeight + spacing) * 2));
			if (ImGui::Button("Options", ImVec2(buttonWidth, buttonHeight))) {
				// Options logic
				LastState = gameState;
				gameState = GAME::GameState::OPTIONS;
				//set audio to normal
				gameAudio.SetMasterVolume((audio * 2));
			}
			ImGui::SetCursorScreenPos(ImVec2(center.x - buttonWidth * 0.5f, center.y - totalHeight * 0.5f + (buttonHeight + spacing) * 3));
			if (ImGui::Button("Quit", ImVec2(buttonWidth, buttonHeight))) {
				// Quit logic
				gameState = GAME::GameState::QUIT;
			}

			ImGui::SetCursorScreenPos(ImVec2(center.x - buttonWidth * 0.5f, center.y - totalHeight * 0.5f + buttonHeight + spacing));
			if (ImGui::Button("End Run", ImVec2(buttonWidth, buttonHeight))) {
				gameState = GAME::GameState::GAME_OVER;
				//set audio to normal
				gameAudio.SetMasterVolume((audio * 2));
				//[*]
				//_*_
				using namespace GW::AUDIO;
				GMusic& music = registry.ctx().get<GMusic>();
				GAudio& gameAudio = registry.ctx().get<GAudio>();
				music.Create("../Audio/LoseGameMusic.wav", gameAudio);
				music.Play(true);
				//UTIL::ChangeCurrentMusic(registry, "../Audio/LoseGameMusic.wav");
			}

			ImGui::End();

		}

		else if (gameState == GAME::GameState::CREDIT) {
			if (MenuCleared == true) {
				MenuCleared = false;
			}

			//[*]
			if ("../Audio/CreditsMusic.wav" != registry.ctx().get<GAME::BlockGameMusic>().currentMusic)
			{
				using namespace GW::AUDIO;
				GMusic& music = registry.ctx().get<GMusic>();
				GAudio& gameAudio = registry.ctx().get<GAudio>();
				music.Create("../Audio/CreditsMusic.wav", gameAudio);
				music.Play(true);
				registry.ctx().erase<GAME::BlockGameMusic>();
				registry.ctx().emplace<GAME::BlockGameMusic>();
				registry.ctx().get<GAME::BlockGameMusic>().currentMusic = "../Audio/CreditsMusic.wav";
			}


			// Transparent blue background (alpha 0.7 for 70% transparency)
			ImGui::PushStyleColor(ImGuiCol_WindowBg, ImVec4(0.2f, 0.2f, 0.8f, 1.0f));
			ImGui::Begin("PauseMenu", nullptr, ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize |
				ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoScrollbar |
				ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoBringToFrontOnFocus);

			ImGui::PopStyleColor();

			// Use the big font and set color ONCE for all credits
			ImGui::PushFont(bigFont);
			ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.90f, 0.2f, 0.9f, 0.9f)); // Pinkish

			float buttonWidth = 200.0f, buttonHeight = 50.0f, spacing = 20.0f;
			float totalHeight = buttonHeight * 3 + spacing * 2;
			ImVec2 center = ImVec2(winSize.x * 0.5f, winSize.y * 0.3f);

			// Title
			const char* pausedText = "CREDIT";
			ImVec2 textSize = ImGui::CalcTextSize(pausedText);
			float textX = center.x - buttonWidth * 0.5f + (buttonWidth - textSize.x) * 0.5f;
			float textY = center.y - totalHeight * 0.5f - (buttonHeight + spacing);
			ImGui::SetCursorScreenPos(ImVec2(textX, textY));
			ImGui::Text("%s", pausedText);

			ImGui::SetCursorScreenPos(ImVec2(center.x - buttonWidth * 0.8f, center.y - totalHeight * 0.5f + buttonHeight + spacing * 4 * (5 + 1)));
			if (ImGui::Button("Return", ImVec2(buttonWidth * 1.5, buttonHeight * 1.5))) {
				gameState = GAME::GameState::OPTIONS;
			}

			// Names: just increment the y-position for each name
			const char* names[] = { "Jack     - Audio", "Jamauri  - UI / Menus", "Mitchell - Gameplay", "Valenco  - Level", "Victor   - Design" };
			int name_count = sizeof(names) / sizeof(names[0]);
			for (int i = 0; i < name_count; ++i) {
				ImGui::SetCursorScreenPos(ImVec2(
					center.x - buttonWidth * 1.1f,
					center.y - totalHeight * 0.5f + buttonHeight + spacing * 4 * (i + 1)
				));
				ImGui::Text("%s", names[i]);
			}

			ImGui::PopStyleColor();
			ImGui::PopFont();

			ImGui::End();
		}

		else if (gameState == GAME::GameState::OPTIONS) {

			if (MenuCleared == true) {
				MenuCleared = false;
			}

			//[*]
			if ("../Audio/OptionsMusic.wav" != registry.ctx().get<GAME::BlockGameMusic>().currentMusic)
			{
				using namespace GW::AUDIO;
				GMusic& music = registry.ctx().get<GMusic>();
				GAudio& gameAudio = registry.ctx().get<GAudio>();
				music.Create("../Audio/OptionsMusic.wav", gameAudio);
				music.Play(true);
				registry.ctx().erase<GAME::BlockGameMusic>();
				registry.ctx().emplace<GAME::BlockGameMusic>();
				registry.ctx().get<GAME::BlockGameMusic>().currentMusic = "../Audio/OptionsMusic.wav";
			}

			ImGui::PushStyleColor(ImGuiCol_WindowBg, ImVec4(0.01f, 0.2f, 0.2f, 0.9999f));
			ImGui::Begin("GameOver", nullptr, ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize |
				ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoScrollbar |
				ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoBringToFrontOnFocus);

			ImGui::PopStyleColor();



			// Store bigFont somewhere accessible if you want to us
			io.Fonts->Build();
			//Draw menu buttons
			float buttonWidth = 200.0f, buttonHeight = 50.0f, spacing = 20.0f;
			float totalHeight = buttonHeight * 3 + spacing * 2;
			ImVec2 center = ImVec2(winSize.x * 0.5f, winSize.y * 0.3f);
			ImVec2 textSize = ImGui::CalcTextSize("Paused");
			float textX = center.x - buttonWidth * 0.876f + (buttonWidth - textSize.x) * 0.5f;
			float textY = center.y - totalHeight * 0.5f - (buttonHeight + spacing);

			//Set Color
			ImGui::PushFont(bigFont);
			ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.71f, 0.2f, 0.2f, 0.9999f));
			// Set position so "Paused" is centered over the button row:
			ImGui::SetCursorScreenPos(ImVec2(center.x - buttonWidth * 1.85 + (buttonWidth - textSize.x) * 0.5f + 30, textY));
			ImGui::Text("O P T I O N S");
			ImGui::PopStyleColor();
			ImGui::PopFont();

			ImGui::SetCursorScreenPos(ImVec2(center.x - buttonWidth * 0.5f, center.y - totalHeight * 0.5f + (buttonHeight + spacing) * 2));
			if (ImGui::Button("Return", ImVec2(buttonWidth, buttonHeight))) {
				gameState = LastState;
			}
			
			ImGui::SetCursorScreenPos(ImVec2(center.x - buttonWidth * 0.5f, center.y - totalHeight * 0.5f + (buttonHeight + spacing) * 3));
			if (ImGui::Button("Credits", ImVec2(buttonWidth, buttonHeight))) {
				// Options logic
				gameState = GAME::GameState::CREDIT;

				////[*]
				//if ("../Audio/CreditsMusic.wav" != registry.ctx().get<GAME::BlockGameMusic>().currentMusic)
				//{
				//	using namespace GW::AUDIO;
				//	GMusic& music = registry.ctx().get<GMusic>();
				//	GAudio& gameAudio = registry.ctx().get<GAudio>();
				//	music.Create("../Audio/CreditsMusic.wav", gameAudio);
				//	music.Play(true);
				//	registry.ctx().erase<GAME::BlockGameMusic>();
				//	registry.ctx().emplace<GAME::BlockGameMusic>();
				//	registry.ctx().get<GAME::BlockGameMusic>().currentMusic = "../Audio/CreditsMusic.wav";
				//}
			}

			ImGui::SetCursorScreenPos(ImVec2(center.x - buttonWidth * 0.5f, center.y - totalHeight * 0.5f + (buttonHeight + spacing) ));
			if (ImGui::Button("High Scores", ImVec2(buttonWidth, buttonHeight))) {
				// Options logic
				gameState = GAME::GameState::HIGHSCORES;
			}
		
			ImGui::SetCursorScreenPos(ImVec2(center.x - buttonWidth * 0.5f, center.y - totalHeight * 0.5f + (buttonHeight + spacing) * 4));
			if (ImGui::Button("Sound Settings", ImVec2(buttonWidth, buttonHeight))) {
				// Quit logic
				gameState = GAME::GameState::SOUNDSETTINGS;
			}
			ImGui::End();



			}

		else if (gameState == GAME::GameState::SOUNDSETTINGS) {
			//_*_1

			if (MenuCleared == true) {
				MenuCleared = false;
			}

			ImGui::PushStyleColor(ImGuiCol_WindowBg, ImVec4(0.01f, 0.2f, 0.2f, 0.9999f));
			ImGui::Begin("GameOver", nullptr, ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize |
				ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoScrollbar |
				ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoBringToFrontOnFocus);

			ImGui::PopStyleColor();



			// Store bigFont somewhere accessible if you want to us
			io.Fonts->Build();
			//Draw menu buttons
			float buttonWidth = 200.0f, buttonHeight = 50.0f, spacing = 20.0f;
			float totalHeight = buttonHeight * 3 + spacing * 2;
			ImVec2 center = ImVec2(winSize.x * 0.5f, winSize.y * 0.3f);
			ImVec2 textSize = ImGui::CalcTextSize("SOUND");
			float textX = center.x - buttonWidth * 0.876f + (buttonWidth - textSize.x) * 0.5f;
			float textY = center.y - totalHeight * 0.5f - (buttonHeight + spacing);

			//Set Color
			ImGui::PushFont(bigFont);
			ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.71f, 0.2f, 0.2f, 0.9999f));
			// Set position so "Paused" is centered over the button row:
			ImGui::SetCursorScreenPos(ImVec2(center.x - buttonWidth * 1.85 + (buttonWidth - textSize.x) * 0.5f, textY));
			ImGui::Text("O P T I O N S");
			ImGui::PopStyleColor();
			ImGui::PopFont();

			float rightOffset = 140.0f;
			ImGui::SetCursorScreenPos(ImVec2(center.x - buttonWidth * 0.5f + rightOffset, center.y - totalHeight * 0.5f + (buttonHeight + spacing) * 2));

			if (ImGui::Button("+", ImVec2(buttonWidth/4, buttonHeight))) {
				if (Audio.value < 0.1) {
					Audio.value += 0.01;
					std::ofstream emplaceAudio;
					emplaceAudio.open("../Audio/SavedAudioLevel.txt");
					emplaceAudio << Audio.value;
					emplaceAudio.close();
				}
			}


			ImGui::SetCursorScreenPos(ImVec2(center.x - buttonWidth * 0.5f , center.y - totalHeight * 0.5f + (buttonHeight + spacing) * 2));
			if (ImGui::Button("-", ImVec2(buttonWidth/4, buttonHeight))) {
				if (Audio.value > 0.005) {
					Audio.value -= 0.01;
					std::ofstream emplaceAudio;
					emplaceAudio.open("../Audio/SavedAudioLevel.txt");
					emplaceAudio << Audio.value;
					emplaceAudio.close();
				}

			}

			std::string AudioLevel = "MUSIC: " + std::to_string(int(Audio.value * 1000));
			ImGui::SetCursorScreenPos(ImVec2(center.x - buttonWidth * 0.5f + rightOffset/2.2, center.y - totalHeight * 0.5f + (buttonHeight + spacing) * 2));
			ImGui::Text("%s", AudioLevel.c_str());


			ImGui::SetCursorScreenPos(ImVec2(center.x - buttonWidth * 0.5f, center.y - totalHeight * 0.5f + (buttonHeight + spacing) * 4));
			if (ImGui::Button("Return", ImVec2(buttonWidth, buttonHeight))) {
				gameState = GAME::GameState::OPTIONS;
				//_*_3
				//output to file the sound level

			}
			
			
			ImGui::End();



			}

		else if (gameState == GAME::GameState::HIGHSCORES) {

			if (MenuCleared == true) {
				MenuCleared = false;
			}

			ImGui::PushStyleColor(ImGuiCol_WindowBg, ImVec4(0.01f, 0.2f, 0.2f, 0.9999f));
			ImGui::Begin("HIGH SCORES", nullptr, ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize |
				ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoScrollbar |
				ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoBringToFrontOnFocus);

			ImGui::PopStyleColor();
			std::string HighscoreDisplay1 = "The GOAT:  " + std::to_string(highScore[0]);
			std::string HighscoreDisplay2 = "Rank 2:  " + std::to_string(highScore[1]);
			std::string HighscoreDisplay3 = "Rank 3:  " + std::to_string(highScore[2]);
			std::string HighscoreDisplay4 = "Rank 4:  " + std::to_string(highScore[3]);
			std::string HighscoreDisplay5 = "Rank 5:  " + std::to_string(highScore[3]);


			// Store bigFont somewhere accessible if you want to us
			io.Fonts->Build();
			//Draw menu buttons
			float buttonWidth = 200.0f, buttonHeight = 50.0f, spacing = 20.0f;
			float totalHeight = buttonHeight * 3 + spacing * 2;
			ImVec2 center = ImVec2(winSize.x * 0.5f, winSize.y * 0.3f);
			ImVec2 textSize = ImGui::CalcTextSize("Paused");
			float textX = center.x - buttonWidth * 0.876f + (buttonWidth - textSize.x) * 0.5f;
			float textY = center.y - totalHeight * 0.5f - (buttonHeight + spacing);

			//Set Color
			ImGui::PushFont(bigFont);
			ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.71f, 0.2f, 0.2f, 0.9999f));
			// Set position so "Paused" is centered over the button row:
			ImGui::SetCursorScreenPos(ImVec2(center.x - buttonWidth * 1.85 + (buttonWidth - textSize.x) * 0.5f + 30, textY));
			ImGui::Text("HIGH SCORES");
			
			ImGui::SetCursorScreenPos(ImVec2(center.x - buttonWidth * 1.85 + (buttonWidth - textSize.x) * 0.5f + 30, center.y - totalHeight * 0.5f + (buttonHeight + spacing) ));
			ImGui::Text("%s", HighscoreDisplay1.c_str());

			ImGui::SetCursorScreenPos(ImVec2(center.x - buttonWidth * 1.85 + (buttonWidth - textSize.x) * 0.5f + 30, center.y - totalHeight * 0.5f + (buttonHeight + spacing)*2));
			ImGui::Text("%s", HighscoreDisplay2.c_str());

			ImGui::SetCursorScreenPos(ImVec2(center.x - buttonWidth * 1.85 + (buttonWidth - textSize.x) * 0.5f + 30, center.y - totalHeight * 0.5f + (buttonHeight + spacing)*3));
			ImGui::Text("%s", HighscoreDisplay3.c_str());

			ImGui::SetCursorScreenPos(ImVec2(center.x - buttonWidth * 1.85 + (buttonWidth - textSize.x) * 0.5f + 30, center.y - totalHeight * 0.5f + (buttonHeight + spacing)*4));
			ImGui::Text("%s", HighscoreDisplay4.c_str());
		
			ImGui::SetCursorScreenPos(ImVec2(center.x - buttonWidth * 1.85 + (buttonWidth - textSize.x) * 0.5f + 30, center.y - totalHeight * 0.5f + (buttonHeight + spacing) * 5));
			ImGui::Text("%s", HighscoreDisplay5.c_str());
		
			ImGui::PopStyleColor();
			ImGui::PopFont();
			ImGui::SetCursorScreenPos(ImVec2(center.x - buttonWidth * 0.5f, center.y - totalHeight * 0.5f + (buttonHeight + spacing) * 6));
			if (ImGui::Button("Return", ImVec2(buttonWidth, buttonHeight))) {
				gameState = GAME::GameState::OPTIONS; ;
			}
			ImGui::End();



			}
		

#pragma endregion
	}

	// run this code when a VulkanRenderer component is updated
	void Update_VulkanRenderer(entt::registry& registry, entt::entity entity)
	{
		
		
		unsigned int windowWidth, windowHeight;

		auto& vulkanRenderer = registry.get<VulkanRenderer>(entity);
		{
			float r = 0.12f, g = 0.12f, b = 0.16f, a = 1.0f;
			if (registry.ctx().contains<GAME::SceneColors>()) {
				const auto& sc = registry.ctx().get<GAME::SceneColors>();
				r = sc.clear[0]; g = sc.clear[1]; b = sc.clear[2]; a = sc.clear[3];
			}
			vulkanRenderer.clrAndDepth[0].color.float32[0] = r;
			vulkanRenderer.clrAndDepth[0].color.float32[1] = g;
			vulkanRenderer.clrAndDepth[0].color.float32[2] = b;
			vulkanRenderer.clrAndDepth[0].color.float32[3] = a;
		}

		if (-vulkanRenderer.vlkSurface.StartFrame(2, vulkanRenderer.clrAndDepth))
		{
			std::cout << "Failed to start frame!" << std::endl;
			return;
		}

		auto win = registry.get<GW::SYSTEM::GWindow>(entity);
		unsigned int frame;
		vulkanRenderer.vlkSurface.GetSwapchainCurrentImage(frame);

		VkCommandBuffer commandBuffer;
		unsigned int currentBuffer;
		vulkanRenderer.vlkSurface.GetSwapchainCurrentImage(currentBuffer);
		vulkanRenderer.vlkSurface.GetCommandBuffer(currentBuffer, (void**)&commandBuffer);

		ImGuiIO& io = ImGui::GetIO();
		IMGUI_Update(registry, entity, io);


		win.GetClientWidth(windowWidth);
		win.GetClientHeight(windowHeight);
		VkViewport viewport = CreateViewportFromWindowDimensions(windowWidth, windowHeight);
		vkCmdSetViewport(commandBuffer, 0, 1, &viewport);

		VkRect2D scissor = CreateScissorFromWindowDimensions(windowWidth, windowHeight);
		vkCmdSetScissor(commandBuffer, 0, 1, &scissor);

		vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, vulkanRenderer.pipeline);

		// Update uniform and storage buffers
		registry.patch<VulkanUniformBuffer>(entity);
	
			auto& group = registry.group<GeometryData, GPUInstance>(entt::get<>, entt::exclude<DoNotRender>); //Can have an exclude call
			group.sort<GeometryData>([](const GeometryData& a, const GeometryData& b) {
				return a < b;
				});

			std::vector<GPUInstance> GPUInstanceData;
			std::map<GeometryData, int> GeometryDataMap;

			for (auto entity : group)
			{
				auto& geometry = group.get<GeometryData>(entity);
				auto& instance = group.get<GPUInstance>(entity);
				auto& currentGeometry = GeometryDataMap.find(geometry);
				if (currentGeometry != GeometryDataMap.end())
				{
					currentGeometry->second++;
				}
				else
				{
					GeometryDataMap[geometry] = 1;
				}
				GPUInstanceData.push_back(instance);
			}

			registry.emplace<std::vector<GPUInstance>>(entity, GPUInstanceData);

		// Check for presence of the buffers first as they take a few frames before they are created
			auto& vertexBuffer = registry.get<VulkanVertexBuffer>(entity);
			auto& indexBuffer = registry.get<VulkanIndexBuffer>(entity);

			if (vertexBuffer.buffer != VK_NULL_HANDLE && indexBuffer.buffer != VK_NULL_HANDLE)
			{
				VkDeviceSize offsets[] = { 0 };
				vkCmdBindVertexBuffers(commandBuffer, 0, 1, &vertexBuffer.buffer, offsets);
				vkCmdBindIndexBuffer(commandBuffer, indexBuffer.buffer, 0, VkIndexType::VK_INDEX_TYPE_UINT32);
			}

			// TODO: Update buffers here before the bind of the descriptor sets

			registry.patch<VulkanGPUInstanceBuffer>(entity);

			vkCmdBindDescriptorSets(commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, vulkanRenderer.pipelineLayout, 0, 1, &vulkanRenderer.descriptorSets[frame], 0, nullptr);

			// TODO: Draw all the things that need drawing

			int instanceCount = 0;
			for (auto& geometry : GeometryDataMap)
			{
				vkCmdDrawIndexed(commandBuffer, geometry.first.indexCount, geometry.second, geometry.first.indexStart, geometry.first.vertexStart, instanceCount);
				instanceCount += geometry.second;
			}

			//// --- IMGUI RENDER ---
			

			ImGui::Render();
			ImGui_ImplVulkan_RenderDrawData(ImGui::GetDrawData(), commandBuffer);

			

		vulkanRenderer.vlkSurface.EndFrame(true);

		if (StartShutDown == true) {
			ImGui_ImplVulkan_Shutdown();
			ImGui::DestroyContext();
		
		}
	}

	// run this code when a VulkanRenderer component is updated
	void Destroy_VulkanRenderer(entt::registry& registry, entt::entity entity)
	{
		auto& vulkanRenderer = registry.get<VulkanRenderer>(entity);
		// wait till everything has completed
		vkDeviceWaitIdle(vulkanRenderer.device);
		CleanupMenuBackground(registry, entity);
		if (registry.ctx().contains<ImGUIRendere>())
			registry.ctx().get<ImGUIRendere>().Destory(vulkanRenderer.device);
	

		

		 // Destroy descriptor pools (all of them!)
		
		 if (vulkanRenderer.descriptorPool != nullptr) {
			 vkDestroyDescriptorPool(vulkanRenderer.device, vulkanRenderer.descriptorPool, nullptr);
			 vulkanRenderer.descriptorPool = nullptr;
		 }
		
		

		 // Destroy command pool (after freeing all command buffers!)
		 vkDestroyCommandPool(vulkanRenderer.device, vulkanRenderer.commandPool, nullptr);
		

	
		// Remove Buffer compontents
		registry.remove<VulkanIndexBuffer>(entity);
		registry.remove<VulkanVertexBuffer>(entity);
		registry.remove<VulkanGPUInstanceBuffer>(entity);
		registry.remove<VulkanUniformBuffer>(entity);


		vkDestroyDescriptorSetLayout(vulkanRenderer.device, vulkanRenderer.descriptorLayout, nullptr);
		// Release allocated shaders & pipeline
		vkDestroyShaderModule(vulkanRenderer.device, vulkanRenderer.vertexShader, nullptr);
		vkDestroyShaderModule(vulkanRenderer.device, vulkanRenderer.fragmentShader, nullptr);
		vkDestroyPipelineLayout(vulkanRenderer.device, vulkanRenderer.pipelineLayout, nullptr);
		vkDestroyPipeline(vulkanRenderer.device, vulkanRenderer.pipeline, nullptr);
	
	}

	// Use this MACRO to connect the EnTT Component Logic
	CONNECT_COMPONENT_LOGIC() {
		// register the Window component's logic
		registry.on_construct<VulkanRenderer>().connect<Construct_VulkanRenderer>();
		registry.on_update<VulkanRenderer>().connect<Update_VulkanRenderer>();
		registry.on_destroy<VulkanRenderer>().connect<Destroy_VulkanRenderer>();
		
	}

} // namespace DRAW