#pragma once

#include <QSqlDatabase>

#include "../../application/platforms/IPlatformRepository.h"

class DatabaseManager;
class QSqlQuery;

class PlatformRepository final : public IPlatformRepository
{
public:
    explicit PlatformRepository(const DatabaseManager &databaseManager);

    std::vector<Platform> findAll() const override;
    std::vector<PlatformServiceInfo> findAllServices() const override;
    std::optional<Platform> findById(std::int64_t id) const override;
    std::optional<PlatformServiceInfo> findServiceById(std::int64_t id) const override;

    std::int64_t create(const Platform &platform, const std::optional<PlatformServiceInfo> &newService) override;
    bool update(const Platform &platform) override;
    bool updateService(const PlatformServiceInfo &service) override;
    bool remove(std::int64_t id) override;
    bool removeService(std::int64_t id) override;

private:
    static Platform readPlatform(const QSqlQuery &query);
    static PlatformServiceInfo readPlatformServiceInfo(const QSqlQuery &query);
    
    QSqlDatabase database_;
};