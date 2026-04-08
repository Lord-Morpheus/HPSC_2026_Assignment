#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <random>
#include <string>
#include <vector>

using namespace std;

struct ParticleInput {
	int id;
	double x;
	double y;
	double z;
	double vx;
	double vy;
	double vz;
	double mass;
	double radius;
};

struct CaseInput {
	string name;
	string purpose;
	int num_particles;
	double wall_length;
	double wall_breadth;
	double wall_height;
	double time_step;
	double normal_stiffness;
	double damping_coefficient;
	double gravity;
	double total_time_simulated;
	vector<ParticleInput> particles;
};

static void write_solver_input_block(ostream& out, const CaseInput& tc) {
	out << tc.num_particles << '\n';
	out << fixed << setprecision(6)
		<< tc.wall_length << ' ' << tc.wall_breadth << ' ' << tc.wall_height << ' '
		<< tc.time_step << ' ' << tc.normal_stiffness << ' ' << tc.damping_coefficient << ' '
		<< tc.gravity << ' ' << tc.total_time_simulated << '\n';
	for (const auto& p : tc.particles) {
		out << p.id << ' ' << p.x << ' ' << p.y << ' ' << p.z << ' '
			<< p.vx << ' ' << p.vy << ' ' << p.vz << ' '
			<< p.mass << ' ' << p.radius << '\n';
	}
}

static void write_single_case_file(const filesystem::path& dir, const CaseInput& tc) {
	ofstream out(dir / (tc.name + ".txt"));
	write_solver_input_block(out, tc);
}

static vector<ParticleInput> generate_random_particles(int n, double L, double B, double H, double radius, unsigned int seed) {
	mt19937 rng(seed);
	uniform_real_distribution<double> dx(radius + 0.02, L - radius - 0.02);
	uniform_real_distribution<double> dy(radius + 0.02, B - radius - 0.02);
	uniform_real_distribution<double> dz(radius + 0.02, H - radius - 0.02);
	uniform_real_distribution<double> dv(-0.4, 0.4);

	vector<ParticleInput> particles;
	particles.reserve(static_cast<size_t>(n));
	for (int i = 0; i < n; ++i) {
		particles.push_back({
			i + 1,
			dx(rng), dy(rng), dz(rng),
			dv(rng), dv(rng), dv(rng),
			1.0, radius
		});
	}
	return particles;
}

static CaseInput make_single_particle_test1_case() {
	return {
		"verification_test1_single_particle",
		"Single-particle Test 1 (Free Fall): zero initial velocity under gravity.",
		1,
		10.0, 10.0, 10.0,
		0.01, 1000.0, 0.1, 9.81, 3.0,
		{{1, 5.0, 9.0, 5.0, 0.0, 0.0, 0.0, 1.0, 0.20}}
	};
}

static CaseInput make_single_particle_test2_case() {
	return {
		"verification_test2_single_particle",
		"Single-particle Test 2 (Constant Velocity): gravity set to zero.",
		1,
		10.0, 10.0, 10.0,
		0.01, 1000.0, 0.1, 0.0, 3.0,
		{{1, 5.0, 5.0, 5.0, 0.30, -0.20, 0.10, 1.0, 0.20}}
	};
}

static CaseInput make_single_particle_test3_case() {
	return {
		"verification_test3_single_particle",
		"Single-particle Test 3 (Particle Bounce): drop near bottom wall with damping.",
		1,
		10.0, 10.0, 10.0,
		0.005, 3000.0, 1.0, 9.81, 3.0,
		{{1, 5.0, 4.0, 5.0, 0.0, -1.0, 0.0, 1.0, 0.25}}
	};
}

static CaseInput make_test4_random_case(int n) {
	double L = 0.0;
	double B = 0.0;
	double H = 0.0;
	double r = 0.0;
	double dt = 0.0;

	if (n == 200) {
		L = B = H = 30.0;
		r = 0.18;
		dt = 0.002;
	} else if (n == 1000) {
		L = B = H = 50.0;
		r = 0.15;
		dt = 0.001;
	} else {
		L = B = H = 95.0;
		r = 0.12;
		dt = 0.001;
	}

	return {
		"verification_random_N" + to_string(n),
		"Random movement case: random initial positions and velocities.",
		n,
		L, B, H,
		dt, 4200.0, 1.2, 9.81, 1.0,
		generate_random_particles(n, L, B, H, r, static_cast<unsigned int>(700 + n))
	};
}

int main() {
	const filesystem::path out_dir = "./testcases";
	filesystem::create_directories(out_dir);

	vector<CaseInput> tests;
	tests.push_back(make_single_particle_test1_case());
	tests.push_back(make_single_particle_test2_case());
	tests.push_back(make_single_particle_test3_case());
	const vector<int> sizes = {200, 1000, 5000};
	for (const int n : sizes) {
		tests.push_back(make_test4_random_case(n));
	}

	for (const auto& tc : tests) {
		write_single_case_file(out_dir, tc);
	}

	cout << "Generated " << tests.size() << " test input files in folder: " << out_dir.string() << '\n';
	return 0;
}