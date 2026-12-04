#pragma once

#include <cstdint>
#include <string>

struct PlatformServiceInfo
{
    std::int64_t id = 0;
    std::string name;
    std::string websiteUrl;
    std::string normalizedWebsiteUrl;
    std::string createdAt;
    std::string updatedAt;
};