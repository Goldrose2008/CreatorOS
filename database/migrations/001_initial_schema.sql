
PRAGMA foreign_keys = ON;

CREATE TABLE object_types (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    uuid TEXT NOT NULL UNIQUE,
    name TEXT NOT NULL,
    description TEXT,
    created_at TEXT NOT NULL,
    updated_at TEXT NOT NULL
);

CREATE UNIQUE INDEX ux_object_types_name
    ON object_types(name COLLATE NOCASE);


CREATE TABLE objects (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    uuid TEXT NOT NULL UNIQUE,
    object_type_id INTEGER,
    name TEXT NOT NULL,
    description TEXT,
    deadline_at TEXT,
    progress REAL,
    created_at TEXT NOT NULL,
    updated_at TEXT NOT NULL,
    deleted_at TEXT,
    former_object_type_uuid TEXT,
    former_object_type_name TEXT,
    deleted_timezone TEXT,

    FOREIGN KEY (object_type_id)
        REFERENCES object_types(id)
        ON DELETE SET NULL,

    CHECK (progress IS NULL OR (progress >= 0 AND progress <= 100)),
    CHECK (object_type_id IS NOT NULL OR deleted_at IS NOT NULL),
    CHECK 
    (
        (object_type_id IS NOT NULL AND former_object_type_uuid IS NULL AND former_object_type_name IS NULL)
        OR
        (object_type_id IS NULL AND deleted_at IS NOT NULL AND former_object_type_uuid IS NOT NULL AND former_object_type_name IS NOT NULL)
    ),

    CHECK ((deleted_at IS NULL AND deleted_timezone IS NULL) OR (deleted_at IS NOT NULL AND deleted_timezone IS NOT NULL))
);

CREATE UNIQUE INDEX ux_objects_active_name
    ON objects(name COLLATE NOCASE)
    WHERE deleted_at IS NULL;

CREATE INDEX ix_objects_object_type_id
    ON objects(object_type_id);

CREATE INDEX ix_objects_deleted_at
    ON objects(deleted_at);


CREATE TABLE object_relations (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    uuid TEXT NOT NULL UNIQUE,
    parent_object_id INTEGER NOT NULL,
    child_object_id INTEGER NOT NULL,
    role TEXT NOT NULL,
    created_at TEXT NOT NULL,
    updated_at TEXT NOT NULL,

    FOREIGN KEY (parent_object_id)
        REFERENCES objects(id)
        ON DELETE CASCADE,

    FOREIGN KEY (child_object_id)
        REFERENCES objects(id)
        ON DELETE CASCADE,

    CHECK (parent_object_id <> child_object_id),
    CHECK (role IN ('main', 'addition', 'support')),

    UNIQUE (parent_object_id, child_object_id)
);

CREATE INDEX ix_object_relations_child_object_id
    ON object_relations(child_object_id);

CREATE TABLE platform_services (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    name TEXT NOT NULL,
    website_url TEXT NOT NULL,
    normalized_website_url TEXT NOT NULL,
    created_at TEXT NOT NULL,
    updated_at TEXT NOT NULL
);

CREATE UNIQUE INDEX ux_platform_services_normalized_website_url
    ON platform_services(normalized_website_url);

CREATE TABLE platforms (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    name TEXT NOT NULL,
    service_id INTEGER NOT NULL,
    username TEXT,
    profile_url TEXT,
    external_id TEXT,
    created_at TEXT NOT NULL,
    updated_at TEXT NOT NULL,

    FOREIGN KEY (service_id)
        REFERENCES platform_services(id)
);

CREATE INDEX ix_platforms_service_id
    ON platforms(service_id);    