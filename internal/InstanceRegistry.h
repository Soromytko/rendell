#pragma once
#include <utils/Registry.h>

namespace rendell {
class Device;

class InstanceRegistry final {
public:
    static InstanceRegistry &getInstance() {
        static InstanceRegistry instance;
        return instance;
    }

    InstanceRegistry(const InstanceRegistry &) = delete;
    InstanceRegistry &operator=(const InstanceRegistry &) = delete;
    InstanceRegistry(InstanceRegistry &&) = delete;
    InstanceRegistry &operator=(InstanceRegistry &&) = delete;

    Registry<Device> &getRegistry() { return _registry; }

private:
    InstanceRegistry(size_t capacity = 12)
        : _registry(capacity) {}

    Registry<Device> _registry;
};

} // namespace rendell