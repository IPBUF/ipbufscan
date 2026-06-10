/*
 * MySQL output plugin for ipbufscan
 *
 * Outputs scan results directly to a MySQL database.
 * Usage: -oS mysql://[user[:password]@][host[:port]][/database]
 *
 * This module uses dynamic loading of libmysqlclient.dll/libmysqlclient.so
 * and simple string-based queries to avoid complex type dependencies.
 */

#include "output.h"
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

/*
 * MySQL support via dynamic loading. We use simple string queries
 * to avoid complex prepared statement handling.
 */

/* MySQL opaque types */
struct st_mysql;
typedef struct st_mysql MYSQL;
struct st_mysql_res;
typedef struct st_mysql_res MYSQL_RES;

/* MySQL error codes */
#define CR_UNKNOWN_ERROR        2000
#define CR_OK                   0

/* For platforms that don't have my_ulonglong defined */
#ifndef my_ulonglong
typedef unsigned long long my_ulonglong;
#endif

/* MySQL function types - only those we need */
typedef MYSQL* (*mysql_init_t)(MYSQL*);
typedef MYSQL* (*mysql_real_connect_t)(MYSQL*, const char*, const char*, const char*,
                                       const char*, unsigned int, const char*, unsigned long);
typedef void (*mysql_close_t)(MYSQL*);
typedef int (*mysql_query_t)(MYSQL*, const char*);
typedef const char* (*mysql_error_t)(MYSQL*);
typedef unsigned int (*mysql_errno_t)(MYSQL*);
typedef MYSQL_RES* (*mysql_store_result_t)(MYSQL*);
typedef void (*mysql_free_result_t)(MYSQL_RES*);
typedef my_ulonglong (*mysql_insert_id_t)(MYSQL*);

struct MySQLFuncs {
    mysql_init_t init;
    mysql_real_connect_t connect;
    mysql_close_t close;
    mysql_query_t query;
    mysql_error_t error;
    mysql_errno_t errcode;
    mysql_store_result_t store_result;
    mysql_free_result_t free_result;
    mysql_insert_id_t insert_id;
};

static struct MySQLFuncs g_mysql;
static void *g_mysql_lib = NULL;
static int g_mysql_ready = 0;

#ifdef _WIN32
static const char *mysql_dll_names[] = {
    "libmysql.dll",
    "libmysql_x64.dll"
};

static int
load_mysql_lib(void)
{
    size_t i;

    if (g_mysql_ready)
        return 0;

    for (i = 0; i < sizeof(mysql_dll_names)/sizeof(mysql_dll_names[0]); i++) {
        g_mysql_lib = LoadLibraryA(mysql_dll_names[i]);
        if (g_mysql_lib)
            break;
    }

    if (g_mysql_lib == NULL) {
        LOG(0, "mysql: cannot load libmysql.dll - make sure MySQL Connector/C is installed\n");
        return -1;
    }

    g_mysql.init = (mysql_init_t)GetProcAddress(g_mysql_lib, "mysql_init");
    g_mysql.connect = (mysql_real_connect_t)GetProcAddress(g_mysql_lib, "mysql_real_connect");
    g_mysql.close = (mysql_close_t)GetProcAddress(g_mysql_lib, "mysql_close");
    g_mysql.query = (mysql_query_t)GetProcAddress(g_mysql_lib, "mysql_query");
    g_mysql.error = (mysql_error_t)GetProcAddress(g_mysql_lib, "mysql_error");
    g_mysql.errcode = (mysql_errno_t)GetProcAddress(g_mysql_lib, "mysql_errno");
    g_mysql.store_result = (mysql_store_result_t)GetProcAddress(g_mysql_lib, "mysql_store_result");
    g_mysql.free_result = (mysql_free_result_t)GetProcAddress(g_mysql_lib, "mysql_free_result");
    g_mysql.insert_id = (mysql_insert_id_t)GetProcAddress(g_mysql_lib, "mysql_insert_id");

    if (!g_mysql.init || !g_mysql.connect || !g_mysql.close || !g_mysql.query) {
        LOG(0, "mysql: failed to load MySQL functions\n");
        FreeLibrary(g_mysql_lib);
        g_mysql_lib = NULL;
        return -1;
    }

    g_mysql_ready = 1;
    return 0;
}

static void
unload_mysql_lib(void)
{
    if (g_mysql_lib) {
        FreeLibrary(g_mysql_lib);
        g_mysql_lib = NULL;
    }
    g_mysql_ready = 0;
}
#else
static const char *mysql_so_names[] = {
    "libmysqlclient.so",
    "libmysqlclient.so.21",
    "libmysqlclient_r.so"
};

static int
load_mysql_lib(void)
{
    size_t i;

    if (g_mysql_ready)
        return 0;

    for (i = 0; i < sizeof(mysql_so_names)/sizeof(mysql_so_names[0]); i++) {
        g_mysql_lib = dlopen(mysql_so_names[i], RTLD_LAZY);
        if (g_mysql_lib)
            break;
    }

    if (g_mysql_lib == NULL) {
        LOG(0, "mysql: cannot load libmysqlclient.so: %s\n", dlerror());
        return -1;
    }

    g_mysql.init = (mysql_init_t)dlsym(g_mysql_lib, "mysql_init");
    g_mysql.connect = (mysql_real_connect_t)dlsym(g_mysql_lib, "mysql_real_connect");
    g_mysql.close = (mysql_close_t)dlsym(g_mysql_lib, "mysql_close");
    g_mysql.query = (mysql_query_t)dlsym(g_mysql_lib, "mysql_query");
    g_mysql.error = (mysql_error_t)dlsym(g_mysql_lib, "mysql_error");
    g_mysql.errno = (mysql_errno_t)dlsym(g_mysql_lib, "mysql_errno");
    g_mysql.store_result = (mysql_store_result_t)dlsym(g_mysql_lib, "mysql_store_result");
    g_mysql.free_result = (mysql_free_result_t)dlsym(g_mysql_lib, "mysql_free_result");
    g_mysql.insert_id = (mysql_insert_id_t)dlsym(g_mysql_lib, "mysql_insert_id");

    if (!g_mysql.init || !g_mysql.connect || !g_mysql.close || !g_mysql.query) {
        LOG(0, "mysql: failed to load MySQL functions\n");
        dlclose(g_mysql_lib);
        g_mysql_lib = NULL;
        return -1;
    }

    g_mysql_ready = 1;
    return 0;
}

static void
unload_mysql_lib(void)
{
    if (g_mysql_lib) {
        dlclose(g_mysql_lib);
        g_mysql_lib = NULL;
    }
    g_mysql_ready = 0;
}
#endif

/****************************************************************************
 * Parse MySQL connection URL: mysql://[user[:pass]@][host[:port]][/db]
 ****************************************************************************/
static int
parse_mysql_url(const char *url,
                char *host, size_t host_len, unsigned *port,
                char *user, size_t user_len, char *pass, size_t pass_len,
                char *db, size_t db_len)
{
    const char *p = url;
    const char *end;

    /* Skip "mysql://" prefix */
    if (strncmp(p, "mysql://", 8) == 0)
        p += 8;
    else if (strncmp(p, "mysql:", 6) == 0)
        p += 6;

    if (*p == '\0')
        return -1;

    /* Parse user */
    end = strchr(p, ':');
    if (end && (!strchr(p, '@') || end < strchr(p, '@'))) {
        if ((size_t)(end - p) < user_len) {
            memcpy(user, p, end - p);
            user[end - p] = '\0';
        }
        p = end + 1;

        /* Parse password */
        end = strchr(p, '@');
        if (end) {
            if ((size_t)(end - p) < pass_len) {
                memcpy(pass, p, end - p);
                pass[end - p] = '\0';
            }
            p = end + 1;
        }
    }

    /* Parse host */
    end = strchr(p, ':');
    if (!end) end = strchr(p, '/');
    if (!end) end = p + strlen(p);

    if ((size_t)(end - p) < host_len) {
        memcpy(host, p, end - p);
        host[end - p] = '\0';
    }
    p = end;

    /* Parse port */
    if (*p == ':') {
        p++;
        if (port) *port = (unsigned)strtoul(p, (char**)&end, 10);
        p = end;
    } else {
        if (port) *port = 3306;
    }

    /* Skip '/' */
    if (*p == '/') p++;

    /* Parse database */
    end = p + strlen(p);
    if ((size_t)(end - p) < db_len) {
        memcpy(db, p, end - p);
        db[end - p] = '\0';
    }

    return 0;
}

/****************************************************************************
 * Create the scan_results table
 ****************************************************************************/
static int
mysql_create_table(MYSQL *conn)
{
    const char *sql =
        "CREATE TABLE IF NOT EXISTS scan_results ("
        "  id BIGINT UNSIGNED AUTO_INCREMENT PRIMARY KEY,"
        "  ip VARCHAR(45) NOT NULL,"
        "  port INT UNSIGNED NOT NULL,"
        "  protocol VARCHAR(10) NOT NULL,"
        "  status VARCHAR(20) NOT NULL,"
        "  reason VARCHAR(100),"
        "  ttl INT UNSIGNED,"
        "  timestamp BIGINT UNSIGNED NOT NULL,"
        "  service_name VARCHAR(50),"
        "  banner TEXT,"
        "  created_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP,"
        "  INDEX idx_ip (ip),"
        "  INDEX idx_port (port),"
        "  INDEX idx_timestamp (timestamp)"
        ") ENGINE=InnoDB DEFAULT CHARSET=utf8mb4";

    if (g_mysql.query(conn, sql) != 0) {
        LOG(0, "mysql: CREATE TABLE failed: %s\n", g_mysql.error(conn));
        return -1;
    }

    return 0;
}

/****************************************************************************
 ****************************************************************************/
static void
mysql_out_open(struct Output *out, FILE *fp)
{
    MYSQL *conn = NULL;
    char host[256] = {0};
    char user[128] = {0};
    char pass[128] = {0};
    char db[128] = {0};
    unsigned port = 3306;

    UNUSEDPARM(fp);

    if (load_mysql_lib() != 0) {
        LOG(0, "mysql: library load failed\n");
        exit(1);
    }

    if (parse_mysql_url(out->sql.connection_string,
                        host, sizeof(host), &port,
                        user, sizeof(user), pass, sizeof(pass),
                        db, sizeof(db)) != 0) {
        LOG(0, "mysql: invalid connection URL\n");
        LOG(0, "mysql: usage: -oS mysql://[user[:pass]@][host[:port]][/database]\n");
        exit(1);
    }

    LOG(0, "mysql: connecting to %s:%u, database: %s\n", host, port, db);

    conn = g_mysql.init(NULL);
    if (conn == NULL) {
        LOG(0, "mysql: init failed\n");
        exit(1);
    }

    if (g_mysql.connect(conn, host, user, pass, db, port, NULL, 0) == NULL) {
        LOG(0, "mysql: connection failed: %s\n", g_mysql.error(conn));
        g_mysql.close(conn);
        exit(1);
    }

    LOG(0, "mysql: connected successfully\n");

    if (mysql_create_table(conn) != 0) {
        g_mysql.close(conn);
        exit(1);
    }

    out->sql.db = conn;
    out->sql.is_connected = 1;
}

/****************************************************************************
 ****************************************************************************/
static void
mysql_out_close(struct Output *out, FILE *fp)
{
    UNUSEDPARM(fp);

    if (out->sql.db) {
        g_mysql.close(out->sql.db);
        out->sql.db = NULL;
    }

    out->sql.is_connected = 0;
    unload_mysql_lib();
}

/****************************************************************************
 * Insert a record using simple string query (avoids prepared statement complexity)
 ****************************************************************************/
static void
mysql_insert(MYSQL *conn,
             const char *ip_str, unsigned port, const char *protocol,
             const char *status_str, const char *reason_str,
             unsigned ttl, unsigned long long timestamp,
             const char *service_name, const char *banner_str)
{
    char sql[8192];
    int len;

    if (banner_str && banner_str[0] != '\0') {
        /* Insert with banner */
        len = sprintf_s(sql, sizeof(sql),
            "INSERT INTO scan_results (ip, port, protocol, status, reason, ttl, timestamp, service_name, banner, created_at) "
            "VALUES ('%s', %u, '%s', '%s', '%s', %u, %llu, '%s', '",
            ip_str, port, protocol, status_str, reason_str, ttl, timestamp, service_name);

        /* Escape single quotes in banner */
        {
            const char *p = banner_str;
            while (*p && len + 4 < (int)sizeof(sql) - 10) {
                if (*p == '\'') {
                    sql[len++] = '\\';
                    sql[len++] = '\'';
                } else {
                    sql[len++] = *p;
                }
                p++;
            }
        }

        sprintf_s(sql + len, sizeof(sql) - len, "')");
    } else {
        /* Insert without banner */
        sprintf_s(sql, sizeof(sql),
            "INSERT INTO scan_results (ip, port, protocol, status, reason, ttl, timestamp, created_at) "
            "VALUES ('%s', %u, '%s', '%s', '%s', %u, %llu, NOW())",
            ip_str, port, protocol, status_str, reason_str, ttl, timestamp);
    }

    if (g_mysql.query(conn, sql) != 0) {
        LOG(1, "mysql: insert failed: %s\n", g_mysql.error(conn));
    }
}

/****************************************************************************
 ****************************************************************************/
static void
mysql_out_status(struct Output *out, FILE *fp, time_t timestamp, int status,
               ipaddress ip, unsigned ip_proto, unsigned port, unsigned reason, unsigned ttl)
{
    MYSQL *conn = (MYSQL*)out->sql.db;
    char ip_str[64];
    char reason_str[128];
    ipaddress_formatted_t fmt = ipaddress_fmt(ip);

    UNUSEDPARM(fp);

    if (!conn)
        return;

    sprintf_s(ip_str, sizeof(ip_str), "%s", fmt.string);

    mysql_insert(conn, ip_str, port,
                name_from_ip_proto(ip_proto),
                status_string(status),
                reason_string(reason, reason_str, sizeof(reason_str)),
                ttl, (unsigned long long)timestamp,
                NULL, NULL);
}

/****************************************************************************
 ****************************************************************************/
static void
mysql_out_banner(struct Output *out, FILE *fp, time_t timestamp,
        ipaddress ip, unsigned ip_proto, unsigned port,
        enum ApplicationProtocol proto,
        unsigned ttl,
        const unsigned char *px, unsigned length)
{
    MYSQL *conn = (MYSQL*)out->sql.db;
    char ip_str[64];
    char banner_str[8192];
    char service_str[64];
    ipaddress_formatted_t fmt = ipaddress_fmt(ip);

    UNUSEDPARM(fp);

    if (!conn)
        return;

    sprintf_s(ip_str, sizeof(ip_str), "%s", fmt.string);
    sprintf_s(service_str, sizeof(service_str), "%s", ipbufscan_app_to_string(proto));
    normalize_string(px, length, banner_str, sizeof(banner_str));

    mysql_insert(conn, ip_str, port,
                name_from_ip_proto(ip_proto),
                "open", "syn-ack",
                ttl, (unsigned long long)timestamp,
                service_str, banner_str);
}

/****************************************************************************
 ****************************************************************************/
const struct OutputType mysql_output = {
    "mysql",
    0,
    mysql_out_open,
    mysql_out_close,
    mysql_out_status,
    mysql_out_banner
};
