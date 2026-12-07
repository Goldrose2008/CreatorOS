#include "DatabaseManager.h"

#include <QDir>
#include <QFile>
#include <stdexcept>
#include <QSqlError>
#include <QSqlQuery>
#include <QStandardPaths>
#include <QStringList>

DatabaseManager::DatabaseManager() : connectionName_(QStringLiteral("CreatorOS.Main"))
{
}

DatabaseManager::~DatabaseManager()
{
    closeConnection();
}

bool DatabaseManager::initialize(QString *errorMessage)
{
    if (initialized_ && database_.isOpen())
        return true;

    initialized_ = false;

    if (database_.isValid())
        closeConnection();

    const QString appDataPath = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);

    if (appDataPath.isEmpty())
    {
        if (errorMessage != nullptr)
            *errorMessage = QStringLiteral("Application data directory is unavailable.");

        return false;
    }

    QDir directory;

    if (!directory.mkpath(appDataPath))
    {
        if (errorMessage != nullptr)
            *errorMessage = QStringLiteral("Failed to create application data directory.");

        return false;
    }

    databasePath_ = QDir(appDataPath).filePath(QStringLiteral("creatoros.sqlite"));
    database_ = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), connectionName_);
    database_.setDatabaseName(databasePath_);

    if (!database_.open())
    {
        if (errorMessage != nullptr)
            *errorMessage = database_.lastError().text();

        return false;
    }

    QSqlQuery foreignKeysQuery(database_);

    if (!foreignKeysQuery.exec(QStringLiteral("PRAGMA foreign_keys = ON")))
    {
        if (errorMessage != nullptr)
            *errorMessage = QStringLiteral("PRAGMA foreign_keys = ON: ") + foreignKeysQuery.lastError().text();

        return false;
    }

    foreignKeysQuery.finish();
    QSqlQuery foreignKeysCheckQuery(database_);

    if (!foreignKeysCheckQuery.exec(QStringLiteral("PRAGMA foreign_keys")))
    {
        if (errorMessage != nullptr)
            *errorMessage = QStringLiteral("PRAGMA foreign_keys check (exec): ") + foreignKeysCheckQuery.lastError().text();

        return false;
    }

    if (!foreignKeysCheckQuery.next())
    {
        if (errorMessage != nullptr)
            *errorMessage = QStringLiteral("PRAGMA foreign_keys check (fetch): ") + foreignKeysCheckQuery.lastError().text();

        return false;
    }

    const int foreignKeysEnabled = foreignKeysCheckQuery.value(0).toInt();
    foreignKeysCheckQuery.finish();

    if (foreignKeysEnabled != 1)
    {
        if (errorMessage != nullptr)
            *errorMessage = QStringLiteral("Failed to enable SQLite foreign keys.");

        return false;
    }

    if (!applySchema(errorMessage))
        return false;

    initialized_ = true;

    return true;
}

QSqlDatabase DatabaseManager::database() const
{
    return database_;
}

QString DatabaseManager::databasePath() const
{
    return databasePath_;
}

bool DatabaseManager::applySchema(QString *errorMessage)
{
    QSqlQuery versionQuery(database_);

    if (!versionQuery.exec(QStringLiteral("PRAGMA user_version")))
    {
        if (errorMessage != nullptr)
            *errorMessage = QStringLiteral("PRAGMA user_version (exec): ") + versionQuery.lastError().text();

        return false;
    }

    if (!versionQuery.next())
    {
        if (errorMessage != nullptr)
            *errorMessage = QStringLiteral("PRAGMA user_version (fetch): ") + versionQuery.lastError().text();

        return false;
    }

    const int currentVersion = versionQuery.value(0).toInt();
    versionQuery.finish();

    if (currentVersion == 1)
        return true;

    if (currentVersion != 0)
    {
        if (errorMessage != nullptr)
        {
            *errorMessage = QStringLiteral("Unsupported database schema version (%1). Delete the old creatoros.sqlite database before starting this version of CreatorOS.").arg(currentVersion);
        }

        return false;
    }

    return applyInitialSchema(database_, QStringLiteral(":/database/migrations/001_initial_schema.sql"), errorMessage);
}

QStringList DatabaseManager::splitSqlStatements(const QString &sql)
{
    QStringList statements;
    QString currentStatement;
    bool insideSingleQuotes = false;
    bool insideDoubleQuotes = false;

    for (int i = 0; i < sql.size(); ++i)
    {
        const QChar character = sql.at(i);

        if (character == '\'' && !insideDoubleQuotes)
        {
            currentStatement += character;

            if (insideSingleQuotes && i + 1 < sql.size() && sql.at(i + 1) == '\'')
                currentStatement += sql.at(++i);
            else
                insideSingleQuotes = !insideSingleQuotes;

            continue;
        }

        if (character == '"' && !insideSingleQuotes)
        {
            currentStatement += character;

            if (insideDoubleQuotes && i + 1 < sql.size() && sql.at(i + 1) == '"')
                currentStatement += sql.at(++i);
            else
                insideDoubleQuotes = !insideDoubleQuotes;

            continue;
        }

        if (character == ';' && !insideSingleQuotes && !insideDoubleQuotes)
        {
            const QString statement = currentStatement.trimmed();

            // Внутренние команды триггера не являются отдельными SQL-запросами.
            // Завершённый CREATE TRIGGER заканчивается ключевым словом END.
            const bool isTriggerStatement = statement.contains(QStringLiteral("CREATE TRIGGER"), Qt::CaseInsensitive);
            const bool isTriggerEnd = statement.endsWith(QStringLiteral("END"), Qt::CaseInsensitive);

            if (isTriggerStatement && !isTriggerEnd)
            {
                currentStatement += character;
                continue;
            }

            if (!statement.isEmpty())
                statements.append(statement);

            currentStatement.clear();
            continue;
        }

        currentStatement += character;
    }

    const QString lastStatement = currentStatement.trimmed();

    if (!lastStatement.isEmpty())
        statements.append(lastStatement);

    return statements;
}

bool DatabaseManager::applyInitialSchema(QSqlDatabase &database, const QString &resourcePath, QString *errorMessage)
{
    QFile migrationFile(resourcePath);

    if (!migrationFile.open(QIODevice::ReadOnly))
    {
        if (errorMessage != nullptr)
            *errorMessage = QStringLiteral("Database migration was not found: ") + migrationFile.errorString();

        return false;
    }

    const QByteArray schemaData = migrationFile.readAll();

    if (migrationFile.error() != QFileDevice::NoError)
    {
        if (errorMessage != nullptr)
            *errorMessage = QStringLiteral("Failed to read database schema: ") + migrationFile.errorString();

        return false;
    }

    const QString sql = QString::fromUtf8(schemaData);
    const QStringList statements = splitSqlStatements(sql);

    if (statements.isEmpty())
    {
        if (errorMessage != nullptr)
            *errorMessage = QStringLiteral("Database schema is empty.");

        return false;
    }

    if (!database.transaction())
    {
        if (errorMessage != nullptr)
            *errorMessage = database.lastError().text();

        return false;
    }

    int statementIndex = 0;

    for (const QString &statement : statements)
    {
        QSqlQuery schemaQuery(database);

        if (!schemaQuery.exec(statement))
        {
            const QString error = QStringLiteral("Initial schema statement %1 failed: ").arg(statementIndex + 1) + schemaQuery.lastError().text() + QStringLiteral("\nSQL: ") + statement;
            schemaQuery.finish();
            database.rollback();

            if (errorMessage != nullptr)
                *errorMessage = error;
            
            return false;
        }
        ++statementIndex;
    }

    QSqlQuery versionUpdate(database);

    if (!versionUpdate.exec(QStringLiteral("PRAGMA user_version = 1")))
    {
        const QString error = versionUpdate.lastError().text();
        versionUpdate.finish();
        database.rollback();

        if (errorMessage != nullptr)
            *errorMessage = error;

        return false;
    }

    versionUpdate.finish();

    if (!database.commit())
    {
        const QString error = database.lastError().text();
        database.rollback();

        if (errorMessage != nullptr)
            *errorMessage = error;

        return false;
    }

    return true;
}

void DatabaseManager::closeConnection()
{
    if (!database_.isValid())
        return;

    const QString connectionName = database_.connectionName();
    database_.close();
    database_ = QSqlDatabase();
    QSqlDatabase::removeDatabase(connectionName);
}
