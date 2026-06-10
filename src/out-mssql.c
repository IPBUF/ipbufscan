/*
 * MSSQL (Microsoft SQL Server) output plugin for ipbufscan
 *
 * Outputs scan results directly to a MSSQL database.
 * Usage: -oS mssql://[user[:password]@][host[:port]][/database]
 *
 * Windows: Uses ODBC via dynamic loading of odbc32.dll
 * Linux: Uses FreeTDS via unixODBC
 *
 * This module uses dynamic loading and simple string queries to avoid
 * complex type dependencies with system ODBC headers.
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
#include <unistd.h>
#include <sys/types.h>
#include <stdarg.h>
#endif

/*
 * MSSQL/ODBC support via dynamic loading. We use simple string queries
 * to avoid complex prepared statement handling with ODBC headers.
 */

/* ODBC opaque types - declared as incomplete structs */
struct ODBC_Env;
struct ODBC_Conn;
struct ODBC_Stmt;

/* ODBC return codes */
#define ODBC_SUCCESS             0
#define ODBC_SUCCESS_WITH_INFO   1
#define ODBC_ERROR               (-1)
#define ODBC_INVALID_HANDLE      (-2)
#define ODBC_SQL_NTS             (-3)

/* ODBC function types */
typedef int (*SQLAllocHandle_t)(int HandleType, void *InputHandle, void **OutputHandle);
typedef int (*SQLFreeHandle_t)(int HandleType, void *Handle);
typedef int (*SQLSetEnvAttr_t)(void *EnvHandle, int Attribute, void *Value, int StringLength);
typedef int (*SQLDriverConnect_t)(void *ConnHandle, void *WindowHandle,
                                  char *InConnectionString, short StringLength1,
                                  char *OutConnectionString, short BufferLength, short *StringLength2Ptr,
                                  unsigned short DriverCompletion);
typedef int (*SQLExecDirect_t)(void *StmtHandle, char *StatementText, int TextLength);
typedef int (*SQLFetch_t)(void *StmtHandle);
typedef int (*SQLPrepare_t)(void *StmtHandle, char *StatementText, int TextLength);
typedef int (*SQLBindParameter_t)(void *StmtHandle, unsigned short ParameterNumber,
                                  short InputOutputType, short ValueType,
                                  short ParameterType, unsigned long ColumnSize,
                                  short DecimalDigits, void *ParameterValue,
                                  long BufferLength, unsigned long *StrLen_or_Ind);
typedef int (*SQLExecute_t)(void *StmtHandle);
typedef int (*SQLFreeStmt_t)(void *StmtHandle, unsigned short Option);
typedef int (*SQLDisconnect_t)(void *ConnHandle);
typedef int (*SQLGetDiagRec_t)(int HandleType, void *Handle, int RecNumber,
                               char *Sqlstate, int *NativeError, char *MessageText,
                               int BufferLength, short *TextLength);
typedef int (*SQLNumResultCols_t)(void *StmtHandle, short *ColumnCount);

struct MssqlFuncs {
    SQLAllocHandle_t AllocHandle;
    SQLFreeHandle_t FreeHandle;
    SQLSetEnvAttr_t SetEnvAttr;
    SQLDriverConnect_t DriverConnect;
    SQLExecDirect_t ExecDirect;
    SQLFetch_t Fetch;
    SQLPrepare_t Prepare;
    SQLBindParameter_t BindParameter;
    SQLExecute_t Execute;
    SQLFreeStmt_t FreeStmt;
    SQLDisconnect_t Disconnect;
    SQLGetDiagRec_t GetDiagRec;
    SQLNumResultCols_t NumResultCols;
};

static struct MssqlFuncs g_mssql;
static void *g_odbc_lib = NULL;
static int g_mssql_ready = 0;

#ifdef _WIN32
static int
load_mssql_lib(void)
{
    HMODULE hOdbc;

    if (g_mssql_ready)
        return 0;

    hOdbc = GetModuleHandleA("odbc32.dll");
    if (hOdbc == NULL) {
        hOdbc = LoadLibraryA("odbc32.dll");
    }

    if (hOdbc == NULL) {
        LOG(0, "mssql: cannot load odbc32.dll\n");
        LOG(0, "mssql: ODBC is required for MSSQL output\n");
        return -1;
    }

    g_odbc_lib = hOdbc;

    g_mssql.AllocHandle = (SQLAllocHandle_t)GetProcAddress(hOdbc, "SQLAllocHandle");
    g_mssql.FreeHandle = (SQLFreeHandle_t)GetProcAddress(hOdbc, "SQLFreeHandle");
    g_mssql.SetEnvAttr = (SQLSetEnvAttr_t)GetProcAddress(hOdbc, "SQLSetEnvAttr");
    g_mssql.DriverConnect = (SQLDriverConnect_t)GetProcAddress(hOdbc, "SQLDriverConnect");
    g_mssql.ExecDirect = (SQLExecDirect_t)GetProcAddress(hOdbc, "SQLExecDirectW");
    g_mssql.Fetch = (SQLFetch_t)GetProcAddress(hOdbc, "SQLFetch");
    g_mssql.Prepare = (SQLPrepare_t)GetProcAddress(hOdbc, "SQLPrepareW");
    g_mssql.BindParameter = (SQLBindParameter_t)GetProcAddress(hOdbc, "SQLBindParameter");
    g_mssql.Execute = (SQLExecute_t)GetProcAddress(hOdbc, "SQLExecute");
    g_mssql.FreeStmt = (SQLFreeStmt_t)GetProcAddress(hOdbc, "SQLFreeStmt");
    g_mssql.Disconnect = (SQLDisconnect_t)GetProcAddress(hOdbc, "SQLDisconnect");
    g_mssql.GetDiagRec = (SQLGetDiagRec_t)GetProcAddress(hOdbc, "SQLGetDiagRecW");
    g_mssql.NumResultCols = (SQLNumResultCols_t)GetProcAddress(hOdbc, "SQLNumResultCols");

    if (!g_mssql.AllocHandle || !g_mssql.DriverConnect || !g_mssql.ExecDirect) {
        LOG(0, "mssql: failed to load ODBC functions\n");
        FreeLibrary(hOdbc);
        g_odbc_lib = NULL;
        return -1;
    }

    g_mssql_ready = 1;
    return 0;
}

static void
unload_mssql_lib(void)
{
    if (g_odbc_lib) {
        HMODULE hOdbc = GetModuleHandleA("odbc32.dll");
        if (g_odbc_lib != hOdbc) {
            FreeLibrary(g_odbc_lib);
        }
        g_odbc_lib = NULL;
    }
    g_mssql_ready = 0;
}

#else
static int
load_mssql_lib(void)
{
    const char *odbc_libs[] = {
        "libodbc.so",
        "libodbc.so.2",
        "libtdsodbc.so"
    };
    size_t i;

    if (g_mssql_ready)
        return 0;

    for (i = 0; i < sizeof(odbc_libs)/sizeof(odbc_libs[0]); i++) {
        g_odbc_lib = dlopen(odbc_libs[i], RTLD_LAZY);
        if (g_odbc_lib)
            break;
    }

    if (g_odbc_lib == NULL) {
        LOG(0, "mssql: cannot load ODBC library\n");
        LOG(0, "mssql: please install unixODBC and FreeTDS\n");
        return -1;
    }

    g_mssql.AllocHandle = (SQLAllocHandle_t)dlsym(g_odbc_lib, "SQLAllocHandle");
    g_mssql.FreeHandle = (SQLFreeHandle_t)dlsym(g_odbc_lib, "SQLFreeHandle");
    g_mssql.SetEnvAttr = (SQLSetEnvAttr_t)dlsym(g_odbc_lib, "SQLSetEnvAttr");
    g_mssql.DriverConnect = (SQLDriverConnect_t)dlsym(g_odbc_lib, "SQLDriverConnect");
    g_mssql.ExecDirect = (SQLExecDirect_t)dlsym(g_odbc_lib, "SQLExecDirect");
    g_mssql.Fetch = (SQLFetch_t)dlsym(g_odbc_lib, "SQLFetch");
    g_mssql.Prepare = (SQLPrepare_t)dlsym(g_odbc_lib, "SQLPrepare");
    g_mssql.BindParameter = (SQLBindParameter_t)dlsym(g_odbc_lib, "SQLBindParameter");
    g_mssql.Execute = (SQLExecute_t)dlsym(g_odbc_lib, "SQLExecute");
    g_mssql.FreeStmt = (SQLFreeStmt_t)dlsym(g_odbc_lib, "SQLFreeStmt");
    g_mssql.Disconnect = (SQLDisconnect_t)dlsym(g_odbc_lib, "SQLDisconnect");
    g_mssql.GetDiagRec = (SQLGetDiagRec_t)dlsym(g_odbc_lib, "SQLGetDiagRec");
    g_mssql.NumResultCols = (SQLNumResultCols_t)dlsym(g_odbc_lib, "SQLNumResultCols");

    if (!g_mssql.AllocHandle || !g_mssql.DriverConnect) {
        LOG(0, "mssql: failed to load ODBC functions\n");
        dlclose(g_odbc_lib);
        g_odbc_lib = NULL;
        return -1;
    }

    g_mssql_ready = 1;
    return 0;
}

static void
unload_mssql_lib(void)
{
    if (g_odbc_lib) {
        dlclose(g_odbc_lib);
        g_odbc_lib = NULL;
    }
    g_mssql_ready = 0;
}
#endif

/****************************************************************************
 * Get ODBC error message
 ****************************************************************************/
static void
mssql_get_error(int handle_type, void *handle, char *buf, size_t len)
{
    char sqlstate[6];
    int native;
    char message[1024];
    short textlen;

    if (g_mssql.GetDiagRec(handle_type, handle, 1, sqlstate, &native,
                           message, sizeof(message), &textlen) >= 0) {
        sprintf_s(buf, len, "[%s] %s", sqlstate, message);
    } else {
        sprintf_s(buf, len, "unknown ODBC error");
    }
}

/****************************************************************************
 * Parse MSSQL connection URL: mssql://[user[:pass]@][host[:port]][/database]
 ****************************************************************************/
static int
parse_mssql_url(const char *url,
                char *host, size_t host_len, unsigned *port,
                char *user, size_t user_len, char *pass, size_t pass_len,
                char *db, size_t db_len)
{
    const char *p = url;
    const char *end;

    /* Skip "mssql://" prefix */
    if (strncmp(p, "mssql://", 8) == 0)
        p += 8;
    else if (strncmp(p, "mssql:", 6) == 0)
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
        if (port) *port = 1433;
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
 * Build ODBC connection string
 ****************************************************************************/
static void
build_connection_string(const char *host, unsigned port,
                        const char *user, const char *pass,
                        const char *db, char *conn_str, size_t len)
{
    if (user[0]) {
        sprintf_s(conn_str, len,
            "DRIVER={ODBC Driver 17 for SQL Server};"
            "SERVER=%s,%u;"
            "DATABASE=%s;"
            "UID=%s;"
            "PWD=%s;"
            "TrustServerCertificate=yes;"
            "Encrypt=no",
            host, port, db, user, pass);
    } else {
        sprintf_s(conn_str, len,
            "DRIVER={ODBC Driver 17 for SQL Server};"
            "SERVER=%s,%u;"
            "DATABASE=%s;"
            "Trusted_Connection=yes;"
            "TrustServerCertificate=yes;"
            "Encrypt=no",
            host, port, db);
    }
}

/****************************************************************************
 * Create the scan_results table
 ****************************************************************************/
static int
mssql_create_table(void *hDbc)
{
    const char *stmts[] = {
        "IF NOT EXISTS (SELECT * FROM sysobjects WHERE name='scan_results' AND xtype='U') "
        "CREATE TABLE scan_results ("
        "  id BIGINT IDENTITY(1,1) PRIMARY KEY,"
        "  ip NVARCHAR(45) NOT NULL,"
        "  port INT NOT NULL,"
        "  protocol NVARCHAR(10) NOT NULL,"
        "  status NVARCHAR(20) NOT NULL,"
        "  reason NVARCHAR(100),"
        "  ttl INT,"
        "  timestamp BIGINT NOT NULL,"
        "  service_name NVARCHAR(50),"
        "  banner NVARCHAR(MAX),"
        "  created_at DATETIME DEFAULT CURRENT_TIMESTAMP)",

        "IF NOT EXISTS (SELECT * FROM sys.indexes WHERE name='idx_mssql_ip') "
        "CREATE INDEX idx_mssql_ip ON scan_results(ip)",

        "IF NOT EXISTS (SELECT * FROM sys.indexes WHERE name='idx_mssql_port') "
        "CREATE INDEX idx_mssql_port ON scan_results(port)"
    };
    size_t i;

    for (i = 0; i < sizeof(stmts)/sizeof(stmts[0]); i++) {
        if (g_mssql.ExecDirect(hDbc, (char*)stmts[i], -1) != ODBC_SUCCESS) {
            LOG(1, "mssql: CREATE warning (may already exist)\n");
        }
    }

    return 0;
}

/****************************************************************************
 ****************************************************************************/
static void
mssql_out_open(struct Output *out, FILE *fp)
{
    void *hEnv = NULL;
    void *hDbc = NULL;
    char host[256] = {0};
    char user[128] = {0};
    char pass[128] = {0};
    char db[128] = {0};
    unsigned port = 1433;
    char conn_str[1024];
    char err_buf[256];
    int ret;

    UNUSEDPARM(fp);

    if (load_mssql_lib() != 0) {
        LOG(0, "mssql: library load failed\n");
        exit(1);
    }

    if (parse_mssql_url(out->sql.connection_string,
                        host, sizeof(host), &port,
                        user, sizeof(user), pass, sizeof(pass),
                        db, sizeof(db)) != 0) {
        LOG(0, "mssql: invalid connection URL\n");
        LOG(0, "mssql: usage: -oS mssql://[user[:pass]@][host[:port]][/database]\n");
        exit(1);
    }

    build_connection_string(host, port, user, pass, db, conn_str, sizeof(conn_str));

    LOG(0, "mssql: connecting to %s:%u, database: %s\n", host, port, db);

    /* Allocate environment handle */
    ret = g_mssql.AllocHandle(1, NULL, &hEnv);  /* SQL_HANDLE_ENV = 1 */
    if (ret != ODBC_SUCCESS) {
        LOG(0, "mssql: alloc env handle failed\n");
        exit(1);
    }

    /* Set ODBC version */
    g_mssql.SetEnvAttr(hEnv, 200, (void*)3, 0);  /* SQL_OV_ODBC3 = 3 */

    /* Allocate connection handle */
    ret = g_mssql.AllocHandle(2, hEnv, &hDbc);  /* SQL_HANDLE_DBC = 2 */
    if (ret != ODBC_SUCCESS) {
        LOG(0, "mssql: alloc conn handle failed\n");
        g_mssql.FreeHandle(1, hEnv);
        exit(1);
    }

    /* Connect */
    ret = g_mssql.DriverConnect(hDbc, NULL, conn_str, ODBC_SQL_NTS,
                                NULL, 0, NULL, 1);  /* SQL_DRIVER_NOPROMPT = 1 */
    if (ret != ODBC_SUCCESS && ret != ODBC_SUCCESS_WITH_INFO) {
        mssql_get_error(2, hDbc, err_buf, sizeof(err_buf));
        LOG(0, "mssql: connection failed: %s\n", err_buf);
        g_mssql.FreeHandle(2, hDbc);
        g_mssql.FreeHandle(1, hEnv);
        exit(1);
    }

    LOG(0, "mssql: connected successfully\n");

    if (mssql_create_table(hDbc) != 0) {
        g_mssql.Disconnect(hDbc);
        g_mssql.FreeHandle(2, hDbc);
        g_mssql.FreeHandle(1, hEnv);
        exit(1);
    }

    out->sql.db = hDbc;
    out->sql.is_connected = 1;
}

/****************************************************************************
 ****************************************************************************/
static void
mssql_out_close(struct Output *out, FILE *fp)
{
    UNUSEDPARM(fp);

    if (out->sql.db) {
        g_mssql.Disconnect(out->sql.db);
        g_mssql.FreeHandle(2, out->sql.db);
        out->sql.db = NULL;
    }

    out->sql.is_connected = 0;
    unload_mssql_lib();
}

/****************************************************************************
 * Insert a record using simple string query
 ****************************************************************************/
static void
mssql_insert(void *hDbc,
             const char *ip_str, unsigned port, const char *protocol,
             const char *status_str, const char *reason_str,
             unsigned ttl, long long timestamp,
             const char *service_name, const char *banner_str)
{
    void *hStmt = NULL;
    char sql[8192];
    int len;
    char err_buf[256];

    /* Allocate statement handle */
    if (g_mssql.AllocHandle(3, hDbc, &hStmt) != ODBC_SUCCESS) {  /* SQL_HANDLE_STMT = 3 */
        LOG(0, "mssql: alloc stmt failed\n");
        return;
    }

    if (banner_str && banner_str[0] != '\0') {
        /* Insert with banner - escape single quotes */
        len = sprintf_s(sql, sizeof(sql),
            "INSERT INTO scan_results (ip, port, protocol, status, reason, ttl, timestamp, service_name, banner, created_at) "
            "VALUES (N'%s', %u, N'%s', N'%s', N'%s', %u, %lld, N'%s', N'",
            ip_str, port, protocol, status_str, reason_str, ttl, timestamp, service_name);

        /* Escape single quotes in banner */
        {
            const char *p = banner_str;
            while (*p && len + 4 < (int)sizeof(sql) - 10) {
                if (*p == '\'') {
                    sql[len++] = '\'';
                    sql[len++] = '\'';
                } else {
                    sql[len++] = *p;
                }
                p++;
            }
        }

        sprintf_s(sql + len, sizeof(sql) - len, "')");
    } else {
        sprintf_s(sql, sizeof(sql),
            "INSERT INTO scan_results (ip, port, protocol, status, reason, ttl, timestamp, created_at) "
            "VALUES (N'%s', %u, N'%s', N'%s', N'%s', %u, %lld, GETDATE())",
            ip_str, port, protocol, status_str, reason_str, ttl, timestamp);
    }

    if (g_mssql.ExecDirect(hStmt, sql, -1) != ODBC_SUCCESS) {
        mssql_get_error(3, hStmt, err_buf, sizeof(err_buf));
        LOG(1, "mssql: insert failed: %s\n", err_buf);
    }

    g_mssql.FreeStmt(hStmt, 1);  /* SQL_DROP = 1 */
}

/****************************************************************************
 ****************************************************************************/
static void
mssql_out_status(struct Output *out, FILE *fp, time_t timestamp, int status,
               ipaddress ip, unsigned ip_proto, unsigned port, unsigned reason, unsigned ttl)
{
    void *hDbc = out->sql.db;
    char ip_str[64];
    char reason_str[128];
    ipaddress_formatted_t fmt = ipaddress_fmt(ip);

    UNUSEDPARM(fp);

    if (!hDbc)
        return;

    sprintf_s(ip_str, sizeof(ip_str), "%s", fmt.string);

    mssql_insert(hDbc, ip_str, port,
                name_from_ip_proto(ip_proto),
                status_string(status),
                reason_string(reason, reason_str, sizeof(reason_str)),
                ttl, (long long)timestamp,
                NULL, NULL);
}

/****************************************************************************
 ****************************************************************************/
static void
mssql_out_banner(struct Output *out, FILE *fp, time_t timestamp,
        ipaddress ip, unsigned ip_proto, unsigned port,
        enum ApplicationProtocol proto,
        unsigned ttl,
        const unsigned char *px, unsigned length)
{
    void *hDbc = out->sql.db;
    char ip_str[64];
    char banner_str[8192];
    char service_str[64];
    ipaddress_formatted_t fmt = ipaddress_fmt(ip);

    UNUSEDPARM(fp);

    if (!hDbc)
        return;

    sprintf_s(ip_str, sizeof(ip_str), "%s", fmt.string);
    sprintf_s(service_str, sizeof(service_str), "%s", ipbufscan_app_to_string(proto));
    normalize_string(px, length, banner_str, sizeof(banner_str));

    mssql_insert(hDbc, ip_str, port,
                name_from_ip_proto(ip_proto),
                "open", "syn-ack",
                ttl, (long long)timestamp,
                service_str, banner_str);
}

/****************************************************************************
 ****************************************************************************/
const struct OutputType mssql_output = {
    "mssql",
    0,
    mssql_out_open,
    mssql_out_close,
    mssql_out_status,
    mssql_out_banner
};
