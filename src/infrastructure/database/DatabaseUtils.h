#pragma once

#include <QSqlDatabase>
#include <QSqlError>
#include <QSqlQuery>
#include <QVariant>

#include <cstdint>
#include <optional>
#include <stdexcept>

namespace DatabaseUtils
{
    inline std::optional<QSqlQuery> findRecordById(const QSqlDatabase &database, const QString &tableName, std::int64_t id)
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

        return query;
    }
}
