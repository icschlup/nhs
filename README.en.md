# Home Assistant • NHS Premium 1500 VA

[Português](README.md) · **English** · [Full package](https://github.com/icschlup/nhs/releases/latest) · [Credits and licensing](NOTICE.md)

A **Home Assistant OS app for ARM64** that monitors the NHS Premium 1500 VA UPS through Network UPS Tools (NUT). This adaptation adds experimental support for the SEC `RWD` command to the `gamatronic` driver. RWD requests a timed interruption of the UPS output.

> **Monitoring verified on physical hardware. RWD disabled by default.** A hardware attempt with the previous version received no confirmed acknowledgement. Version 0.09-nhs2 was tested with simulated responses. Output may drop immediately and restoration after 15 seconds is not guaranteed.

## Diagnostics without an output cycle

Append `nhs_rwd_diagnostic` to the device's `config` list and restart only the app. Keep existing options. This mode blocks the private command even when `nhs_rwd_enable` is present. The `PREVIEW_NO_WRITE` line shows the intended bytes without writing RWD to the serial port. Monitoring queries continue. Keep `instcmds` and `actions` empty. [Interpreting logs](DIAGNOSTICS.md).

[Add this repository to Home Assistant](https://my.home-assistant.io/redirect/supervisor_addon_repository/?repository_url=https%3A%2F%2Fgithub.com%2Ficschlup%2Fnhs)

## What you can do

- Track input and output voltage, battery charge, frequency, load percentage and utility status through the Home Assistant NUT integration.
- Use `OL` (online) and `OB` (on battery) in automations. Outages shorter than the integration polling interval can go unreported.
- Serve other NUT clients if you publish the port on your trusted LAN. Configure a shutdown policy separately on each client.
- Compare the [original](upstream/gamatronic.c) and [modified](adapted/gamatronic.c) drivers, rebuild the binary and run tests without a physical UPS.

This package does not install shutdown schedules, power buttons, Telegram notifications or household automations. The standard app remains suitable for ordinary monitoring.

## Verified configuration

| Component | Reference |
|---|---|
| Platform | Home Assistant OS with Supervisor, Linux AArch64 |
| UPS | NHS Sistemas de Energia, `PREMIUM 1500 VA` |
| Firmware | `PDVPR(PWM_KV30_0) V.27` |
| Connection | USB virtual serial port, SEC protocol |
| Base | Home Assistant Community App NUT 0.18.2, NUT 2.8.5 |
| Driver | `gamatronic` 0.09 → 0.09-nhs2 |

The included binary targets ARM64 only. The product name alone does not identify the protocol. Other revisions, especially units speaking the NHS binary protocol, may require a different driver.

## Install in Home Assistant

1. Back up the current options. Record the USB path, users, port and any automations that monitor or restart the app. Schedule the change while utility power is stable. Expect a short monitoring gap.
2. Open **Settings → Apps → App store → ⋮ → Repositories** and add `https://github.com/icschlup/nhs`. Older releases may use **Add-ons**. This is a Supervisor app. HACS is not required.
3. Install **Home Assistant • NHS UPS (NUT + RWD)**. Keep startup manual during validation. Building the app requires access to the GHCR image pinned by digest in the [Dockerfile](addon/Dockerfile).
4. Under **Settings → System → Hardware**, find the serial port. Prefer a stable `/dev/serial/by-id/` path. Copy the [monitoring example](monitor.example.yaml) into the app options and replace the path and password. Preserve your previously verified battery thresholds.
5. Pause any watchdog or recovery automation that starts the previous NUT server. Stop that app and disable its automatic startup. Only one driver can own the serial interface at a time.
6. Start the new app and allow initial polling to finish. Under **Settings → Devices & services**, add **Network UPS Tools (NUT)** or reconfigure the existing entry. Enter the hostname displayed by Supervisor for your installation, port `3493` and your configured account. The hostname prefix depends on the installation method.
7. Look for `0.09-nhs2` in the logs. Watch two voltage updates and compare battery and utility status with the UPS display. Check remote clients. Then enable automatic startup and the watchdog and point any recovery automations at the new app.

**Local installation.** Extract the complete package, copy only the contents of [addon](addon) into a dedicated directory in the local apps share and refresh the store. Choose one installation method. The local installation was validated on a physical HA system.

### Network and permissions

The example leaves `instcmds` and `actions` empty and sets `shutdown_host` to false. External port mapping is disabled by default. For LAN clients, publish TCP 3493 only on a trusted network and restrict access to the intended hosts. For a shutdown-monitoring client, create a separate account with `upsmon: secondary`. Keep credentials out of GitHub. This app has USB access and runs the driver as root inside the container.

## Why this adaptation exists

The observed firmware advertised IDs **80** (RWD) and **82** (SDA) in AP2. ID **83** (PSD) was absent. The original `shutdown.return` routine uses PSD and did not produce a confirmed physical output cycle on this unit. The stock driver defines RWD in its header but does not expose it as a command. The [SEC specification](https://networkupstools.org/protocols/sec-protocol.html) describes RWD as an immediate action followed by a restart after the requested interval.

The [extension](rwd.inc) leaves normal NUT shutdown handling separate. Its private command requires an explicit driver option, NUT permission and confirmation. It checks the exact device identity, observed AP2 signature, `OL` status, SDA 1, 100% battery, no reported alarms and utility-powered output. It blocks a second write attempt in the same process even after a missing acknowledgement. Restarting the driver resets this guard.

**Bench safety.** Keep the feature disabled on a live installation. The command does not shut down operating systems before interrupting power. Use an expendable test load, independent measurement, on-site supervision and separate power for the controller and network. A protocol acknowledgement does not establish that power returned. Never retry automatically after a lost response.

## Testing and building

Run `sh test.sh` from the repository root on Linux x86-64 with Docker. The build downloads dependencies. Tests run offline using a pseudoterminal, a private Unix socket and the ARM64 binary under QEMU. Do not pass USB devices to the container. See [tests and reproduction](TESTS.md).

To rebuild on a disposable Debian 12 x86-64 system, see [BUILD.md](BUILD.md). The package contains [full original archives](upstream), modified source and the generator. Check the distributed files with `sha256sum -c SHA256SUMS` before rebuilding.

## Troubleshooting and rollback

| Symptom | Check |
|---|---|
| `WAIT` during startup | Allow time for a full polling cycle and an integration refresh. |
| Persistent `Driver not connected` | Check USB, stable device path, protocol and competing serial drivers. |
| Clients online, sensors unavailable | Reconfigure the integration hostname. The old hostname may no longer resolve. |
| No RWD in the command list | Expected in the monitoring profile. |

To roll back, pause automatic recovery, stop the modified app, disable its automatic startup and release the port. Restore the previous app with saved settings. Reconfigure the integration hostname and restore references in automations, watchdog and startup settings. Verify readings and clients before removing either package.

## Credits

Adapted by **Iago Schlup (@icschlup)**. Original driver by **John Marley, Jules Taplin, Eric Lawson, Arnaud Quette and Nadav Moskovitch**, maintained by the NUT community. Base app by **Dale Higgs and Home Assistant Community Apps contributors**. This independent project has no official affiliation with the manufacturer or upstream projects. See [attribution, source and licensing](NOTICE.md).
