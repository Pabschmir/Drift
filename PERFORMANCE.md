# Drift 0.10.3 performance report

## Installed desktop

Observed on the same PC in two 90-second sessions using tools/Measure-Stability.ps1. The older installation ran Full live capture. The new installation ran native glass as requested. The saved profile comparison after restart showed only the Quality entry changed. The older process had been running longer. Workload, background apps, media and cache warmth were uncontrolled. These numbers describe the two configurations and cannot isolate the release's effect.

| Main process, mean / peak | 0.10.2 Full, 90.4 s | 0.10.3 native, 90.5 s |
|---|---:|---:|
| CPU, % of system | 1.400 / 13.298 | 0.398 / 16.480 |
| Samples above 1% CPU | 22 of 74 | 3 of 73 |
| Private commit, MiB | 196.55 / 209.56 | 120.33 / 124.91 |
| Working set, MiB | 181.96 / 189.11 | 115.02 / 119.48 |
| Threads | 27.95 / 30 | 31.10 / 34 |
| Handles | 1,806.72 / 1,821 | 1,670.63 / 1,702 |
| GDI objects | 71 / 71 | 48.92 / 49 |
| USER objects | 71.45 / 75 | 58.18 / 61 |
| Busiest GPU engine, % | 1.18 / 11 | 0 / 0 |
| GPU commitment, MiB | 114.65 / 142.06 | 46.43 / 46.91 |
| WebView2 observed | 0 | 0 |

Average CPU cleared the 0.5% target. Peak CPU increased. All three elevated samples in the new run occurred between 6.5 and 9 seconds into sampling. The cause was not isolated. Thread count rose and private memory exceeded the 100 MB target. Zero reported GPU activity is subject to counter precision.

In a second 60.7-second warm sample with corrected process tracking, CPU averaged 0.021% and peaked at 0.218%. None of 50 samples exceeded 1%. Private memory averaged 120.95 MiB and peaked at 121.39 MiB. Working set averaged 115.51 MiB, handles averaged 1,645 and GPU commitment held at 46.91 MiB. The only descendant was the Drift helper. No WebView2 processes were observed. This short interval does not rule out recurring spikes.

Discarded the original descendant counts for both runs. A reused helper PID incorrectly associated older applications with Drift. The corrected profiler verifies creation time at every generation.

CPU is normalized to all logical processors. Peak means the highest sampled interval, so subsecond stalls may escape detection. Memory and object counts refer to the main process. GPU is the busiest reported engine for that PID. GPU commitment includes shared allocations. Descendants are sampled about every ten seconds. No working-set trimming was used.

## Matched hidden workloads

The reference is 0.10.2 with counters added. Both x64 builds ran sequentially after compilation stopped with the same hidden workload and Rust layout backend. Raw outputs are kept locally in Reports/0103 under repeat-base and repeat-final.

| Workload | 0.10.2 | 0.10.3 |
|---|---:|---:|
| Standard crosshair, 100 cycles | 228.00 ms | 3.64 ms |
| GPU crosshair, 100 cycles | 244.02 ms | 3.88 ms |
| Windows created per 100 cycles per backend | 100 | 1 |
| Artwork uploads per 100 cycles per backend | 100 | 1 |
| Position calls including duplicate sync | 200 | 100 |
| Settings, 51 opens and closes, private change | +0.06 MiB | +0.14 MiB |
| Settings, handle change | +6 | +2 |
| Editor, private MiB at 1,000 and 6,000 gestures | 225.06 → 225.06 | 225.27 → 225.27 |
| Editor, handles over same interval | 1,418 → 1,418 | 1,413 → 1,413 |
| Launcher, forced D2D submissions per second | ~1,576 | ~1,575 |
| Launcher, range of round p95 times | 0.688–0.763 ms | 0.805–0.990 ms |
| Whole test process CPU seconds | 3.30 | 2.88 |

Crosshair timings cover setup, duplicate synchronization and disabling with presentation suppressed. Reuse keeps one extra USER object while hidden. Teardown returned it. This test cannot establish an FPS recovery. Launcher throughput uses four rounds of 80 forced paints and flushes divided by aggregate wall time. Tail latency worsened in this pair. No launcher speedup is claimed. Both editor runs recorded zero measurable process CPU during their five-second hidden idle segment. This does not measure the running desktop's refresh frequency.

An additional final-only sweep opened and destroyed twelve floating views ten times. From round one to ten, private memory went from 210.15 to 207.13 MiB with 1,416 handles, 67 GDI objects and 31 USER objects throughout. Hidden tests skip normal subscriptions and the 12-second Settings release timer.

## WebView2 and materials

- Notes sampled browser tree private memory peaked at 144.17 MiB before and 152.58 MiB after. Both peaked at six processes, with five at the peak-memory sample. The increase warrants longer repeated-session profiling. The first reference attempt lacked its loader and was discarded. Offline Translate alone peaked at 103.69 MiB on the candidate. Browser snapshots at roughly 160 ms plus query time cover direct browser processes and their children.
- Offscreen material lab, 1,120 × 448, 180 frames per mode. GPU ms per frame changed from 0.105 to 0.105, 0.135 to 0.093 and 0.120 to 0.085 for levels 0 through 2. The neutral checker remained at zero channel difference. Edge displacement changed from six to seven pixels with one level of peak foreground RGB change. No video capture or display synchronization is included.

## Background work and evidence limits

The host retains recurring 1, 2, 3, 5, 60 and 1,800 second jobs, an aligned clock and adaptive 350 ms or 2 s recorder checks. Efficiency mode gates background work, defers volume scans and pauses live glass. Idle volume indexes become eligible for eviction after two minutes instead of ten, with a 30-second threshold on entry into efficiency mode. The existing countdown updates once per second instead of four times. These are source-level schedules. Actual timer wake counts were unavailable.

Native mode disarms the capture timer. Optional live mode coalesces frame arrivals and checks active feeds every 500 ms. Where Windows supports it, requests are limited to a minimum interval of 16 ms in Full or 50 ms in reduced quality. Actual rendered desktop frequency, energy savings, live video latency, real tray behavior, gameplay frame times, physical monitor transitions and overnight memory stability remain unverified. See [regression checks](REGRESSION_TESTS.md). The Rust layout boundary is unchanged because these measurements did not justify rewriting Windows resource management.
