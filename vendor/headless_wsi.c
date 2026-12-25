/* headless_wsi.c : a swapchain without a window system, for tests and pictures on machines (or drivers, NVIDIA) that cannot present to VK_EXT_headless_surface.
   These functions stand in front of those of the Vulkan loader. Only when SDL_VIDEODRIVER=offscreen they do something of their own: the swapchain is a few ordinary images,
   acquiring gives the next one, presenting only waits for the drawing. Otherwise every call goes on to the loader. librw is not changed. */
#define _GNU_SOURCE
#ifdef _WIN32
#include <windows.h>
#define dlsym(next, name) (void*)GetProcAddress(LoadLibraryA("vulkan-1.dll"), name)
#else
#include <dlfcn.h>
#endif
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <vulkan/vulkan.h>

enum { MAX_IMAGES = 8 };
struct Chain { uint32_t num, next; VkImage images[MAX_IMAGES]; VkDeviceMemory memory[MAX_IMAGES]; };
static VkPhysicalDevice gPhysical;
static VkQueue gQueue;

static int
Headless(void)
{
	static int on = -1;
	if(on < 0){ const char *s = getenv("SDL_VIDEODRIVER"); on = s && strcmp(s, "offscreen") == 0; }
	return on;
}

static void *
Real(const char *name)
{
	void *p = dlsym(RTLD_NEXT, name);
	if(p == NULL){ fprintf(stderr, "headless_wsi: the Vulkan loader has no %s\n", name); abort(); }
	return p;
}
#define REAL(name) static PFN_##name real; if(real == NULL) real = (PFN_##name)Real(#name)

VKAPI_ATTR VkResult VKAPI_CALL
vkCreateDevice(VkPhysicalDevice physical, const VkDeviceCreateInfo *info, const VkAllocationCallbacks *a, VkDevice *device)
{
	REAL(vkCreateDevice);
	gPhysical = physical;
	return real(physical, info, a, device);
}

VKAPI_ATTR void VKAPI_CALL
vkGetDeviceQueue(VkDevice device, uint32_t family, uint32_t index, VkQueue *queue)
{
	REAL(vkGetDeviceQueue);
	real(device, family, index, queue);
	if(gQueue == VK_NULL_HANDLE) gQueue = *queue;
}

VKAPI_ATTR VkResult VKAPI_CALL
vkGetPhysicalDeviceSurfaceSupportKHR(VkPhysicalDevice physical, uint32_t family, VkSurfaceKHR surface, VkBool32 *supported)
{
	REAL(vkGetPhysicalDeviceSurfaceSupportKHR);
	if(!Headless()) return real(physical, family, surface, supported);
	*supported = VK_TRUE;
	return VK_SUCCESS;
}

VKAPI_ATTR VkResult VKAPI_CALL
vkGetPhysicalDeviceSurfaceCapabilitiesKHR(VkPhysicalDevice physical, VkSurfaceKHR surface, VkSurfaceCapabilitiesKHR *caps)
{
	REAL(vkGetPhysicalDeviceSurfaceCapabilitiesKHR);
	if(!Headless()) return real(physical, surface, caps);
	memset(caps, 0, sizeof(*caps));
	caps->minImageCount = 2; caps->maxImageCount = MAX_IMAGES;
	caps->currentExtent.width = caps->currentExtent.height = 0xFFFFFFFF;	/* the size of the window decides */
	caps->minImageExtent.width = caps->minImageExtent.height = 1;
	caps->maxImageExtent.width = caps->maxImageExtent.height = 8192;
	caps->maxImageArrayLayers = 1;
	caps->supportedTransforms = caps->currentTransform = VK_SURFACE_TRANSFORM_IDENTITY_BIT_KHR;
	caps->supportedCompositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR;
	caps->supportedUsageFlags = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_SAMPLED_BIT;
	return VK_SUCCESS;
}

VKAPI_ATTR VkResult VKAPI_CALL
vkGetPhysicalDeviceSurfaceFormatsKHR(VkPhysicalDevice physical, VkSurfaceKHR surface, uint32_t *num, VkSurfaceFormatKHR *formats)
{
	static const VkSurfaceFormatKHR list[2] = { { VK_FORMAT_B8G8R8A8_UNORM, VK_COLOR_SPACE_SRGB_NONLINEAR_KHR }, { VK_FORMAT_R8G8B8A8_UNORM, VK_COLOR_SPACE_SRGB_NONLINEAR_KHR } };
	REAL(vkGetPhysicalDeviceSurfaceFormatsKHR);
	if(!Headless()) return real(physical, surface, num, formats);
	if(formats == NULL){ *num = 2; return VK_SUCCESS; }
	uint32_t room = *num;
	*num = room < 2 ? room : 2;
	memcpy(formats, list, *num * sizeof(list[0]));
	return room < 2 ? VK_INCOMPLETE : VK_SUCCESS;
}

VKAPI_ATTR VkResult VKAPI_CALL
vkGetPhysicalDeviceSurfacePresentModesKHR(VkPhysicalDevice physical, VkSurfaceKHR surface, uint32_t *num, VkPresentModeKHR *modes)
{
	REAL(vkGetPhysicalDeviceSurfacePresentModesKHR);
	if(!Headless()) return real(physical, surface, num, modes);
	if(modes == NULL){ *num = 1; return VK_SUCCESS; }
	if(*num < 1) return VK_INCOMPLETE;
	*num = 1; modes[0] = VK_PRESENT_MODE_FIFO_KHR;
	return VK_SUCCESS;
}

VKAPI_ATTR void VKAPI_CALL
vkDestroySwapchainKHR(VkDevice device, VkSwapchainKHR swapchain, const VkAllocationCallbacks *a)
{
	REAL(vkDestroySwapchainKHR);
	if(!Headless()){ real(device, swapchain, a); return; }
	struct Chain *c = (struct Chain*)(uintptr_t)swapchain;
	if(c == NULL) return;
	vkDeviceWaitIdle(device);
	for(uint32_t i = 0; i < c->num; i++){ vkDestroyImage(device, c->images[i], NULL); vkFreeMemory(device, c->memory[i], NULL); }
	free(c);
}

VKAPI_ATTR VkResult VKAPI_CALL
vkCreateSwapchainKHR(VkDevice device, const VkSwapchainCreateInfoKHR *info, const VkAllocationCallbacks *a, VkSwapchainKHR *swapchain)
{
	REAL(vkCreateSwapchainKHR);
	if(!Headless()) return real(device, info, a, swapchain);
	VkPhysicalDeviceMemoryProperties memory;
	vkGetPhysicalDeviceMemoryProperties(gPhysical, &memory);
	struct Chain *c = calloc(1, sizeof(*c));
	uint32_t num = info->minImageCount < MAX_IMAGES ? info->minImageCount : MAX_IMAGES;
	for(uint32_t i = 0; i < num; i++){
		VkImageCreateInfo image = { VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO };
		image.imageType = VK_IMAGE_TYPE_2D; image.format = info->imageFormat;
		image.extent.width = info->imageExtent.width; image.extent.height = info->imageExtent.height; image.extent.depth = 1;
		image.mipLevels = 1; image.arrayLayers = 1; image.samples = VK_SAMPLE_COUNT_1_BIT; image.tiling = VK_IMAGE_TILING_OPTIMAL; image.usage = info->imageUsage;
		VkResult r = vkCreateImage(device, &image, NULL, &c->images[i]);
		if(r != VK_SUCCESS){ vkDestroySwapchainKHR(device, (VkSwapchainKHR)(uintptr_t)c, NULL); return r; }
		c->num++;
		VkMemoryRequirements need;
		vkGetImageMemoryRequirements(device, c->images[i], &need);
		VkMemoryAllocateInfo allocate = { VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO };
		allocate.allocationSize = need.size;
		for(uint32_t t = memory.memoryTypeCount; t-- > 0;)	/* a type on the device, else any that fits */
			if(need.memoryTypeBits & 1u << t && (memory.memoryTypes[t].propertyFlags & VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT || !(need.memoryTypeBits & 1u << allocate.memoryTypeIndex)))
				allocate.memoryTypeIndex = t;
		r = vkAllocateMemory(device, &allocate, NULL, &c->memory[i]);
		if(r == VK_SUCCESS) r = vkBindImageMemory(device, c->images[i], c->memory[i], 0);
		if(r != VK_SUCCESS){ vkDestroySwapchainKHR(device, (VkSwapchainKHR)(uintptr_t)c, NULL); return r; }
	}
	*swapchain = (VkSwapchainKHR)(uintptr_t)c;
	return VK_SUCCESS;
}

VKAPI_ATTR VkResult VKAPI_CALL
vkGetSwapchainImagesKHR(VkDevice device, VkSwapchainKHR swapchain, uint32_t *num, VkImage *images)
{
	REAL(vkGetSwapchainImagesKHR);
	if(!Headless()) return real(device, swapchain, num, images);
	struct Chain *c = (struct Chain*)(uintptr_t)swapchain;
	if(images == NULL){ *num = c->num; return VK_SUCCESS; }
	uint32_t room = *num;
	*num = room < c->num ? room : c->num;
	memcpy(images, c->images, *num * sizeof(VkImage));
	return room < c->num ? VK_INCOMPLETE : VK_SUCCESS;
}

VKAPI_ATTR VkResult VKAPI_CALL
vkAcquireNextImageKHR(VkDevice device, VkSwapchainKHR swapchain, uint64_t timeout, VkSemaphore semaphore, VkFence fence, uint32_t *index)
{
	REAL(vkAcquireNextImageKHR);
	if(!Headless()) return real(device, swapchain, timeout, semaphore, fence, index);
	struct Chain *c = (struct Chain*)(uintptr_t)swapchain;
	*index = c->next;
	c->next = (c->next + 1) % c->num;
	/* the image is free when everything before has been drawn: one queue, so its order is enough */
	VkSubmitInfo submit = { VK_STRUCTURE_TYPE_SUBMIT_INFO };
	submit.signalSemaphoreCount = semaphore != VK_NULL_HANDLE;
	submit.pSignalSemaphores = &semaphore;
	return vkQueueSubmit(gQueue, 1, &submit, fence);
}

VKAPI_ATTR VkResult VKAPI_CALL
vkQueuePresentKHR(VkQueue queue, const VkPresentInfoKHR *info)
{
	REAL(vkQueuePresentKHR);
	if(!Headless()) return real(queue, info);
	VkPipelineStageFlags stages[16];
	for(int i = 0; i < 16; i++) stages[i] = VK_PIPELINE_STAGE_ALL_COMMANDS_BIT;
	VkSubmitInfo submit = { VK_STRUCTURE_TYPE_SUBMIT_INFO };
	submit.waitSemaphoreCount = info->waitSemaphoreCount;
	submit.pWaitSemaphores = info->pWaitSemaphores;
	submit.pWaitDstStageMask = stages;
	VkResult r = vkQueueSubmit(queue, 1, &submit, VK_NULL_HANDLE);
	if(info->pResults) for(uint32_t i = 0; i < info->swapchainCount; i++) info->pResults[i] = r;
	return r;
}
