#pragma once

#include <QMainWindow>
#include <memory>

#include "../infrastructure/database/DatabaseManager.h"

class ObjectRelationRepository;
class ObjectRelationService;
class ObjectRepository;
class ObjectService;
class ObjectTypeRepository;
class ObjectTypeService;
class PlatformRepository;
class PlatformService;

class MainWindow final : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);

    bool initialize(QString *errorMessage = nullptr);
    
    ~MainWindow() override;

private:
    DatabaseManager databaseManager_;

    std::unique_ptr<ObjectRelationRepository> objectRelationRepository_;
    std::unique_ptr<ObjectRepository> objectRepository_;
    std::unique_ptr<ObjectTypeRepository> objectTypeRepository_;
    std::unique_ptr<PlatformRepository> platformRepository_;

    std::unique_ptr<ObjectRelationService> objectRelationService_;
    std::unique_ptr<ObjectTypeService> objectTypeService_;
    std::unique_ptr<ObjectService> objectService_;
    std::unique_ptr<PlatformService> platformService_;
};