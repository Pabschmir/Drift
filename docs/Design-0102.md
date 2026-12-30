# Drift 0.10.2 verification

See the [editor guide](Control-Center.md) and [Rust ABI notes](Rust-layout.md). The x64 and ARM64 release builds link the Rust backend. Windows x64 ran the native checks. ARM64 was cross-compiled only.

## Local measurements

| Check | 0.10.1 | 0.10.2 |
| --- | ---: | ---: |
| Hidden checks, process CPU seconds | 3.36 | 2.75 |
| Hidden checks, elapsed seconds | 4.29 | 3.98 |
| Working set at check snapshot, MiB | 86.5 | 86.8 |
| Private commit at check snapshot, MiB | 116.5 | 116.0 |
| Four render submissions, ms/frame | 0.588–0.787 | 0.588–0.787 |
| Peak sampled GPU engine during checks | 12% | 8% |

These are single local runs of tools/Measure-Design.ps1. The fixtures changed between builds. GPU counters are sparse and render submission time excludes display presentation. The differences do not establish a speedup.

The fixed 32-control benchmark averaged 1.30 µs per grid in Rust and 1.70 µs in C++ on this host. Both checksums matched. The synthetic material lab measured zero channel difference on the neutral checker, six pixels of edge displacement and a foreground peak delta of one channel level. The GPU timeline measured 0.105–0.135 ms per 1120 × 448 frame.

## Reproduction and limits

- Run tools/Check-Layout.ps1 and the normal build. The hidden editor fixture verifies a separate Settings HWND, switching the active panel, drag cancellation across pages, resize, undo, validation and layout recovery through a temporary Windows INI file.
- Set DRIFT_SOAK=1 for a hidden --test run. Across 6,000 drag and undo operations the sampled private commit stayed at 186.51 MiB and open handles at 1,403. A five-second sleep checks only background work in the test process.
- Set DRIFT_DEMO=1 for a hidden --test run from an isolated output directory. The editor renders 240 frames into center.bgra at 344 × 704, BGRA, 30 fps. The clip uses synthetic inputs, a deterministic clock and sample data. It records no desktop content.
- Secondary bounds and 100%, 125%, 150% and 200% scaling were exercised with synthetic coordinates. Physical monitor moves, hardware brightness, long-term memory usage, user consent prompts and focus changes with third-party applications still need interactive testing.
- The installed build uses native glass. The bar had no live lens or capture exclusion after restart. The post-close INI comparison showed only the requested live quality change. The rollback folder beside RegisteredDrift contains the previous executable, initial INI and after-close INI.

## Installed process

The pre-update background sample used 0.061% of machine CPU and about 209 MiB private. The new process averaged 8.82% of machine CPU in the first 13-second sample. A later sample reached 331 MiB private before dropping below 270 MiB. The final 32-second sample averaged 0.31% of machine CPU, peaked at 2% on the sampled GPU engine and used 273–281 MiB private. The installed process remained responsive. Background activity was uncontrolled, so the higher live memory and startup load warrant longer profiling. The short fixture run only establishes stability of its own edit loop.
