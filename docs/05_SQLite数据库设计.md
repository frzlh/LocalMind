# LocalMind — SQLite数据库设计

**版本**: 1.0.0
**日期**: 2026-04-30

---

## 1. 数据库概述

### 1.1 数据库配置
- **数据库文件**: `database/localmind.db`
- **编码**: UTF-8
- **WAL模式**: 启用（提高并发读写性能）
- **自动清理**: 每周一次VACUUM

### 1.2 表清单

| 表名 | 用途 | 预估数据量 |
|------|------|-----------|
| knowledge_directories | 知识目录配置 | < 100行 |
| file_meta | 文件元信息 | < 100万行 |
| file_content | 文件文本内容 | 与file_meta等量 |
| index_terms | 倒排索引词项 | < 1000万行 |
| search_history | 搜索历史 | < 10万行 |
| ai_chat_history | AI问答记录 | < 1万行 |
| system_config | 系统配置 | < 50行 |
| db_version | 数据库版本管理 | 1行 |

---

## 2. 表结构详细设计

### 2.1 knowledge_directories（知识目录表）

```sql
CREATE TABLE IF NOT EXISTS knowledge_directories (
    id          INTEGER PRIMARY KEY AUTOINCREMENT,
    dir_path    TEXT    NOT NULL UNIQUE,
    dir_name    TEXT    NOT NULL,
    enabled     INTEGER NOT NULL DEFAULT 1,
    file_count  INTEGER NOT NULL DEFAULT 0,
    created_at  TEXT    NOT NULL DEFAULT (datetime('now', 'localtime'))
);

CREATE INDEX IF NOT EXISTS idx_kd_enabled ON knowledge_directories(enabled);
```

**约束说明**:
- `dir_path` 唯一，防止重复添加同一目录
- `enabled` 布尔值：0=禁用，1=启用
- `dir_name` 用户可自定义显示名称，默认取目录名

### 2.2 file_meta（文件元信息表）

```sql
CREATE TABLE IF NOT EXISTS file_meta (
    id          INTEGER PRIMARY KEY AUTOINCREMENT,
    file_path   TEXT    NOT NULL UNIQUE,
    file_name   TEXT    NOT NULL,
    file_size   INTEGER NOT NULL DEFAULT 0,
    file_hash   TEXT    NOT NULL DEFAULT '',
    file_type   TEXT    NOT NULL DEFAULT '',
    directory_id INTEGER NOT NULL,
    created_at  TEXT    NOT NULL DEFAULT (datetime('now', 'localtime')),
    modified_at TEXT    NOT NULL DEFAULT '',
    scanned_at  TEXT    NOT NULL DEFAULT (datetime('now', 'localtime')),
    status      INTEGER NOT NULL DEFAULT 0,
    
    FOREIGN KEY (directory_id) REFERENCES knowledge_directories(id) ON DELETE CASCADE
);

CREATE INDEX IF NOT EXISTS idx_fm_path ON file_meta(file_path);
CREATE INDEX IF NOT EXISTS idx_fm_directory ON file_meta(directory_id);
CREATE INDEX IF NOT EXISTS idx_fm_type ON file_meta(file_type);
CREATE INDEX IF NOT EXISTS idx_fm_status ON file_meta(status);
CREATE INDEX IF NOT EXISTS idx_fm_hash ON file_meta(file_hash);
CREATE INDEX IF NOT EXISTS idx_fm_modified ON file_meta(modified_at);
```

**约束说明**:
- `file_path` 唯一，每个文件只存一条记录
- `file_hash` SHA-256哈希值，用于变更检测
- `status`: 0=正常, 1=已删除, 2=待更新
- 外键级联删除：删除目录时级联删除其下文件

### 2.3 file_content（文件内容表）

```sql
CREATE TABLE IF NOT EXISTS file_content (
    id             INTEGER PRIMARY KEY AUTOINCREMENT,
    file_id        INTEGER NOT NULL UNIQUE,
    content        TEXT    NOT NULL DEFAULT '',
    content_length INTEGER NOT NULL DEFAULT 0,
    created_at     TEXT    NOT NULL DEFAULT (datetime('now', 'localtime')),
    
    FOREIGN KEY (file_id) REFERENCES file_meta(id) ON DELETE CASCADE
);

CREATE INDEX IF NOT EXISTS idx_fc_file ON file_content(file_id);
```

**约束说明**:
- `file_id` 唯一，与file_meta一对一
- `content_length` 冗余存储，避免每次查询时计算
- 大文本内容考虑使用 `WITHOUT ROWID` 优化（评估后决定）

### 2.4 index_terms（倒排索引表）

```sql
CREATE TABLE IF NOT EXISTS index_terms (
    id           INTEGER PRIMARY KEY AUTOINCREMENT,
    term         TEXT    NOT NULL,
    doc_id       INTEGER NOT NULL,
    term_freq    INTEGER NOT NULL DEFAULT 1,
    positions    BLOB    NOT NULL DEFAULT '',
    
    FOREIGN KEY (doc_id) REFERENCES file_meta(id) ON DELETE CASCADE
);

CREATE INDEX IF NOT EXISTS idx_it_term ON index_terms(term);
CREATE UNIQUE INDEX IF NOT EXISTS idx_it_term_doc ON index_terms(term, doc_id);
CREATE INDEX IF NOT EXISTS idx_it_doc ON index_terms(doc_id);
```

**约束说明**:
- `term` + `doc_id` 联合唯一索引，避免重复
- `positions` BLOB存储位置列表（QList<int>序列化为二进制）
- **查询模式**：通过term查询 -> 获取posting list -> 计算BM25

**positions序列化格式**:
```
QList<int> → QDataStream → QByteArray → BLOB
```

### 2.5 search_history（搜索历史表）

```sql
CREATE TABLE IF NOT EXISTS search_history (
    id           INTEGER PRIMARY KEY AUTOINCREMENT,
    keyword      TEXT    NOT NULL,
    result_count INTEGER NOT NULL DEFAULT 0,
    searched_at  TEXT    NOT NULL DEFAULT (datetime('now', 'localtime'))
);

CREATE INDEX IF NOT EXISTS idx_sh_time ON search_history(searched_at DESC);
CREATE INDEX IF NOT EXISTS idx_sh_keyword ON search_history(keyword);
```

### 2.6 ai_chat_history（AI问答记录表）

```sql
CREATE TABLE IF NOT EXISTS ai_chat_history (
    id            INTEGER PRIMARY KEY AUTOINCREMENT,
    role          INTEGER NOT NULL DEFAULT 0,
    content       TEXT    NOT NULL DEFAULT '',
    context_files TEXT    NOT NULL DEFAULT '[]',
    model_name    TEXT    NOT NULL DEFAULT '',
    created_at    TEXT    NOT NULL DEFAULT (datetime('now', 'localtime'))
);

CREATE INDEX IF NOT EXISTS idx_ach_time ON ai_chat_history(created_at DESC);
```

**约束说明**:
- `role`: 0=用户, 1=助手
- `context_files`: JSON数组，存储引用的文件路径列表

### 2.7 system_config（系统配置表）

```sql
CREATE TABLE IF NOT EXISTS system_config (
    key        TEXT PRIMARY KEY,
    value      TEXT    NOT NULL DEFAULT '',
    updated_at TEXT    NOT NULL DEFAULT (datetime('now', 'localtime'))
);
```

### 2.8 db_version（数据库版本表）

```sql
CREATE TABLE IF NOT EXISTS db_version (
    id         INTEGER PRIMARY KEY CHECK (id = 1),
    version    INTEGER NOT NULL DEFAULT 1,
    updated_at TEXT    NOT NULL DEFAULT (datetime('now', 'localtime'))
);
```

---

## 3. 索引策略

### 3.1 索引清单

| 索引名 | 表 | 列 | 类型 | 用途 |
|--------|------|------|------|------|
| idx_kd_enabled | knowledge_directories | enabled | 普通 | 查询启用目录 |
| idx_fm_path | file_meta | file_path | 普通 | 按路径查找文件 |
| idx_fm_directory | file_meta | directory_id | 普通 | 按目录查询文件 |
| idx_fm_status | file_meta | status | 普通 | 过滤已删除文件 |
| idx_fm_hash | file_meta | file_hash | 普通 | 文件去重检查 |
| idx_it_term | index_terms | term | 普通 | **倒排索引核心查询** |
| idx_it_term_doc | index_terms | term,doc_id | 唯一 | 防止重复索引 |
| idx_it_doc | index_terms | doc_id | 普通 | 删除文档时清理索引 |
| idx_sh_time | search_history | searched_at | 降序 | 最近搜索排序 |
| idx_ach_time | ai_chat_history | created_at | 降序 | 最近对话排序 |

### 3.2 查询优化

**高频查询1：倒排索引查询**
```sql
-- 根据关键词查询posting list
SELECT doc_id, term_freq, positions 
FROM index_terms 
WHERE term = ?
ORDER BY term_freq DESC;
```

**高频查询2：文件路径查找**
```sql
SELECT * FROM file_meta WHERE file_path = ?;
```

**高频查询3：增量扫描检查**
```sql
SELECT file_path, file_hash, modified_at, status 
FROM file_meta 
WHERE directory_id = ? AND status = 0;
```

**批量插入优化**：
```sql
-- 使用事务批量插入
BEGIN TRANSACTION;
INSERT INTO index_terms (term, doc_id, term_freq, positions) VALUES (?, ?, ?, ?);
-- ... 批量执行
COMMIT;
```

---

## 4. 数据库迁移策略

### 4.1 版本管理

```cpp
// DBManager::migrate()
bool migrate() {
    int currentVersion = getCurrentVersion();
    
    if (currentVersion < 1) {
        // v0 → v1: 创建所有表
        createTables();
        setVersion(1);
    }
    if (currentVersion < 2) {
        // v1 → v2: 示例迁移
        // execute("ALTER TABLE file_meta ADD COLUMN tags TEXT DEFAULT ''");
        setVersion(2);
    }
    // ... 后续版本迁移
    
    return true;
}
```

### 4.2 迁移原则
- 每次迁移不可逆，只向前
- 迁移脚本必须幂等
- 大表迁移使用批处理避免锁表
- 迁移前自动备份

---

## 5. 数据完整性

### 5.1 外键约束
```sql
PRAGMA foreign_keys = ON;
```

### 5.2 数据一致性
- 删除知识目录 → 级联删除文件 → 级联删除内容 → 级联删除索引
- 删除文件 → 级联删除内容 → 级联删除索引
- 操作均在事务中执行

### 5.3 定期维护
```cpp
// 每周执行
void maintenance() {
    dbManager->execute("VACUUM");
    dbManager->execute("ANALYZE");
    // 清理30天前的搜索历史
    dbManager->execute("DELETE FROM search_history WHERE searched_at < datetime('now', '-30 days', 'localtime')");
}
```

---

## 6. 数据库连接管理

### 6.1 WAL模式配置

```cpp
bool initialize(const QString& dbPath) {
    m_db = QSqlDatabase::addDatabase("QSQLITE");
    m_db.setDatabaseName(dbPath);
    
    if (!m_db.open()) return false;
    
    // 启用WAL模式
    QSqlQuery query(m_db);
    query.exec("PRAGMA journal_mode = WAL");
    query.exec("PRAGMA synchronous = NORMAL");
    query.exec("PRAGMA cache_size = -64000");  // 64MB缓存
    query.exec("PRAGMA temp_store = MEMORY");
    query.exec("PRAGMA mmap_size = 268435456"); // 256MB内存映射
    query.exec("PRAGMA foreign_keys = ON");
    
    return true;
}
```

### 6.2 连接池策略
- 简单策略：主线程使用主连接，后台线程使用独立命名连接
- 命名规则：`LocalMind_DB_main`, `LocalMind_DB_scan_1`, ...

---

*文档结束*
