
#pragma once

#include <cctype>
#include <cstdint>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>

namespace StringUtils
{
    inline std::string trim(std::string_view value)
    {
        std::size_t first = 0;

        while (first < value.size() && std::isspace(static_cast<unsigned char>(value[first])))
            ++first;

        std::size_t last = value.size();

        while (last > first && std::isspace(static_cast<unsigned char>(value[last - 1])))
            --last;

        return std::string(value.substr(first, last - first));
    }

    inline bool isBlank(std::string_view value)
    {
        return trim(value).empty();
    }

    inline void toLower(std::string &value)
    {
        for (char &character : value)
            character = static_cast<char>(std::tolower(static_cast<unsigned char>(character)));
    }
}

namespace ServiceUtils
{
    template <typename Repository>
    auto findEntityByID(const Repository &repository, std::int64_t id) -> decltype(repository.findById(id))
    {
        if (id <= 0)
            return std::nullopt;

        return repository.findById(id);
    }

    template <typename Repository, typename... Args>
    auto createAndLoadEntity(Repository &repository, const std::string &errorMessage, Args&&... args)
    {
        const std::int64_t id = repository.create(std::forward<Args>(args)...);
        const auto entity = findEntityByID(repository, id);

        if (!entity.has_value())
            throw std::runtime_error(errorMessage);

        return entity.value();
    }
}
