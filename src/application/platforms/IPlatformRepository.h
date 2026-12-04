#pragma once

#include <cstdint>
#include <optional>
#include <vector>

#include "../../domain/models/Platform.h"
#include "../../domain/models/PlatformServiceInfo.h"

class IPlatformRepository
{
public:
    virtual ~IPlatformRepository() = default;

    virtual std::vector<Platform> findAll() const = 0;
    virtual std::optional<Platform> findById(std::int64_t id) const = 0;
    virtual std::vector<PlatformServiceInfo> findAllServices() const = 0;
    virtual std::optional<PlatformServiceInfo> findServiceById(std::int64_t id) const = 0;
    
    virtual std::int64_t create(const Platform &platform, const std::optional<PlatformServiceInfo> &newService) = 0;
    virtual bool update(const Platform &platform) = 0;
    virtual bool updateService(const PlatformServiceInfo &service) = 0;
    virtual bool remove(std::int64_t id) = 0;
    virtual bool removeService(std::int64_t id) = 0;

};