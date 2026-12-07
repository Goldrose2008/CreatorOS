#pragma once

#include <QSqlDatabase>
#include <QString>
#include <QStringList>

class DatabaseManager
{
public:
    DatabaseManager();
    ~DatabaseManager();

    bool initialize(QString *errorMessage = nullptr);

    QSqlDatabase database() const;
    QString databasePath() const;

private:
    bool applySchema(QString *errorMessage);
    static QStringList splitSqlStatements(const QString &sql);
    static bool applyInitialSchema(QSqlDatabase &database, const QString &resourcePath, QString *errorMessage);
    void closeConnection();

    QSqlDatabase database_;
    QString connectionName_;
    QString databasePath_;
    bool initialized_ = false;
};