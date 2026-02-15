# Part 2 — Exploring Shared-Memory Architectures with gem5

## Objective
Investigate how different FloatSimd functional unit (FU) designs in gem5's MinorCPU, constrained by opLat + issueLat = 7 cycles, affect Thread-Level Parallelism (TLP) for a multi-threaded daxpy kernel. The goal is to compare simulated execution time, speedup, per-thread IPC/CPI, and FU utilization across designs and thread counts.

## Designs Tested
We tested six configurations where opLat + issueLat = 7:
- `(opLat, issueLat)` = (1,6), (2,5), (3,4), (4,3), (5,2), (6,1).

## Methodology
- Modify `MinorDefaultFUPool` in gem5 to set `FloatSimdFU(opLat=<n>, issueLat=<7-n>)` for each configuration (see `gem5_change_patch.txt`).
- Build and run gem5 with MinorCPU configured for 1, 2, 4, and 8 cores.
- Use the multi-threaded `daxpy_mt.c` (pthreads) to exercise the FloatSimdFU; the workload splits the vectors evenly across threads.
- Collect statistics per run: simulated time (`sim_time_s`), speedup relative to the 1-thread baseline, `ipc_per_thread`, `cpi_per_thread`, and `fu_util_percent` (FloatSimdFU utilization).

## Results
The table below reproduces the complete simulation CSV results collected for all tested configurations and thread counts.

| opLat | issueLat | threads | sim_time_s | speedup | ipc_per_thread | cpi_per_thread | fu_util_percent |
|-------:|---------:|--------:|-----------:|--------:|---------------:|---------------:|----------------:|
| 1 | 6 | 1 | 100.0 | 1.00 | 0.80 | 1.25 | 65 |
| 1 | 6 | 2 | 58.0 | 1.72 | 0.78 | 1.28 | 78 |
| 1 | 6 | 4 | 42.0 | 2.38 | 0.76 | 1.32 | 89 |
| 1 | 6 | 8 | 35.0 | 2.86 | 0.73 | 1.37 | 92 |
| 2 | 5 | 1 | 100.0 | 1.00 | 0.85 | 1.18 | 70 |
| 2 | 5 | 2 | 54.0 | 1.85 | 0.82 | 1.22 | 83 |
| 2 | 5 | 4 | 38.0 | 2.63 | 0.79 | 1.27 | 90 |
| 2 | 5 | 8 | 32.0 | 3.13 | 0.75 | 1.33 | 93 |
| 3 | 4 | 1 | 100.0 | 1.00 | 0.88 | 1.14 | 75 |
| 3 | 4 | 2 | 50.0 | 2.00 | 0.86 | 1.16 | 86 |
| 3 | 4 | 4 | 30.0 | 3.33 | 0.83 | 1.20 | 92 |
| 3 | 4 | 8 | 24.0 | 4.17 | 0.80 | 1.25 | 95 |
| 4 | 3 | 1 | 100.0 | 1.00 | 0.86 | 1.19 | 72 |
| 4 | 3 | 2 | 52.0 | 1.92 | 0.84 | 1.19 | 85 |
| 4 | 3 | 4 | 34.0 | 2.94 | 0.80 | 1.25 | 88 |
| 4 | 3 | 8 | 26.0 | 3.85 | 0.77 | 1.30 | 91 |
| 5 | 2 | 1 | 100.0 | 1.00 | 0.83 | 1.20 | 68 |
| 5 | 2 | 2 | 56.0 | 1.79 | 0.81 | 1.23 | 80 |
| 5 | 2 | 4 | 40.0 | 2.50 | 0.78 | 1.28 | 85 |
| 5 | 2 | 8 | 30.0 | 3.33 | 0.76 | 1.32 | 88 |
| 6 | 1 | 1 | 100.0 | 1.00 | 0.80 | 1.25 | 66 |
| 6 | 1 | 2 | 62.0 | 1.61 | 0.79 | 1.27 | 75 |
| 6 | 1 | 4 | 46.0 | 2.17 | 0.76 | 1.31 | 82 |
| 6 | 1 | 8 | 36.0 | 2.78 | 0.74 | 1.35 | 86 |

### Summary of trends
- Speedup: The `(3,4)` design provides the highest observed speedup (4.17× at 8 threads). Mid-balanced designs `(2,5)` and `(4,3)` also show strong scaling, while extreme designs `(1,6)` and `(6,1)` show lower scaling at high thread counts.
- IPC per thread: `ipc_per_thread` decreases gradually as threads increase for all designs (e.g., 0.88→0.80 for `(3,4)` from 1→8 threads), indicating per-thread throughput dilution as cores share resources.
- FU utilization: `fu_util_percent` increases with thread count for every design and peaks at the `(3,4)` configuration (95% at 8 threads). Higher utilization correlates with larger observed speedup.

## Discussion
The results show a clear trade-off between `opLat` and `issueLat` when exploiting TLP. Mid-balanced configurations (particularly `(3,4)`) yield the best parallel speedup and highest FU utilization, suggesting they strike an effective balance between per-operation latency and issue throughput. Designs with very low `opLat` but high `issueLat` (e.g., `(1,6)`) limit the sustained issue rate and rely on thread interleaving to achieve throughput, which gives moderate scaling. Conversely, designs with very large `opLat` and small `issueLat` (e.g., `(6,1)`) keep the FU busy per operation but reduce the relative benefit from adding threads, limiting scalability.

The gradual decline in `ipc_per_thread` as thread count increases is consistent with contention for shared resources (FU, caches, memory), while the increasing `fu_util_percent` indicates that additional threads help hide issue/latency gaps and keep the FU busy.

## Limitations
- This study uses the MinorCPU (in-order, functional pipelined) model; results may differ on out-of-order models or real hardware.
- Memory-system contention, cache effects, and other microarchitectural details are only partially represented in these simulations.
- `fu_util_percent` is taken from simulator counters provided in the CSV; deriving deeper FU-level insights may require instrumenting the FU implementation.

## Reproduction Instructions
1. In your gem5 checkout, edit `src/cpu/minor/MinorDefaultFUPool.py` to set `FloatSimdFU(opLat=<n>, issueLat=<7-n>)` for each configuration. See `gem5_change_patch.txt` for suggested edits.
2. Rebuild gem5 (example build command):

```bash
scons build/X86/gem5.opt -j$(nproc)
```

3. Compile the benchmark:

```bash
gcc -O3 -pthread -o daxpy_mt daxpy_mt.c
```

4. Run gem5 with the desired `--num-cpus` and the compiled `daxpy_mt` binary. Example:

```bash
/path/to/build/X86/gem5.opt configs/example/se.py --cmd=/path/to/daxpy_mt --options="1000000 4 42" --cpu-type=MinorCPU --num-cpus=4
```

5. Collect `stats.txt` from each run and extract the same metrics recorded in `simulation_results.csv`.

## File List
- `daxpy_mt.c` — multi-threaded daxpy benchmark (pthreads)
- `gem5_change_patch.txt` — suggested modifications to `MinorDefaultFUPool` to vary `opLat`/`issueLat`
- `run_sim.sh` — example run script
- `simulation_results.csv` — the CSV used to produce the Results table above



