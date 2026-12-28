/*
Magma - Abstraction layer over Khronos Vulkan API.
Copyright (C) 2018-2026 Victor Coda.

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
#pragma once

namespace magma
{
    /* Structure specifying a 3x4 affine transformation matrix. */

#ifdef VK_KHR_acceleration_structure
    struct TransformMatrix : VkTransformMatrixKHR
    {
        constexpr TransformMatrix() noexcept;
        constexpr TransformMatrix(
            float _00, float _01, float _02, float _03,
            float _10, float _11, float _12, float _13,
            float _20, float _21, float _22, float _23) noexcept;
        template<int M, int N>
        constexpr TransformMatrix(const float (&m)[M][N]) noexcept;
        template<class Matrix>
        constexpr TransformMatrix(const Matrix& m) noexcept;
        constexpr TransformMatrix(float tx, float ty, float tz) noexcept;
        constexpr TransformMatrix(float s, float tx, float ty, float tz) noexcept;
        constexpr TransformMatrix(
            float sx, float sy, float sz,
            float tx, float ty, float tz) noexcept;
        constexpr TransformMatrix(const VkTransformMatrixKHR&) noexcept;
    };

    /* Acceleration structure instances can be built into top-level
       acceleration structures. Each acceleration structure instance
       is a separate entry in the top-level acceleration structure
       which includes all the geometry of a bottom-level acceleration
       structure at a transformed location. Multiple instances
       can point to the same bottom level acceleration structure. */

    struct AccelerationStructureInstance : VkAccelerationStructureInstanceKHR
    {
        constexpr AccelerationStructureInstance() noexcept;
        void init(lent_ptr<BottomLevelAccelerationStructure> accelerationStructure,
            const TransformMatrix& xform,
            uint32_t shaderBindingTableRecordOffset = 0,
            uint32_t customIndex = 0) noexcept;
        constexpr void setTriangleFacingCull(bool enable) noexcept;
        constexpr bool isTriangleFacingCullEnabled() const noexcept;
        constexpr void setFrontTriangleCcw(bool counterclockwise) noexcept;
        constexpr bool isFrontTriangleCcw() const noexcept;
        constexpr void setForceOpaque(bool enable) noexcept;
        constexpr bool isForceOpaqueEnabled() const noexcept;
        constexpr void setForceNoOpaque(bool enable) noexcept;
        constexpr bool isForceNoOpaqueEnabled() const noexcept;
    #ifdef VK_KHR_opacity_micromap
        constexpr void setForceOpacityMicromap2State(bool enable) noexcept;
        constexpr bool isForceOpacityMicromap2StateEnabled() const noexcept;
        constexpr void setOpacityMicromaps(bool enable) noexcept;
        constexpr bool isOpacityMicromapsEnabled() const noexcept;
    #endif // VK_KHR_opacity_micromap
    };
#endif // VK_KHR_acceleration_structure

    /* Structure specifying a transform in SRT decomposition.
       The effective derived transform is given by T * R * S, where

           [sx a  b  pvx]
       S = [0  sy c  pvy]
           [0  0  sz pvz]

           [1 0 0 tx]
       T = [0 1 0 ty]
           [0 0 1 tz]

       R = [qx, qy, qz, qw], where

       [qx, qy, qz] = sin(theta/2) * [ax, ay, az] */

#ifdef VK_NV_ray_tracing_motion_blur
    struct SRTData : VkSRTDataNV
    {
        constexpr SRTData() noexcept;
        constexpr void setScale(float scale) noexcept;
        constexpr void setScale(float sx, float sy, float sz) noexcept;
        constexpr void setShear(float a, float b, float c) noexcept;
        constexpr void setPivot(float pvx, float pvy, float pvz) noexcept;
        constexpr void setRotation(float qx, float qy, float qz, float qw) noexcept;
        constexpr void setTranslation(float tx, float ty, float tz) noexcept;
    };

    /* Acceleration structure motion instances can be built into
       top-level acceleration structures. Each acceleration structure
       instance includes a type of motion and parameters to determine
       the motion of the instance over time. */

    struct AccelerationStructureMatrixMotionInstance : VkAccelerationStructureMatrixMotionInstanceNV
    {
        constexpr AccelerationStructureMatrixMotionInstance() noexcept;
        void init(lent_ptr<BottomLevelAccelerationStructure> accelerationStructure,
            const TransformMatrix& t0,
            const TransformMatrix& t1,
            uint32_t shaderBindingTableRecordOffset = 0,
            uint32_t customIndex = 0) noexcept;
        constexpr void setTriangleFacingCull(bool enable) noexcept;
        constexpr bool isTriangleFacingCullEnabled() const noexcept;
        constexpr void setFrontTriangleCcw(bool counterclockwise) noexcept;
        constexpr bool isFrontTriangleCcw() const noexcept;
        constexpr void setForceOpaque(bool enable) noexcept;
        constexpr bool isForceOpaqueEnabled() const noexcept;
        constexpr void setForceNoOpaque(bool enable) noexcept;
        constexpr bool isForceNoOpaqueEnabled() const noexcept;
    #ifdef VK_KHR_opacity_micromap
        constexpr void setForceOpacityMicromap2State(bool enable) noexcept;
        constexpr bool isForceOpacityMicromap2StateEnabled() const noexcept;
        constexpr void setOpacityMicromaps(bool enable) noexcept;
        constexpr bool isOpacityMicromapsEnabled() const noexcept;
    #endif // VK_KHR_opacity_micromap
    };

    struct AccelerationStructureSRTMotionInstance : VkAccelerationStructureSRTMotionInstanceNV
    {
        constexpr AccelerationStructureSRTMotionInstance() noexcept;
        void init(lent_ptr<BottomLevelAccelerationStructure> accelerationStructure,
            const SRTData& t0,
            const SRTData& t1,
            uint32_t shaderBindingTableRecordOffset = 0,
            uint32_t customIndex = 0) noexcept;
        constexpr void setTriangleFacingCull(bool enable) noexcept;
        constexpr bool isTriangleFacingCullEnabled() const noexcept;
        constexpr void setFrontTriangleCcw(bool counterclockwise) noexcept;
        constexpr bool isFrontTriangleCcw() const noexcept;
        constexpr void setForceOpaque(bool enable) noexcept;
        constexpr bool isForceOpaqueEnabled() const noexcept;
        constexpr void setForceNoOpaque(bool enable) noexcept;
        constexpr bool isForceNoOpaqueEnabled() const noexcept;
    #ifdef VK_KHR_opacity_micromap
        constexpr void setForceOpacityMicromap2State(bool enable) noexcept;
        constexpr bool isForceOpacityMicromap2StateEnabled() const noexcept;
        constexpr void setOpacityMicromaps(bool enable) noexcept;
        constexpr bool isOpacityMicromapsEnabled() const noexcept;
    #endif // VK_KHR_opacity_micromap
    };

    struct alignas(16) AccelerationStructureMotionInstance : VkAccelerationStructureMotionInstanceNV
    {
        constexpr AccelerationStructureMotionInstance() noexcept;
        constexpr AccelerationStructureMotionInstance(const VkAccelerationStructureInstanceKHR& instance,
            VkAccelerationStructureMotionInstanceFlagsNV flags = 0) noexcept;
        constexpr AccelerationStructureMotionInstance(const VkAccelerationStructureMatrixMotionInstanceNV& instance,
            VkAccelerationStructureMotionInstanceFlagsNV flags = 0) noexcept;
        constexpr AccelerationStructureMotionInstance(const VkAccelerationStructureSRTMotionInstanceNV& instance,
            VkAccelerationStructureMotionInstanceFlagsNV flags = 0) noexcept;
    };
#endif // VK_NV_ray_tracing_motion_blur
} // namespace magma

#include "accelerationStructureInstance.inl"
