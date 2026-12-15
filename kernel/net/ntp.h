#ifndef NTP_H
#define NTP_H

#include <stdint.h>
#include <stdbool.h>

/*
 * SNTP client (RFC 4330) over the existing UDP stack.
 *
 *   ntp                    sync against the default pool (pool.ntp.org)
 *   ntp <server>           sync against a host name or dotted IP
 *   ntp status             show sync state and drift
 *
 * The CMOS RTC is never written. Instead the offset between the RTC-derived
 * clock and NTP time is kept in software; `date` uses it when synced.
 */

#define NTP_DEFAULT_SERVER "pool.ntp.org"

typedef enum { NTP_OK = 0, NTP_ERR, NTP_TIMEOUT, NTP_BAD_PACKET } ntp_result_t;

void          ntp_init(void);
ntp_result_t  ntp_sync(const char* server, uint32_t timeout_ticks);
bool          ntp_synced(void);
uint32_t      ntp_epoch(void);        /* Unix seconds; RTC-based until first sync */

/* Filled in after a successful sync. */
typedef struct {
    uint32_t server_ip;
    int32_t  offset_ms;
    uint32_t last_sync_tick;
    uint32_t sync_count;
} ntp_status_t;
void ntp_status(ntp_status_t* out);

#endif
