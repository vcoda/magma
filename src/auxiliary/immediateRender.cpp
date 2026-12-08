/*
Magma - Abstraction layer over Khronos Vulkan API.
Copyright (C) 2018-2025 Victor Coda.

This program is free software: you can redistribute it and/or modify
it under the terms of the GNU General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

This program is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
GNU General Public License for more details.

You should have received a copy of the GNU General Public License
along with this program. If not, see <https://www.gnu.org/licenses/>.
*/
#include "pch.h"
#pragma hdrstop
#include "immediateRender.h"
#include "graphicsPipelineCache.h"
#include "../objects/physicalDevice.h"
#include "../objects/device.h"
#include "../objects/deviceMemory.h"
#include "../objects/commandBuffer.h"
#include "../objects/pipelineLibrary.h"
#include "../objects/graphicsPipeline.h"
#include "../objects/renderPass.h"
#include "../objects/shaderModule.h"
#include "../objects/vertexBuffer.h"
#include "../states/vertexInputStructure.h"
#include "../states/inputAssemblyState.h"
#include "../states/viewportState.h"
#include "../states/tesselationState.h"
#include "../misc/deviceFeatures.h"
#include "../misc/featureQuery.h"
#include "../misc/pushConstantRange.h"
#include "../packed/unpackColor.h"

namespace magma::aux
{
ImmediateRender::ImmediateRender(const uint32_t maxVertexCount, std::unique_ptr<RenderPass> renderPass,
    std::shared_ptr<PipelineLayout> layout /* nullptr */,
    std::shared_ptr<Allocator> allocator /* nullptr */):
    maxVertexCount(maxVertexCount),
    wideLinesEnabled(renderPass->getDevice()->getEnabledFeatures().wideLines),
    largePointsEnabled(renderPass->getDevice()->getEnabledFeatures().largePoints),
    stippledLinesEnabled(renderPass->getDevice()->getFeatureQuery()->stippledLinesEnabled()),
    sharedLayout(std::move(layout)),
    pipelineCache(std::make_unique<GraphicsPipelineCache>(renderPass->getDevice(), true, false,
    #ifdef VK_KHR_pipeline_library
        nullptr,
    #endif
        MAGMA_HOST_ALLOCATOR(allocator))),
    renderPass(std::move(renderPass)),
    rasterizationState(renderstate::fillCullBackCcw),
    multisampleState(renderstate::dontMultisample),
    depthStencilState(renderstate::depthAlwaysDontWrite),
    colorBlendState(renderstate::dontBlendRgba)
{
    const std::shared_ptr<Device>& device = pipelineCache->getDevice();
    const std::shared_ptr<PhysicalDevice>& physicalDevice = device->getPhysicalDevice();
    const VkPhysicalDeviceProperties properties = physicalDevice->getProperties();
    const VkPhysicalDeviceLimits& limits = properties.limits;
    pointSizeRange[0] = limits.pointSizeRange[0];
    pointSizeRange[1] = limits.pointSizeRange[1];
    lineWidthRange[0] = limits.lineWidthRange[0];
    lineWidthRange[1] = limits.lineWidthRange[1];
    pointSizeGranularity = limits.pointSizeGranularity;
    lineWidthGranularity = limits.lineWidthGranularity;
    const std::unique_ptr<DeviceFeatures>& features = device->getPhysicalDevice()->features();
    const bool stagedPool = features->supportsDeviceLocalHostVisibleMemory();
    vertexBuffer = std::make_unique<DynamicVertexBuffer>(device, (maxVertexCount + 1) * sizeof(Vertex), stagedPool, allocator);
    if (!sharedLayout)
    {   // If layout hasn't been specified, create a default one
        constexpr push::VertexConstantRange<PushConstants> pushConstantRange;
        sharedLayout = std::make_shared<PipelineLayout>(device, pushConstantRange, MAGMA_HOST_ALLOCATOR(allocator));
    }
    constexpr
    #include "spirv/output/immv"
    constexpr
    #include "spirv/output/immf"
    constexpr hash_t vsImmHash = core::hashArray(vsImm);
    constexpr hash_t fsImmHash = core::hashArray(fsImm);
    std::shared_ptr<ShaderModule> vertexShader = std::make_shared<ShaderModule>(device, vsImm, vsImmHash, MAGMA_HOST_ALLOCATOR(allocator), false);
    std::shared_ptr<ShaderModule> fragmentShader = std::make_shared<ShaderModule>(device, fsImm, fsImmHash, MAGMA_HOST_ALLOCATOR(allocator), false);
    shaderStages.emplace_back(VK_SHADER_STAGE_VERTEX_BIT, std::move(vertexShader), "main");
    shaderStages.emplace_back(VK_SHADER_STAGE_FRAGMENT_BIT, std::move(fragmentShader), "main");
    setIdentity();
    memcpy(viewProj, world, sizeof(world));
}

const std::unique_ptr<PipelineCache>& ImmediateRender::getPipelineCache() const noexcept
{
    return pipelineCache->getPipelineCache();
}

bool ImmediateRender::beginPrimitive(VkPrimitiveTopology topology,
    const char *labelName /* nullptr */,
    uint32_t labelColor /* 0xFFFFFFFF */)
{
    MAGMA_ASSERT(!insidePrimitive);
    if (insidePrimitive)
        return false;
    if (!v)
    {
        v = (Vertex *)vertexBuffer->getMemory()->map();
        if (!v)
            return false;
        // Set attributes to initial state
        normal(0.f, 0.f, 0.f);
        color(1.f, 1.f, 1.f, 1.f);
        texCoord(0.f, 0.f);
        pointSize(1.f);
    }
    Primitive primitive;
    primitive.wideLineState = (rasterizationState.lineWidth > 1.f);
    primitive.stippledLineState = stippledLineState;
    primitive.pipeline = lookupPipeline(topology, primitive.wideLineState, primitive.stippledLineState);
    primitive.lineWidth = lineWidth;
    primitive.lineStippleFactor = lineStippleFactor;
    primitive.lineStipplePattern = lineStipplePattern;
    memcpy(primitive.world, world, sizeof(world));
    primitive.vertexCount = 0;
    primitive.firstVertex = vertexCount;
    primitive.labelName = labelName;
    primitive.labelColor = labelColor;
    primitives.push_back(primitive);
    insidePrimitive = true;
    return true;
}

bool ImmediateRender::endPrimitive(bool loop /* false */) noexcept
{
    MAGMA_ASSERT(insidePrimitive);
    if (!insidePrimitive)
        return false;
    if (loop && (primitives.back().vertexCount > 0))
    {
        MAGMA_ASSERT(vertexCount < maxVertexCount);
        if (vertexCount >= maxVertexCount)
        {
            insidePrimitive = false;
            return false;
        }
        // Propagate state to the next vertex
        Vertex *last = v;
        *++v = *last;
        // Copy first to last
        const Vertex *first = last - primitives.back().vertexCount;
        *last = *first;
        ++primitives.back().vertexCount;
        ++vertexCount;
    }
    insidePrimitive = false;
    return true;
}

bool ImmediateRender::commitPrimitives(lent_ptr<CommandBuffer> cmdBuffer,
    bool freePrimitiveList /* true */) noexcept
{
    MAGMA_ASSERT(!insidePrimitive);
    if (insidePrimitive || primitives.empty())
        return false;
    cmdBuffer->bindVertexBuffer(0, vertexBuffer);
    std::shared_ptr<GraphicsPipeline> prevPipeline;
    PushConstants pushConstants;
    memcpy(pushConstants.viewProj, viewProj, sizeof(viewProj));
    for (auto const& primitive: primitives)
    {
        if (primitive.labelName)
        {
            float r, g, b, a;
            packed::dwordToFloat4(primitive.labelColor, r, g, b, a);
        #if defined(VK_EXT_debug_utils)
            cmdBuffer->beginDebugLabel(primitive.labelName, r, g, b, a);
        #elif defined(VK_EXT_debug_marker)
            cmdBuffer->beginDebugMarker(primitive.labelName, r, g, b, a);
        #endif
        }
        if (primitive.pipeline != prevPipeline)
        {
            cmdBuffer->bindPipeline(primitive.pipeline);
            prevPipeline = primitive.pipeline;
        }
        if (wideLinesEnabled && !primitive.wideLineState)
            cmdBuffer->setLineWidth(primitive.lineWidth);
    #ifdef VK_EXT_line_rasterization
        if (stippledLinesEnabled && !primitive.stippledLineState)
            cmdBuffer->setLineStipple(primitive.lineStippleFactor, primitive.lineStipplePattern);
    #endif // VK_EXT_line_rasterization
        memcpy(pushConstants.world, primitive.world, sizeof(primitive.world));
        cmdBuffer->pushConstantBlock(sharedLayout, VK_SHADER_STAGE_VERTEX_BIT, pushConstants);
        cmdBuffer->draw(primitive.vertexCount, primitive.firstVertex);
        if (primitive.labelName)
        {
        #if defined(VK_EXT_debug_utils)
            cmdBuffer->endDebugLabel();
        #elif defined(VK_EXT_debug_marker)
            cmdBuffer->endDebugMarker();
        #endif
        }
    }
    if (freePrimitiveList)
        reset();
    return true;
}

bool ImmediateRender::reset() noexcept
{
    MAGMA_ASSERT(!insidePrimitive);
    if (insidePrimitive)
        return false;
    if (vertexBuffer->getMemory()->mapped())
    {
        vertexBuffer->getMemory()->unmap();
        v = nullptr;
    }
    primitives.clear();
    vertexCount = 0;
    return true;
}

std::shared_ptr<GraphicsPipeline> ImmediateRender::lookupPipeline(VkPrimitiveTopology topology, bool wideLineState, bool stippledLineState)
{
    MAGMA_UNUSED(stippledLineState);
    static constexpr VertexInputStructure<Vertex, 4> vertexInputState({
        MAGMA_VERTEX_ATTRIBUTE(Vertex, position, 0),
        MAGMA_VERTEX_ATTRIBUTE(Vertex, normalPSize, 1),
        MAGMA_VERTEX_ATTRIBUTE(Vertex, color, 2),
        MAGMA_VERTEX_ATTRIBUTE(Vertex, texCoord, 3)
    });
    constexpr const InputAssemblyState *inputAssemblyStates[] = {
        &renderstate::pointList,
        &renderstate::lineList,
        &renderstate::lineStrip,
        &renderstate::triangleList,
        &renderstate::triangleStrip,
        &renderstate::triangleFan,
        &renderstate::lineListWithAdjacency,
        &renderstate::lineStripWithAdjacency,
        &renderstate::triangleListWithAdjacency,
        &renderstate::triangleStripWithAdjacency,
        &renderstate::patchList};
    std::vector<VkDynamicState> dynamicStates = {VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR};
    if (wideLinesEnabled && !wideLineState)
        dynamicStates.push_back(VK_DYNAMIC_STATE_LINE_WIDTH);
#ifdef VK_EXT_line_rasterization
    if (stippledLinesEnabled && !stippledLineState)
        dynamicStates.push_back(VK_DYNAMIC_STATE_LINE_STIPPLE_EXT);
#endif
    // Create new or grab existing graphics pipeline
    return pipelineCache->lookupPipeline(shaderStages,
        vertexInputState, *inputAssemblyStates[topology],
        TesselationState(), ViewportState(),
        rasterizationState, multisampleState,
        depthStencilState, colorBlendState, dynamicStates,
        sharedLayout, renderPass, 0);
}
} // namespace magma::aux
