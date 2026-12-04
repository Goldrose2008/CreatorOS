#pragma once

#include <cstdint>
#include <optional>
#include <string>

struct Platform
{
    std::int64_t id = 0;
    std::string name;
    std::int64_t serviceId = 0;

    std::optional<std::string> username;
    std::optional<std::string> profileUrl;
    std::optional<std::string> externalId;

    std::string createdAt;
    std::string updatedAt;
};