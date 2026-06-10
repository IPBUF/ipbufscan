/*
 * SQLite output plugin for ipbufscan
 *
 * Outputs scan results directly to a SQLite database.
 * Usage: -oS sqlite:scan_results.db
 *
 * Supports two modes:
 * 1. Embedded (USE_EMBEDDED_SQLITE): Uses SQLite amalgamation, no external DLL needed
 * 2. Dynamic loading: Loads sqlite3.dll at runtime
 */

#include "output.h"
#include "ipbufscan.h"
#include "ipbufscan-app.h"
#include "ipbufscan-status.h"
#include "string_s.h"
#include "logger.h"
#include "util-malloc.h"

#ifdef _WIN32
#include <windows.h>
#else
#include <dlfcn.h>
#endif

/* Use standard types instead of SQLite types to avoid conflicts */
typedef long long SQLINT64;

#define SQLITE_OK           0
#define SQLITE_ERROR        1
#define SQLITE_BUSY         5
#define SQLITE_MISUSE       21
#define SQLITE_DONE         101

#ifndef SQLITE_TRANSIENT
#define SQLITE_TRANSIENT    ((void*)(-1))
#endif

/*
 * EMBEDDED MODE: Include SQLite amalgamation directly
 * This avoids the need for external sqlite3.dll
 */
#ifdef USE_EMBEDDED_SQLITE
/* Include sqlite3.h which defines all the types and function prototypes */
#include "thirdparty/sqlite/sqlite-amalgamation-3450100/sqlite3.h"
/* sqlite3.c is compiled separately in build.ps1 */
#define DONT_INCLUDE_SQLITE_TYPES
#endif

/*
 * DYNAMIC LOADING MODE: Load sqlite3.dll at runtime
 */
#ifndef USE_EMBEDDED_SQLITE
/* Forward type declarations for dynamic loading mode */
struct Sqlite3;
struct Sqlite3Stmt;
typedef struct Sqlite3 sqlite3;
typedef struct Sqlite3Stmt sqlite3_stmt;

/* SQLite function pointer types */
typedef int (*sqlite3_open_t)(const char*, sqlite3**);
typedef int (*sqlite3_close_t)(sqlite3*);
typedef int (*sqlite3_prepare_v2_t)(sqlite3*, const char*, int, sqlite3_stmt**, const char**);
typedef int (*sqlite3_step_t)(sqlite3_stmt*);
typedef int (*sqlite3_finalize_t)(sqlite3_stmt*);
typedef int (*sqlite3_exec_t)(sqlite3*, const char*, int(*)(void*,int,char**,char**), void*, char**);
typedef int (*sqlite3_bind_int64_t)(sqlite3_stmt*, int, SQLINT64);
typedef int (*sqlite3_bind_text_t)(sqlite3_stmt*, int, const char*, int, void(*)(void*));
typedef const char* (*sqlite3_sql_t)(sqlite3_stmt*);
typedef SQLINT64 (*sqlite3_last_insert_rowid_t)(sqlite3*);

struct SqliteFuncs {
    sqlite3_open_t open;
    sqlite3_close_t close;
    sqlite3_prepare_v2_t prepare;
    sqlite3_step_t step;
    sqlite3_finalize_t finalize;
    sqlite3_exec_t exec;
    sqlite3_bind_int64_t bind_int64;
    sqlite3_bind_text_t bind_text;
    sqlite3_sql_t sql;
    sqlite3_last_insert_rowid_t last_rowid;
};

static struct SqliteFuncs g_sqlite;
static void *g_sqlite_lib = NULL;
static int g_sqlite_ready = 0;

#ifdef _WIN32
static int
load_sqlite_lib(void)
{
    if (g_sqlite_ready)
        return 0;

    /* Try loading sqlite3.dll from various locations */
    const char *dll_names[] = {
        "sqlite3.dll",
        "sqlite3_x64.dll",
        ".\\sqlite3.dll",
        ".\\bin\\sqlite3.dll"
    };
    size_t i;

    for (i = 0; i < sizeof(dll_names)/sizeof(dll_names[0]); i++) {
        g_sqlite_lib = LoadLibraryA(dll_names[i]);
        if (g_sqlite_lib)
            break;
    }

    if (g_sqlite_lib == NULL) {
        LOG(0, "sqlite: cannot load sqlite3.dll\n");
        LOG(0, "sqlite: please put sqlite3.dll in the same directory as ipbufscan.exe\n");
        return -1;
    }

    g_sqlite.open = (sqlite3_open_t)GetProcAddress(g_sqlite_lib, "sqlite3_open");
    g_sqlite.close = (sqlite3_close_t)GetProcAddress(g_sqlite_lib, "sqlite3_close");
    g_sqlite.prepare = (sqlite3_prepare_v2_t)GetProcAddress(g_sqlite_lib, "sqlite3_prepare_v2");
    g_sqlite.step = (sqlite3_step_t)GetProcAddress(g_sqlite_lib, "sqlite3_step");
    g_sqlite.finalize = (sqlite3_finalize_t)GetProcAddress(g_sqlite_lib, "sqlite3_finalize");
    g_sqlite.exec = (sqlite3_exec_t)GetProcAddress(g_sqlite_lib, "sqlite3_exec");
    g_sqlite.bind_int64 = (sqlite3_bind_int64_t)GetProcAddress(g_sqlite_lib, "sqlite3_bind_int64");
    g_sqlite.bind_text = (sqlite3_bind_text_t)GetProcAddress(g_sqlite_lib, "sqlite3_bind_text");
    g_sqlite.sql = (sqlite3_sql_t)GetProcAddress(g_sqlite_lib, "sqlite3_sql");
    g_sqlite.last_rowid = (sqlite3_last_insert_rowid_t)GetProcAddress(g_sqlite_lib, "sqlite3_last_insert_rowid");

    if (!g_sqlite.open || !g_sqlite.close || !g_sqlite.prepare ||
        !g_sqlite.step || !g_sqlite.finalize || !g_sqlite.exec) {
        LOG(0, "sqlite: failed to load sqlite3 functions\n");
        FreeLibrary(g_sqlite_lib);
        g_sqlite_lib = NULL;
        return -1;
    }

    g_sqlite_ready = 1;
    return 0;
}

static void
unload_sqlite_lib(void)
{
    if (g_sqlite_lib) {
        FreeLibrary(g_sqlite_lib);
        g_sqlite_lib = NULL;
    }
    g_sqlite_ready = 0;
}
#else
static int
load_sqlite_lib(void)
{
    const char *so_names[] = {
        "libsqlite3.so",
        "libsqlite3.so.3",
        "/usr/lib/libsqlite3.so",
        "/usr/lib64/libsqlite3.so"
    };
    size_t i;

    if (g_sqlite_ready)
        return 0;

    for (i = 0; i < sizeof(so_names)/sizeof(so_names[0]); i++) {
        g_sqlite_lib = dlopen(so_names[i], RTLD_LAZY);
        if (g_sqlite_lib)
            break;
    }

    if (g_sqlite_lib == NULL) {
        LOG(0, "sqlite: cannot load libsqlite3.so\n");
        return -1;
    }

    g_sqlite.open = (sqlite3_open_t)dlsym(g_sqlite_lib, "sqlite3_open");
    g_sqlite.close = (sqlite3_close_t)dlsym(g_sqlite_lib, "sqlite3_close");
    g_sqlite.prepare = (sqlite3_prepare_v2_t)dlsym(g_sqlite_lib, "sqlite3_prepare_v2");
    g_sqlite.step = (sqlite3_step_t)dlsym(g_sqlite_lib, "sqlite3_step");
    g_sqlite.finalize = (sqlite3_finalize_t)dlsym(g_sqlite_lib, "sqlite3_finalize");
    g_sqlite.exec = (sqlite3_exec_t)dlsym(g_sqlite_lib, "sqlite3_exec");
    g_sqlite.bind_int64 = (sqlite3_bind_int64_t)dlsym(g_sqlite_lib, "sqlite3_bind_int64");
    g_sqlite.bind_text = (sqlite3_bind_text_t)dlsym(g_sqlite_lib, "sqlite3_bind_text");
    g_sqlite.sql = (sqlite3_sql_t)dlsym(g_sqlite_lib, "sqlite3_sql");
    g_sqlite.last_rowid = (sqlite3_last_insert_rowid_t)dlsym(g_sqlite_lib, "sqlite3_last_insert_rowid");

    g_sqlite_ready = 1;
    return 0;
}

static void
unload_sqlite_lib(void)
{
    if (g_sqlite_lib) {
        dlclose(g_sqlite_lib);
        g_sqlite_lib = NULL;
    }
    g_sqlite_ready = 0;
}
#endif /* WIN32 */

#endif /* !USE_EMBEDDED_SQLITE */

/****************************************************************************
 * Create the scan_results table if it doesn't exist
 ****************************************************************************/
static int
sqlite_create_table(sqlite3 *db)
{
#ifdef USE_EMBEDDED_SQLITE
    int ret;
    char *errmsg = NULL;

    ret = sqlite3_exec(db,
        "CREATE TABLE IF NOT EXISTS scan_results ("
        "  id INTEGER PRIMARY KEY AUTOINCREMENT,"
        "  ip VARCHAR(45) NOT NULL,"
        "  port INTEGER NOT NULL,"
        "  protocol VARCHAR(10) NOT NULL,"
        "  status VARCHAR(20) NOT NULL,"
        "  reason VARCHAR(100),"
        "  ttl INTEGER,"
        "  timestamp INTEGER NOT NULL,"
        "  service_name VARCHAR(50),"
        "  banner TEXT,"
        "  created_at DATETIME"
        ")",
        NULL, NULL, &errmsg);

    if (ret != SQLITE_OK) {
        LOG(0, "sqlite: CREATE TABLE failed: %s\n", errmsg ? errmsg : "unknown");
        if (errmsg) sqlite3_free(errmsg);
        return -1;
    }

    /* Create indexes */
    sqlite3_exec(db, "CREATE INDEX IF NOT EXISTS idx_scan_ip ON scan_results(ip)", NULL, NULL, NULL);
    sqlite3_exec(db, "CREATE INDEX IF NOT EXISTS idx_scan_port ON scan_results(port)", NULL, NULL, NULL);
    sqlite3_exec(db, "CREATE INDEX IF NOT EXISTS idx_scan_timestamp ON scan_results(timestamp)", NULL, NULL, NULL);

    return 0;
#else
    int ret;
    char *errmsg = NULL;

    ret = g_sqlite.exec(db,
        "CREATE TABLE IF NOT EXISTS scan_results ("
        "  id INTEGER PRIMARY KEY AUTOINCREMENT,"
        "  ip VARCHAR(45) NOT NULL,"
        "  port INTEGER NOT NULL,"
        "  protocol VARCHAR(10) NOT NULL,"
        "  status VARCHAR(20) NOT NULL,"
        "  reason VARCHAR(100),"
        "  ttl INTEGER,"
        "  timestamp INTEGER NOT NULL,"
        "  service_name VARCHAR(50),"
        "  banner TEXT,"
        "  created_at DATETIME"
        ")",
        NULL, NULL, &errmsg);

    if (ret != SQLITE_OK) {
        LOG(0, "sqlite: CREATE TABLE failed: %s\n", errmsg ? errmsg : "unknown");
        if (errmsg) free(errmsg);
        return -1;
    }

    /* Create indexes */
    g_sqlite.exec(db, "CREATE INDEX IF NOT EXISTS idx_scan_ip ON scan_results(ip)", NULL, NULL, NULL);
    g_sqlite.exec(db, "CREATE INDEX IF NOT EXISTS idx_scan_port ON scan_results(port)", NULL, NULL, NULL);
    g_sqlite.exec(db, "CREATE INDEX IF NOT EXISTS idx_scan_timestamp ON scan_results(timestamp)", NULL, NULL, NULL);

    return 0;
#endif
}

/****************************************************************************
 ****************************************************************************/
static void
sqlite_out_open(struct Output *out, FILE *fp)
{
    sqlite3 *db = NULL;
    const char *db_path;
    int ret;

    UNUSEDPARM(fp);

    /* Already initialized - skip double initialization */
    if (out->sql.db != NULL && out->sql.is_connected) {
        return;
    }

#ifdef USE_EMBEDDED_SQLITE
    /* Initialize SQLite if needed */
    ret = sqlite3_initialize();
    if (ret != SQLITE_OK) {
        LOG(0, "sqlite: initialization failed: %d\n", ret);
        exit(1);
    }
#else
    if (load_sqlite_lib() != 0) {
        LOG(0, "sqlite: library load failed\n");
        exit(1);
    }
#endif

    /* Extract path: "sqlite:path" or just "path" */
    db_path = out->sql.connection_string;
    if (strncmp(db_path, "sqlite:", 7) == 0)
        db_path += 7;

    if (db_path[0] == '\0') {
        LOG(0, "sqlite: missing database path (use -oS sqlite:filename.db)\n");
        exit(1);
    }

    LOG(0, "sqlite: opening database: %s\n", db_path);

#ifdef USE_EMBEDDED_SQLITE
    ret = sqlite3_open(db_path, &db);
#else
    ret = g_sqlite.open(db_path, &db);
#endif
    if (ret != SQLITE_OK || db == NULL) {
        LOG(0, "sqlite: cannot open database: %s\n", db_path);
        exit(1);
    }

    if (sqlite_create_table(db) != 0) {
#ifdef USE_EMBEDDED_SQLITE
        sqlite3_close(db);
#else
        g_sqlite.close(db);
#endif
        exit(1);
    }

    out->sql.db = db;
    out->sql.is_connected = 1;

    LOG(0, "sqlite: database opened successfully\n");

    /* Enable WAL mode for better concurrency */
#ifdef USE_EMBEDDED_SQLITE
    sqlite3_exec(db, "PRAGMA journal_mode=WAL", NULL, NULL, NULL);
    sqlite3_exec(db, "PRAGMA synchronous=NORMAL", NULL, NULL, NULL);
    /* Use auto-commit mode (no explicit BEGIN needed) */
#endif
}

/****************************************************************************
 ****************************************************************************/
static void
sqlite_out_close(struct Output *out, FILE *fp)
{
    UNUSEDPARM(fp);

    if (out->sql.db) {
#ifdef USE_EMBEDDED_SQLITE
        /* Commit any pending transaction before closing */
        sqlite3_exec(out->sql.db, "COMMIT", NULL, NULL, NULL);
        sqlite3_close(out->sql.db);
        sqlite3_shutdown();
#else
        if (out->sql.stmt) {
            g_sqlite.finalize(out->sql.stmt);
        }
        g_sqlite.close(out->sql.db);
        unload_sqlite_lib();
#endif
        out->sql.db = NULL;
    }

    out->sql.is_connected = 0;
}

/****************************************************************************
 * Insert a port status record
 ****************************************************************************/
static void
sqlite_insert_status(struct Output *out,
                     const char *ip_str, unsigned port, const char *protocol,
                     const char *status_str, const char *reason_str,
                     unsigned ttl, SQLINT64 timestamp)
{
    sqlite3_stmt *stmt = NULL;
    int ret;

    /* SQL: INSERT INTO scan_results (ip,port,protocol,status,reason,ttl,timestamp) VALUES (?,?,?,?,?,?,?) */
    static const char sql[] =
        "INSERT INTO scan_results (ip, port, protocol, status, reason, ttl, timestamp, created_at) "
        "VALUES (?1, ?2, ?3, ?4, ?5, ?6, ?7, datetime('now', 'localtime'))";

#ifdef USE_EMBEDDED_SQLITE
    if (!out->sql.db) {
        return;
    }

    ret = sqlite3_prepare_v2(out->sql.db, sql, -1, &stmt, NULL);
    if (ret != SQLITE_OK) {
        LOG(0, "sqlite: prepare failed: %d\n", ret);
        return;
    }

    sqlite3_bind_text(stmt, 1, ip_str, -1, SQLITE_TRANSIENT);
    sqlite3_bind_int64(stmt, 2, port);
    sqlite3_bind_text(stmt, 3, protocol, -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 4, status_str, -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 5, reason_str, -1, SQLITE_TRANSIENT);
    sqlite3_bind_int64(stmt, 6, ttl);
    sqlite3_bind_int64(stmt, 7, timestamp);

    ret = sqlite3_step(stmt);
    if (ret != SQLITE_DONE) {
        LOG(0, "sqlite: insert status failed: %d\n", ret);
    } else {
        LOG(1, "sqlite: insert status succeeded\n");
    }

    sqlite3_finalize(stmt);
#else
    ret = g_sqlite.prepare(out->sql.db, sql, -1, &stmt, NULL);
    if (ret != SQLITE_OK) {
        LOG(0, "sqlite: prepare failed: %d\n", ret);
        return;
    }

    g_sqlite.bind_text(stmt, 1, ip_str, -1, SQLITE_TRANSIENT);
    g_sqlite.bind_int64(stmt, 2, port);
    g_sqlite.bind_text(stmt, 3, protocol, -1, SQLITE_TRANSIENT);
    g_sqlite.bind_text(stmt, 4, status_str, -1, SQLITE_TRANSIENT);
    g_sqlite.bind_text(stmt, 5, reason_str, -1, SQLITE_TRANSIENT);
    g_sqlite.bind_int64(stmt, 6, ttl);
    g_sqlite.bind_int64(stmt, 7, timestamp);

    ret = g_sqlite.step(stmt);
    if (ret != SQLITE_DONE) {
        LOG(0, "sqlite: insert status failed: %d\n", ret);
    } else {
        LOG(1, "sqlite: insert status succeeded\n");
    }

    g_sqlite.finalize(stmt);
#endif
}

/****************************************************************************
 * Insert a banner record
 ****************************************************************************/
static void
sqlite_insert_banner(struct Output *out,
                     const char *ip_str, unsigned port, const char *protocol,
                     const char *service_name, const char *banner_str,
                     unsigned ttl, SQLINT64 timestamp)
{
    sqlite3_stmt *stmt = NULL;
    int ret;

    /* SQL: INSERT WITH banner */
    static const char sql[] =
        "INSERT INTO scan_results (ip, port, protocol, status, reason, ttl, timestamp, service_name, banner, created_at) "
        "VALUES (?1, ?2, ?3, 'open', 'syn-ack', ?4, ?5, ?6, ?7, datetime('now', 'localtime'))";

#ifdef USE_EMBEDDED_SQLITE
    if (!out->sql.db) {
        return;
    }

    ret = sqlite3_prepare_v2(out->sql.db, sql, -1, &stmt, NULL);
    if (ret != SQLITE_OK) {
        LOG(0, "sqlite: prepare banner failed: %d\n", ret);
        return;
    }

    sqlite3_bind_text(stmt, 1, ip_str, -1, SQLITE_TRANSIENT);
    sqlite3_bind_int64(stmt, 2, port);
    sqlite3_bind_text(stmt, 3, protocol, -1, SQLITE_TRANSIENT);
    sqlite3_bind_int64(stmt, 4, ttl);
    sqlite3_bind_int64(stmt, 5, timestamp);
    sqlite3_bind_text(stmt, 6, service_name, -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 7, banner_str, -1, SQLITE_TRANSIENT);

    ret = sqlite3_step(stmt);
    if (ret != SQLITE_DONE) {
        LOG(1, "sqlite: insert banner failed: %d\n", ret);
    }

    sqlite3_finalize(stmt);
#else
    ret = g_sqlite.prepare(out->sql.db, sql, -1, &stmt, NULL);
    if (ret != SQLITE_OK) {
        LOG(0, "sqlite: prepare banner failed: %d\n", ret);
        return;
    }

    g_sqlite.bind_text(stmt, 1, ip_str, -1, SQLITE_TRANSIENT);
    g_sqlite.bind_int64(stmt, 2, port);
    g_sqlite.bind_text(stmt, 3, protocol, -1, SQLITE_TRANSIENT);
    g_sqlite.bind_int64(stmt, 4, ttl);
    g_sqlite.bind_int64(stmt, 5, timestamp);
    g_sqlite.bind_text(stmt, 6, service_name, -1, SQLITE_TRANSIENT);
    g_sqlite.bind_text(stmt, 7, banner_str, -1, SQLITE_TRANSIENT);

    ret = g_sqlite.step(stmt);
    if (ret != SQLITE_DONE) {
        LOG(1, "sqlite: insert banner failed: %d\n", ret);
    }

    g_sqlite.finalize(stmt);
#endif
}

/****************************************************************************
 ****************************************************************************/
static void
sqlite_out_status(struct Output *out, FILE *fp, time_t timestamp, int status,
               ipaddress ip, unsigned ip_proto, unsigned port, unsigned reason, unsigned ttl)
{
    char ip_str[64];
    char reason_str[128];
    ipaddress_formatted_t fmt = ipaddress_fmt(ip);

    UNUSEDPARM(fp);

    if (!out->sql.db) {
        return;
    }

    sprintf_s(ip_str, sizeof(ip_str), "%s", fmt.string);

    sqlite_insert_status(out, ip_str, port,
                        name_from_ip_proto(ip_proto),
                        status_string(status),
                        reason_string(reason, reason_str, sizeof(reason_str)),
                        ttl, (SQLINT64)timestamp);
}

/****************************************************************************
 ****************************************************************************/
static void
sqlite_out_banner(struct Output *out, FILE *fp, time_t timestamp,
        ipaddress ip, unsigned ip_proto, unsigned port,
        enum ApplicationProtocol proto,
        unsigned ttl,
        const unsigned char *px, unsigned length)
{
    char ip_str[64];
    char banner_str[8192];
    char service_str[64];
    ipaddress_formatted_t fmt = ipaddress_fmt(ip);

    UNUSEDPARM(fp);

    if (!out->sql.db)
        return;

    sprintf_s(ip_str, sizeof(ip_str), "%s", fmt.string);
    sprintf_s(service_str, sizeof(service_str), "%s", ipbufscan_app_to_string(proto));
    normalize_string(px, length, banner_str, sizeof(banner_str));

    sqlite_insert_banner(out, ip_str, port,
                        name_from_ip_proto(ip_proto),
                        service_str, banner_str,
                        ttl, (SQLINT64)timestamp);
}

/****************************************************************************
 ****************************************************************************/
const struct OutputType sqlite_output = {
    "sqlite",
    0,
    sqlite_out_open,
    sqlite_out_close,
    sqlite_out_status,
    sqlite_out_banner
};
