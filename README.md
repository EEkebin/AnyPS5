# Compute pipeline prebuild on translation-cache hits

A synthetic fixture submits 24 distinct compute kernels, verifies their output words, attaches a hidden 128 × 128 SDL Vulkan window to replace the headless device, then submits the same kernels. Each measurement times submission through `AgcDriverWaitIdle`. The resident phase averages 24 subsequent batches per process. Each process verifies every output and reports pipeline creation, prebuild and dispatch-adoption counts. Four shader prebuild threads were selected. The disk shader cache was disabled. Driver-managed caches were left intact.

## Reproduce

1. Put `CacheHitBench.cpp` beside `core/libs/prx/libSceAgcDriver/tests/execution/GatedDispatchCapture.cpp` in a scratch checkout. Build the project as a Release test build with `CacheHitBench` in `ANYPS5_AGC_EXECUTION_TESTS`. Build target `agc_driver_cache_hit_bench_tests`. It reuses the upstream test's packet and descriptor builders.
2. For each revision below, put the same test executable in `compute-runs/<arm>/bench.exe` with the matching build's `libSceAgcDriver.prx`, `libkernel.prx` and `libc.prx`. Put the toolchain runtime on PATH. The measurements here used MinGW GCC 15.2 on Windows with an RTX 4090 and driver 621.40.
3. From a shell with profiling and performance tracing disabled, run `python measure_compute.py` and then `python summarize_compute.py`. The first command replaces `compute-measurements.csv`. It alternates the order of each matched pair and shuffles the four comparisons in each block with a fixed seed. Each phase's median and paired percent change are computed separately. The interval is a percentile bootstrap of the median of the 12 paired percent changes.
4. For the exact PR-base confirmation, populate `compute-runs/trace-main` and `compute-runs/trace-candidate` and run `python confirm_main.py`. This replaces `current-main.csv`. The 12 pairs alternate execution order and use the compute queue.
5. For the two performance traces, run the same executable with argument `compute`, `APS5_PREBUILD_THREADS=4`, `ANYPS5_NO_SHADER_CACHE=1`, `ANYPS5_REQUIRE_VULKAN=1`, and `APS5_TRACE_FRAMES=0:1`. Run once, restart, and keep the second capture in its own working directory. The harness brackets the first post-attach batch with presents only when tracing. Traces include presentation work and use separate runs from the uninstrumented timings. The traces here used clean production modules and the separately built fixture executable.

## Revisions

| Arm | Source |
|---|---|
| main | `d77ab2d7a25bee3a5058c5ca7d477c5a3a3ed69e` |
| pr27872 | Same main plus #27812 at `49ef7c2d06aeccd81ad4c65a0b166f6db7c87bc4` and #27872 at `d7a60caecc11dd4a23b481c517bd3e7d690af171` |
| main-hit / pr27872-hit | Corresponding arm with the one-line production diff from `43fc5fd7d3fd` |
| trace-main | PR base `1f56d725203402bb8853acdd287b1a63638de16d` |
| trace-candidate | PR head `43fc5fd7d3fdc64f6f08fcb5daaf993b56293528` |

The main update between the matrix and confirmation touched three relinker code-generation files. The `main/` and `candidate/` directories contain the exact-base confirmation traces, their JSONL summary lines and the output of the upstream `tools/trace_digest.py`.

