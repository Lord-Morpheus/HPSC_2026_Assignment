#pragma once

#include <algorithm>
#include <chrono>
#include <cmath>
#include <vector>

struct Vector3D
{
	double x, y, z;
	Vector3D(double x = 0.0, double y = 0.0, double z = 0.0)
	{
		this->x = x;
		this->y = y;
		this->z = z;
	}
	Vector3D operator+(const Vector3D &v) const { return Vector3D(x + v.x, y + v.y, z + v.z); }
	Vector3D operator-(const Vector3D &v) const { return Vector3D(x - v.x, y - v.y, z - v.z); }
	Vector3D operator*(double scalar) const { return Vector3D(x * scalar, y * scalar, z * scalar); }
	Vector3D operator+=(const Vector3D &v)
	{
		x += v.x;
		y += v.y;
		z += v.z;
		return *this;
	}
	Vector3D operator-=(const Vector3D &v)
	{
		x -= v.x;
		y -= v.y;
		z -= v.z;
		return *this;
	}
	bool operator==(const Vector3D &v) const { return x == v.x && y == v.y && z == v.z; }
};

static double dot(const Vector3D &v1, const Vector3D &v2) { return v1.x * v2.x + v1.y * v2.y + v1.z * v2.z; }
static double norm(const Vector3D &v) { return std::sqrt(dot(v, v)); }

struct particle
{
	int id, contact_count = 0;
	Vector3D position;
	Vector3D velocity;
	double mass, radius;
	Vector3D force;
	particle(int id = 0, Vector3D position = Vector3D(), Vector3D velocity = Vector3D(), double mass = 0.0, double radius = 0.0)
		: id(id), position(position), velocity(velocity), mass(mass), radius(radius), force(0, 0, 0) {}
};

struct ContactForceResult
{
	Vector3D force;
	bool is_contact;
};

struct ProfileStats
{
	double reset_force_s = 0.0;
	double pair_contact_s = 0.0;
	double wall_and_integrate_s = 0.0;
	double kinetic_energy_s = 0.0;
	double output_write_s = 0.0;
	double input_parse_s = 0.0;
	double testcase_total_s = 0.0;
	long long pair_checks = 0;
	long long pair_contacts = 0;
	long long wall_contacts = 0;
	long long steps = 0;

	void add(const ProfileStats &other)
	{
		reset_force_s += other.reset_force_s;
		pair_contact_s += other.pair_contact_s;
		wall_and_integrate_s += other.wall_and_integrate_s;
		kinetic_energy_s += other.kinetic_energy_s;
		output_write_s += other.output_write_s;
		input_parse_s += other.input_parse_s;
		testcase_total_s += other.testcase_total_s;
		pair_checks += other.pair_checks;
		pair_contacts += other.pair_contacts;
		wall_contacts += other.wall_contacts;
		steps += other.steps;
	}
};

class DEM_solver
{
public:
	std::vector<particle> particles;
	int total_collisions = 0;
	double max_velocity = 0.0;
	double gravity_acceleration = 9.81;
	ProfileStats profile;

	void add_particle(particle &p) { particles.push_back(p); }
	int get_num_particles() { return static_cast<int>(particles.size()); }
	void set_gravity(double g_input) { gravity_acceleration = g_input; }

	ContactForceResult contactForce(const particle &p1, const particle &p2, double normal_stiffness, double damping_coefficient)
	{
		Vector3D distance_vector = p2.position - p1.position;
		double distance = norm(distance_vector);
		double overlap = p1.radius + p2.radius - distance;

		if (overlap <= 0)
			return {Vector3D(0, 0, 0), false};

		Vector3D direction = distance_vector * (1.0 / (distance + 1e-9));
		double relative_velocity = dot(p2.velocity - p1.velocity, direction);
		double contact_force_magnitude = std::max(0.0, normal_stiffness * overlap - damping_coefficient * relative_velocity);
		return {direction * contact_force_magnitude, true};
	}

	Vector3D gravityForce(const particle &p) { return Vector3D(0, -gravity_acceleration * p.mass, 0); }

	ContactForceResult wallForce(const particle &p, double wall_length, double wall_breadth, double wall_height, double normal_stiffness, double damping_coefficient)
	{
		Vector3D force(0, 0, 0);

		auto applyForce = [&](double overlap, double relative_velocity, const Vector3D &direction)
		{
			if (overlap <= 0)
				return;
			double Fn = std::max(0.0, normal_stiffness * overlap - damping_coefficient * relative_velocity);
			force += direction * Fn;
		};

		applyForce(p.radius - p.position.x, p.velocity.x, Vector3D(1, 0, 0));
		applyForce(p.position.x + p.radius - wall_length, -p.velocity.x, Vector3D(-1, 0, 0));
		applyForce(p.radius - p.position.y, p.velocity.y, Vector3D(0, 1, 0));
		applyForce(p.position.y + p.radius - wall_breadth, -p.velocity.y, Vector3D(0, -1, 0));
		applyForce(p.radius - p.position.z, p.velocity.z, Vector3D(0, 0, 1));
		applyForce(p.position.z + p.radius - wall_height, -p.velocity.z, Vector3D(0, 0, -1));

		if (force == Vector3D(0, 0, 0))
		{
			return {force, false};
		}
		return {force, true};
	}

	void run_simulation(double time_step, double wall_length, double wall_breadth, double wall_height, double normal_stiffness, double damping_coefficient)
	{
		int num_particles = get_num_particles();
		auto t0 = std::chrono::high_resolution_clock::now();
		for (auto &p : particles)
		{
			p.force = Vector3D(0, 0, 0);
		}
		auto t1 = std::chrono::high_resolution_clock::now();
		profile.reset_force_s += std::chrono::duration<double>(t1 - t0).count();

		for (int i = 0; i < num_particles; i++)
		{
			for (int j = i + 1; j < num_particles; j++)
			{
				profile.pair_checks++;
				ContactForceResult result = contactForce(particles[i], particles[j], normal_stiffness, damping_coefficient);
				if (result.is_contact)
				{
					particles[i].force += result.force;
					particles[j].force -= result.force;
					particles[i].contact_count++, particles[j].contact_count++;
					total_collisions++;
					profile.pair_contacts++;
				}
			}
		}
		auto t2 = std::chrono::high_resolution_clock::now();
		profile.pair_contact_s += std::chrono::duration<double>(t2 - t1).count();

		for (auto &p : particles)
		{
			p.force += gravityForce(p);
			ContactForceResult wall_result = wallForce(p, wall_length, wall_breadth, wall_height, normal_stiffness, damping_coefficient);
			if (wall_result.is_contact)
			{
				p.force += wall_result.force;
				p.contact_count++;
				total_collisions++;
				profile.wall_contacts++;
			}
			Vector3D acceleration = p.force * (1.0 / p.mass);
			p.velocity += acceleration * time_step;
			p.position += p.velocity * time_step;
			p.force = Vector3D(0, 0, 0);
			max_velocity = std::max(max_velocity, norm(p.velocity));
		}
		auto t3 = std::chrono::high_resolution_clock::now();
		profile.wall_and_integrate_s += std::chrono::duration<double>(t3 - t2).count();
		profile.steps++;
	}

	double kineticEnergy()
	{
		auto start = std::chrono::high_resolution_clock::now();
		double total_energy = 0.0;
		for (const auto &p : particles)
		{
			total_energy += 0.5 * p.mass * dot(p.velocity, p.velocity);
		}
		auto end = std::chrono::high_resolution_clock::now();
		profile.kinetic_energy_s += std::chrono::duration<double>(end - start).count();
		return total_energy;
	}

	double getMaxVelocity() { return max_velocity; }
	int getTotalCollisions() { return total_collisions; }
};

