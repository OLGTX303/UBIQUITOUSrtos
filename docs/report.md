# SCSE 3143 | Ubiquitous Computing

# Real-Time Greenhouse Robot Positioning
## UWB-based QNX Neutrino 8.0 Software-in-the-Loop prototype

Technical report — group review draft

Group members: [insert names]

Member contributions: [complete from actual team work]

Application basis: Li et al. (2024), greenhouse robot localization using UWB and an improved unscented Kalman filter.

Prepared 4 December 2026 | VMware QNX 8.0 x86_64
---PAGE---
# Abstract and scope

This project adapts a published greenhouse robot-positioning application to a QNX Neutrino SIL prototype. The motivating system uses four fixed ultra-wideband anchors and a UWB tag carried by a greenhouse crop-protection robot. Plants and metal structures can cause non-line-of-sight (NLOS) ranging errors. The source paper identifies communication conditions and corrects location estimates with an improved unscented Kalman filter (IUKF).

The prototype replaces radios with deterministic synthetic ranges. A QNX timer produces a 10 Hz stream; one range is deliberately biased every fifth frame. A broker checks messages and estimates coordinates, an actuator process receives position updates, and a telemetry process sends records. The baseline uses all ranges; the resolution excludes the simulated NLOS anchor. This residual/outlier method is a teaching simplification, not the paper’s IUKF.

One VM run of 50 frames produced position RMSE of 0.263879 m before correction and 0.017903 m after correction. Separate concurrency exercises showed lost updates in an unsynchronized counter and missed 100 ms response deadlines when synchronous IPC was delayed. Mutex protection and reply-first IPC removed those observed faults in the corresponding runs.

These are demonstrations on a virtualized host, not field validation, certified safety results, or WCET guarantees. Group names, member reviews, contribution records, and individual reflections remain to be completed by the students.
---PAGE---
# 1. Introduction and SDG application

Ubiquitous agricultural systems combine sensing, connectivity, context interpretation, and automated response. A greenhouse crop-protection robot needs a current location estimate to follow a planned path, coordinate tasks, and avoid unsafe motion. Indoor satellite positioning is unreliable, so local positioning technologies such as UWB can support navigation in covered growing areas.

The selected application is based on Li, Gao, Zhao, and Mao (2024), who designed and tested a real-time greenhouse localization system for a plant-protection robot. Their architecture has greenhouse equipment, network transmission, and remote application layers. Four anchors are arranged around the localization area; a tag on the mobile carrier exchanges UWB messages with the anchors. The study addresses NLOS bias caused by vegetation and greenhouse structures and evaluates an IUKF correction method [1].

This application relates to SDG 2 (Zero Hunger) through the broader potential of protected-crop automation. This project does not claim that its prototype increases yield or reduces chemical use; those impacts would need field evidence. The learning objective is to make the application’s real-time and concurrent software structure explicit and testable without physical hardware.

Scope is limited to synthetic position generation, message validation, a simple correction stage, safety-state handling, telemetry, and concurrency demonstrations. Radio propagation, anchor calibration, robot dynamics, cloud deployment, production authentication, and certification are out of scope. The implementation is an educational adaptation, not a reproduction of the paper’s hardware or algorithm.
---PAGE---
# 2. Requirements and timing model

Functional requirements: (1) produce periodic synthetic ranges for four anchors; (2) inject nominal noise and a controlled positive NLOS bias; (3) reject malformed messages; (4) compute and return a two-dimensional position; (5) send tracking or safe-stop commands to the actuator; (6) detect stale sensor data; (7) emit telemetry; and (8) provide baseline/resolution concurrency modes.

Non-functional requirements include modular processes, bounded demonstration memory, observable deadlines, integrity checks, and separation of safety work from analytics. The token and checksum are demonstration checks only. A deployable design needs a keyed MAC, replay protection, key management, least-privilege process abilities, secure boot, and threat analysis.

Initial task parameters (T period, C WCET budget, D relative deadline, P priority):

| Task | T | C budget | D | P |
|---|---:|---:|---:|---:|
| Synthetic sensor sampling | 100 ms | 3 ms | 20 ms | 30 |
| Safety control/watchdog | 100 ms | 2 ms | 10 ms | 40 |
| IPC validation/position | 100 ms | 5 ms | 30 ms | 25 |
| Telemetry aggregation | 500 ms | 8 ms | 200 ms | 10 |

These are design budgets, not measured WCET. Priority values are illustrative and require verification against the QNX guest’s policy and privilege configuration. Replace budgets with measured timing evidence and explain measurement limits.
---PAGE---
# 3. Architecture and data flow

The system contains four QNX executables. The sensor process creates a CLOCK_MONOTONIC timer and waits for its periodic signal. Each wake-up generates four ranges and sends one typed request to the broker through the QNX name service.

The broker registers greenhouse_broker with name_attach and serves range and telemetry requests using MsgReceive, MsgReply, and MsgError. It validates a demonstration token and checksum, calculates ordinary least-squares trilateration, excludes a flagged synthetic NLOS anchor, records raw and corrected errors, and forwards the corrected position to the actuator.

The actuator process owns a control channel and watchdog thread. Position updates refresh the last-update time under a PTHREAD_PRIO_INHERIT mutex. A stale stream leaves the controller in its existing safe state. The current geofence check is a simple rectangular demo, not validated motion-control logic.

The telemetry client sends periodic queue-depth records and emits JSON lines. It is local logging, not a host GenAI service. A separate race executable compares unsynchronized and protected shared updates. An IPC executable compares delayed synchronous replies with reply-first deferred analytics.

Message ownership reduces shared-memory coupling. Synchronous IPC makes request/reply boundaries clear but blocks the sender until the server replies. The design therefore keeps slow work outside the sensor and control response paths.
---PAGE---
# 4. Concurrency literature review

Sun, Cheung, Guo, and Cheng studied interrupt-driven concurrency bugs in IoT and wireless sensor network programs. Their work models erroneous interleavings among interrupt procedure instances that access shared memory and communication channels, and presents DAEMON for detecting and locating faults [2]. This is relevant to periodic sensor updates: a range-buffer update can race with a broker reading the same sample.

Kim et al. introduced PASAN for concurrency faults involving peripheral accesses in embedded systems [3]. Their work emphasizes that protecting one register or address may not serialize a complete peripheral transaction; a sensor state machine can be corrupted if requests overlap. Our radios are simulated, but the lesson is to serialize a complete range-frame acquisition, not just individual values.

Wang et al. presented SDRacer for detecting, validating, and suggesting repairs for races in interrupt-driven embedded software [4]. The paper supports repeatable SIL stress cases that force an interleaving, then compare the observed failure with a synchronization repair.

Li et al. analyzed 132 real-world concurrency bugs from industrial interrupt-driven embedded software [5]. Their study shows that concurrency defects arise from interleavings and shared-state interactions, not only obvious simultaneous writes. Together, these studies motivate testing sensor-buffer races, message ordering, and deadline effects. They do not imply that a QNX design is automatically correct; ownership, ordering, and timing must be specified by the application.
---PAGE---
# 5. Concurrency problem A: range-buffer race

A sensor producer and consumer can race if the consumer reads a shared frame while the producer is updating it. The broker may combine ranges from two sampling cycles and compute an inconsistent position. In a greenhouse robot this can cause an unnecessary stop or a missed path constraint.

The baseline test starts four writer threads that increment a shared volatile counter without mutual exclusion. In one QNX VM run, the expected count was 1,000,000 and the observed count was 540,777, demonstrating lost updates. The resolution adds a pthread mutex around each increment; it observed 1,000,000.

The counter is a minimal concurrency witness, not a substitute for stressing a real ring buffer. The main design constructs each sensor message locally and sends it as one immutable message. If threads share a ring buffer inside a process, a mutex must protect the whole frame update/read transaction. Keep critical sections short and check sequence numbers so stale frames cannot overwrite newer samples silently.

QNX message passing reduces shared-state coupling because the receiver obtains a discrete message. Its trade-off is synchronous blocking: a correct payload may still arrive too late if the server delays its reply. The second experiment addresses this interacting timing hazard.
---PAGE---
# 6. Concurrency problem B: synchronous IPC blocking

QNX MsgSend blocks until the server replies. If a broker performs analytics, file I/O, or a remote request before MsgReply, the sensor or controller can miss its deadline even when its own computation is short.

The IPC experiment uses a local QNX channel and a 100 ms client deadline. In baseline mode, the server waits 150 ms before replying. All five MsgSend calls exceeded the deadline; measured waits were near 151 ms and there were five misses out of five. In the resolution mode, the server replies immediately and moves the 150 ms analytics delay to background workers. The five synchronous response times were below 1 ms; maximum was 0.409 ms and there were zero misses.

This is an architectural repair: keep the safety-critical reply path short and defer noncritical analytics. A production implementation should also bound queue length, define overload behavior, attach sequence numbers, and decide whether stale or dropped telemetry is acceptable. Pulses suit small event notifications; typed messages suit complete data records.

The two problems interact: a sensor-buffer race can corrupt a payload while a delayed broker can make a correct payload arrive too late. The design combines message ownership/checksums with bounded request handling, short critical sections, and a safety watchdog.
---PAGE---
# 7. QNX implementation and security

The four target programs are built with the QNX SDP 8.0 x86_64 host compiler. The sensor uses timer_create(CLOCK_MONOTONIC) with a 100 ms interval and waits via sigwait. The broker uses name_attach, MsgReceive, MsgReply, and MsgError. The actuator registers its own QNX name and receives control messages.

The broker’s educational integrity check combines a fixed token and an FNV-style checksum over ranges. This does not provide cryptographic authentication: the token is embedded in the binary, the checksum can be recomputed, and there is no replay protection. A production gateway should use a keyed MAC, sequence-window/nonce validation, protected keys, sender authorization, and a least-privilege security policy.

The controller thread successfully ran at SCHED_FIFO priority 63 in the guest. The actuator shared watchdog state is protected by a mutex configured for priority inheritance. QNX documents this as temporarily raising the owner’s priority when a higher-priority thread blocks on that mutex [10]. The optional priority-stress program did not show a useful baseline-versus-inheritance difference in recorded VM runs, so it is excluded from the measured evidence.

The target was built on Windows and copied into the QNX guest over SSH. The QNX guest runs as qnxuser; root SSH and a password change were not needed. No Raspberry Pi or physical UWB modules were used.
---PAGE---
---PAGE---
# 8. RTOS comparison method

The comparison uses QNX Neutrino, FreeRTOS, and VxWorks because they represent a protected message-passing RTOS, a compact microcontroller kernel, and a commercial embedded OS with user processes and partitioning options. It combines peer-reviewed studies with current vendor documentation. No cross-kernel benchmark was run for this project.

Aroca and Caurin compare several RTOSs including QNX Neutrino and VxWorks using latency, jitter, response-time, and qualitative observations [6]. Jape, Kulkarni, and Pawade provide a broad comparison that includes QNX, VxWorks, and FreeRTOS [7]. Mazzi, Gaga, and Errahimi benchmark FreeRTOS against RTX5 on Cortex-M4 using task-switching, preemption, semaphore, and messaging metrics [8]. These studies use different hardware and versions; their numerical results cannot be transferred to this VMware target.

The criteria are kernel architecture and isolation, scheduling, IPC, fault containment, timing evidence, and suitability for greenhouse robotics. Vendor documentation describes supported mechanisms, not guaranteed application response times. Actual determinism depends on the board, configuration, drivers, interrupts, memory, and application WCET.

For the greenhouse robot, bounded local control and safe behavior during stale localization matter more than rich user-space services. OS selection also depends on hardware, certification, engineering skills, cost, and process-isolation needs.
---PAGE---
# 9. Comparative evaluation matrix

| Criterion | QNX Neutrino 8 | FreeRTOS | VxWorks 7 |
|---|---|---|---|
| Kernel / isolation | Microkernel; protected user processes | Small embedded kernel; isolation depends on MCU/MPU port | Kernel with optional RTP protection/partitioning |
| Scheduling | Priority-driven preemption; POSIX policies | Priority-based tasks; tick and port configuration matter | Priority preemption; optional round-robin and partitioning |
| IPC | MsgSend/Receive/Reply, pulses, POSIX IPC | Queues, task notifications, semaphores | Message queues, events, shared memory |
| Memory / fault containment | Process boundaries aid service isolation | Small footprint; applications often share address space | RTPs and memory protection in supported configurations |
| Suitability here | Best fit for process IPC coursework and QNX assignment | Good fit for low-cost sensor-node firmware | Commercial option with vendor support and partitioning |

QNX fits this assignment because it exercises process separation, native message passing, pulses, pthread synchronization, and Momentics tracing. FreeRTOS is attractive for low-cost anchor/tag firmware; its mutexes include a simplified priority-inheritance mechanism [12]. Memory protection depends on the chosen MCU and MPU port. VxWorks supports priority preemption, optional round-robin, real-time processes, message queues, and time/space partitioning options in supported configurations [13].

No OS is deterministic by name alone. The application must be measured on its target and configuration. Shared-memory queues can be fast but require careful synchronization; synchronous messages provide clear semantics but can block senders. All three need defined overload and stale-data behavior.
---PAGE---
# 10. SIL execution and measurement

The QNX 8.0 x86_64 virtual target ran in VMware Workstation. The SDP host compiler generated target binaries, copied to the guest over SSH. The demo starts actuator, broker, telemetry, then sensor. The sensor produces 50 frames at nominal 100 ms intervals. Every fifth frame gets a positive 0.9 m bias on one anchor and a synthetic NLOS mask.

The broker calculates ordinary least-squares trilateration from all four ranges. For an NLOS-marked frame, it recomputes the estimate without that range. It compares both outputs to synthetic ground truth, writes a CSV row, and reports aggregate RMSE. Ground truth is test instrumentation, not a physical sensor input.

The broker measures a local interval around integrity validation and position calculations using CLOCK_MONOTONIC. It excludes queueing before MsgReceive, actuator MsgSend/Reply, timer delivery, scheduler delays, and host virtualization overhead. It must not be described as end-to-end latency or WCET.

The separate concurrency executables run baseline and resolution modes. The race test compares shared updates with and without a mutex. The IPC test records each synchronous MsgSend wait against a 100 ms deadline while delaying analytics before or after the reply. Logs and per-frame results are part of the project package.
---PAGE---
# 11. Results

The recorded 50-frame localization run produced raw position RMSE of 0.263879 m. After removing the synthetic NLOS-marked range, RMSE was 0.017903 m, a 93.2% reduction in this deterministic software run. The maximum local broker processing interval in the consolidated run was approximately 2.578 microseconds. These values describe this workload on this VM only.

The source greenhouse paper reported 0.416 m uncorrected RMSE and 0.134 m after its IUKF method, a 68% reduction under its own experimental conditions [1]. The figures are not directly comparable: the paper used physical anchors and a greenhouse robot; this SIL used idealized synthetic distances, deterministic noise, and an injected channel-state flag. The SIL correction is cleaner because it knows which anchor was marked NLOS.

The race baseline observed 540,777 updates from 1,000,000 expected operations. The mutex-protected run reached 1,000,000. This confirms the harness exposes and removes that counter race; it does not prove there are no races elsewhere.

The IPC baseline measured about 151 ms per MsgSend against a 100 ms deadline, with five misses in five requests. Reply-first/deferred-analytics mode measured at most 0.409 ms in five requests, with zero misses. Repeat multiple times and report median, maximum, configuration, and run count before final submission.
---PAGE---
# 12. Timing and schedulability discussion

The design budgets are candidate constraints, not WCET measurements. End-to-end response includes timer release, sensor execution, message queueing, broker work, actuator delivery, and control execution. A schedulability analysis must also include blocking, interrupts, and shared-resource interference.

VMware provides a repeatable development target but adds a host hypervisor and workload scheduler. Host load, virtual CPU count, and memory settings can change observed timing. Therefore the broker body interval is evidence of a short code path, not proof that the actuator deadline is always met.

For stronger evidence, run repeated tests with a fixed VM configuration; record release and completion timestamps; compute response-time distributions and deadline misses; repeat under CPU and IPC stress; and preserve Momentics .kev traces if the virtual image supports tracing. Document QNX build, VMware settings, clock resolution, compiler flags, and run count. Replace the initial budgets with measured profiles and a stated margin.

A real deployment needs hardware tests and target-specific analysis across sampling, radio communication, control output, fault handling, watchdog recovery, and telemetry load. Average execution time alone is not a safety argument.
---PAGE---
# 13. Discussion and limitations

The prototype illustrates three engineering trade-offs. Position accuracy depends on sensor quality and outlier handling; the paper motivates correction, but this project’s method relies on a synthetic known-NLOS mask. Synchronous IPC clarifies transactions but blocks until reply. A mutex restores shared-state correctness, while a long critical section can increase blocking.

The “security gateway” is only a demonstration token/checksum gate. It lacks cryptographic authentication, replay defense, secure key storage, authorization rules, and process-policy enforcement. The position filter is not IUKF. The geofence is not validated safety logic. Telemetry is local JSON rather than a network host bridge. These gaps are disclosed so the report does not overstate the implementation.

The tests show injected faults and repairs for specific cases. They do not prove every schedule, full correctness, or certification. The four-person group must confirm ownership, add the assigned concurrency-paper reviews, validate the RTOS sources, and ensure each member can explain the code and evidence.

Future improvements include a realistic UWB channel model, randomized NLOS and packet loss, proper filtering, authenticated messages with nonces, bounded telemetry queues, explicit scheduling analysis, and trace-based timing evidence. The assignment permits SIL, so hardware is not required.
---PAGE---
# 14. Conclusion

This report adapts a documented greenhouse UWB localization study into a QNX Neutrino SIL prototype. The application relates to SDG 2 and uses separate sensor, broker, actuator, and telemetry processes. The QNX virtual target runs without Raspberry Pi or UWB hardware.

The measured SIL run reduced synthetic position RMSE from 0.263879 m to 0.017903 m when the injected NLOS anchor was flagged and removed. The race experiment changed from 540,777 observed increments to the expected 1,000,000 after mutex protection. The synchronous IPC experiment changed from five deadline misses to none when analytics was deferred until after reply. These values are limited to the controlled VM workload and are not field or WCET evidence.

QNX is a practical fit for the assignment’s process isolation and native IPC outcomes. FreeRTOS may suit constrained sensor nodes, while VxWorks offers commercial scheduling and partitioning options. Final OS selection depends on hardware and assurance needs and should be supported with version-specific citations and measurements.

The project is ready for group review, but not submission until placeholders are replaced, sources are verified, experiments are repeated, the narrated demo is recorded, the reflection is completed, and individual forum participation is done.
---PAGE---
# References

[1] M. Li, H. Gao, M. Zhao, and H. Mao, “Development and Experimentation of a Real-Time Greenhouse Positioning System Based on IUKF-UWB,” Agriculture, vol. 14, no. 9, 1479, 2024. doi:10.3390/agriculture14091479.

[2] Y. Sun, S. C. Cheung, S. Guo, and M. Cheng, “Disclosing and Locating Concurrency Bugs of Interrupt-Driven IoT Programs,” IEEE Internet of Things Journal, vol. 6, no. 5, pp. 8945–8957, 2019. doi:10.1109/JIOT.2019.2925291.

[3] T. Kim et al., “PASAN: Detecting Peripheral Access Concurrency Bugs within Bare-Metal Embedded Applications,” USENIX Security Symposium, 2021.

[4] Y. Wang, F. Gao, L. Wang, T. Yu, J. Zhao, and X. Li, “Automatic Detection, Validation, and Repair of Race Conditions in Interrupt-Driven Embedded Software,” IEEE Transactions on Software Engineering, vol. 48, no. 1, pp. 346–363, 2022. doi:10.1109/TSE.2020.2989176.

[5] C. Li et al., “An Empirical Study on Concurrency Bugs in Interrupt-Driven Embedded Software,” ISSTA, 2023. doi:10.1145/3597926.3598140.

[6] R. V. Aroca and G. Caurin, “A Real Time Operating Systems (RTOS) Comparison,” Workshop on Operating Systems Platforms for Embedded Real-Time Applications, 2009.

[7] S. Jape, M. Kulkarni, and D. Pawade, “Comparison of Contemporary Real Time Operating Systems,” International Journal of Advanced Research in Computer and Communication Engineering, vol. 4, no. 11, 2015. doi:10.17148/IJARCCE.2015.41192.

[8] Y. Mazzi, A. Gaga, and F. Errahimi, “Benchmarking and Comparison of Two Open-source RTOSs for Embedded Systems Based on ARM Cortex-M4 MCU,” Indian Journal of Science and Technology, vol. 14, no. 16, pp. 1261–1273, 2021. doi:10.17485/IJST/v14i16.387.

[9] QNX Software Systems, “Message-passing API,” QNX SDP 8.0 System Architecture documentation, https://qnx.com/developers/docs/8.0/com.qnx.doc.neutrino.sys_arch/topic/ipc_Message_API.html

[10] QNX Software Systems, “pthread_mutexattr_setprotocol()” and “timer_create(),” QNX SDP 8.0 C Library Reference, https://qnx.com/developers/docs/8.0/com.qnx.doc.neutrino.lib_ref/topic/p/pthread_mutexattr_setprotocol.html and https://qnx.com/developers/docs/8.0/com.qnx.doc.neutrino.lib_ref/topic/t/timer_create.html
---PAGE---
# References (continued)

[11] H. Fayyad-Kazan, L. Perneel, and M. Timmerman, “Linux PREEMPT-RT vs. Commercial RTOSs: How Big is the Performance Gap?,” 2013, pp. 135–142.

[12] FreeRTOS, “Mutexes,” Kernel Documentation, https://www.freertos.org/Documentation/02-Kernel/02-Kernel-features/02-Queues-mutexes-and-semaphores/04-Mutexes

[13] Wind River, “VxWorks 7 Datasheet,” product documentation, https://www.windriver.com/themes/Windriver/pdf/vxworks-7-datasheet.pdf
---PAGE---
# Appendix A. Contribution, disclosure, and submission checklist

Contribution matrix — replace with the real team’s work:

- Member 1, sensor/context lead: [name, code/review/evidence]
- Member 2, actuator/safety lead: [name, code/review/evidence]
- Member 3, QNX IPC/security lead: [name, code/review/evidence]
- Member 4, analytics/host bridge/fault injection lead: [name, code/review/evidence]

AI-use declaration draft: “Generative AI was used to help organize the project plan, explain QNX APIs, draft and refine prototype code and report text, and troubleshoot build/runtime issues. The authors reviewed and modified the outputs, checked citations, and ran the reported QNX VM experiments. The group takes responsibility for the final submission.” Edit to reflect actual use and follow the lecturer’s policy.

Before submission, verify all 3–4 concurrency papers are assigned and reviewed; at least three RTOS articles are critically discussed; each RTOS claim is cited; T, C, D, P values are defined; timing results and traces are attached if available; the code archive has source/build instructions/logs; all members appear in the demo; the reflection is 500–1,000 words using Gibbs’ cycle; and each student posts one question and one response in the course forum.

Current raw evidence: results/uwb_results.csv, results/broker.log, and results/telemetry.log. Save final concurrency logs after the consolidated run. Do not claim unperformed tests or forum activity.

