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

    inline std::optional<std::int64_t> findIdByValue(
        const QSqlDatabase &database,
        const QString &tableName,
        const QString &columnName,
        const QVariant &value,
        const std::optional<std::int64_t> &excludeId = std::nullopt
    )
    {
        QSqlQuery query(database);
        QString sql = QStringLiteral("SELECT id FROM %1 WHERE %2 = :value").arg(tableName, columnName);

        if (excludeId.has_value())
            sql += QStringLiteral(" AND id <> :exclude_id");

        sql += QStringLiteral(" LIMIT 1");
        query.prepare(sql);
        query.bindValue(QStringLiteral(":value"), value);

        if (excludeId.has_value())
            query.bindValue(QStringLiteral(":exclude_id"), QVariant::fromValue(excludeId.value()));

        if (!query.exec())
            throw std::runtime_error(query.lastError().text().toStdString());

        if (!query.next())
        {
            if (query.lastError().isValid())
                throw std::runtime_error(query.lastError().text().toStdString());

            return std::nullopt;
        }

        return query.value("id").toLongLong();
    }

    template <typename Entity>
    std::vector<Entity> findAll(
        const QSqlDatabase &database, 
        const QString &tableName, 
        Entity (*readEntity)(const QSqlQuery &), 
        const QString &whereClause = QString(),
        const QString &orderByClause = QStringLiteral("name COLLATE NOCASE ASC, id ASC"))
    {
        QSqlQuery query(database);
        QString sql = QStringLiteral("SELECT * FROM %1").arg(tableName);

        if (!whereClause.isEmpty())
            sql += QStringLiteral(" WHERE ") + whereClause;
        
        sql += QStringLiteral(" ORDER BY ") + orderByClause;
        query.prepare(sql);

        if (!query.exec())
            throw std::runtime_error(query.lastError().text().toStdString());

        std::vector<Entity> entities;

        while (query.next())
            entities.push_back(readEntity(query));

        if (query.lastError().isValid())
            throw std::runtime_error(query.lastError().text().toStdString());

        return entities;
    }

    inline bool existsByName(
        const QSqlDatabase &database,
        const QString &tableName,
        const QString &name,
        const std::optional<std::int64_t> &excludeId = std::nullopt,
        const QString &whereClause = QString()
    )
    {
        QSqlQuery query(database);
        QString sql = QStringLiteral("SELECT 1 FROM %1 WHERE name = :name COLLATE NOCASE").arg(tableName);

        if (!whereClause.isEmpty())
            sql += QStringLiteral(" AND ") + whereClause;

        if (excludeId.has_value())
            sql += QStringLiteral(" AND id <> :exclude_id");

        sql += QStringLiteral(" LIMIT 1");

        query.prepare(sql);
        query.bindValue(QStringLiteral(":name"), name);

        if (excludeId.has_value())
            query.bindValue(QStringLiteral(":exclude_id"), QVariant::fromValue(excludeId.value()));

        if (!query.exec())
            throw std::runtime_error(query.lastError().text().toStdString());

        const bool exists = query.next();

        if (!exists && query.lastError().isValid())
            throw std::runtime_error(query.lastError().text().toStdString());

        return exists;
    }
 
}
