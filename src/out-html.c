#include "output.h"
#include "ipbufscan-app.h"
#include "ipbufscan-status.h"
#include "string_s.h"


/****************************************************************************
 ****************************************************************************/
static void
html_out_open(struct Output *out, FILE *fp)
{
    UNUSEDPARM(out);
    fprintf(fp, "<!DOCTYPE html>\r\n");
    fprintf(fp, "<html>\r\n");
    fprintf(fp, "<head>\r\n");
    fprintf(fp, "  <meta charset=\"UTF-8\">\r\n");
    fprintf(fp, "  <title>Ipbufscan Scan Results</title>\r\n");
    fprintf(fp, "  <style>\r\n");
    fprintf(fp, "    body { font-family: Arial, sans-serif; margin: 20px; background: #f5f5f5; }\r\n");
    fprintf(fp, "    h1 { color: #333; }\r\n");
    fprintf(fp, "    table { border-collapse: collapse; width: 100%%; background: white; box-shadow: 0 1px 3px rgba(0,0,0,0.12); }\r\n");
    fprintf(fp, "    th, td { border: 1px solid #ddd; padding: 12px; text-align: left; }\r\n");
    fprintf(fp, "    th { background-color: #4CAF50; color: white; }\r\n");
    fprintf(fp, "    tr:nth-child(even) { background-color: #f9f9f9; }\r\n");
    fprintf(fp, "    tr:hover { background-color: #f1f1f1; }\r\n");
    fprintf(fp, "    .status-open { color: #4CAF50; font-weight: bold; }\r\n");
    fprintf(fp, "    .status-closed { color: #f44336; }\r\n");
    fprintf(fp, "    .banner { max-width: 300px; overflow: hidden; text-overflow: ellipsis; white-space: nowrap; }\r\n");
    fprintf(fp, "    .summary { margin-bottom: 20px; padding: 15px; background: white; border-radius: 5px; }\r\n");
    fprintf(fp, "  </style>\r\n");
    fprintf(fp, "</head>\r\n");
    fprintf(fp, "<body>\r\n");
    fprintf(fp, "  <h1>Ipbufscan Scan Results</h1>\r\n");
    fprintf(fp, "  <div class=\"summary\">\r\n");
    fprintf(fp, "    <p><strong>Scanner:</strong> ipbufscan</p>\r\n");
    fprintf(fp, "    <p><strong>Scan Start:</strong> %u</p>\r\n", (unsigned)time(0));
    fprintf(fp, "  </div>\r\n");
    fprintf(fp, "  <table>\r\n");
    fprintf(fp, "    <thead>\r\n");
    fprintf(fp, "      <tr>\r\n");
    fprintf(fp, "        <th>IP Address</th>\r\n");
    fprintf(fp, "        <th>Port</th>\r\n");
    fprintf(fp, "        <th>Protocol</th>\r\n");
    fprintf(fp, "        <th>Status</th>\r\n");
    fprintf(fp, "        <th>Service</th>\r\n");
    fprintf(fp, "        <th>Banner</th>\r\n");
    fprintf(fp, "      </tr>\r\n");
    fprintf(fp, "    </thead>\r\n");
    fprintf(fp, "    <tbody>\r\n");
}


/****************************************************************************
 ****************************************************************************/
static void
html_out_close(struct Output *out, FILE *fp)
{
    char buffer[256];
    time_t now = time(0);
    struct tm tm;

    if (out->is_gmt)
        gmtime_s(&tm, &now);
    else
        localtime_s(&tm, &now);
    strftime(buffer, sizeof(buffer), "%Y-%m-%d %H:%M:%S", &tm);

    fprintf(fp, "    </tbody>\r\n");
    fprintf(fp, "  </table>\r\n");
    fprintf(fp, "  <div class=\"summary\">\r\n");
    fprintf(fp, "    <p><strong>Scan Complete:</strong> %s</p>\r\n", buffer);
    fprintf(fp, "    <p><strong>TCP Open:</strong> %" PRIu64 "</p>\r\n", out->counts.tcp.open);
    fprintf(fp, "    <p><strong>TCP Closed:</strong> %" PRIu64 "</p>\r\n", out->counts.tcp.closed);
    fprintf(fp, "    <p><strong>UDP Open:</strong> %" PRIu64 "</p>\r\n", out->counts.udp.open);
    fprintf(fp, "    <p><strong>ARP Open:</strong> %" PRIu64 "</p>\r\n", out->counts.arp.open);
    fprintf(fp, "  </div>\r\n");
    fprintf(fp, "</body>\r\n");
    fprintf(fp, "</html>\r\n");
}


/****************************************************************************
 ****************************************************************************/
static void
html_out_status(struct Output *out, FILE *fp, time_t timestamp, int status,
               ipaddress ip, unsigned ip_proto, unsigned port, unsigned reason, unsigned ttl)
{
    ipaddress_formatted_t fmt = ipaddress_fmt(ip);

    UNUSEDPARM(out);
    UNUSEDPARM(timestamp);
    UNUSEDPARM(reason);
    UNUSEDPARM(ttl);

    fprintf(fp, "      <tr>\r\n");
    fprintf(fp, "        <td>%s</td>\r\n", fmt.string);
    fprintf(fp, "        <td>%u</td>\r\n", port);
    fprintf(fp, "        <td>%s</td>\r\n", name_from_ip_proto(ip_proto));
    fprintf(fp, "        <td class=\"status-%s\">%s</td>\r\n",
            status_string(status), status_string(status));
    fprintf(fp, "        <td>-</td>\r\n");
    fprintf(fp, "        <td>-</td>\r\n");
    fprintf(fp, "      </tr>\r\n");
}


/****************************************************************************
 ****************************************************************************/
static void
html_out_banner(struct Output *out, FILE *fp, time_t timestamp,
        ipaddress ip, unsigned ip_proto, unsigned port,
        enum ApplicationProtocol proto,
        unsigned ttl,
        const unsigned char *px, unsigned length)
{
    char banner_buffer[4096];
    ipaddress_formatted_t fmt = ipaddress_fmt(ip);

    UNUSEDPARM(out);
    UNUSEDPARM(timestamp);
    UNUSEDPARM(ttl);

    fprintf(fp, "      <tr>\r\n");
    fprintf(fp, "        <td>%s</td>\r\n", fmt.string);
    fprintf(fp, "        <td>%u</td>\r\n", port);
    fprintf(fp, "        <td>%s</td>\r\n", name_from_ip_proto(ip_proto));
    fprintf(fp, "        <td class=\"status-open\">open</td>\r\n");
    fprintf(fp, "        <td>%s</td>\r\n", ipbufscan_app_to_string(proto));
    fprintf(fp, "        <td class=\"banner\">%s</td>\r\n",
            normalize_string(px, length, banner_buffer, sizeof(banner_buffer)));
    fprintf(fp, "      </tr>\r\n");
}


/****************************************************************************
 ****************************************************************************/
const struct OutputType html_output = {
    "html",
    0,
    html_out_open,
    html_out_close,
    html_out_status,
    html_out_banner
};
