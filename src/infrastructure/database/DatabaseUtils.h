#pragma once

#include <QSqlDatabase>
#include <QSqlError>
#include <QSqlQuery>
#include <QVariant>

#include <cstdint>
#include <optional>
#include <stdexcept>
#include <vector>

namespace DatabaseUtils
{
    template <typename Entity>
    std::optional<Entity> findById(const QSqlDatabase &database, const QString &tableName, std::int64_t id, Entity (*readEntity)(const QSqlQuery &))
    {
        if (id <= 0)
            return std::nullopt;

        QSqlQuery query(database);
        query.prepare(QStringLiteral("SELECT * FROM %1 WHERE id = :id").arg(tableName));
        query.bindValue(QStringLiteral(":id"), QVariant::fromValue(id));

        if (!query.exec())
            throw std::runtime_error(query.lastError().text().toStdString());

        if (!query.next())
        {
            if (query.lastError().isValid())
                throw std::runtime_error(query.lastError().text().toStdString());

            return std::nullopt;
        }

        return readEntity(query);
    }

    template <typename Entity>
    std::vector<Entity> findAll(const QSqlDatabase &database, const QString &tableName, Entity (*readEntity)(const QSqlQuery &))
    {
        QSqlQuery query(database);
        query.prepare(QStringLiteral("SELECT * FROM %1 ORDER BY name COLLATE NOCASE ASC, id ASC").arg(tableName));

        if (!query.exec())
            throw std::runtime_error(query.lastError().text().toStdString());

        std::vector<Entity> entities;

        while (query.next())
            entities.push_back(readEntity(query));

        if (query.lastError().isValid())
            throw std::runtime_error(query.lastError().text().toStdString());

        return entities;
    }



    
    
}
