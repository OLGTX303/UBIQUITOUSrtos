<div align="center">

# Greenhouse UWB Robot Positioning

### QNX Neutrino · Software-in-the-Loop (SIL) · Real-Time Systems

**Synthetic UWB localization, resilient IPC, and actuator safety — demonstrated on QNX 8.0 in VMware.**

![QNX](https://img.shields.io/badge/OS-QNX%20Neutrino%208.0-0066A4?style=flat-square)
![Language](https://img.shields.io/badge/Language-C-A8B9CC?style=flat-square&logo=c)
![Environment](https://img.shields.io/badge/Environment-VMware-607078?style=flat-square)
![Hardware](https://img.shields.io/badge/Hardware-Simulation%20Only-3A8F77?style=flat-square)

[Architecture](#architecture) · [Test results](#measured-vm-run) · [Build & run](#build-and-execute) · [Team](#team-members--contributions)

</div>

---

## At a glance

This university project explores **real-time robot positioning and safety** using synthetic ultra-wideband (UWB) measurements and QNX message passing. It is a **software-in-the-loop demonstration**, not a field deployment with physical UWB radios.

| 50-frame simulated run | RMSE before correction | RMSE after correction | IPC deadline misses (after fix) |
|:--:|:--:|:--:|:--:|
| **50 frames** | **0.263879 m** | **0.017903 m** | **0 / 5** |

> These are recorded **VM demonstration results**, not physical accuracy or worst-case real-time guarantees.

## Team members & contributions

| Group member | Role | Main contributions |
|:--|:--|:--|
| **Khoo Yuan Man**<br>`A24CS0096` | **Edge Sensor & Context Awareness Lead** | Simulated UWB sensor data, periodic sensor sampling, NLOS fault simulation, race-condition testing, and mutex-based resolution. |
| **Zuo Boyu**<br>`A24CS4045` | **Hard Real-Time Actuator & Safety Lead** | Actuator control, watchdog implementation, safety-state handling, real-time scheduling, and priority inheritance. |
| **Lee Tung Ern**<br>`A24CS0103` | **QNX IPC & Security Gateway Lead** | Inter-process communication, broker implementation, message validation, IPC blocking testing, and resolution. |
| **Lee May Yan**<br>`A24CS0101` | **Analytics, GenAI Offloader & Fault-Injection Lead** | Telemetry, experimental data analysis, fault-injection testing, result comparison, and system integration coordination. |

> Contributions above describe the team's assigned responsibilities; each member should review the description for accuracy before submission.

---

## Project basis
This project adapts Li, Gao, Zhao, and Mao (2024), “Development and Experimentation of a Real-Time Greenhouse Positioning System Based on IUKF-UWB,” *Agriculture*, 14(9), 1479, https://doi.org/10.3390/agriculture14091479. The paper's greenhouse localization prototype uses four UWB anchors and a tag on a crop-protection mobile carrier, and studies non-line-of-sight (NLOS) distance errors caused by plants and structures. Its reported dynamic RMSE changes from 0.416 m uncorrected to 0.134 m with its IUKF-based method.

Our SIL uses synthetic ranges and a synthetic channel-state flag. It is an educational adaptation; our residual/outlier rejection is not the paper's IUKF, and our simulated result must not be presented as reproducing the paper's field result.

## Architecture

The project uses a periodic sensor node, an IPC broker, an actuator controller, and a telemetry client, plus standalone concurrency and scheduling demos.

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

Each member should verify their listed contributions and understand the implementation and report. Do not claim unperformed measurements or forum activity. Disclose AI assistance according to the assignment instructions.


## Project files

- [Technical report (DOCX)](docs/technical_report_draft.docx) — regenerate with `docs/generate_docx.js` (requires the Node `docx` package).
- [Full report (Markdown)](docs/report.md) — project design, implementation, and evaluation.
- [Presentation](deliverables/Greenhouse_UWB_QNX_SIL.pptx) — project slides.
- [Recorded results](results/) — demonstration logs and synthetic UWB measurements.
- [Source code](src/) — QNX processes and experiments.
