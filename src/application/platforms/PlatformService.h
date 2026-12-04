#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include "../../domain/models/Platform.h"
#include "../../domain/models/PlatformServiceInfo.h"

class IPlatformRepository;

class PlatformService
{
public:
    explicit PlatformService(IPlatformRepository &repository);

    std::vector<Platform> getAllPlatforms() const;
    std::optional<Platform> getPlatformByID(std::int64_t id) const;
    std::vector<PlatformServiceInfo> getAllPlatformServices() const;
    std::optional<PlatformServiceInfo> getPlatformServiceByID(std::int64_t id) const;

    bool isPlatformNameValid(const std::string &name) const;
    
    Platform createPlatform(const Platform &sourcePlatform, const std::optional<PlatformServiceInfo> &newService = std::nullopt);
    bool updatePlatform(const Platform &sourcePlatform);
    bool updatePlatformService(const PlatformServiceInfo &sourceService);
    bool deletePlatform(std::int64_t id) const;
    bool deletePlatformService(std::int64_t id) const;

private:
    void setPlatformFields(Platform &platform, const Platform &source) const;
    void setPlatformServiceFields(PlatformServiceInfo &service, const PlatformServiceInfo &source) const;

    static std::string normalizeWebsiteUrl(const std::string &websiteUrl);

    IPlatformRepository &repository_;
};