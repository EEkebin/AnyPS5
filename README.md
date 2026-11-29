# Two compute dispatches with different image selectors

`MaskImageTrace.cpp` runs a synthetic compute program twice against the same R32 float texture. The first descriptor selects constant one for alpha. The second selects red, whose stored value is 0.25. The fixture checks all 32 output lanes after each dispatch, then prints the difference in the Vulkan device's native compute-pipeline creation counter. The trace spans one present on the same Vulkan device used for the dispatches.

## Reproduction

1. Copy `MaskImageTrace.cpp` next to `core/libs/prx/libSceAgcDriver/tests/execution/RuntimeImages.cpp` in a scratch checkout. The trace fixture reuses the synthetic shader words and storage from that file.
2. Configure a Release build with tests enabled and `MaskImageTrace` in `ANYPS5_AGC_EXECUTION_TESTS`. Build `agc_driver_mask_image_trace_tests` and make the build's AGC and C runtime libraries available as for the ordinary mesh and compute tests.
3. Run that executable with `ANYPS5_REQUIRE_VULKAN=1`, `ANYPS5_NO_SHADER_CACHE=1` and `APS5_TRACE_FRAMES=0:1`. Use the same settings for both revisions. Run once, then restart in a fresh output directory to capture. Leave logging on the terminal and disable other profiling and tracing options.
4. Run `python tools/trace_digest.py <trace.json.gz> --summary <aps5-summary.jsonl>` in each capture directory. Both digests and unmodified trace files are included here.

| Revision | Native compute pipelines created | Correct lane outputs |
|---|---:|---:|
| main `e89b87ab223c314447f0fbf3bac9fcc04b43fd1b` | 2 | 64/64 |
| PR `fa639e0c9d` | 1 | 64/64 |

Collected with MinGW GCC 15.2 in Release mode on Windows build 26300, Intel i7-13700K, NVIDIA RTX 4090, driver 621.40. This fixture counts creations. Neither the two individual trace durations nor their ratio estimates an application speedup.

