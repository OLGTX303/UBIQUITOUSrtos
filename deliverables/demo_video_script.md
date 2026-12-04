# Demo video script (target: 6–8 minutes)

**Recording setup:** keep all four members’ faces visible for the full recording, as required by the brief. Share the VMware QNX terminal when showing the live run. Replace speaker labels with names and only describe experiments that the group actually ran.

## 0:00–1:30 — Speaker 1: application and motivation

“Hello, we are presenting our QNX software-in-the-loop prototype for greenhouse robot positioning. Our application is based on the 2024 study by Li and colleagues on UWB positioning for a greenhouse crop-protection robot. Four fixed anchors measure distance to a tag carried by the mobile robot. This relates to SDG 2 because it supports the broader area of smart agriculture, although our prototype does not measure crop yield or agricultural impact.

“Greenhouse plants and structures can block or reflect radio signals. That creates non-line-of-sight ranging error and can shift a robot’s estimated position. The paper uses an improved unscented Kalman filter to reduce those errors. Our course prototype keeps the same application problem but simulates ranges in software so we can test QNX without a Raspberry Pi or UWB hardware. Our correction is a simpler flagged-range rejection step, not the paper’s IUKF.”

**Show:** slide 2 and its four-anchor greenhouse schematic.

## 1:30–3:00 — Speaker 2: architecture and race condition

“Our QNX design separates the work into four processes. The sensor node generates a range frame every 100 milliseconds using a CLOCK_MONOTONIC timer. The IPC and security broker validates the message, computes a position, and forwards it. The actuator process updates its safe state and watchdog. A lower-priority telemetry client sends JSON-style status records.

“We also tested a shared-data race. Four threads update a shared counter. In the unsynchronized baseline, one run recorded 540,777 instead of one million because writes were lost. With a mutex, the observed count was one million. This small test demonstrates why the complete sensor frame needs synchronization if producer and consumer share memory. In our main design, sending each complete frame as a QNX message reduces shared-state coupling.”

**Show:** slide 3, then slide 4; if possible show the QNX logs or `concurrency.log`.

## 3:00–4:35 — Speaker 3: IPC blocking and RTOS comparison

“Our second concurrency case is synchronous IPC blocking. QNX MsgSend waits until the server replies. In the baseline, the server delays its reply by about 150 milliseconds, longer than our 100 millisecond demonstration deadline. The five baseline requests missed the deadline. In the resolution, the server replies first and completes slow analytics in background workers. In the latest run, the maximum request wait was 0.409 milliseconds, with zero misses.

“This demonstrates a design rule for this system: keep safety-critical request/reply work short, and defer noncritical analytics. Our comparison covers QNX Neutrino, FreeRTOS, and VxWorks. QNX is a strong fit for this assignment because of its process model and native message passing. FreeRTOS is a compact option for sensor-node firmware, while VxWorks offers commercial process isolation and partitioning options. We did not benchmark the other kernels.”

**Show:** slide 5 and slide 6. Point out the 100 ms deadline line/value and qualitative comparison caveat.

## 4:35–6:20 — Speaker 4: results, limits, and conclusion

“Our integrated SIL run processed 50 synthetic frames and injected an NLOS range every fifth frame. Using all four ranges, the position RMSE was 0.263879 metres. After omitting the simulated NLOS range, the RMSE was 0.017903 metres. This is a controlled software result. It is not directly comparable to the paper’s greenhouse experiment, because our distances and channel flag are synthetic and our method is not IUKF.

“The broker recorded a maximum local position-processing interval of 2.578 microseconds in the latest run, but that number excludes message queueing, actuator IPC, timer delivery, and VMware host scheduling, so we do not claim it is WCET or end-to-end latency. Our token and checksum are only an educational integrity check, not cryptographic authentication. The next steps are repeated timing runs, a profiler trace if supported by the virtual image, replacing the placeholder group contributions, and completing each member’s reflection and forum work.

“Thank you. We are happy to answer questions about the simulated NLOS case, the QNX processes, and the concurrency results.”

**Show:** slide 7 and slide 8. Then show the QNX terminal’s final `SUMMARY` and `concurrency.log` briefly.
