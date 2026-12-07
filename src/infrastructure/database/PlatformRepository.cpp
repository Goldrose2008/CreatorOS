
#include "PlatformRepository.h"

#include <QSqlError>
#include <QSqlQuery>
#include <QVariant>

#include <stdexcept>

#include "DatabaseManager.h"

PlatformRepository::PlatformRepository(const DatabaseManager &databaseManager) : database_(databaseManager.database())
{
}

std::vector<Platform> PlatformRepository::findAll() const
{
    QSqlQuery query(database_);
    query.prepare("SELECT * FROM platforms ORDER BY name COLLATE NOCASE ASC, id ASC");

    if (!query.exec())
        throw std::runtime_error(query.lastError().text().toStdString());

    std::vector<Platform> platforms;

    while (query.next())
        platforms.push_back(readPlatform(query));
    
    if (query.lastError().isValid())
        throw std::runtime_error(query.lastError().text().toStdString());

    return platforms;
}

std::optional<Platform> PlatformRepository::findById(std::int64_t id) const
{
    if (id <= 0)
        return std::nullopt;

    QSqlQuery query(database_);
    query.prepare("SELECT * FROM platforms WHERE id = :id");
    query.bindValue(QStringLiteral(":id"), QVariant::fromValue(id));

    if (!query.exec())
        throw std::runtime_error(query.lastError().text().toStdString());

    if (!query.next())
    {
        if (query.lastError().isValid())
            throw std::runtime_error(query.lastError().text().toStdString());

        return std::nullopt;
    }

    return readPlatform(query);
}

std::vector<PlatformServiceInfo> PlatformRepository::findAllServices() const
{
    QSqlQuery query(database_);
    query.prepare("SELECT * FROM platform_services ORDER BY name COLLATE NOCASE ASC, id ASC");

    if (!query.exec())
        throw std::runtime_error(query.lastError().text().toStdString());

    std::vector<PlatformServiceInfo> services;

    while (query.next())
        services.push_back(readPlatformServiceInfo(query));

    if (query.lastError().isValid())
        throw std::runtime_error(query.lastError().text().toStdString());

    return services;
}

std::optional<PlatformServiceInfo> PlatformRepository::findServiceById(std::int64_t id) const
{
    if (id <= 0)
        return std::nullopt;

    QSqlQuery query(database_);
    query.prepare("SELECT * FROM platform_services WHERE id = :id");
    query.bindValue(QStringLiteral(":id"), QVariant::fromValue(id));

    if (!query.exec())
        throw std::runtime_error(query.lastError().text().toStdString());

    if (!query.next())
    {
        if (query.lastError().isValid())
            throw std::runtime_error(query.lastError().text().toStdString());

        return std::nullopt;
    }

    return readPlatformServiceInfo(query);
}

std::int64_t PlatformRepository::create(const Platform &platform, const std::optional<PlatformServiceInfo> &newService)
{
    QSqlDatabase database = database_;

    if (!database.transaction())
        throw std::runtime_error(database.lastError().text().toStdString());

    try
    {
        std::int64_t serviceId = platform.serviceId;

        if (newService.has_value())
        {
            if (platform.serviceId != 0)
                throw std::invalid_argument("A new platform service cannot be combined with an existing service ID.");

            QSqlQuery findServiceQuery(database);
            findServiceQuery.prepare("SELECT id FROM platform_services WHERE normalized_website_url = :normalized_website_url");
            findServiceQuery.bindValue(QStringLiteral(":normalized_website_url"), QString::fromUtf8(newService->normalizedWebsiteUrl.c_str()));

            if (!findServiceQuery.exec())
                throw std::runtime_error(findServiceQuery.lastError().text().toStdString());

            const bool serviceExists = findServiceQuery.next();

            if (!serviceExists && findServiceQuery.lastError().isValid())
                throw std::runtime_error(findServiceQuery.lastError().text().toStdString());

            if (serviceExists)
                serviceId = findServiceQuery.value("id").toLongLong();

            findServiceQuery.finish();

            if (!serviceExists)
            {
                QSqlQuery createServiceQuery(database);

                createServiceQuery.prepare(QStringLiteral(
                    "INSERT INTO platform_services (name, website_url, normalized_website_url) "
                    "VALUES (:name, :website_url, :normalized_website_url)"));

                createServiceQuery.bindValue(QStringLiteral(":name"), QString::fromUtf8(newService->name.c_str()));
                createServiceQuery.bindValue(QStringLiteral(":website_url"), QString::fromUtf8(newService->websiteUrl.c_str()));
                createServiceQuery.bindValue(QStringLiteral(":normalized_website_url"), QString::fromUtf8(newService->normalizedWebsiteUrl.c_str()));

                if (!createServiceQuery.exec())
                    throw std::runtime_error(createServiceQuery.lastError().text().toStdString());

                serviceId = createServiceQuery.lastInsertId().toLongLong();
                createServiceQuery.finish();
            }
        }
        else if (serviceId <= 0)
        {
            throw std::invalid_argument("Platform service ID must be positive.");
        }

        QSqlQuery createPlatformQuery(database);

        createPlatformQuery.prepare(QStringLiteral(
            "INSERT INTO platforms (name, service_id, username, profile_url, external_id) "
            "VALUES (:name, :service_id, :username, :profile_url, :external_id)"));

        createPlatformQuery.bindValue(QStringLiteral(":name"), QString::fromUtf8(platform.name.c_str()));
        createPlatformQuery.bindValue(QStringLiteral(":service_id"), QVariant::fromValue(serviceId));

        if (platform.username.has_value())
            createPlatformQuery.bindValue(QStringLiteral(":username"), QString::fromUtf8(platform.username->c_str()));
        else
            createPlatformQuery.bindValue(QStringLiteral(":username"), QVariant());

        if (platform.profileUrl.has_value())
            createPlatformQuery.bindValue(QStringLiteral(":profile_url"), QString::fromUtf8(platform.profileUrl->c_str()));
        else
            createPlatformQuery.bindValue(QStringLiteral(":profile_url"), QVariant());

        if (platform.externalId.has_value())
            createPlatformQuery.bindValue(QStringLiteral(":external_id"), QString::fromUtf8(platform.externalId->c_str()));
        else
            createPlatformQuery.bindValue(QStringLiteral(":external_id"), QVariant());

        if (!createPlatformQuery.exec())
            throw std::runtime_error(createPlatformQuery.lastError().text().toStdString());

        const std::int64_t platformId = createPlatformQuery.lastInsertId().toLongLong();
        createPlatformQuery.finish();
        
        if (!database.commit())
            throw std::runtime_error(database.lastError().text().toStdString());

        return platformId;
    }
    catch (...)
    {
        database.rollback();
        throw;
    }
}

bool PlatformRepository::update(const Platform &platform)
{
    QSqlQuery query(database_);

    query.prepare(QStringLiteral(
        "UPDATE platforms SET "
        "name = :name, "
        "service_id = :service_id, "
        "username = :username, "
        "profile_url = :profile_url, "
        "external_id = :external_id, "
        "updated_at = strftime('%Y-%m-%dT%H:%M:%fZ', 'now') "
        "WHERE id = :id"
    ));

    query.bindValue(QStringLiteral(":name"), QString::fromUtf8(platform.name.c_str()));
    query.bindValue(QStringLiteral(":service_id"), QVariant::fromValue(platform.serviceId));

    if (platform.username.has_value())
        query.bindValue(QStringLiteral(":username"), QString::fromUtf8(platform.username->c_str()));
    else
        query.bindValue(QStringLiteral(":username"), QVariant());

    if (platform.profileUrl.has_value())
        query.bindValue(QStringLiteral(":profile_url"), QString::fromUtf8(platform.profileUrl->c_str()));
    else
        query.bindValue(QStringLiteral(":profile_url"), QVariant());

    if (platform.externalId.has_value())
        query.bindValue(QStringLiteral(":external_id"), QString::fromUtf8(platform.externalId->c_str()));
    else
        query.bindValue(QStringLiteral(":external_id"), QVariant());

    query.bindValue(QStringLiteral(":id"), QVariant::fromValue(platform.id));

    if (!query.exec())
        throw std::runtime_error(query.lastError().text().toStdString());

    return query.numRowsAffected() > 0;
}

bool PlatformRepository::updateService(const PlatformServiceInfo &service)
{
    if (service.id <= 0)
        return false;

    QSqlQuery findConflictQuery(database_);

    findConflictQuery.prepare(QStringLiteral("SELECT id FROM platform_services WHERE normalized_website_url = :normalized_website_url AND id <> :id LIMIT 1"));
    findConflictQuery.bindValue(QStringLiteral(":normalized_website_url"), QString::fromUtf8(service.normalizedWebsiteUrl.c_str()));
    findConflictQuery.bindValue(QStringLiteral(":id"), QVariant::fromValue(service.id));

    if (!findConflictQuery.exec())
        throw std::runtime_error(findConflictQuery.lastError().text().toStdString());

    const bool hasConflict = findConflictQuery.next();

    if (!hasConflict && findConflictQuery.lastError().isValid())
        throw std::runtime_error(findConflictQuery.lastError().text().toStdString());

    findConflictQuery.finish();

    if (hasConflict)
        throw std::runtime_error("Another platform service already uses this website URL.");
    
    QSqlQuery query(database_);

    query.prepare(QStringLiteral(
        "UPDATE platform_services SET "
        "name = :name, "
        "website_url = :website_url, "
        "normalized_website_url = :normalized_website_url, "
        "updated_at = strftime('%Y-%m-%dT%H:%M:%fZ', 'now') "
        "WHERE id = :id"
    ));
    query.bindValue(QStringLiteral(":name"), QString::fromUtf8(service.name.c_str()));
    query.bindValue(QStringLiteral(":website_url"), QString::fromUtf8(service.websiteUrl.c_str()));
    query.bindValue(QStringLiteral(":normalized_website_url"), QString::fromUtf8(service.normalizedWebsiteUrl.c_str()));
    query.bindValue(QStringLiteral(":id"), QVariant::fromValue(service.id));

    if (!query.exec())
        throw std::runtime_error(query.lastError().text().toStdString());

    return query.numRowsAffected() > 0;
}

bool PlatformRepository::remove(std::int64_t id)
{
    if (id <= 0)
        return false;

    QSqlQuery query(database_);
    query.prepare("DELETE FROM platforms WHERE id = :id");
    query.bindValue(QStringLiteral(":id"), QVariant::fromValue(id));

    if (!query.exec())
        throw std::runtime_error(query.lastError().text().toStdString());

    return query.numRowsAffected() > 0;
}

bool PlatformRepository::removeService(std::int64_t id)
{
    if (id <= 0)
        return false;

    QSqlQuery query(database_);

    query.prepare(QStringLiteral(
        "DELETE FROM platform_services WHERE id = :id "
        "AND NOT EXISTS ("
        "    SELECT 1 FROM platforms "
        "    WHERE platforms.service_id = platform_services.id)"
    ));

    query.bindValue(QStringLiteral(":id"), QVariant::fromValue(id));

    if (!query.exec())
        throw std::runtime_error(query.lastError().text().toStdString());

    return query.numRowsAffected() > 0;
}

Platform PlatformRepository::readPlatform(const QSqlQuery &query)
{
    Platform platform;
    platform.id = query.value("id").toLongLong();
    platform.name = query.value("name").toString().toStdString();
    platform.serviceId = query.value("service_id").toLongLong();

    if (!query.value("username").isNull())
        platform.username = query.value("username").toString().toStdString();

    if (!query.value("profile_url").isNull())
        platform.profileUrl = query.value("profile_url").toString().toStdString();

    if (!query.value("external_id").isNull())
        platform.externalId = query.value("external_id").toString().toStdString();

    platform.createdAt = query.value("created_at").toString().toStdString();
    platform.updatedAt = query.value("updated_at").toString().toStdString();

    return platform;
}

PlatformServiceInfo PlatformRepository::readPlatformServiceInfo(const QSqlQuery &query)
{
    PlatformServiceInfo service;
    service.id = query.value("id").toLongLong();
    service.name = query.value("name").toString().toStdString();
    service.websiteUrl = query.value("website_url").toString().toStdString();
    service.normalizedWebsiteUrl = query.value("normalized_website_url").toString().toStdString();
    service.createdAt = query.value("created_at").toString().toStdString();
    service.updatedAt = query.value("updated_at").toString().toStdString();

    return service;
}
