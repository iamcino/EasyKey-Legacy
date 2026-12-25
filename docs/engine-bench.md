# Engine bench and allocation gate

Configure Sources/EasyKey/tests with CMake and build Release. Run
`EngineBench_linked 20` and `EngineBench_included 20`, saving stdout as JSON.
Run `python tools/check-bench.py linked.json included.json` from the repo root.
The baseline is Windows/MSVC-specific. CI runs this check in the Windows
`engine-tests` job of `.github/workflows/msbuild.yml`, step "Gate engine
allocations", when a change touches the engine, its tests or this gate.

The harness includes the unchanged GoldenCorpusTests.cpp with its main renamed.
After cold initialization and one warmup, each repetition replays corpus() 100
times. Characterization assertions remain active. Before each pass the
public smart-switch setter moves the last-key cache to a bench sentinel,
because map initialization alone retains that cache. This fixture reset is
outside measured calls; the golden corpus remains unchanged. Rendering and expected
strings are outside the measured engine entry points. The fixed corpus covers
tone/restore, BugC2, 31/32/33/64-character boundaries, quick consonants, macro
and EN/VN transitions. The synthetic decider cases run as warmup validation;
they are not keystroke latency samples.

Per-key time is summed engine keyboard-call time divided by call count.
Per-word time is summed engine keyboard-call time divided by corpus typing
sessions (one corpusType invocation, including multiword rows). Both include
space finalization and English macro calls. EN macro-disabled passthrough,
mouse/session reset, setup, rendering, OS hook and injection are excluded.
These are engine processing metrics, not end-to-end typing latency. p50/p95
are percentiles across repetition averages, not individual-event tails.

Allocation categories are disjoint: pre_main counts replaceable ordinary C++
new/new[] before main; per_key counts during ordinary engine keyboard calls;
per_word counts during space finalization. The latter two are totals per 100
corpus passes, not averages. Cold init and mouse/session reset allocations are
excluded. Direct malloc/realloc, aligned new, Win32 heaps, allocations inside
DLLs, and OS activity are blind spots. This is a C++ allocation census, not a
claim that all process heap activity is counted. Counts are not atomically
updated: this harness is single threaded. All overrides live in the bench TU.

Clock period and the measured mean empty-clock interval are emitted. Two
steady_clock reads surround each call; on MSVC this uses QPC. No overhead is
subtracted. Sub-microsecond timings approach the instrument floor. The rig
runner pins its bench subprocess to CPU 0 and uses above-normal priority;
competing build activity must finish before recording. Shared desktop activity,
virtualization, frequency scaling and background services remain uncontrolled.
The baseline file records machine, base SHA, sample count and measured spread.

CI gates allocation counts only, against every mode's committed limits, and
rejects missing modes, short runs and changed call counts. A lowered baseline
copy must fail. Latency is rig-only. A future nightly soft signal could compare
the same rig/corpus/toolchain using relative tolerance
`min(25%, max(3 * sigma / baseline_mean, 10%))`. Rebaseline explicitly after
reviewing toolchain or workload changes. No nightly job is implemented in T3.

## reference PC baseline, 2026-12-06

20 repetitions of 100 corpus passes, /O1 + /GL + /LTCG. CPU 0 affinity and above-normal priority requested. No active cl/link process was observed immediately before capture. Shared desktop activity and frequency remain uncontrolled.

| Mode | Key p50 / p95 ns | Word p50 / p95 ns | pre_main | per_key | per_word | Empty interval ns |
|---|---:|---:|---:|---:|---:|---:|
| linked | 172.914 / 219.554 | 3087.750 / 3920.607 | 1268 | 1800 | 11700 | 31.640 |
| included | 421.758 / 498.970 | 7531.393 / 8910.179 | 1268 | 1800 | 11700 | 20.710 |

Each repetition has 49,300 ordinary calls, 700 space finalizations and 2,800 typing sessions. Alloc counts were identical in every repetition and mode. The nominal steady_clock period is 1 ns; observed Windows intervals are quantized in 100 ns ticks. This is not 1 ns measurement resolution. Timing spread is too large to resolve a 5% difference. Pre-main counts describe this bench executable (including test support/CRT), not the shipped EXE startup.

Allocation checker PASS, lowered linked pre_main limit 0 FAIL exit 1: `linked.pre_main: 1268 > 0`. Release CTest: 20/20; EngineStateTests includes Engine.cpp and GoldenCorpusTests links Engine.obj. Golden source untouched.
