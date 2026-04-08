from __future__ import annotations

import argparse
import re
from pathlib import Path

import matplotlib.pyplot as plt
import numpy as np


def parse_testcase_file(path: Path) -> dict:
	"""Parse one testcase input file in the DEM solver format."""
	with path.open("r", encoding="utf-8") as f:
		lines = [line.strip() for line in f if line.strip()]

	n = int(lines[0])
	wall_length, wall_breadth, wall_height, dt, kn, cn, g, total_time = map(float, lines[1].split())
	particles = []
	for i in range(n):
		pid, x, y, z, vx, vy, vz, mass, radius = lines[2 + i].split()
		particles.append(
			{
				"id": int(pid),
				"x": float(x),
				"y": float(y),
				"z": float(z),
				"vx": float(vx),
				"vy": float(vy),
				"vz": float(vz),
				"mass": float(mass),
				"radius": float(radius),
			}
		)

	return {
		"num_particles": n,
		"wall": (wall_length, wall_breadth, wall_height),
		"dt": dt,
		"kn": kn,
		"cn": cn,
		"g": g,
		"total_time": total_time,
		"particles": particles,
	}


def parse_result_file(path: Path) -> dict:
	"""Parse solver output text file into arrays for plotting."""
	time_re = re.compile(
		r"Time t=\s*([-+0-9.eE]+), "
		r"Total Kinetic Energy of the system: ([-+0-9.eE]+), "
		r"Total Collisions: ([-+0-9.eE]+), "
		r"Maximum Velocity: ([-+0-9.eE]+)"
	)
	particle_re = re.compile(
		r"Particle ID: (\d+), Position: \(([-+0-9.eE]+), ([-+0-9.eE]+), ([-+0-9.eE]+)\), "
		r"Velocity: \(([-+0-9.eE]+), ([-+0-9.eE]+), ([-+0-9.eE]+)\), "
		r"Contact Count: (\d+), Kinetic Energy: ([-+0-9.eE]+)"
	)

	times = []
	total_ke = []
	total_collisions = []
	max_velocity = []

	pos_x = []
	pos_y = []
	pos_z = []
	vel_x = []
	vel_y = []
	vel_z = []
	particle_ke = []

	with path.open("r", encoding="utf-8") as f:
		for line in f:
			line = line.strip()
			if not line:
				continue

			tm = time_re.match(line)
			if tm:
				times.append(float(tm.group(1)))
				total_ke.append(float(tm.group(2)))
				total_collisions.append(float(tm.group(3)))
				max_velocity.append(float(tm.group(4)))
				continue

			pm = particle_re.match(line)
			if pm:
				pos_x.append(float(pm.group(2)))
				pos_y.append(float(pm.group(3)))
				pos_z.append(float(pm.group(4)))
				vel_x.append(float(pm.group(5)))
				vel_y.append(float(pm.group(6)))
				vel_z.append(float(pm.group(7)))
				particle_ke.append(float(pm.group(9)))

	return {
		"t": np.array(times),
		"total_ke": np.array(total_ke),
		"total_collisions": np.array(total_collisions),
		"max_velocity": np.array(max_velocity),
		"x": np.array(pos_x),
		"y": np.array(pos_y),
		"z": np.array(pos_z),
		"vx": np.array(vel_x),
		"vy": np.array(vel_y),
		"vz": np.array(vel_z),
		"particle_ke": np.array(particle_ke),
	}


def semi_implicit_free_fall(y0: float, vy0: float, g: float, dt: float, total_time: float) -> tuple[np.ndarray, np.ndarray, np.ndarray]:
	"""Integrate free-fall using the same semi-implicit Euler scheme as the solver."""
	steps = int(np.floor(total_time / dt + 1e-9))
	t = np.arange(steps) * dt

	y = np.zeros(steps)
	vy = np.zeros(steps)

	y_curr = y0
	vy_curr = vy0
	for i in range(steps):
		vy_curr = vy_curr - g * dt
		y_curr = y_curr + vy_curr * dt
		y[i] = y_curr
		vy[i] = vy_curr

	return t, y, vy


def analytical_free_fall(y0: float, vy0: float, g: float, t: np.ndarray) -> tuple[np.ndarray, np.ndarray]:
	y = y0 + vy0 * t - 0.5 * g * t * t
	vy = vy0 - g * t
	return y, vy


def save_figure(fig: plt.Figure, out_path: Path) -> None:
	fig.tight_layout()
	fig.savefig(out_path, dpi=160)
	plt.close(fig)


def main() -> None:
	parser = argparse.ArgumentParser(description="Generate plots from DEM simulation results")
	parser.add_argument("--results-dir", type=str, default="simulation_results",
		help="Directory containing simulation results (default: simulation_results)")
	parser.add_argument("--plots-dir", type=str, default=None,
		help="Directory to save plots (default: plots_single_particle or plots_parallel_results)")
	
	args = parser.parse_args()
	
	root = Path(__file__).resolve().parent
	testcase_dir = root / "testcases"
	result_dir = root / args.results_dir
	
	# Auto-determine plot directory if not specified
	if args.plots_dir is None:
		if "parallel" in args.results_dir.lower():
			plot_dir = root / "plots_parallel_results"
		else:
			plot_dir = root / "plots_single_particle"
	else:
		plot_dir = root / args.plots_dir
	
	plot_dir.mkdir(parents=True, exist_ok=True)

	test1_case = parse_testcase_file(testcase_dir / "verification_test1_single_particle.txt")
	test2_case = parse_testcase_file(testcase_dir / "verification_test2_single_particle.txt")
	test3_case = parse_testcase_file(testcase_dir / "verification_test3_single_particle.txt")

	test1_res = parse_result_file(result_dir / "verification_test1_single_particle_result.txt")
	test2_res = parse_result_file(result_dir / "verification_test2_single_particle_result.txt")
	test3_res = parse_result_file(result_dir / "verification_test3_single_particle_result.txt")

	# Solver logs state after each step but labels time as T; shift by dt for analytical alignment.
	t1 = test1_res["t"] + test1_case["dt"]
	t2 = test2_res["t"] + test2_case["dt"]
	t3 = test3_res["t"] + test3_case["dt"]

	p1 = test1_case["particles"][0]

	# 1) Particle trajectory in free-fall test.
	fig = plt.figure(figsize=(8, 5))
	plt.plot(t1, test1_res["x"], label="x(t)")
	plt.plot(t1, test1_res["y"], label="y(t)")
	plt.plot(t1, test1_res["z"], label="z(t)")
	plt.xlabel("Time")
	plt.ylabel("Position")
	plt.title("Free-Fall Particle Trajectory")
	plt.grid(alpha=0.3)
	plt.legend()
	save_figure(fig, plot_dir / "01_free_fall_trajectory.png")

	# 2) Numerical vs analytical solution (using y, vy because gravity is on y-axis in solver).
	y_true, vy_true = analytical_free_fall(p1["y"], p1["vy"], test1_case["g"], t1)
	fig, axes = plt.subplots(1, 2, figsize=(12, 4.5))
	axes[0].plot(t1, test1_res["y"], label="Numerical y")
	axes[0].plot(t1, y_true, "--", label="Analytical y")
	axes[0].set_xlabel("Time")
	axes[0].set_ylabel("Height y")
	axes[0].set_title("Position: Numerical vs Analytical")
	axes[0].grid(alpha=0.3)
	axes[0].legend()

	axes[1].plot(t1, test1_res["vy"], label="Numerical vy")
	axes[1].plot(t1, vy_true, "--", label="Analytical vy")
	axes[1].set_xlabel("Time")
	axes[1].set_ylabel("Velocity vy")
	axes[1].set_title("Velocity: Numerical vs Analytical")
	axes[1].grid(alpha=0.3)
	axes[1].legend()
	save_figure(fig, plot_dir / "02_numerical_vs_analytical.png")

	# 3) Error vs timestep (free-fall, same initial condition, dt sweep).
	dt_values = np.array([0.1, 0.05, 0.02, 0.01, 0.005, 0.002, 0.001])
	pos_error = []
	vel_error = []
	for dt in dt_values:
		ts, y_num, vy_num = semi_implicit_free_fall(p1["y"], p1["vy"], test1_case["g"], float(dt), test1_case["total_time"])
		y_exact, vy_exact = analytical_free_fall(p1["y"], p1["vy"], test1_case["g"], ts + dt)
		pos_error.append(abs(y_num[-1] - y_exact[-1]))
		vel_error.append(abs(vy_num[-1] - vy_exact[-1]))

	fig = plt.figure(figsize=(8, 5))
	plt.loglog(dt_values, pos_error, "o-", label="|y_num - y_exact| at final time")
	plt.loglog(dt_values, vel_error, "s-", label="|vy_num - vy_exact| at final time")
	plt.xlabel("Timestep dt")
	plt.ylabel("Absolute Error")
	plt.title("Error vs Timestep (Free Fall)")
	plt.grid(alpha=0.3, which="both")
	plt.legend()
	save_figure(fig, plot_dir / "03_error_vs_timestep.png")

	# 4) Bouncing particle height vs time.
	fig = plt.figure(figsize=(8, 5))
	plt.plot(t3, test3_res["y"], color="tab:orange")
	plt.xlabel("Time")
	plt.ylabel("Height y")
	plt.title("Bouncing Particle Height vs Time")
	plt.grid(alpha=0.3)
	save_figure(fig, plot_dir / "04_bounce_height_vs_time.png")

	# 5) Kinetic energy vs time (single-particle tests).
	fig = plt.figure(figsize=(8, 5))
	plt.plot(t1, test1_res["total_ke"], label="Test 1: Free fall")
	plt.plot(t2, test2_res["total_ke"], label="Test 2: Constant velocity")
	plt.plot(t3, test3_res["total_ke"], label="Test 3: Bounce")
	plt.xlabel("Time")
	plt.ylabel("Total Kinetic Energy")
	plt.title("Kinetic Energy vs Time")
	plt.grid(alpha=0.3)
	plt.legend()
	save_figure(fig, plot_dir / "05_kinetic_energy_vs_time.png")

	# 6) Particle configuration snapshots with denser temporal sampling.
	wall_length, wall_breadth, _ = test3_case["wall"]
	snapshot_interval = 0.15
	snapshot_times = np.arange(t3[0], t3[-1] + 1e-12, snapshot_interval)
	snapshot_indices = np.searchsorted(t3, snapshot_times, side="left")
	snapshot_indices = np.clip(snapshot_indices, 0, len(t3) - 1)
	snapshot_indices = np.unique(snapshot_indices)

	n_snapshots = len(snapshot_indices)
	n_cols = 5
	n_rows = int(np.ceil(n_snapshots / n_cols))
	fig, axes = plt.subplots(n_rows, n_cols, figsize=(3.0 * n_cols, 2.8 * n_rows))
	axes = np.atleast_1d(axes).ravel()

	for ax_i, idx in enumerate(snapshot_indices):
		ax = axes[ax_i]
		ax.scatter(test3_res["x"][idx], test3_res["y"][idx], s=55, color="tab:orange")
		ax.set_xlim(0, wall_length)
		ax.set_ylim(0, 4)
		ax.set_title(f"t={t3[idx]:.3f}")
		ax.set_xlabel("x")
		ax.set_ylabel("y")
		ax.grid(alpha=0.3)

	for ax_i in range(n_snapshots, len(axes)):
		axes[ax_i].axis("off")

	fig.suptitle(f"Particle Configuration Snapshots (Bounce Test, dt~{snapshot_interval}s)")
	save_figure(fig, plot_dir / "06_particle_configuration_snapshots.png")

	print("Saved plots in:", plot_dir)


if __name__ == "__main__":
	main()
