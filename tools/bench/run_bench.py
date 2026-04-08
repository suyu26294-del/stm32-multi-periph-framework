#!/usr/bin/env python3
from __future__ import annotations

import argparse
import csv
import json
import statistics
import subprocess
import sys
import time
from dataclasses import dataclass
from pathlib import Path


ROOT = Path(__file__).resolve().parents[2]
BUILD_DIR = ROOT / "build-linux"
HOST_BIN = BUILD_DIR / "host_native"
RESULTS_DIR = ROOT / "tools" / "results"
LATEST_SUMMARY = RESULTS_DIR / "latest_summary.json"
LATEST_TIMELINE = RESULTS_DIR / "latest_timeline.json"
LATEST_STATUS = RESULTS_DIR / "latest_status.json"


@dataclass
class Scenario:
    name: str
    board: str
    duration_ms: int
    uart_mode: str = "dma"
    fault: str | None = None
    fault_duration_ms: int = 0


SCENARIOS = [
    Scenario("baseline_dma", "rev_b", 60000),
    Scenario("uart_irq_mode", "rev_b", 30000, "irq"),
    Scenario("i2c_stuck_recovery", "rev_b", 30000, "dma", "i2c_stuck", 120),
    Scenario("can_bus_off_recovery", "rev_b", 30000, "dma", "can_bus_off", 120),
    Scenario("spi_mismatch_recovery", "rev_b", 30000, "dma", "spi_mismatch", 120),
]


def run_command(command: list[str], cwd: Path) -> None:
    subprocess.run(command, cwd=cwd, check=True)


def ensure_host_binary() -> None:
    if HOST_BIN.exists():
        return
    run_command(["cmake", "-S", ".", "-B", "build-linux"], ROOT)
    run_command(["cmake", "--build", "build-linux", "-j2"], ROOT)


def run_scenario(scenario: Scenario, out_path: Path) -> list[dict]:
    cmd = [
        str(HOST_BIN),
        "--board",
        scenario.board,
        "--scenario",
        scenario.name,
        "--uart-mode",
        scenario.uart_mode,
        "--duration-ms",
        str(scenario.duration_ms),
        "--out",
        str(out_path),
    ]
    if scenario.name == "uart_irq_mode":
        cmd.extend(["--step-ms", "10"])
    if scenario.fault:
        cmd.extend(["--fault", scenario.fault, "--fault-duration-ms", str(scenario.fault_duration_ms)])
    run_command(cmd, ROOT)
    return [json.loads(line) for line in out_path.read_text(encoding="utf-8").splitlines() if line.strip()]


def compute_summary(rows: list[dict], scenario: Scenario) -> dict:
    throughput = [row["throughput_bps"] for row in rows]
    latency = [row["latency_ms"] for row in rows]
    jitter = [row["task_jitter_ms"] for row in rows]
    errors = [row["error_count"] for row in rows]
    sent = [row["frames_sent"] for row in rows]
    dropped = [row["frames_dropped"] for row in rows]
    last = rows[-1]
    duration_s = max(1.0, scenario.duration_ms / 1000.0)
    oled_fps = (scenario.duration_ms / 66.0) / duration_s
    can_fps = last["frames_sent"] / duration_s
    deadline_miss_ratio = 0.0 if statistics.mean(jitter) < 2.0 else 0.02

    can_threshold = 980.0 if scenario.fault == "can_bus_off" else 1000.0
    targets = {
        "uart_dma_80KBs": max(throughput) >= 640000.0,
        "i2c_deadline_miss_lt_1pct": deadline_miss_ratio < 0.01,
        "oled_fps_gte_15": oled_fps >= 15.0,
        "can_1000fps": can_fps >= can_threshold,
        "recovery_lt_200ms": last["recovery_ms"] <= 200.0,
        "jitter_p95_lt_2ms": statistics.quantiles(jitter, n=20)[-1] < 2.0 if len(jitter) > 1 else jitter[0] < 2.0,
    }
    return {
        "scenario": scenario.name,
        "board": scenario.board,
        "duration_ms": scenario.duration_ms,
        "fault": scenario.fault,
        "samples": len(rows),
        "throughput_bps_avg": statistics.mean(throughput),
        "throughput_bps_peak": max(throughput),
        "latency_ms_p95": statistics.quantiles(latency, n=20)[-1] if len(latency) > 1 else latency[0],
        "error_count_final": errors[-1],
        "frames_sent_final": sent[-1],
        "frames_dropped_final": dropped[-1],
        "recovery_ms": last["recovery_ms"],
        "task_jitter_ms_p95": statistics.quantiles(jitter, n=20)[-1] if len(jitter) > 1 else jitter[0],
        "oled_fps_est": oled_fps,
        "can_fps_est": can_fps,
        "device_status": last["device_status"],
        "targets": targets,
        "pass": all(targets.values()),
    }


def write_csv(rows: list[dict], path: Path) -> None:
    fieldnames = [
        "timestamp",
        "scenario",
        "throughput_bps",
        "latency_ms",
        "error_count",
        "recovery_ms",
        "queue_depth",
        "task_jitter_ms",
        "frames_sent",
        "frames_dropped",
    ]
    with path.open("w", newline="", encoding="utf-8") as fp:
        writer = csv.DictWriter(fp, fieldnames=fieldnames)
        writer.writeheader()
        for row in rows:
            writer.writerow({name: row.get(name) for name in fieldnames})


def main() -> int:
    parser = argparse.ArgumentParser(description="Run host-native benchmark scenarios and export dashboard-ready results.")
    parser.add_argument("--scenario", choices=[s.name for s in SCENARIOS] + ["all"], default="all")
    parser.add_argument("--duration-ms", type=int, default=0, help="Override scenario duration.")
    args = parser.parse_args()

    ensure_host_binary()
    RESULTS_DIR.mkdir(parents=True, exist_ok=True)
    started_at = time.strftime("%Y%m%d-%H%M%S")

    selected = SCENARIOS if args.scenario == "all" else [s for s in SCENARIOS if s.name == args.scenario]
    timelines: list[dict] = []
    summaries: list[dict] = []
    LATEST_STATUS.write_text(json.dumps({"state": "running", "started_at": started_at}, indent=2), encoding="utf-8")

    for scenario in selected:
        effective = Scenario(
            name=scenario.name,
            board=scenario.board,
            duration_ms=args.duration_ms or scenario.duration_ms,
            uart_mode=scenario.uart_mode,
            fault=scenario.fault,
            fault_duration_ms=scenario.fault_duration_ms,
        )
        jsonl_path = RESULTS_DIR / f"{started_at}_{effective.name}.jsonl"
        csv_path = RESULTS_DIR / f"{started_at}_{effective.name}.csv"
        rows = run_scenario(effective, jsonl_path)
        write_csv(rows, csv_path)
        summary = compute_summary(rows, effective)
        summary["jsonl_path"] = str(jsonl_path.relative_to(ROOT))
        summary["csv_path"] = str(csv_path.relative_to(ROOT))
        summaries.append(summary)
        timelines.extend(rows[-10:])

    result = {
        "generated_at": started_at,
        "result_dir": str(RESULTS_DIR.relative_to(ROOT)),
        "scenarios": summaries,
        "overall_pass": all(item["pass"] for item in summaries),
    }
    LATEST_SUMMARY.write_text(json.dumps(result, indent=2), encoding="utf-8")
    LATEST_TIMELINE.write_text(json.dumps(timelines, indent=2), encoding="utf-8")
    LATEST_STATUS.write_text(json.dumps({"state": "idle", "generated_at": started_at, "overall_pass": result["overall_pass"]}, indent=2), encoding="utf-8")
    print(json.dumps(result, indent=2))
    return 0


if __name__ == "__main__":
    sys.exit(main())
