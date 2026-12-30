/* Modified by Iago Schlup, 2026-12-30: opt-in NHS RWD extension. */
/* gamatronic.c
 *
 * SEC UPS Driver ported to the new NUT API for Gamatronic UPS Usage.
 *
 * TODO: Replace lots of printf() by upslogx() or upsdebugx() below!
 *
 * Copyright (C)
 *   2001 John Marley <John.Marley@alcatel.com.au>
 *   2002 Jules Taplin <jules@netsitepro.co.uk>
 *   2002 Eric Lawson <elawson@inficad.com>
 *   2005 Arnaud Quette <arnaud.quette@gmail.com>
 *   2005 Nadav Moskovitch <blutz@walla.com / http://www.gamatronic.com>
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA 02111-1307 USA
 *
 */

#include "main.h"
#include "serial.h"
#include "gamatronic.h"
#include "nut_stdint.h"

#define DRIVER_NAME	"Gamatronic UPS driver"
#define DRIVER_VERSION	"0.09-nhs1"

/* driver description structure */
upsdrv_info_t upsdrv_info = {
	DRIVER_NAME,
	DRIVER_VERSION,
	"John Marley <John.Marley@alcatel.com.au>\n" \
	"Jules Taplin <jules@netsitepro.co.uk>\n" \
	"Eric Lawson <elawson@inficad.com>\n" \
	"Arnaud Quette <arnaud.quette@gmail.com>\n" \
	"Nadav Moskovitch <blutz@walla.com / http://www.gamatronic.com>",
	DRV_STABLE,
	{ NULL }
};

#define ENDCHAR	'\r'
#define IGNCHARS	""
#define SER_WAIT_SEC	1	/* allow 3.0 sec for ser_get calls */
#define SER_WAIT_USEC	0

/* Reasons for this number are lost in history; protocol docs at
 * https://networkupstools.org/protocols/sec-protocol.html and
 * https://networkupstools.org/protocols/us9003.html specify 128
 * bytes as the max data length in a message; +5 chars for meta
 * data and +1 for `\0` termination yields maybe 134 as the limit.
 */
/* FIXME: Some methods get a buffer and assume its length.
 * This should normally be a parameter! */
#define GAMATRONIC_BUF_LEN	140

/* Forward decls */
static int instcmd(const char *cmdname, const char *extra);

static int sec_upsrecv (char *buf)
{
	char lenbuf[4];
	int ret;

	ser_get_line(upsfd, buf, GAMATRONIC_BUF_LEN, ENDCHAR, IGNCHARS, SER_WAIT_SEC, SER_WAIT_USEC);
	if (buf[0] == SEC_MSG_STARTCHAR) {
		switch (buf[1]) {
			case SEC_NAK:
				return(-1);
			case SEC_ACK:
				return(0);
			case SEC_DATAMSG:
				strncpy(lenbuf, buf+2, 3);
				lenbuf[3] = '\0';
				ret = atoi(lenbuf);
				if (ret > GAMATRONIC_BUF_LEN) {
					upsdebugx(1, "%s: got a longer response message "
						"than expected for protocol: %d (%s) > %d",
						__func__, ret, lenbuf, GAMATRONIC_BUF_LEN);
					ret = GAMATRONIC_BUF_LEN;
				}
				if (ret > 0) {
					/* Note: ser_get_line() returns a
					 * safely zero-terminated string */
					memmove(buf, buf+5, (GAMATRONIC_BUF_LEN - 5));
					return(ret);
				}

				/* else (ret <= 0) : */
				upsdebugx(1, "%s: invalid response message length: %s",
					__func__, lenbuf);
				return (-2);

			default:
				return(-2);
		}
	}
	else
		return (-2);
}

static ssize_t sec_cmd(const char mode, const char *command, char *msgbuf, ssize_t *buflen)
{
	char msg[GAMATRONIC_BUF_LEN];
	ssize_t ret;

	memset(msg, 0, sizeof(msg));

	/* create the message string */
	if (*buflen > 0) {
		snprintf(msg, sizeof(msg), "%c%c%03zd%s%s", SEC_MSG_STARTCHAR,
			mode, (*buflen)+3, command, msgbuf);
	}
	else {
		snprintf(msg, sizeof(msg), "%c%c003%s", SEC_MSG_STARTCHAR,
			mode, command);
	}
	upsdebugx(1, "PC-->UPS: \"%s\"",msg);
	ret = ser_send(upsfd, "%s", msg);

	upsdebugx(1, " send returned: %" PRIiSIZE, ret);

	if (ret == -1) return -1;

	ret = sec_upsrecv(msg);

	if (ret < 0) return -1;

	strncpy(msgbuf, msg, (size_t)ret);
	upsdebugx(1, "UPS<--PC: \"%s\"",msg);

/*
	*(msgbuf+ret) = '\0';
*/

	*buflen = ret;
	return ret;
}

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


static void addquery(const char *cmd, int field, int varnum, int pollflag)
{
	int q;

	for (q=0; q<SEC_QUERYLIST_LEN; q++) {
		if (sec_querylist[q].command == NULL) {
			/* command has not been recorded yet */
			sec_querylist[q].command = cmd;
			sec_querylist[q].pollflag = pollflag;
			upsdebugx(1, " Query %d is %s",q,cmd);
		}
		if (sec_querylist[q].command == cmd) {
			sec_querylist[q].varnum[field-1] = varnum;
			upsdebugx(1, " Querying varnum %d",varnum);
			break;
		}
	}
}

static void sec_setinfo(int varnum, char *value)
{
	if (*sec_varlist[varnum].setcmd)
	{ /*Not empty*/
		if (sec_varlist[varnum].flags == FLAG_STRING) {
			dstate_setinfo(sec_varlist[varnum].setcmd,"%s", value);
	 	}
		else if (sec_varlist[varnum].unit == 1) {
			dstate_setinfo(sec_varlist[varnum].setcmd,"%s", value);
		}
		else if (sec_varlist[varnum].flags == FLAG_MULTI) {
			if (atoi(value) < 0) {
				dstate_setinfo(sec_varlist[varnum].setcmd,"0");
			}
			else {
				dstate_setinfo(sec_varlist[varnum].setcmd,"%d", atoi(value) * sec_varlist[varnum].unit);
			}
		}
		else {
			dstate_setinfo(sec_varlist[varnum].setcmd,"%.1f", atof(value) / sec_varlist[varnum].unit);
		}
	}
}

static void update_pseudovars( void )
{
	status_init();

	if(strcmp(sec_varlist[9].value,"1")== 0) {
		status_set("OFF");
	}
	if(strcmp(sec_varlist[76].value,"0")== 0) {
		status_set("OL");
	}
	if(strcmp(sec_varlist[76].value,"1")== 0) {
		status_set("OB");
	}
	if(strcmp(sec_varlist[76].value,"2")== 0) {
		status_set("BYPASS");
	}
	if(strcmp(sec_varlist[76].value,"3")== 0) {
		status_set("TRIM");
	}
	if(strcmp(sec_varlist[76].value,"4")== 0) {
		status_set("BOOST");
	}
	if(strcmp(sec_varlist[10].value,"1")== 0) {
		status_set("OVER");
	}
	if(strcmp(sec_varlist[22].value,"1")== 0) {
		status_set("LB");
	}
	if(strcmp(sec_varlist[19].value,"2")== 0) {
		status_set("RB");
	}

	status_commit();
}

static void sec_poll ( int pollflag ) {
	ssize_t msglen;
	int f, q;
	char retbuf[GAMATRONIC_BUF_LEN], *n, *r;

	for (q=0; q<SEC_QUERYLIST_LEN; q++) {
		if (sec_querylist[q].command == NULL) break;
		if (sec_querylist[q].pollflag != pollflag) continue;

		msglen = 0;
		sec_cmd(SEC_POLLCMD, sec_querylist[q].command, retbuf, &msglen);
		r = retbuf;
		*(r+msglen) = '\0';
		for (f=0; f<SEC_MAXFIELDS; f++) {
			n = strchr(r, ',');
			if (n != NULL) *n = '\0';

			if (sqv(q,f) > 0) {
				if (strcmp(sec_varlist[sqv(q,f)].value, r) != 0) {
#ifdef HAVE_PRAGMAS_FOR_GCC_DIAGNOSTIC_IGNORED_FORMAT_TRUNCATION
#pragma GCC diagnostic push
#endif
#ifdef HAVE_PRAGMA_GCC_DIAGNOSTIC_IGNORED_FORMAT_TRUNCATION
#pragma GCC diagnostic ignored "-Wformat-truncation"
#endif
					/* NOTE: We intentionally limit the amount
					 * of characters picked from "r" buffer
					 * into respectively sized "*.value"
					 */
					int len = snprintf(sec_varlist[sqv(q,f)].value,
						sizeof(sec_varlist[sqv(q,f)].value), "%s", r);

					if (len < 0) {
						upsdebugx(1, "%s: got an error while extracting value", __func__);
					}

					if ((intmax_t)len > (intmax_t)sizeof(sec_varlist[sqv(q,f)].value)
					||  (intmax_t)strnlen(r, sizeof(retbuf)) > (intmax_t)sizeof(sec_varlist[sqv(q,f)].value)
					) {
						upsdebugx(1, "%s: value was truncated", __func__);
					}
#ifdef HAVE_PRAGMAS_FOR_GCC_DIAGNOSTIC_IGNORED_FORMAT_TRUNCATION
#pragma GCC diagnostic pop
#endif
					sec_setinfo(sqv(q,f), r);
				}

				/* If SEC VAR is alarm and it's on, add it to the alarm property */
				if (sec_varlist[sqv(q,f)].flags & FLAG_ALARM && strcmp(r,"1")== 0) {
					alarm_set(sec_varlist[sqv(q,f)].name);
				}
			}

			if (n == NULL) break;
			r = n+1;
		}
	}

}

void upsdrv_initinfo(void)
{
	ssize_t msglen;
	int v;
	char *a, *p, avail_list[300];

	/* find out which variables/commands this UPS supports */
	msglen = 0;
	sec_cmd(SEC_POLLCMD, SEC_AVAILP1, avail_list, &msglen);
	p = avail_list + msglen;
	if (p != avail_list) *p++ = ',';
	msglen = 0;
	sec_cmd(SEC_POLLCMD, SEC_AVAILP2, p, &msglen);
	*(p+msglen) = '\0';

	if (strlen(avail_list) == 0) {
		fatalx(EXIT_FAILURE, "No available variables found!");
	}
	a = avail_list;
	while ((p = strtok(a, ",")) != NULL) {
		a = NULL;
		v = atoi(p);
		/* don't bother adding a write-only variable */
		if (sec_varlist[v].flags == FLAG_WONLY) continue;
		addquery(sec_varlist[v].cmd, sec_varlist[v].field, v, sec_varlist[v].poll);
	}

	/* poll one time values */
	sec_poll(FLAG_POLLONCE);

	printf("UPS: %s %s\n", dstate_getinfo("ups.mfr"), dstate_getinfo("ups.model"));

	/* commands ----------------------------------------------- */

    if (testvar("nhs_rwd_enable") && nhs_identity()) {
        dstate_addcmd("nhs.rwd");
    }
	dstate_addcmd("shutdown.return");

	/* install handlers */
	upsh.instcmd = instcmd;
}

void upsdrv_updateinfo(void)
{
	alarm_init();
	/* poll status values values */
	sec_poll(FLAG_POLL);
	alarm_commit();
	update_pseudovars();
	dstate_dataok();
}

void upsdrv_shutdown(void)
{
	/* Only implement "shutdown.default"; do not invoke
	 * general handling of other `sdcommands` here */

	int	ret = do_loop_shutdown_commands("shutdown.return", NULL);
	if (handling_upsdrv_shutdown > 0)
		set_exit_flag(ret == STAT_INSTCMD_HANDLED ? EF_EXIT_SUCCESS : EF_EXIT_FAILURE);
}

static
int instcmd(const char *cmdname, const char *extra)
{
	/* May be used in logging below, but not as a command argument */
	NUT_UNUSED_VARIABLE(extra);
	upsdebug_INSTCMD_STARTING(cmdname, extra);

/*
	if (!strcasecmp(cmdname, "test.battery.stop")) {
		upslog_INSTCMD_POWERSTATE_MAYBE(cmdname, extra);
		ser_send_buf(upsfd, ...);
		return STAT_INSTCMD_HANDLED;
	}
*/


    if (!strcasecmp(cmdname, "nhs.rwd")) {
        return nhs_cycle(extra);
    }

	if (!strcasecmp(cmdname, "shutdown.return")) {
		ssize_t msglen;
		char msgbuf[SMALLBUF];

		msglen = snprintf(msgbuf, sizeof(msgbuf), "-1");
		upslog_INSTCMD_POWERSTATE_CHANGE(cmdname, extra);
		sec_cmd(SEC_SETCMD, SEC_SHUTDOWN, msgbuf, &msglen);

		msglen = snprintf(msgbuf, sizeof(msgbuf), "1");
		sec_cmd(SEC_SETCMD, SEC_AUTORESTART, msgbuf, &msglen);

		msglen = snprintf(msgbuf, sizeof(msgbuf), "2");
		sec_cmd(SEC_SETCMD, SEC_SHUTTYPE,msgbuf, &msglen);

		msglen = snprintf(msgbuf, sizeof(msgbuf), "5");
		sec_cmd(SEC_SETCMD, SEC_SHUTDOWN, msgbuf, &msglen);

		return STAT_INSTCMD_HANDLED;
	}

	upslog_INSTCMD_UNKNOWN(cmdname, extra);
	return STAT_INSTCMD_UNKNOWN;
}

void upsdrv_help(void)
{
}

/* optionally tweak prognames[] entries */
void upsdrv_tweak_prognames(void)
{
}

/* list flags and values that you want to receive via -x */
void upsdrv_makevartable(void)
{

    addvar(VAR_FLAG, "nhs_rwd_enable", "Opt in to NHS output cycle for bench testing");
	/* allow '-x xyzzy' */
	/* addvar(VAR_FLAG, "xyzzy", "Enable xyzzy mode"); */

	/* allow '-x foo=<some value>' */
	/* addvar(VAR_VALUE, "foo", "Override foo setting"); */
}

static void setup_serial(const char *port)
{
	char temp[GAMATRONIC_BUF_LEN];
	int i;
	ssize_t ret;

	/* Detect the ups baudrate  */
	for (i=0; i<5; i++) {
		ser_set_speed(upsfd, device_path, baud_rates[i].rate);
		ret = ser_send(upsfd, "^P003MAN");
		ret = sec_upsrecv(temp);
		if (ret >= -1) break;
	}

	if (i == 5) {
		printf("Can't talk to UPS on port %s!\n",port);
		printf("Check the cabling and portname and try again\n");
		printf("Please note that this driver only support UPS Models with SEC Protocol\n");
		ser_close(upsfd, device_path);
		exit (1);
	}
	else
		printf("Connected to UPS on %s baudrate: %" PRIuSIZE "\n",
			port, baud_rates[i].name);
}

void upsdrv_initups(void)
{
	upsfd = ser_open(device_path);
	setup_serial(device_path);
	/* upsfd = ser_open(device_path); */
	/* ser_set_speed(upsfd, device_path, B1200); */

	/* probe ups type later, in upsdrv_initinfo() */

	/* to get variables and flags from the command line, use this:
	 *
	 * first populate with upsdrv_buildvartable above, then...
	 *
	 *                   set flag foo : /bin/driver -x foo
	 * set variable 'cable' to '1234' : /bin/driver -x cable=1234
	 *
	 * to test flag foo in your code:
	 *
	 * 	if (testvar("foo"))
	 * 		do_something();
	 *
	 * to show the value of cable:
	 *
	 *      if ((cable == getval("cable")))
	 *		printf("cable is set to %s\n", cable);
	 *	else
	 *		printf("cable is not set!\n");
	 *
	 * don't use NULL pointers - test the return result first!
	 */

	/* the upsh handlers can't be done here, as they get initialized
	 * shortly after upsdrv_initups() returns to main, and goes back
	 * to upsdrv_initinfo().
	 */
}

void upsdrv_cleanup(void)
{
	/* free(dynamic_mem); */
	ser_close(upsfd, device_path);
}
