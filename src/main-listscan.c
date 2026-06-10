#include "ipbufscan.h"
#include "logger.h"
#include "rand-blackrock.h"


void
main_listscan(struct Ipbufscan *ipbufscan)
{
    uint64_t i;
    uint64_t range;
    uint64_t start;
    uint64_t end;
    struct BlackRock blackrock;
    unsigned increment = ipbufscan->shard.of;
    uint64_t seed = ipbufscan->seed;

    /* If called with no ports, then create a pseudo-port needed
     * for the internal algorithm. */
    if (!massip_has_target_ports(&ipbufscan->targets))
        rangelist_add_range(&ipbufscan->targets.ports, 80, 80);
    massip_optimize(&ipbufscan->targets);

    /* The "range" is the total number of IP/port combinations that
     * the scan can produce */
    range = massip_range(&ipbufscan->targets).lo;


infinite:
    blackrock_init(&blackrock, range, seed, ipbufscan->blackrock_rounds);

    start = ipbufscan->resume.index + (ipbufscan->shard.one-1);
    end = range;
    if (ipbufscan->resume.count && end > start + ipbufscan->resume.count)
        end = start + ipbufscan->resume.count;
    end += (uint64_t)(ipbufscan->retries * ipbufscan->max_rate);

    for (i=start; i<end; ) {
        uint64_t xXx;
        unsigned port;
        ipaddress addr;

        xXx = blackrock_shuffle(&blackrock,  i);

        massip_pick(&ipbufscan->targets, xXx, &addr, &port);
        

        if (ipbufscan->is_test_csv) {
            /* [KLUDGE] [TEST]
             * For testing randomness output, prints last two bytes of
             * IP address as CSV format for import into spreadsheet
             */
            printf("%u,%u\n",(addr.ipv4>>8)&0xFF, (addr.ipv4>>0)&0xFF);
        } else if (ipbufscan->targets.count_ports == 1) {
            ipaddress_formatted_t fmt = ipaddress_fmt(addr);
            /* This is the normal case */
            printf("%s\n", fmt.string);
        } else {
            ipaddress_formatted_t fmt = ipaddress_fmt(addr);
            if (addr.version == 6)
                printf("[%s]:%u\n", fmt.string, port);
            else
                printf("%s:%u\n", fmt.string, port);
        }

        i += increment; /* <------ increment by 1 normally, more with shards/nics */
    }

    if (ipbufscan->is_infinite) {
        seed++;
        goto infinite;
    }
}
