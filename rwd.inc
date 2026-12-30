/* SPDX-License-Identifier: GPL-2.0-or-later
 * Private, opt-in command. Never invoked by UPS shutdown or startup. */
#include <poll.h>
#include <time.h>
#include <unistd.h>
#include <errno.h>

static const char nhs_frame[] = "^S005" SEC_REBOOT "15";

static int nhs_enabled(void)
{
    return testvar("nhs_rwd_enable") && !testvar("nhs_rwd_diagnostic");
}

static int nhs_match(const char *name, const char *expected)
{
    const char *v = dstate_getinfo(name);
    return v && !strcmp(v, expected);
}

static int nhs_identity(void)
{
    return nhs_match("ups.mfr", "NHS Sistemas de Energia")
        && nhs_match("ups.model", "PREMIUM 1500 VA")
        && nhs_match("ups.firmware", "PDVPR(PWM_KV30_0) V.27");
}

/* SEC length-framed reads. A partial or unexpected frame must never authorize
 * the write. Unlike sec_cmd(), compare the actual and declared lengths. */
static int nhs_read(const char *key, char *data)
{
    char h[GAMATRONIC_BUF_LEN] = {0};
    size_t n;
    if (ser_send(upsfd, "^P003%s", key) != 8 ||
        ser_get_line(upsfd, h, sizeof(h), ENDCHAR, IGNCHARS, 1, 0) < 0 ||
        h[0] != '^' || h[1] != 'D' ||
        h[2] < '0' || h[2] > '9' || h[3] < '0' || h[3] > '9' ||
        h[4] < '0' || h[4] > '9') return 0;
    n = (size_t)((h[2]-'0')*100 + (h[3]-'0')*10 + h[4]-'0');
    if (!n || n+5 != strlen(h)) return 0;
    memcpy(data, h+5, n+1);
    return 1;
}

static int nhs_full(const char *p)
{
    int i;
    for (i = 0; i < 5; ++i) {
        p = strchr(p, ',');
        if (!p) return 0;
        ++p;
    }
    return !strncmp(p, "100,", 4);
}

static void nhs_bytes(const char *label, const char *buf, size_t n)
{
    char hex[129], ascii[65];
    size_t i;
    if (n > 64) n = 64;
    hex[0] = 0;
    for (i = 0; i < n; i++) {
        unsigned int b = (unsigned char)buf[i];
        snprintf(hex + 2*i, 3, "%02X", b);
        ascii[i] = (b >= 32 && b <= 126) ? (char)b : '.';
    }
    ascii[n] = 0;
    upslogx(LOG_NOTICE, "NHS2 %s bytes=%d ascii=[%s] hex=%s", label, (int)n, ascii, hex);
}

static void nhs_preview(void)
{
    upslogx(LOG_NOTICE, "NHS2 mode=%s identity=%s",
        testvar("nhs_rwd_diagnostic") ? "diagnostic" : (nhs_enabled() ? "opt-in" : "disabled"),
        nhs_identity() ? "match" : "unknown");
    if (testvar("nhs_rwd_diagnostic"))
        nhs_bytes("PREVIEW_NO_WRITE", nhs_frame, sizeof(nhs_frame)-1);
}

static long long nhs_ms(void)
{
    struct timespec t;
    if (clock_gettime(CLOCK_MONOTONIC, &t)) return -1;
    return (long long)t.tv_sec * 1000 + t.tv_nsec / 1000000;
}

/* One write only. Count bytes handed to the OS. Do not replay partial writes. */
static int nhs_exchange(void)
{
    struct pollfd port = {upsfd, POLLIN, 0};
    char rx[64];
    ssize_t sent, got;
    size_t n = 0, payload;
    long long start, now, first = -1, last = -1, left;
    int rc, err = 0, ok = 0;
    const char *result = "TIMEOUT";
    if (poll(&port, 1, 0) != 0) {
        upslogx(LOG_ERR, "NHS2 result=PORT_NOT_IDLE no write");
        return STAT_INSTCMD_FAILED;
    }
    start = nhs_ms();
    if (start < 0) return STAT_INSTCMD_FAILED;
    sent = write(upsfd, nhs_frame, sizeof(nhs_frame)-1);
    if (sent < 0) err = errno;
    nhs_bytes("TX", nhs_frame, sent > 0 ? (size_t)sent : 0);
    if (sent != (ssize_t)(sizeof(nhs_frame)-1)) {
        result = sent < 0 ? "WRITE_ERROR" : "SHORT_WRITE";
        goto done;
    }
    for (;;) {
        now = nhs_ms();
        if (now < 0) { result = "CLOCK_ERROR"; goto done; }
        left = 2000 - (now - start);
        if (n && left > 150 - (now - last)) left = 150 - (now - last);
        if (left <= 0) break;
        rc = poll(&port, 1, (int)left);
        if (rc == 0) break;
        if (rc < 0 && errno == EINTR) continue;
        if (rc < 0 || !(port.revents & POLLIN)) {
            err = rc < 0 ? errno : EIO;
            result = "READ_ERROR";
            goto done;
        }
        got = read(upsfd, rx+n, sizeof(rx)-n);
        if (got < 0 && (errno == EAGAIN || errno == EINTR)) continue;
        if (got <= 0) {
            err = got < 0 ? errno : 0;
            result = got < 0 ? "READ_ERROR" : "EOF";
            goto done;
        }
        last = nhs_ms();
        if (!n) first = last - start;
        n += (size_t)got;
        if (n == sizeof(rx)) { result = "RX_LIMIT"; goto done; }
    }
    payload = n;
    while (payload && (rx[payload-1] == '\r' || rx[payload-1] == '\n')) --payload;
    if (payload == 2 && rx[0] == '^' && rx[1] == SEC_ACK) {
        result = "ACK"; ok = 1;
    } else if (payload == 2 && rx[0] == '^' && rx[1] == SEC_NAK) {
        result = "NAK";
    } else if (n) result = payload < 2 ? "PARTIAL" : "UNEXPECTED";
done:
    nhs_bytes("RX", rx, n);
    upslogx(ok ? LOG_NOTICE : LOG_ERR,
        "NHS2 result=%s first_ms=%lld elapsed_ms=%lld errno=%d physical=unverified retry=no",
        result, first, nhs_ms()-start, err);
    return ok ? STAT_INSTCMD_HANDLED : STAT_INSTCMD_FAILED;
}

static int nhs_cycle(const char *extra)
{
    static int attempted;
    char data[GAMATRONIC_BUF_LEN];
    /* Require the exact AP2 signature observed on this unit, including
     * 80 (RWD) and 82 (SDA). Never change SDA, ATR or PSD. */
    if (!nhs_enabled() || attempted || !extra ||
        strcmp(extra, "confirm-15") || !nhs_identity())
        return STAT_INSTCMD_INVALID;
    if (!nhs_match("ups.status", "OL") ||
        !nhs_read(SEC_AVAILP2, data) ||
        strcmp(data, "47,51,54,55,56,57,58,59,61,62,63,64,65,68,69,72,73,76,77,80,81,82,84,87,88,89") ||
        !nhs_read(SEC_SHUTTYPE, data) || strcmp(data, "1") ||
        !nhs_read(SEC_BATTSTAT, data) || !nhs_full(data) ||
        !nhs_read(SEC_ALARMSTAT, data) ||
        strcmp(data, "0,0,0,0,0,0,0,0,0,0,0,0,0,0,0") ||
        !nhs_read(SEC_OUTPUTSTAT, data) || strncmp(data, "0,", 2))
        return STAT_INSTCMD_FAILED;
    attempted = 1;
    return nhs_exchange();
}

