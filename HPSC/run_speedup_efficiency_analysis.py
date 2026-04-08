from __future__ import annotations

import argparse
import csv
import os
import subprocess
import time
from datetime import datetime
from pathlib import Path

import matplotlib.pyplot as plt


def choose_threads(max_threads: int) -> list[int]:
    candidates = [1]
    t = 2
    limit = max(1, max_threads)
    while t <= limit:
        candidates.append(t)
        t *= 2
    if candidates[-1] != limit:
        candidates.append(limit)
    return sorted(set(candidates))


def patch_total_time(src_file: Path, dst_file: Path, total_time: float) -> None:
    lines = src_file.read_text(encoding="utf-8").splitlines()
    if len(lines) < 2:
        raise ValueError(f"Unexpected testcase format in {src_file}")

    header = lines[1].split()
    if len(header) != 8:
        raise ValueError(f"Expected 8 header fields in {src_file}, got {len(header)}")

    header[-1] = f"{total_time:.6f}"
    lines[1] = " ".join(header)
    dst_file.write_text("\n".join(lines) + "\n", encoding="utf-8")


def prepare_case_dir(case_dir: Path, original_testcase: Path, total_time: float) -> None:
    case_dir.mkdir(parents=True, exist_ok=True)
    tc_dir = case_dir / "testcases"
    tc_dir.mkdir(parents=True, exist_ok=True)
    dst = tc_dir / original_testcase.name
    patch_total_time(original_testcase, dst, total_time)


def run_solver(exe: Path, cwd: Path, threads: int | None = None) -> float:
    env = os.environ.copy()
    if threads is not None:
        env["OMP_NUM_THREADS"] = str(threads)

    start = time.perf_counter()
    completed = subprocess.run([str(exe)], cwd=str(cwd), env=env, capture_output=True, text=True)
    elapsed = time.perf_counter() - start

    if completed.returncode != 0:
        raise RuntimeError(
            f"Run failed for {exe.name} in {cwd}\n"
            f"stdout:\n{completed.stdout}\n"
            f"stderr:\n{completed.stderr}"
        )
    return elapsed


def parse_profile_value(report_path: Path, key: str) -> float:
    for line in report_path.read_text(encoding="utf-8").splitlines():
        if line.startswith(key):
            token = line.split(":", 1)[1].strip().split()[0]
            return float(token)
    raise ValueError(f"Missing '{key}' in {report_path}")


def parse_core_runtime(report_path: Path) -> float:
    reset = parse_profile_value(report_path, "Force reset")
    pair = parse_profile_value(report_path, "Pair contact loop")
    wall = parse_profile_value(report_path, "Wall+integration loop")
    ke = parse_profile_value(report_path, "Kinetic energy calc")
    return reset + pair + wall + ke


def find_report(case_dir: Path, parallel: bool) -> Path:
    subdir = "parallelized_profiling_results" if parallel else "profiling_result"
    report_dir = case_dir / subdir
    matches = sorted(report_dir.glob("*_profiling_report*.txt"))
    if not matches:
        raise FileNotFoundError(f"No profiling report found in {report_dir}")
    return matches[-1]


def write_table(out_csv: Path, rows: list[dict]) -> None:
    with out_csv.open("w", encoding="utf-8", newline="") as f:
        writer = csv.DictWriter(
            f,
            fieldnames=[
                "threads",
                "wall_runtime_seconds",
                "core_runtime_seconds",
                "speedup",
                "efficiency",
            ],
        )
        writer.writeheader()
        for row in rows:
            writer.writerow(
                {
                    "threads": row["threads"],
                    "wall_runtime_seconds": f"{row['wall_runtime_seconds']:.6f}",
                    "core_runtime_seconds": f"{row['core_runtime_seconds']:.6f}",
                    "speedup": f"{row['speedup']:.6f}",
                    "efficiency": f"{row['efficiency']:.6f}",
                }
            )


def plot_curves(rows: list[dict], out_dir: Path) -> tuple[Path, Path]:
    out_dir.mkdir(parents=True, exist_ok=True)
    threads = [row["threads"] for row in rows]
    speedup = [float(row["speedup"]) for row in rows]
    efficiency = [float(row["efficiency"]) for row in rows]

    speedup_png = out_dir / "speedup_vs_threads.png"
    eff_png = out_dir / "efficiency_vs_threads.png"

    fig1, ax1 = plt.subplots(figsize=(8.2, 5.2))
    ax1.plot(threads, speedup, marker="o", linewidth=2, label="Observed speedup")
    ax1.plot(threads, threads, linestyle="--", linewidth=1.6, label="Ideal speedup")
    ax1.set_xlabel("Number of threads")
    ax1.set_ylabel("Speedup")
    ax1.set_title("Speedup vs Number of Threads")
    ax1.grid(alpha=0.3)
    ax1.legend()
    fig1.tight_layout()
    fig1.savefig(speedup_png, dpi=180)
    plt.close(fig1)

    fig2, ax2 = plt.subplots(figsize=(8.2, 5.2))
    ax2.plot(threads, efficiency, marker="s", linewidth=2, color="tab:green")
    ax2.axhline(1.0, linestyle="--", linewidth=1.2, color="tab:gray")
    ax2.set_xlabel("Number of threads")
    ax2.set_ylabel("Parallel Efficiency")
    ax2.set_title("Parallel Efficiency vs Number of Threads")
    ax2.grid(alpha=0.3)
    fig2.tight_layout()
    fig2.savefig(eff_png, dpi=180)
    plt.close(fig2)

    return speedup_png, eff_png


def write_notes(path: Path, serial_time: float, total_time: float, threads: list[int]) -> None:
    text = (
        "Speedup/Efficiency benchmark notes\n"
        f"- Baseline executable: parallelized_simulator.exe with 1 thread\n"
        f"- Parallel executable: parallelized_simulator.exe with p threads\n"
        f"- Thread counts: {threads}\n"
        f"- Baseline core runtime (s): {serial_time:.6f}\n"
        f"- Modified testcase total_time used for benchmarking: {total_time:.6f}\n"
        "- This benchmark uses copied testcases in this run folder only; original project result folders are untouched.\n"
    )
    path.write_text(text, encoding="utf-8")


def main() -> None:
    parser = argparse.ArgumentParser(description="Generate speedup and efficiency analysis for the parallelized DEM simulator.")
    parser.add_argument("--max-threads", type=int, default=min(8, os.cpu_count() or 8))
    parser.add_argument("--total-time", type=float, default=0.10)
    parser.add_argument("--analysis-root", type=Path, default=Path(__file__).resolve().parent / "thread_scaling_analysis")
    args = parser.parse_args()

    project_root = Path(__file__).resolve().parent
    parallel_exe = project_root / "parallelized_simulator.exe"
    source_tc = project_root / "testcases" / "verification_random_N5000.txt"

    if not parallel_exe.exists():
        raise SystemExit("parallelized_simulator.exe not found in HPSC directory.")
    if not source_tc.exists():
        raise SystemExit("N=5000 testcase file not found.")

    threads = choose_threads(args.max_threads)

    run_id = datetime.now().strftime("run_%Y%m%d_%H%M%S")
    run_root = args.analysis_root / run_id
    run_root.mkdir(parents=True, exist_ok=True)

    rows: list[dict] = []
    baseline_core: float | None = None
    for t in threads:
        case_dir = run_root / f"parallel_threads_{t}"
        prepare_case_dir(case_dir, source_tc, args.total_time)
        wall_runtime = run_solver(parallel_exe, case_dir, threads=t)
        profile_report = find_report(case_dir, parallel=True)
        core_runtime = parse_core_runtime(profile_report)

        if t == 1:
            baseline_core = core_runtime

        if baseline_core is None:
            raise RuntimeError("Thread list must include 1 for baseline speedup calculation.")

        speedup = baseline_core / core_runtime
        efficiency = speedup / t
        rows.append(
            {
                "threads": t,
                "wall_runtime_seconds": wall_runtime,
                "core_runtime_seconds": core_runtime,
                "speedup": speedup,
                "efficiency": efficiency,
            }
        )

    out_csv = run_root / "speedup_efficiency_table.csv"
    write_table(out_csv, rows)
    speedup_png, eff_png = plot_curves(rows, run_root / "plots")
    write_notes(run_root / "benchmark_notes.txt", baseline_core, args.total_time, threads)

    print(f"Run folder: {run_root}")
    print(f"Table: {out_csv}")
    print(f"Speedup plot: {speedup_png}")
    print(f"Efficiency plot: {eff_png}")


if __name__ == "__main__":
    main()
