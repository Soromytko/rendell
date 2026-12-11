#pragma once
#include <rendell/ResourceId.h>

#include <shared_mutex>

namespace rendell {
class Device;
class GarbageCollector;

[[nodiscard]] std::shared_lock<std::shared_mutex> beginUsingDevice(DeviceId id,
                                                                     Device *&result);
[[nodiscard]] std::shared_lock<std::shared_mutex> beginUsingGC(DeviceId id,
                                                               GarbageCollector *&result);
} // namespace rendell