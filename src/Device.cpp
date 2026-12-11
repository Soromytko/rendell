#include <rendell/Device.h>

#include <DeviceImpl.h>
#include <InstanceRegistry.h>
#include <Pool.h>
#include <RenderPipeline.h>
#include <RenderPipelineStorage.h>
#include <logging.h>

#define IMPL getImpl(_implStorage)

namespace rendell {
static DeviceImpl &getImpl(std::byte *storage) {
    return *reinterpret_cast<DeviceImpl *>(storage);
}

void Device::CommandBufferWrapper<ResourceCommandBuffer>::end() noexcept {
    assert(_buffer);
    getImpl(_device._implStorage).submitCommandBuffer(_buffer, _nativeViewId);
}

void Device::CommandBufferWrapper<RenderCommandBuffer>::end() noexcept {
    assert(_buffer);
    getImpl(_device._implStorage).submitCommandBuffer(_buffer, _nativeViewId);
}

Device::Device(Initer initer)
    : _id(InstanceRegistry::getInstance().getRegistry().registerEntry(this))
    , _garbageCollector(initer.garbageCollectorLockFreeCapacity) {
    static_assert(sizeof(DeviceImpl) == _implSize, "ImplSize is too small!");
    static_assert(alignof(DeviceImpl) == _implAlign, "ImplAlign mismatch!");

    if (!_id) {
        throw std::runtime_error("Failed to register Instance: Registry is full.");
    }

    new (_implStorage) DeviceImpl(_id, initer);
}

Device::~Device() {
    InstanceRegistry::getInstance().getRegistry().unregisterEntry(_id);

    IMPL.~DeviceImpl();
}

NativeViewId Device::registerNativeView(NativeView nativeView) {
    DeviceImpl &impl = IMPL;
    const NativeViewId nativeViewId = impl.renderPipelineStorage.createRenderPipeline(
        impl.initer.api, nativeView, impl.initer.useSeparateRenderThread);
    if (nativeViewId == InvalidNativeViewId) {
        RENDELL_WARNING("Failure to register native view!");
    }
    return nativeViewId;
}

void Device::unregisterNativeView(NativeViewId nativeViewId) {
    if (nativeViewId == InvalidNativeViewId) {
        return;
    }
    if (!IMPL.renderPipelineStorage.releaseRenderPipeline(nativeViewId)) {
        RENDELL_WARNING("This is not valid NativeViewId: {}", static_cast<size_t>(nativeViewId));
        return;
    }
}

Device::ResourceCommandBufferScoped Device::beginResourceScope(NativeViewId nativeViewId) {
    auto buffer = IMPL.resourceCommandBufferPool.pop();
    return ResourceCommandBufferScoped(*this, buffer, nativeViewId);
}

Device::RenderCommandBufferScoped Device::beginRenderScope(NativeViewId nativeViewId) {
    auto buffer = IMPL.renderCommandBufferPool.pop();
    return RenderCommandBufferScoped(*this, buffer, nativeViewId);
}

void Device::endScope(ResourceCommandBufferScoped wrapper) {
    assert(wrapper._buffer);
    assert(this == &wrapper._device);
}

void Device::endScope(RenderCommandBufferScoped wrapper) {
    assert(wrapper._buffer);
    assert(this == &wrapper._device);
}

void Device::renderFrame(NativeViewId nativeViewId) {
    IMPL.submitGarbageCollector(nativeViewId, _garbageCollector);
    auto &renderPipeline = IMPL.getRenderPipeline(nativeViewId);
    renderPipeline.waitAndRender();

    auto &releasedResourceIds = renderPipeline.getReleasedResourceIds();
    IMPL.releaseResourceIds(releasedResourceIds);
}

bool Device::isValid(IndexBufferId id) {
    return IMPL.resourceIdAllocator.isValid(id);
}

bool Device::isValid(VertexBufferId id) {
    return IMPL.resourceIdAllocator.isValid(id);
}

bool Device::isValid(UniformBufferId id) {
    return IMPL.resourceIdAllocator.isValid(id);
}

bool Device::isValid(ShaderBufferId id) {
    return IMPL.resourceIdAllocator.isValid(id);
}

bool Device::isValid(VertexAssemblyId id) {
    return IMPL.resourceIdAllocator.isValid(id);
}

bool Device::isValid(Texture2DId id) {
    return IMPL.resourceIdAllocator.isValid(id);
}

bool Device::isValid(Texture2DArrayId id) {
    return IMPL.resourceIdAllocator.isValid(id);
}

bool Device::isValid(VertexShaderId id) {
    return IMPL.resourceIdAllocator.isValid(id);
}

bool Device::isValid(FragmentShaderId id) {
    return IMPL.resourceIdAllocator.isValid(id);
}

bool Device::isValid(ShaderProgramId id) {
    return IMPL.resourceIdAllocator.isValid(id);
}

bool Device::isValid(UniformId id) {
    return IMPL.resourceIdAllocator.isValid(id);
}

} // namespace rendell
