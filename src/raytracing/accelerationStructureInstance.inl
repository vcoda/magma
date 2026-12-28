namespace magma
{
#ifdef VK_KHR_acceleration_structure
constexpr TransformMatrix::TransformMatrix() noexcept:
    TransformMatrix(
        1, 0, 0, 0,
        0, 1, 0, 0,
        0, 0, 1, 0
    )
{}

constexpr TransformMatrix::TransformMatrix(
    float _00, float _01, float _02, float _03,
    float _10, float _11, float _12, float _13,
    float _20, float _21, float _22, float _23) noexcept:
    VkTransformMatrixKHR{{
        {_00, _01, _02, _03},
        {_10, _11, _12, _13},
        {_20, _21, _22, _23}
    }}
{}

template<int M, int N>
constexpr TransformMatrix::TransformMatrix(const float (&m)[M][N]) noexcept:
    TransformMatrix(
        m[0][0], m[0][1], m[0][2], N >= 4 ? m[0][3] : 0.f,
        m[1][0], m[1][1], m[1][2], N >= 4 ? m[1][3] : 0.f,
        m[2][0], m[2][1], m[2][2], N >= 4 ? m[2][3] : 0.f
    )
{
    static_assert((M >= 3) && (N >= 3), "at least 3x3 matrix is expected");
}

template<class Matrix>
constexpr TransformMatrix::TransformMatrix(const Matrix& m) noexcept:
    TransformMatrix(
        m[0][0], m[0][1], m[0][2], m[0][3],
        m[1][0], m[1][1], m[1][2], m[1][3],
        m[2][0], m[2][1], m[2][2], m[2][3]
    )
{}

constexpr TransformMatrix::TransformMatrix(float tx, float ty, float tz) noexcept:
    TransformMatrix(1.f, tx, ty, tz)
{}

constexpr TransformMatrix::TransformMatrix(float s, float tx, float ty, float tz) noexcept:
    TransformMatrix(s, s, s, tx, ty, tz)
{}

constexpr TransformMatrix::TransformMatrix(float sx, float sy, float sz, float tx, float ty, float tz) noexcept:
    TransformMatrix(
        sx, 0.f, 0.f, tx,
        0.f, sy, 0.f, ty,
        0.f, 0.f, sz, tz
    )
{}

constexpr TransformMatrix::TransformMatrix(const VkTransformMatrixKHR& m) noexcept:
    VkTransformMatrixKHR{m}
{}

constexpr AccelerationStructureInstance::AccelerationStructureInstance() noexcept:
    VkAccelerationStructureInstanceKHR{
        TransformMatrix(), // transform
        0, // instanceCustomIndex
        0xFF, // mask
        0, // instanceShaderBindingTableRecordOffset
        0, // flags
        0ull // accelerationStructureReference
    }
{}

inline void AccelerationStructureInstance::init(lent_ptr<BottomLevelAccelerationStructure> accelerationStructure,
    const TransformMatrix& xform, uint32_t shaderBindingTableRecordOffset /* 0 */,
    uint32_t customIndex /* 0 */) noexcept
{
    MAGMA_ASSERT(customIndex <= 0xFFFFFF);
    MAGMA_ASSERT(shaderBindingTableRecordOffset <= 0xFFFFFF);
    transform = xform;
    instanceCustomIndex = (customIndex & 0xFFFFFF);
    instanceShaderBindingTableRecordOffset = (shaderBindingTableRecordOffset & 0xFFFFFF);
    accelerationStructureReference = accelerationStructure->getReference();
}

constexpr void AccelerationStructureInstance::setTriangleFacingCull(bool enable) noexcept
{
    if (!enable)
        flags |= VK_GEOMETRY_INSTANCE_TRIANGLE_FACING_CULL_DISABLE_BIT_KHR;
    else
        flags &= ~VK_GEOMETRY_INSTANCE_TRIANGLE_FACING_CULL_DISABLE_BIT_KHR;
}

constexpr bool AccelerationStructureInstance::isTriangleFacingCullEnabled() const noexcept
{
    return !(flags & VK_GEOMETRY_INSTANCE_TRIANGLE_FACING_CULL_DISABLE_BIT_KHR);
}

constexpr void AccelerationStructureInstance::setFrontTriangleCcw(bool counterclockwise) noexcept
{
    if (counterclockwise)
        flags |= VK_GEOMETRY_INSTANCE_TRIANGLE_FRONT_COUNTERCLOCKWISE_BIT_KHR;
    else
        flags &= ~VK_GEOMETRY_INSTANCE_TRIANGLE_FRONT_COUNTERCLOCKWISE_BIT_KHR;
}

constexpr bool AccelerationStructureInstance::isFrontTriangleCcw() const noexcept
{
    return flags & VK_GEOMETRY_INSTANCE_TRIANGLE_FRONT_COUNTERCLOCKWISE_BIT_KHR;
}

constexpr void AccelerationStructureInstance::setForceOpaque(bool enable) noexcept
{
    if (enable)
    {
        flags |= VK_GEOMETRY_INSTANCE_FORCE_OPAQUE_BIT_KHR;
        flags &= ~VK_GEOMETRY_INSTANCE_FORCE_NO_OPAQUE_BIT_KHR;
    }
    else
    {
        flags &= ~VK_GEOMETRY_INSTANCE_FORCE_OPAQUE_BIT_KHR;
    }
}

constexpr bool AccelerationStructureInstance::isForceOpaqueEnabled() const noexcept
{
    return flags & VK_GEOMETRY_INSTANCE_FORCE_OPAQUE_BIT_KHR;
}

constexpr void AccelerationStructureInstance::setForceNoOpaque(bool enable) noexcept
{
    if (enable)
    {
        flags &= ~VK_GEOMETRY_INSTANCE_FORCE_OPAQUE_BIT_KHR;
        flags |= VK_GEOMETRY_INSTANCE_FORCE_NO_OPAQUE_BIT_KHR;
    }
    else
    {
        flags &= ~VK_GEOMETRY_INSTANCE_FORCE_NO_OPAQUE_BIT_KHR;
    }
}

constexpr bool AccelerationStructureInstance::isForceNoOpaqueEnabled() const noexcept
{
    return flags & VK_GEOMETRY_INSTANCE_FORCE_NO_OPAQUE_BIT_KHR;
}

#ifdef VK_KHR_opacity_micromap
constexpr void AccelerationStructureInstance::setForceOpacityMicromap2State(bool enable) noexcept
{
    if (enable)
        flags |= VK_GEOMETRY_INSTANCE_FORCE_OPACITY_MICROMAP_2_STATE_BIT_KHR;
    else
        flags &= ~VK_GEOMETRY_INSTANCE_FORCE_OPACITY_MICROMAP_2_STATE_BIT_KHR;
}

constexpr bool AccelerationStructureInstance::isForceOpacityMicromap2StateEnabled() const noexcept
{
    return flags & VK_GEOMETRY_INSTANCE_FORCE_OPACITY_MICROMAP_2_STATE_BIT_KHR;
}

constexpr void AccelerationStructureInstance::setOpacityMicromaps(bool enable) noexcept
{
    if (!enable)
        flags |= VK_GEOMETRY_INSTANCE_DISABLE_OPACITY_MICROMAPS_BIT_KHR;
    else
        flags &= ~VK_GEOMETRY_INSTANCE_DISABLE_OPACITY_MICROMAPS_BIT_KHR;
}

constexpr bool AccelerationStructureInstance::isOpacityMicromapsEnabled() const noexcept
{
    return !(flags & VK_GEOMETRY_INSTANCE_DISABLE_OPACITY_MICROMAPS_BIT_KHR);
}
#endif // VK_KHR_opacity_micromap
#endif // VK_KHR_acceleration_structure

#ifdef VK_NV_ray_tracing_motion_blur
constexpr SRTData::SRTData() noexcept:
    VkSRTDataNV{
        1, // sx is the x component of the scale of the transform
        0, // a is one component of the shear for the transform
        0, // b is one component of the shear for the transform
        0, // pvx is the x component of the pivot point of the transform
        1, // sy is the y component of the scale of the transform
        0, // c is one component of the shear for the transform
        0, // pvy is the y component of the pivot point of the transform
        1, // sz is the z component of the scale of the transform
        0, // pvz is the z component of the pivot point of the transform
        0, // qx is the x component of the rotation quaternion
        0, // qy is the y component of the rotation quaternion
        0, // qz is the z component of the rotation quaternion
        1, // qw is the w component of the rotation quaternion
        0, // tx is the x component of the post-rotation translation
        0, // ty is the y component of the post-rotation translation
        0  // tz is the z component of the post-rotation translation
    }
{}

constexpr void SRTData::setScale(float scale) noexcept
{
    sx = sy = sz = scale;
}

constexpr void SRTData::setScale(float sx_, float sy_, float sz_) noexcept
{
    sx = sx_;
    sy = sy_;
    sz = sz_;
}

constexpr void SRTData::setShear(float a_, float b_, float c_) noexcept
{
    a = a_;
    b = b_;
    c = c_;
}

constexpr void SRTData::setPivot(float pvx_, float pvy_, float pvz_) noexcept
{
    pvx = pvx_;
    pvy = pvy_;
    pvz = pvz_;
}

constexpr void SRTData::setRotation(float qx_, float qy_, float qz_, float qw_) noexcept
{
    qx = qx_;
    qy = qy_;
    qz = qz_;
    qw = qw_;
}

constexpr void SRTData::setTranslation(float tx_, float ty_, float tz_) noexcept
{
    tx = tx_;
    ty = ty_;
    tz = tz_;
}

constexpr AccelerationStructureMatrixMotionInstance::AccelerationStructureMatrixMotionInstance() noexcept:
    VkAccelerationStructureMatrixMotionInstanceNV{
        TransformMatrix(), // transformT0
        TransformMatrix(), // transformT1
        0, // instanceCustomIndex
        0xFF, // mask
        0, // instanceShaderBindingTableRecordOffset
        0, // flags
        0ull // accelerationStructureReference
    }
{}

inline void AccelerationStructureMatrixMotionInstance::init(lent_ptr<BottomLevelAccelerationStructure> accelerationStructure,
    const TransformMatrix& t0, const TransformMatrix& t1, uint32_t shaderBindingTableRecordOffset /* 0 */,
    uint32_t customIndex /* 0 */) noexcept
{
    MAGMA_ASSERT(customIndex <= 0xFFFFFF);
    MAGMA_ASSERT(shaderBindingTableRecordOffset <= 0xFFFFFF);
    transformT0 = t0;
    transformT1 = t1;
    instanceCustomIndex = (customIndex & 0xFFFFFF);
    instanceShaderBindingTableRecordOffset = (shaderBindingTableRecordOffset & 0xFFFFFF);
    accelerationStructureReference = accelerationStructure->getReference();
}

constexpr void AccelerationStructureMatrixMotionInstance::setTriangleFacingCull(bool enable) noexcept
{
    if (!enable)
        flags |= VK_GEOMETRY_INSTANCE_TRIANGLE_FACING_CULL_DISABLE_BIT_KHR;
    else
        flags &= ~VK_GEOMETRY_INSTANCE_TRIANGLE_FACING_CULL_DISABLE_BIT_KHR;
}

constexpr bool AccelerationStructureMatrixMotionInstance::isTriangleFacingCullEnabled() const noexcept
{
    return !(flags & VK_GEOMETRY_INSTANCE_TRIANGLE_FACING_CULL_DISABLE_BIT_KHR);
}

constexpr void AccelerationStructureMatrixMotionInstance::setFrontTriangleCcw(bool counterclockwise) noexcept
{
    if (counterclockwise)
        flags |= VK_GEOMETRY_INSTANCE_TRIANGLE_FRONT_COUNTERCLOCKWISE_BIT_KHR;
    else
        flags &= ~VK_GEOMETRY_INSTANCE_TRIANGLE_FRONT_COUNTERCLOCKWISE_BIT_KHR;
}

constexpr bool AccelerationStructureMatrixMotionInstance::isFrontTriangleCcw() const noexcept
{
    return flags & VK_GEOMETRY_INSTANCE_TRIANGLE_FRONT_COUNTERCLOCKWISE_BIT_KHR;
}

constexpr void AccelerationStructureMatrixMotionInstance::setForceOpaque(bool enable) noexcept
{
    if (enable)
    {
        flags |= VK_GEOMETRY_INSTANCE_FORCE_OPAQUE_BIT_KHR;
        flags &= ~VK_GEOMETRY_INSTANCE_FORCE_NO_OPAQUE_BIT_KHR;
    }
    else
    {
        flags &= ~VK_GEOMETRY_INSTANCE_FORCE_OPAQUE_BIT_KHR;
    }
}

constexpr bool AccelerationStructureMatrixMotionInstance::isForceOpaqueEnabled() const noexcept
{
    return flags & VK_GEOMETRY_INSTANCE_FORCE_OPAQUE_BIT_KHR;
}

constexpr void AccelerationStructureMatrixMotionInstance::setForceNoOpaque(bool enable) noexcept
{
    if (enable)
    {
        flags &= ~VK_GEOMETRY_INSTANCE_FORCE_OPAQUE_BIT_KHR;
        flags |= VK_GEOMETRY_INSTANCE_FORCE_NO_OPAQUE_BIT_KHR;
    }
    else
    {
        flags &= ~VK_GEOMETRY_INSTANCE_FORCE_NO_OPAQUE_BIT_KHR;
    }
}

constexpr bool AccelerationStructureMatrixMotionInstance::isForceNoOpaqueEnabled() const noexcept
{
    return flags & VK_GEOMETRY_INSTANCE_FORCE_NO_OPAQUE_BIT_KHR;
}

#ifdef VK_KHR_opacity_micromap
constexpr void AccelerationStructureMatrixMotionInstance::setForceOpacityMicromap2State(bool enable) noexcept
{
    if (enable)
        flags |= VK_GEOMETRY_INSTANCE_FORCE_OPACITY_MICROMAP_2_STATE_BIT_KHR;
    else
        flags &= ~VK_GEOMETRY_INSTANCE_FORCE_OPACITY_MICROMAP_2_STATE_BIT_KHR;
}

constexpr bool AccelerationStructureMatrixMotionInstance::isForceOpacityMicromap2StateEnabled() const noexcept
{
    return flags & VK_GEOMETRY_INSTANCE_FORCE_OPACITY_MICROMAP_2_STATE_BIT_KHR;
}

constexpr void AccelerationStructureMatrixMotionInstance::setOpacityMicromaps(bool enable) noexcept
{
    if (!enable)
        flags |= VK_GEOMETRY_INSTANCE_DISABLE_OPACITY_MICROMAPS_BIT_KHR;
    else
        flags &= ~VK_GEOMETRY_INSTANCE_DISABLE_OPACITY_MICROMAPS_BIT_KHR;
}

constexpr bool AccelerationStructureMatrixMotionInstance::isOpacityMicromapsEnabled() const noexcept
{
    return !(flags & VK_GEOMETRY_INSTANCE_DISABLE_OPACITY_MICROMAPS_BIT_KHR);
}
#endif // VK_KHR_opacity_micromap

constexpr AccelerationStructureSRTMotionInstance::AccelerationStructureSRTMotionInstance() noexcept:
    VkAccelerationStructureSRTMotionInstanceNV{
        SRTData(), // transformT0
        SRTData(), // transformT1
        0, // instanceCustomIndex
        0xFF, // mask
        0, // instanceShaderBindingTableRecordOffset
        0, // flags
        0ull // accelerationStructureReference
    }
{}

inline void AccelerationStructureSRTMotionInstance::init(lent_ptr<BottomLevelAccelerationStructure> accelerationStructure,
    const SRTData& t0, const SRTData& t1, uint32_t shaderBindingTableRecordOffset /* 0 */,
    uint32_t customIndex /* 0 */) noexcept
{
    MAGMA_ASSERT(customIndex <= 0xFFFFFF);
    MAGMA_ASSERT(shaderBindingTableRecordOffset <= 0xFFFFFF);
    transformT0 = t0;
    transformT1 = t1;
    instanceCustomIndex = (customIndex & 0xFFFFFF);
    instanceShaderBindingTableRecordOffset = (shaderBindingTableRecordOffset & 0xFFFFFF);
    accelerationStructureReference = accelerationStructure->getReference();
}

constexpr void AccelerationStructureSRTMotionInstance::setTriangleFacingCull(bool enable) noexcept
{
    if (!enable)
        flags |= VK_GEOMETRY_INSTANCE_TRIANGLE_FACING_CULL_DISABLE_BIT_KHR;
    else
        flags &= ~VK_GEOMETRY_INSTANCE_TRIANGLE_FACING_CULL_DISABLE_BIT_KHR;
}

constexpr bool AccelerationStructureSRTMotionInstance::isTriangleFacingCullEnabled() const noexcept
{
    return !(flags & VK_GEOMETRY_INSTANCE_TRIANGLE_FACING_CULL_DISABLE_BIT_KHR);
}

constexpr void AccelerationStructureSRTMotionInstance::setFrontTriangleCcw(bool counterclockwise) noexcept
{
    if (counterclockwise)
        flags |= VK_GEOMETRY_INSTANCE_TRIANGLE_FRONT_COUNTERCLOCKWISE_BIT_KHR;
    else
        flags &= ~VK_GEOMETRY_INSTANCE_TRIANGLE_FRONT_COUNTERCLOCKWISE_BIT_KHR;
}

constexpr bool AccelerationStructureSRTMotionInstance::isFrontTriangleCcw() const noexcept
{
    return flags & VK_GEOMETRY_INSTANCE_TRIANGLE_FRONT_COUNTERCLOCKWISE_BIT_KHR;
}

constexpr void AccelerationStructureSRTMotionInstance::setForceOpaque(bool enable) noexcept
{
    if (enable)
    {
        flags |= VK_GEOMETRY_INSTANCE_FORCE_OPAQUE_BIT_KHR;
        flags &= ~VK_GEOMETRY_INSTANCE_FORCE_NO_OPAQUE_BIT_KHR;
    }
    else
    {
        flags &= ~VK_GEOMETRY_INSTANCE_FORCE_OPAQUE_BIT_KHR;
    }
}

constexpr bool AccelerationStructureSRTMotionInstance::isForceOpaqueEnabled() const noexcept
{
    return flags & VK_GEOMETRY_INSTANCE_FORCE_OPAQUE_BIT_KHR;
}

constexpr void AccelerationStructureSRTMotionInstance::setForceNoOpaque(bool enable) noexcept
{
    if (enable)
    {
        flags &= ~VK_GEOMETRY_INSTANCE_FORCE_OPAQUE_BIT_KHR;
        flags |= VK_GEOMETRY_INSTANCE_FORCE_NO_OPAQUE_BIT_KHR;
    }
    else
    {
        flags &= ~VK_GEOMETRY_INSTANCE_FORCE_NO_OPAQUE_BIT_KHR;
    }
}

constexpr bool AccelerationStructureSRTMotionInstance::isForceNoOpaqueEnabled() const noexcept
{
    return flags & VK_GEOMETRY_INSTANCE_FORCE_NO_OPAQUE_BIT_KHR;
}

#ifdef VK_KHR_opacity_micromap
constexpr void AccelerationStructureSRTMotionInstance::setForceOpacityMicromap2State(bool enable) noexcept
{
    if (enable)
        flags |= VK_GEOMETRY_INSTANCE_FORCE_OPACITY_MICROMAP_2_STATE_BIT_KHR;
    else
        flags &= ~VK_GEOMETRY_INSTANCE_FORCE_OPACITY_MICROMAP_2_STATE_BIT_KHR;
}

constexpr bool AccelerationStructureSRTMotionInstance::isForceOpacityMicromap2StateEnabled() const noexcept
{
    return flags & VK_GEOMETRY_INSTANCE_FORCE_OPACITY_MICROMAP_2_STATE_BIT_KHR;
}

constexpr void AccelerationStructureSRTMotionInstance::setOpacityMicromaps(bool enable) noexcept
{
    if (!enable)
        flags |= VK_GEOMETRY_INSTANCE_DISABLE_OPACITY_MICROMAPS_BIT_KHR;
    else
        flags &= ~VK_GEOMETRY_INSTANCE_DISABLE_OPACITY_MICROMAPS_BIT_KHR;
}

constexpr bool AccelerationStructureSRTMotionInstance::isOpacityMicromapsEnabled() const noexcept
{
    return !(flags & VK_GEOMETRY_INSTANCE_DISABLE_OPACITY_MICROMAPS_BIT_KHR);
}
#endif // VK_KHR_opacity_micromap

constexpr AccelerationStructureMotionInstance::AccelerationStructureMotionInstance() noexcept:
    VkAccelerationStructureMotionInstanceNV{
        VK_ACCELERATION_STRUCTURE_MOTION_INSTANCE_TYPE_STATIC_NV,
        0,
        AccelerationStructureInstance()
    }
{
    static_assert(sizeof(VkAccelerationStructureMotionInstanceNV) == 152,
        "VkAccelerationStructureMotionInstanceNV structure size mismatch");
    static_assert(sizeof(AccelerationStructureMotionInstance) == 160,
        "VkAccelerationStructureMotionInstanceNV must have a stride of 160 bytes");
}

constexpr AccelerationStructureMotionInstance::AccelerationStructureMotionInstance(const VkAccelerationStructureInstanceKHR& instance,
    VkAccelerationStructureMotionInstanceFlagsNV flags_ /* 0 */) noexcept
{
    type = VK_ACCELERATION_STRUCTURE_MOTION_INSTANCE_TYPE_STATIC_NV;
    flags = flags_;
    data.staticInstance = instance;
}

constexpr AccelerationStructureMotionInstance::AccelerationStructureMotionInstance(const VkAccelerationStructureMatrixMotionInstanceNV& instance,
    VkAccelerationStructureMotionInstanceFlagsNV flags_ /* 0 */) noexcept
{
    type = VK_ACCELERATION_STRUCTURE_MOTION_INSTANCE_TYPE_MATRIX_MOTION_NV;
    flags = flags_;
    data.matrixMotionInstance = instance;
}

constexpr AccelerationStructureMotionInstance::AccelerationStructureMotionInstance(const VkAccelerationStructureSRTMotionInstanceNV& instance,
    VkAccelerationStructureMotionInstanceFlagsNV flags_ /* 0 */) noexcept
{
    type = VK_ACCELERATION_STRUCTURE_MOTION_INSTANCE_TYPE_SRT_MOTION_NV;
    flags = flags_;
    data.srtMotionInstance = instance;
}
#endif // VK_NV_ray_tracing_motion_blur
} // namespace magma
