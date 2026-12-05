# Greenhouse UWB Robot Positioning — QNX SIL

## Project basis
This project adapts Li, Gao, Zhao, and Mao (2024), “Development and Experimentation of a Real-Time Greenhouse Positioning System Based on IUKF-UWB,” *Agriculture*, 14(9), 1479, https://doi.org/10.3390/agriculture14091479. The paper's greenhouse localization prototype uses four UWB anchors and a tag on a crop-protection mobile carrier, and studies non-line-of-sight (NLOS) distance errors caused by plants and structures. Its reported dynamic RMSE changes from 0.416 m uncorrected to 0.134 m with its IUKF-based method.

Our SIL uses synthetic ranges and a synthetic channel-state flag. It is an educational adaptation; our residual/outlier rejection is not the paper's IUKF, and our simulated result must not be presented as reproducing the paper's field result.

## Architecture

- `sensor_node`: QNX `timer_create(CLOCK_MONOTONIC)` drives 50 synthetic range updates at 100 ms; one range is deliberately biased every fifth sample and marked as simulated NLOS.
- `ipc_security_broker`: QNX `name_attach` / `name_open` service receives synchronous `MsgSend` messages, checks a demonstration token and checksum, calculates ordinary and corrected trilateration, records error/timing data to `uwb_results.csv`, and forwards positions to the controller.
- `actuator_ctrl`: separate QNX process receives positions, maintains a stale-data watchdog, and uses a mutex configured with `PTHREAD_PRIO_INHERIT` for shared state.
- `telemetry_genai_client`: sends periodic telemetry to the broker and emits JSON lines. The demo bridge is local logging, not a host GenAI service.
- `race_condition_demo`: baseline lost-update run versus mutex-protected run.
- `ipc_blocking_demo`: demonstrates that synchronous `MsgSend` waits for a reply; baseline server delays the reply, while the resolution replies first and defers analytics.
- `priority_stress_demo`: optional scheduling experiment. The current VM did not show a useful baseline-versus-inheritance difference, so it is not used as the measured proof in the report.

## Build and execute

Build from PowerShell:

```powershell
& 'D:\QNX\work\greenhouse_uwb_sil\build.ps1'
```

Copy all executables from `bin` and `run_demo.sh` into one directory on the QNX guest, then run:

```sh
chmod +x ./*
./run_demo.sh
```

No Raspberry Pi or UWB hardware is required.

## Measured VM run

On the current QNX 8.0 x86_64 VMware target, one 50-frame run produced synthetic position RMSE 0.263879 m before correction and 0.017903 m after dropping the known synthetic NLOS range (93.2% reduction). The broker's measured maximum local processing interval for checksum/position work was 2.578 microseconds in that run. The measurement excludes message queueing, actuator reply, timer delivery, host scheduling, and end-to-end response. It is a single virtualized demonstration, not a WCET guarantee.

The separate race demo observed 540,777/1,000,000 updates in one unsynchronized run and 1,000,000/1,000,000 with a mutex. The synchronous IPC demo measured about 151 ms per request against a 100 ms deadline in baseline mode (5/5 misses), versus a maximum 0.409 ms in reply-first/deferred-analytics mode (0/5 misses). These values are observations from this VM and may vary across runs.

## Real-time assumptions

| Task | Period T | WCET budget C | Deadline D | Priority P |
|---|---:|---:|---:|---:|
| Synthetic sensor sampling | 100 ms | 3 ms | 20 ms | 30 |
| Safety control / watchdog | 100 ms | 2 ms | 10 ms | 40 |
| IPC validation / position | 100 ms | 5 ms | 30 ms | 25 |
| Telemetry aggregation | 500 ms | 8 ms | 200 ms | 10 |

The C budgets are design targets, not measured WCET. The report explains the difference and the limitations of VMware timing.

## Academic integrity and group work

All group members must review, understand, adapt, and fairly divide the implementation and writing. Replace the contribution placeholders with actual names and work. Do not claim unperformed measurements or forum activity. Disclose AI assistance in line with the assignment instructions.


Word report draft: docs/technical_report_draft.docx. Regenerate with docs/generate_docx.js (requires the bundled Node docx package).
