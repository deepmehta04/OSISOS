/*
 * ntp.c - minimal SNTP client (RFC 4330) using UDP port 123.
 *
 * One request at a time: a socket is created, bound to an ephemeral port,
 * a 48-byte client packet is sent, and replies are read until one from the
 * requested server with a valid mode (server, 4) and a sane transmit time.
 *
 * The RTC is not modified. The difference between NTP time and the local
 * RTC-derived epoch is stored as `offset_secs`; ntp_epoch() applies it.
 */
#include "ntp.h"
#include "net.h"
#include "dns.h"
#include "udp.h"
#include "rtc.h"

#define NTP_PORT        123
#define NTP_PACKET_SIZE 48
#define NTP_1970_TO_1900 2208988800UL

static uint32_t server_ip;
static int32_t  offset_secs;
static uint32_t last_sync_tick;
static uint32_t sync_count;

/* ------------------------------------------------------------------ */
/* Local clock (RTC -> Unix seconds)                                   */
/* ------------------------------------------------------------------ */

static int days_before_year(uint32_t y) {
    /* Days from 1970-01-01 to the start of year y. */
    int n = (int)y - 1970;
    return n * 365 + (n - 1) / 4 - (n - 1) / 100 + (n - 1) / 400;
}

static int days_before_month(uint32_t y, uint32_t m) {
    static const int mdays[12] = { 31,28,31,30,31,30,31,31,30,31,30,31 };
    int d = 0;
    for (uint32_t i = 1; i < m && i <= 12; i++) d += mdays[i - 1];
    if (m > 2 && ((y % 4 == 0 && y % 100 != 0) || y % 400 == 0)) d++;
    return d;
}

static uint32_t rtc_epoch(void) {
    rtc_time_t t;
    read_rtc(&t);
    uint32_t days = (uint32_t)(days_before_year(t.year) +
                               days_before_month(t.year, t.month) + t.day - 1);
    return days * 86400UL + t.hour * 3600UL + t.minute * 60UL + t.second;
}

uint32_t ntp_epoch(void) { return rtc_epoch() + (uint32_t)offset_secs; }
bool ntp_synced(void) { return sync_count != 0; }

void ntp_status(ntp_status_t* out) {
    out->server_ip = server_ip;
    out->offset_ms = offset_secs * 1000;
    out->last_sync_tick = last_sync_tick;
    out->sync_count = sync_count;
}

void ntp_init(void) { /* all state is static and zero-initialised */ }

/* ------------------------------------------------------------------ */
/* NTP wire format helpers (all fields are network byte order)         */
/* ------------------------------------------------------------------ */

static uint32_t read_be32(const uint8_t* p) {
    return ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16) |
           ((uint32_t)p[2] << 8)  |  (uint32_t)p[3];
}

static void write_be32(uint8_t* p, uint32_t v) {
    p[0] = (uint8_t)(v >> 24); p[1] = (uint8_t)(v >> 16);
    p[2] = (uint8_t)(v >> 8);  p[3] = (uint8_t)v;
}

ntp_result_t ntp_sync(const char* host, uint32_t timeout_ticks) {
    uint32_t ip = 0;
    if (host && !net_parse_ip(host, &ip)) {
        int r = dns_resolve(host, &ip, 6 * NET_HZ);
        if (r != DNS_OK) return NTP_ERR;
    }
    if (!host) {
        int r = dns_resolve(NTP_DEFAULT_SERVER, &ip, 8 * NET_HZ);
        if (r != DNS_OK) return NTP_ERR;
    }

    int s = udp_socket();
    if (s < 0) return NTP_ERR;
    if (udp_bind(s, 12345) < 0) { udp_close(s); return NTP_ERR; }

    uint8_t pkt[NTP_PACKET_SIZE];
    for (int i = 0; i < NTP_PACKET_SIZE; i++) pkt[i] = 0;
    pkt[0] = 0x23;   /* LI=0, VN=4, mode=3 (client) */

    /* Originate timestamp = our local RTC-derived NTP time. */
    write_be32(pkt + 24, rtc_epoch() + NTP_1970_TO_1900);

    if (udp_sendto(s, ip, NTP_PORT, pkt, NTP_PACKET_SIZE) != NTP_PACKET_SIZE) {
        udp_close(s);
        return NTP_ERR;
    }

    uint8_t reply[NTP_PACKET_SIZE];
    uint32_t src = 0;
    uint16_t sport = 0;
    ntp_result_t result = NTP_TIMEOUT;
    uint32_t deadline = net_now() + timeout_ticks;

    while ((int32_t)(deadline - net_now()) > 0) {
        int n = udp_recvfrom(s, reply, sizeof(reply), &src, &sport,
                             (uint32_t)(deadline - net_now()));
        if (n < NTP_PACKET_SIZE) continue;
        if ((reply[0] & 0x07) != 4) continue;          /* must be a server reply */
        if ((reply[1] & 0x3F) != 4) continue;          /* NTP version 4 */
        if (src != ip) continue;                       /* ignore other servers */

        uint32_t recv  = read_be32(reply + 32);
        uint32_t trans = read_be32(reply + 40);
        if (recv == 0 || trans == 0) { result = NTP_BAD_PACKET; continue; }

        uint32_t remote = trans - NTP_1970_TO_1900;
        offset_secs = (int32_t)(remote - rtc_epoch());
        server_ip = ip;
        last_sync_tick = net_now();
        sync_count++;
        result = NTP_OK;
        break;
    }

    udp_close(s);
    return result;
}
