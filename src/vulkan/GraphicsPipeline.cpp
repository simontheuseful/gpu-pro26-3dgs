#include "vulkan/GraphicsPipeline.hpp"
void GraphicsPipeline::create(Device const& device, SwapChain const& swapChain, DescriptorSetLayout const& descriptorSetLayout)
{
    // .exe is inside the Debug folder, so first we need to exit it to get to the shaders folder
    std::cout << "current path" << std::filesystem::current_path() << std::endl;
    vk::raii::ShaderModule shaderModule = ShaderUtils::createShaderModule(ShaderUtils::readFile(SHADER_DIR "shader.spv"), device);

    // the member pSpecializationInfo allows to specify shader constants
    vk::PipelineShaderStageCreateInfo vertShaderStageInfo{ .stage = vk::ShaderStageFlagBits::eVertex, .module = shaderModule,  .pName = "vertMain" };
    vk::PipelineShaderStageCreateInfo fragShaderStageInfo{ .stage = vk::ShaderStageFlagBits::eFragment, .module = shaderModule, .pName = "fragMain" };

    vk::PipelineShaderStageCreateInfo shaderStages[] = {vertShaderStageInfo, fragShaderStageInfo};	

    vk::PipelineVertexInputStateCreateInfo vertexInputInfo;
    vk::PipelineInputAssemblyStateCreateInfo inputAssembly{.topology = vk::PrimitiveTopology::eTriangleStrip}; // one 4-vertex quad per gaussian instance
    // scissor rectangels define in which regions pixels will be stored
    vk::PipelineViewportStateCreateInfo viewportState{.viewportCount = 1, .scissorCount = 1};

    vk::PipelineRasterizationStateCreateInfo rasterizer{.depthClampEnable        = vk::False, // fragments beyond near and far clipping plane are not clamped to them
                                                .rasterizerDiscardEnable = vk::False, // if true, geometry never passes through rasterizer 
                                                .polygonMode             = vk::PolygonMode::eFill, // fill the area of polygon with fragments (could also be set to just lines or vertices)
                                                .cullMode                = vk::CullModeFlagBits::eNone, // quads are built from eigenvectors, so their winding is arbitrary
                                                .frontFace               = vk::FrontFace::eCounterClockwise,
                                                .depthBiasEnable         = vk::False, // rasterizer can not alter depth values
                                                .lineWidth               = 1.0f};

    vk::PipelineMultisampleStateCreateInfo multisampling{.rasterizationSamples = vk::SampleCountFlagBits::e1, .sampleShadingEnable = vk::False};

    // contains the color configuration per attached framebuffer 
    // premultiplied alpha blending: dst = src + (1 - src.a) * dst
    // (gaussians must be sorted back to front once they have different colors;
    //  with one uniform color the result of the "over" operator is order independent)
    vk::PipelineColorBlendAttachmentState colorBlendAttachment{
    .blendEnable         = vk::True,
    .srcColorBlendFactor = vk::BlendFactor::eOne,
    .dstColorBlendFactor = vk::BlendFactor::eOneMinusSrcAlpha,
    .colorBlendOp        = vk::BlendOp::eAdd,
    .srcAlphaBlendFactor = vk::BlendFactor::eOne,
    .dstAlphaBlendFactor = vk::BlendFactor::eOneMinusSrcAlpha,
    .alphaBlendOp        = vk::BlendOp::eAdd,
    .colorWriteMask = vk::ColorComponentFlagBits::eR | vk::ColorComponentFlagBits::eG | vk::ColorComponentFlagBits::eB | vk::ColorComponentFlagBits::eA};

    // contains the global color blending settings
    vk::PipelineColorBlendStateCreateInfo colorBlending{
    .logicOpEnable = vk::False, .logicOp = vk::LogicOp::eCopy, .attachmentCount = 1, .pAttachments = &colorBlendAttachment};

    std::vector<vk::DynamicState>      dynamicStates = {vk::DynamicState::eViewport, vk::DynamicState::eScissor};
    vk::PipelineDynamicStateCreateInfo dynamicState{.dynamicStateCount = static_cast<uint32_t>(dynamicStates.size()), .pDynamicStates = dynamicStates.data()};

    // TODO: check setLayoutCount and make it no bug prone
    vk::PipelineLayoutCreateInfo pipelineLayoutInfo{
        .setLayoutCount = 1,
        .pSetLayouts = &*descriptorSetLayout.getDescriptorSetLayout(),
        .pushConstantRangeCount = 0,
    };
    pipelineLayout = vk::raii::PipelineLayout(device.getLogical(), pipelineLayoutInfo);

    // reference each stage of the pipeline
    vk::StructureChain<vk::GraphicsPipelineCreateInfo, vk::PipelineRenderingCreateInfo> pipelineCreateInfoChain = {
        {.stageCount          = 2,
        .pStages             = shaderStages,
        .pVertexInputState   = &vertexInputInfo,
        .pInputAssemblyState = &inputAssembly,
        .pViewportState      = &viewportState,
        .pRasterizationState = &rasterizer,
        .pMultisampleState   = &multisampling,
        .pColorBlendState    = &colorBlending,
        .pDynamicState       = &dynamicState,
        .layout              = pipelineLayout,
        .renderPass          = nullptr}, // we are using dynamic render pass and not the traditional
        {.colorAttachmentCount = 1, .pColorAttachmentFormats = &swapChain.getSCSurfaceFormat().format}};

        // create the pipeline
        graphicsPipeline = vk::raii::Pipeline(device.getLogical(), nullptr, pipelineCreateInfoChain.get<vk::GraphicsPipelineCreateInfo>());
}

