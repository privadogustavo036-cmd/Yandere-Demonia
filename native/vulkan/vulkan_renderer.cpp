// Renderizador Vulkan offscreen da Yandere Demonia.
// Alvo: Vulkan 1.4 (a versao mais recente da API; nao existe "Vulkan 1.8").
// Funciona em GPU real ou driver de software (Lavapipe/SwiftShader).
#include <vulkan/vulkan.h>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {
void check(VkResult r, const char* what) {
    if (r != VK_SUCCESS) throw std::runtime_error(std::string(what) + " falhou (VkResult=" + std::to_string((int)r) + ")");
}
std::vector<char> readFile(const std::string& path) {
    std::ifstream f(path, std::ios::binary | std::ios::ate);
    if (!f) throw std::runtime_error("Nao abriu " + path);
    size_t size = (size_t)f.tellg();
    std::vector<char> data(size);
    f.seekg(0); f.read(data.data(), size);
    return data;
}
uint32_t findMemory(VkPhysicalDevice dev, uint32_t typeBits, VkMemoryPropertyFlags props) {
    VkPhysicalDeviceMemoryProperties mp{};
    vkGetPhysicalDeviceMemoryProperties(dev, &mp);
    for (uint32_t i = 0; i < mp.memoryTypeCount; i++)
        if ((typeBits & (1u << i)) && (mp.memoryTypes[i].propertyFlags & props) == props) return i;
    throw std::runtime_error("Tipo de memoria Vulkan nao encontrado");
}
struct Push { float time; float aspect; };
} // namespace

int main(int argc, char** argv) {
    const uint32_t W = argc > 3 ? (uint32_t)atoi(argv[3]) : 1280;
    const uint32_t H = argc > 4 ? (uint32_t)atoi(argv[4]) : 720;
    const std::string outPath = argc > 1 ? argv[1] : "art/vulkan.ppm";
    const std::string shaderDir = argc > 2 ? argv[2] : "shaders";
    const float time = argc > 5 ? (float)atof(argv[5]) : 1.25f;

    try {
        VkApplicationInfo app{VK_STRUCTURE_TYPE_APPLICATION_INFO};
        app.pApplicationName = "Yandere Demonia";
        app.applicationVersion = VK_MAKE_VERSION(0, 2, 0);
        app.pEngineName = "Yuna Engine (C++)";
        app.apiVersion = VK_API_VERSION_1_4; // alvo mais recente da API
        VkInstanceCreateInfo ici{VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO};
        ici.pApplicationInfo = &app;
        VkInstance instance{};
        VkResult r = vkCreateInstance(&ici, nullptr, &instance);
        if (r != VK_SUCCESS) { // loader/driver antigo: tenta 1.3
            app.apiVersion = VK_API_VERSION_1_3;
            check(vkCreateInstance(&ici, nullptr, &instance), "vkCreateInstance");
        }
        uint32_t loaderVersion = 0;
        vkEnumerateInstanceVersion(&loaderVersion);
        printf("Vulkan loader: %u.%u.%u | alvo da aplicacao: 1.4\n",
               VK_VERSION_MAJOR(loaderVersion), VK_VERSION_MINOR(loaderVersion), VK_VERSION_PATCH(loaderVersion));

        uint32_t devCount = 0;
        vkEnumeratePhysicalDevices(instance, &devCount, nullptr);
        if (!devCount) throw std::runtime_error("Nenhum dispositivo Vulkan (sem GPU nem driver de software)");
        std::vector<VkPhysicalDevice> devices(devCount);
        vkEnumeratePhysicalDevices(instance, &devCount, devices.data());
        VkPhysicalDevice phys = devices[0];
        VkPhysicalDeviceProperties props{};
        vkGetPhysicalDeviceProperties(phys, &props);
        printf("Dispositivo: %s | Vulkan %u.%u.%u | tipo %d\n", props.deviceName,
               VK_VERSION_MAJOR(props.apiVersion), VK_VERSION_MINOR(props.apiVersion),
               VK_VERSION_PATCH(props.apiVersion), (int)props.deviceType);

        uint32_t qCount = 0;
        vkGetPhysicalDeviceQueueFamilyProperties(phys, &qCount, nullptr);
        std::vector<VkQueueFamilyProperties> queues(qCount);
        vkGetPhysicalDeviceQueueFamilyProperties(phys, &qCount, queues.data());
        uint32_t qFamily = UINT32_MAX;
        for (uint32_t i = 0; i < qCount; i++)
            if (queues[i].queueFlags & VK_QUEUE_GRAPHICS_BIT) { qFamily = i; break; }
        if (qFamily == UINT32_MAX) throw std::runtime_error("Sem fila grafica");

        float prio = 1.0f;
        VkDeviceQueueCreateInfo qci{VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO};
        qci.queueFamilyIndex = qFamily; qci.queueCount = 1; qci.pQueuePriorities = &prio;
        VkDeviceCreateInfo dci{VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO};
        dci.queueCreateInfoCount = 1; dci.pQueueCreateInfos = &qci;
        VkDevice device{};
        check(vkCreateDevice(phys, &dci, nullptr, &device), "vkCreateDevice");
        VkQueue queue{};
        vkGetDeviceQueue(device, qFamily, 0, &queue);

        const VkFormat format = VK_FORMAT_R8G8B8A8_UNORM;
        VkImageCreateInfo img{VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO};
        img.imageType = VK_IMAGE_TYPE_2D; img.format = format;
        img.extent = {W, H, 1}; img.mipLevels = 1; img.arrayLayers = 1;
        img.samples = VK_SAMPLE_COUNT_1_BIT; img.tiling = VK_IMAGE_TILING_OPTIMAL;
        img.usage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT;
        img.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
        VkImage image{};
        check(vkCreateImage(device, &img, nullptr, &image), "vkCreateImage");
        VkMemoryRequirements memReq{};
        vkGetImageMemoryRequirements(device, image, &memReq);
        VkMemoryAllocateInfo mai{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};
        mai.allocationSize = memReq.size;
        mai.memoryTypeIndex = findMemory(phys, memReq.memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
        VkDeviceMemory imageMem{};
        check(vkAllocateMemory(device, &mai, nullptr, &imageMem), "vkAllocateMemory(image)");
        vkBindImageMemory(device, image, imageMem, 0);

        VkImageViewCreateInfo view{VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO};
        view.image = image; view.viewType = VK_IMAGE_VIEW_TYPE_2D; view.format = format;
        view.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1};
        VkImageView imageView{};
        check(vkCreateImageView(device, &view, nullptr, &imageView), "vkCreateImageView");

        VkAttachmentDescription att{};
        att.format = format; att.samples = VK_SAMPLE_COUNT_1_BIT;
        att.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR; att.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
        att.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
        att.finalLayout = VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL;
        VkAttachmentReference ref{0, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL};
        VkSubpassDescription sub{};
        sub.pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS;
        sub.colorAttachmentCount = 1; sub.pColorAttachments = &ref;
        VkRenderPassCreateInfo rp{VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO};
        rp.attachmentCount = 1; rp.pAttachments = &att;
        rp.subpassCount = 1; rp.pSubpasses = &sub;
        VkRenderPass renderPass{};
        check(vkCreateRenderPass(device, &rp, nullptr, &renderPass), "vkCreateRenderPass");

        VkFramebufferCreateInfo fb{VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO};
        fb.renderPass = renderPass; fb.attachmentCount = 1; fb.pAttachments = &imageView;
        fb.width = W; fb.height = H; fb.layers = 1;
        VkFramebuffer framebuffer{};
        check(vkCreateFramebuffer(device, &fb, nullptr, &framebuffer), "vkCreateFramebuffer");

        auto makeModule = [&](const std::string& path) {
            auto code = readFile(path);
            VkShaderModuleCreateInfo sm{VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO};
            sm.codeSize = code.size();
            sm.pCode = reinterpret_cast<const uint32_t*>(code.data());
            VkShaderModule mod{};
            check(vkCreateShaderModule(device, &sm, nullptr, &mod), "vkCreateShaderModule");
            return mod;
        };
        VkShaderModule vert = makeModule(shaderDir + "/scene.vert.spv");
        VkShaderModule frag = makeModule(shaderDir + "/scene.frag.spv");
        VkPipelineShaderStageCreateInfo stages[2]{};
        stages[0] = {VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO};
        stages[0].stage = VK_SHADER_STAGE_VERTEX_BIT; stages[0].module = vert; stages[0].pName = "main";
        stages[1] = {VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO};
        stages[1].stage = VK_SHADER_STAGE_FRAGMENT_BIT; stages[1].module = frag; stages[1].pName = "main";

        VkPipelineVertexInputStateCreateInfo vin{VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO};
        VkPipelineInputAssemblyStateCreateInfo ia{VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO};
        ia.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
        VkViewport viewport{0, 0, (float)W, (float)H, 0, 1};
        VkRect2D scissor{{0, 0}, {W, H}};
        VkPipelineViewportStateCreateInfo vp{VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO};
        vp.viewportCount = 1; vp.pViewports = &viewport; vp.scissorCount = 1; vp.pScissors = &scissor;
        VkPipelineRasterizationStateCreateInfo rs{VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO};
        rs.polygonMode = VK_POLYGON_MODE_FILL; rs.cullMode = VK_CULL_MODE_NONE;
        rs.frontFace = VK_FRONT_FACE_COUNTER_CLOCKWISE; rs.lineWidth = 1.0f;
        VkPipelineMultisampleStateCreateInfo ms{VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO};
        ms.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;
        VkPipelineColorBlendAttachmentState blend{};
        blend.colorWriteMask = VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT |
                               VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT;
        VkPipelineColorBlendStateCreateInfo cb{VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO};
        cb.attachmentCount = 1; cb.pAttachments = &blend;

        VkPushConstantRange pushRange{VK_SHADER_STAGE_FRAGMENT_BIT, 0, sizeof(Push)};
        VkPipelineLayoutCreateInfo pl{VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO};
        pl.pushConstantRangeCount = 1; pl.pPushConstantRanges = &pushRange;
        VkPipelineLayout layout{};
        check(vkCreatePipelineLayout(device, &pl, nullptr, &layout), "vkCreatePipelineLayout");

        VkGraphicsPipelineCreateInfo gp{VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO};
        gp.stageCount = 2; gp.pStages = stages; gp.pVertexInputState = &vin;
        gp.pInputAssemblyState = &ia; gp.pViewportState = &vp; gp.pRasterizationState = &rs;
        gp.pMultisampleState = &ms; gp.pColorBlendState = &cb;
        gp.layout = layout; gp.renderPass = renderPass;
        VkPipeline pipeline{};
        check(vkCreateGraphicsPipelines(device, VK_NULL_HANDLE, 1, &gp, nullptr, &pipeline), "vkCreateGraphicsPipelines");

        // Buffer de leitura (host-visible)
        VkBufferCreateInfo buf{VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO};
        buf.size = (VkDeviceSize)W * H * 4;
        buf.usage = VK_BUFFER_USAGE_TRANSFER_DST_BIT;
        VkBuffer readback{};
        check(vkCreateBuffer(device, &buf, nullptr, &readback), "vkCreateBuffer");
        vkGetBufferMemoryRequirements(device, readback, &memReq);
        mai.allocationSize = memReq.size;
        mai.memoryTypeIndex = findMemory(phys, memReq.memoryTypeBits,
            VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);
        VkDeviceMemory bufMem{};
        check(vkAllocateMemory(device, &mai, nullptr, &bufMem), "vkAllocateMemory(buffer)");
        vkBindBufferMemory(device, readback, bufMem, 0);

        VkCommandPoolCreateInfo pool{VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO};
        pool.queueFamilyIndex = qFamily;
        VkCommandPool cmdPool{};
        check(vkCreateCommandPool(device, &pool, nullptr, &cmdPool), "vkCreateCommandPool");
        VkCommandBufferAllocateInfo cba{VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO};
        cba.commandPool = cmdPool; cba.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY; cba.commandBufferCount = 1;
        VkCommandBuffer cmd{};
        check(vkAllocateCommandBuffers(device, &cba, &cmd), "vkAllocateCommandBuffers");
        VkCommandBufferBeginInfo begin{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
        vkBeginCommandBuffer(cmd, &begin);
        VkClearValue clear{{{0.05f, 0.03f, 0.12f, 1.0f}}};
        VkRenderPassBeginInfo rpb{VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO};
        rpb.renderPass = renderPass; rpb.framebuffer = framebuffer;
        rpb.renderArea = {{0, 0}, {W, H}}; rpb.clearValueCount = 1; rpb.pClearValues = &clear;
        vkCmdBeginRenderPass(cmd, &rpb, VK_SUBPASS_CONTENTS_INLINE);
        vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, pipeline);
        Push push{time, (float)W / (float)H};
        vkCmdPushConstants(cmd, layout, VK_SHADER_STAGE_FRAGMENT_BIT, 0, sizeof(push), &push);
        vkCmdDraw(cmd, 3, 1, 0, 0);
        vkCmdEndRenderPass(cmd);
        VkBufferImageCopy region{};
        region.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1};
        region.imageExtent = {W, H, 1};
        vkCmdCopyImageToBuffer(cmd, image, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, readback, 1, &region);
        vkEndCommandBuffer(cmd);

        VkSubmitInfo submit{VK_STRUCTURE_TYPE_SUBMIT_INFO};
        submit.commandBufferCount = 1; submit.pCommandBuffers = &cmd;
        check(vkQueueSubmit(queue, 1, &submit, VK_NULL_HANDLE), "vkQueueSubmit");
        check(vkQueueWaitIdle(queue), "vkQueueWaitIdle");

        void* mapped = nullptr;
        check(vkMapMemory(device, bufMem, 0, (VkDeviceSize)W * H * 4, 0, &mapped), "vkMapMemory");
        std::ofstream out(outPath, std::ios::binary);
        if (!out) throw std::runtime_error("Nao criou " + outPath);
        out << "P6\n" << W << " " << H << "\n255\n";
        const uint8_t* px = static_cast<const uint8_t*>(mapped);
        for (uint32_t i = 0; i < W * H; i++) out.write(reinterpret_cast<const char*>(px + i * 4), 3);
        vkUnmapMemory(device, bufMem);
        printf("Frame Vulkan renderizado: %s (%ux%u)\n", outPath.c_str(), W, H);

        vkDestroyCommandPool(device, cmdPool, nullptr);
        vkDestroyBuffer(device, readback, nullptr);
        vkFreeMemory(device, bufMem, nullptr);
        vkDestroyPipeline(device, pipeline, nullptr);
        vkDestroyPipelineLayout(device, layout, nullptr);
        vkDestroyShaderModule(device, vert, nullptr);
        vkDestroyShaderModule(device, frag, nullptr);
        vkDestroyFramebuffer(device, framebuffer, nullptr);
        vkDestroyRenderPass(device, renderPass, nullptr);
        vkDestroyImageView(device, imageView, nullptr);
        vkDestroyImage(device, image, nullptr);
        vkFreeMemory(device, imageMem, nullptr);
        vkDestroyDevice(device, nullptr);
        vkDestroyInstance(instance, nullptr);
        return 0;
    } catch (const std::exception& e) {
        fprintf(stderr, "ERRO Vulkan: %s\n", e.what());
        return 1;
    }
}
