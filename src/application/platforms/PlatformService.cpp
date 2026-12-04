#include "PlatformService.h"

#include <algorithm>
#include <cctype>
#include <stdexcept>

#include "IPlatformRepository.h"
#include "../common/ApplicationUtils.h"

PlatformService::PlatformService(IPlatformRepository &repository) : repository_(repository)
{
}

std::vector<Platform> PlatformService::getAllPlatforms() const
{
    return repository_.findAll();
}

std::optional<Platform> PlatformService::getPlatformByID(std::int64_t id) const
{
    return ServiceUtils::findEntityByID(repository_, id);
}

std::vector<PlatformServiceInfo> PlatformService::getAllPlatformServices() const
{
    return repository_.findAllServices();
}

std::optional<PlatformServiceInfo> PlatformService::getPlatformServiceByID(std::int64_t id) const
{
    if (id <= 0)
        return std::nullopt;

    return repository_.findServiceById(id);
}

bool PlatformService::hasAccounts(std::int64_t id) const
{
    if (id <= 0)
        return false;

    return repository_.hasAccounts(id);
}

bool PlatformService::isPlatformNameValid(const std::string &name) const
{
    return !StringUtils::isBlank(name);
}

Platform PlatformService::createPlatform(const Platform &sourcePlatform, const std::optional<PlatformServiceInfo> &newService)
{
    Platform platform;
    setPlatformFields(platform, sourcePlatform);

    std::optional<PlatformServiceInfo> preparedService;

    if (newService.has_value())
    {
        if (sourcePlatform.serviceId != 0)
            throw std::invalid_argument("A new service cannot be combined with an existing service ID.");

        PlatformServiceInfo service;
        setPlatformServiceFields(service, newService.value());
        preparedService = service;
    }
    else
    {
        if (sourcePlatform.serviceId <= 0 || !repository_.findServiceById(sourcePlatform.serviceId).has_value())
            throw std::invalid_argument("Selected platform service does not exist.");
    }

    return ServiceUtils::createAndLoadEntity(repository_, "Created platform could not be loaded.", platform, preparedService);
}

bool PlatformService::updatePlatform(const Platform &sourcePlatform)
{
    const auto existing = ServiceUtils::findEntityByID(repository_, sourcePlatform.id);

    if (!existing.has_value())
        return false;

    Platform platform = existing.value();
    setPlatformFields(platform, sourcePlatform);

    if (platform.serviceId <= 0 || !repository_.findServiceById(platform.serviceId).has_value())
        throw std::invalid_argument("Selected platform service does not exist.");

    return repository_.update(platform);
}

bool PlatformService::deletePlatform(std::int64_t id) const
{
    if (id <= 0 || repository_.hasAccounts(id))
        return false;

    return repository_.remove(id);
}

bool PlatformService::updatePlatformService(const PlatformServiceInfo &sourceService)
{
    const auto existingService = repository_.findServiceById(sourceService.id);

    if (!existingService.has_value())
        return false;

    PlatformServiceInfo service = existingService.value();
    setPlatformServiceFields(service, sourceService);

    return repository_.updateService(service);
}

void PlatformService::setPlatformFields(Platform &platform, const Platform &source) const
{
    if (!isPlatformNameValid(source.name))
        throw std::invalid_argument("Platform name cannot be empty.");

    platform.name = StringUtils::trim(source.name);
    platform.serviceId = source.serviceId;
    platform.username = source.username.has_value() ? std::optional<std::string>(StringUtils::trim(*source.username)) : std::nullopt;
    platform.profileUrl = source.profileUrl.has_value() ? std::optional<std::string>(StringUtils::trim(*source.profileUrl)) : std::nullopt;
    platform.externalId = source.externalId.has_value() ? std::optional<std::string>(StringUtils::trim(*source.externalId)) : std::nullopt;
}

void PlatformService::setPlatformServiceFields(PlatformServiceInfo &service, const PlatformServiceInfo &source) const
{
    service.name = StringUtils::trim(source.name);

    if (service.name.empty())
        throw std::invalid_argument("Platform service name cannot be empty.");

    service.websiteUrl = StringUtils::trim(source.websiteUrl);
    service.normalizedWebsiteUrl = normalizeWebsiteUrl(service.websiteUrl);
}

std::string PlatformService::normalizeWebsiteUrl(const std::string &websiteUrl)
{
    std::string result = StringUtils::trim(websiteUrl);

    if (result.empty())
        throw std::invalid_argument("Website URL cannot be empty.");

    const auto toLower = [](std::string &value)
    {
        std::transform(
            value.begin(),
            value.end(),
            value.begin(),
            [](unsigned char character)
            {
                return static_cast<char>(std::tolower(character));
            });
    };

    if (result.size() >= 7)
    {
        std::string scheme = result.substr(0, 7);
        toLower(scheme);

        if (scheme == "http://")
            result.erase(0, 7);
    }

    if (result.size() >= 8)
    {
        std::string scheme = result.substr(0, 8);
        toLower(scheme);

        if (scheme == "https://")
            result.erase(0, 8);
    }

    const std::size_t authorityEnd = result.find_first_of("/?#");
    const std::size_t authorityLength = authorityEnd == std::string::npos ? result.size() : authorityEnd;
    const std::string authority = result.substr(0, authorityLength);
    const std::size_t userInfoEnd = authority.rfind('@');
    const std::size_t hostStart = userInfoEnd == std::string::npos ? 0 : userInfoEnd + 1;
    std::size_t hostEnd = authority.size();

    if (hostStart < authority.size() && authority[hostStart] == '[')
    {
        const std::size_t closingBracket = authority.find(']', hostStart);

        if (closingBracket != std::string::npos)
            hostEnd = closingBracket + 1;
    }
    else
    {
        const std::size_t portStart = authority.find(':', hostStart);

        if (portStart != std::string::npos)
            hostEnd = portStart;
    }

    std::string host = authority.substr(hostStart, hostEnd - hostStart);

    if (host.empty())
        throw std::invalid_argument("Website URL has an invalid host.");

    toLower(host);

    if (host.rfind("www.", 0) == 0)
        host.erase(0, 4);

    result.replace(hostStart, hostEnd - hostStart, host);

    const std::size_t pathStart = result.find_first_of("/?#");

    if (pathStart != std::string::npos)
        result.erase(pathStart);

    return result;
}
