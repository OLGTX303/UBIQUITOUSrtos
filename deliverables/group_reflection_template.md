# Group reflection template — Gibbs’ Reflective Cycle

**Draft for the team to personalize.** The assignment requires 500–1,000 words, including each member’s individual technical and collaborative reflection plus a group synthesis. Replace every bracketed prompt with a truthful account from that student. Do not submit the generic prompts as personal experiences.

## Description

Our group adapted a published greenhouse UWB robot-positioning application into a QNX Neutrino software-in-the-loop project. We divided the system into a periodic sensor simulator, an IPC/security broker, an actuator/watchdog, and telemetry. We used synthetic UWB anchor ranges and injected a known NLOS error so we could compare an uncorrected position with a corrected position without physical radios or a Raspberry Pi.

During setup, we had to resolve [describe the actual environment issue, e.g. workspace path, VMware startup, compiler selection, SSH access]. We then built the x86_64 QNX programs with the SDP host compiler, transferred them to the guest, and used QNX message passing to connect the processes.

## Feelings

At the start, [Member 1] felt [describe actual reaction] when [specific challenge]. [Member 2] felt [actual reaction] about coordinating the actuator and sensor timing. [Member 3] felt [actual reaction] while implementing IPC and message validation. [Member 4] felt [actual reaction] while collecting telemetry or stress-test results. As a group, we found [one truthful shared feeling] when the first full run [did/did not] complete.

## Evaluation

A positive part of the work was that the group [describe a real collaboration or technical success]. The race-condition baseline lost updates, and adding a mutex restored the expected counter in the recorded run. The synchronous IPC experiment also showed that work before MsgReply can make a caller miss a deadline, while replying first and deferring analytics reduced the measured wait in our run.

A difficulty was [describe a real problem]. We initially [what was tried], observed [evidence], and changed [what the team did]. Another limitation is that our known NLOS flag makes the correction easier than detecting channel conditions from real UWB diagnostics. Our synthetic RMSE is not a field result and our checksum/token are not production security.

## Analysis

The project helped us connect real-time correctness to both the result and its arrival time. A location value that is numerically accurate but stale may be unsafe for a robot. Synchronous QNX IPC gives a clear message/reply boundary, but a server that performs slow analytics before replying can block a higher-level task. A mutex protects shared data, while the message-based design reduces shared data ownership. In both cases, synchronization choices need to match deadlines and failure behavior.

Each member should add an individual technical lesson: [Member 1’s specific lesson], [Member 2’s lesson], [Member 3’s lesson], and [Member 4’s lesson]. Each member should also explain one collaboration lesson, such as interface agreements, testing ownership, Git workflow, or how integration feedback changed their module. Use concrete examples rather than claiming equal contribution if the work was not equal.

## Conclusion

We learned that a virtual target is useful for testing process structure, messages, fault injection, and reproducible timing experiments. It cannot reproduce UWB propagation or prove hard real-time behavior on a physical robot. Our strongest evidence is limited to the observed VM runs: [insert final RMSE, race, IPC, and timing measurements]. Before submission, the group must repeat the runs and verify that each member can explain the code and results.

## Action plan

For the next project, we will agree on message formats and timing budgets before parallel coding, establish an integration build early, and keep a shared list of test evidence. We will measure release-to-completion response rather than only a short code segment, keep noncritical analytics out of the control path, and record the VM configuration. Each member will confirm their contribution and complete the individual reflection and forum participation before the deadline.

**Member reflection prompts:** For each person, add 2–4 sentences naming (1) a real technical challenge, (2) what they tried, (3) what they learned, and (4) one change they would make next time. Check the finished group reflection is 500–1,000 words.
