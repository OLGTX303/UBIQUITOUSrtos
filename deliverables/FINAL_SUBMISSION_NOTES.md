# Submission status and final handoff

## Ready to review
- QNX 8.0 x86_64 greenhouse UWB software-in-the-loop source, build script, Makefile, and run script.
- Captured VM run: position CSV and process/concurrency logs under `results/`.
- Technical report draft (PDF and Markdown) and 8-slide presentation (PPTX and PDF).
- Four-speaker video script, reflection scaffold, and forum Q&A templates.

## Results reported
- 50 synthetic frames; position RMSE 0.263879 m raw and 0.017903 m after dropping the flagged synthetic NLOS range.
- Race harness: 540,777/1,000,000 unsynchronized versus 1,000,000/1,000,000 mutex-protected.
- Synchronous IPC: 5/5 deadline misses at ~151 ms baseline; 0/5 at max 0.409 ms after reply-first restructuring.
- Broker local processing maximum 2.578 μs in the recorded run; this excludes queueing and end-to-end costs and is not a WCET claim.

## Group actions before submission
1. Replace group/member placeholders with the actual names, assigned engineering modules, and each member’s real contributions.
2. Each member must personalize and verify their own 500–1000-word Gibbs reflection; the scaffold is not a completed personal reflection.
3. Record the 6–8 minute demonstration with all four members visible and using the provided script; recording cannot be produced from this project folder.
4. Each member must complete their individual forum post and reply using the templates and actual course forum requirements.
5. Re-run the QNX demo on the final VM state and update results if numbers change. Capture a profiler trace only if the installed image supports it.
6. Check the course portal’s current submission rules and package filenames before uploading.

## Scope note
The measured location data are synthetic and the correction drops a known simulated NLOS range. This is a QNX SIL demonstration inspired by Li et al. (2024), not a replication of their IUKF field experiment or a physical greenhouse robot.
