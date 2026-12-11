#include <rendell/Service.h>

#include <InstanceRegistry.h>
#include <rendell/Device.h>

namespace rendell {
std::shared_lock<std::shared_mutex> rendell::beginUsingDevice(DeviceId id, Device *&result) {
    return InstanceRegistry::getInstance().getRegistry().beginUsing(id, result);
}

std::shared_lock<std::shared_mutex> rendell::beginUsingGC(DeviceId id,
                                                          GarbageCollector *&result) {
    Device *device;
    auto lock = InstanceRegistry::getInstance().getRegistry().beginUsing(id, device);
    result = device ? &device->getGarbageCollector() : nullptr;
    return lock;
}
} // namespace rendell