#!/bin/sh
# Reproducible local benchmarks: clean build time, `agi status`
# process time, and the in-process workloads in bench_main.c.
#
# Honest methodology (docs/BENCHMARKS.md): every number is a
# wall-clock timing on this machine at this moment, printed with
# the environment record needed to interpret it. Nothing here is
# a capability score or a cross-machine comparison. The build
# step runs `make clean` first, so it deletes build artifacts
# (never sources or state files outside build/).
set -eu
cd "$(dirname "$0")/.."

JOBS="${JOBS:-4}"
ITERATIONS="${1:-2000}"
STATUS_RUNS="${STATUS_RUNS:-20}"

now_ns() { date +%s%N; }

echo "bench_env os=$(uname -srm)"
echo "bench_env cc=$(${CC:-cc} --version 2>/dev/null | head -1)"
echo "bench_env jobs=$JOBS iterations=$ITERATIONS status_runs=$STATUS_RUNS"
if git rev-parse --short HEAD >/dev/null 2>&1; then
    echo "bench_env git_head=$(git rev-parse --short HEAD)"
fi

# Clean build time (includes source-manifest/self-containment checks).
make clean >/dev/null
start=$(now_ns)
make -j"$JOBS" >/dev/null
end=$(now_ns)
echo "bench workload=clean_build samples=1 wall_ns=$((end - start))"

# Status process time: full process startup + status render + exit,
# per invocation. Median/min/max over STATUS_RUNS runs.
samples=""
i=0
while [ "$i" -lt "$STATUS_RUNS" ]; do
    start=$(now_ns)
    ./agi status >/dev/null
    end=$(now_ns)
    samples="$samples $((end - start))"
    i=$((i + 1))
done
echo "$samples" | tr ' ' '\n' | sort -n | awk '
    { v[NR] = $1; sum += $1 }
    END {
        med = (NR % 2) ? v[(NR + 1) / 2] : (v[NR/2] + v[NR/2 + 1]) / 2;
        printf "bench workload=agi_status_process samples=%d min_ns=%d median_ns=%d mean_ns=%.1f max_ns=%d\n",
               NR, v[1], med, sum / NR, v[NR];
    }'

# In-process workloads (reasoning chain fixture, RSI record cycle).
make benchmarks/bench_local >/dev/null
./benchmarks/bench_local "$ITERATIONS"
