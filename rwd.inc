/* SPDX-License-Identifier: GPL-2.0-or-later
 * Private, opt-in command. Never invoked by UPS shutdown or startup. */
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

static int nhs_cycle(const char *extra)
{
    static int attempted;
    char data[GAMATRONIC_BUF_LEN], ack[2];
    /* Require the exact AP2 signature observed on this unit, including
     * 80 (RWD) and 82 (SDA). Never change SDA, ATR or PSD. */
    if (!testvar("nhs_rwd_enable") || attempted || !extra ||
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
    upslogx(LOG_NOTICE, "NHS: requesting one 15-second output cycle");
    if (ser_send(upsfd, "^S005%s15", SEC_REBOOT) != 10 ||
        ser_get_buf_len(upsfd, ack, 2, 2, 0) != 2 ||
        ack[0] != '^' || ack[1] != SEC_ACK) {
        upslogx(LOG_ERR, "NHS: RWD not acknowledged; inspect output, do not retry");
        return STAT_INSTCMD_FAILED;
    }
    upslogx(LOG_NOTICE, "NHS: RWD acknowledged; physical output not verified");
    return STAT_INSTCMD_HANDLED;
}

