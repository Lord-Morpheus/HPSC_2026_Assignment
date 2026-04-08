#include <bits/stdc++.h>
#include <omp.h>
#define ll long long
using namespace std;

struct Vector3D
{
  double x, y, z;
  Vector3D(double x, double y, double z)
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
static double norm(const Vector3D &v) { return sqrt(dot(v, v)); }

struct particle
{
  int id, contact_count = 0;
  Vector3D position;
  Vector3D velocity;
  double mass, radius;
  Vector3D force;
  particle(int id, Vector3D position, Vector3D velocity, double mass, double radius) : id(id), position(position), velocity(velocity), mass(mass), radius(radius), force(0, 0, 0) {}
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
  vector<particle> particles;
  int total_collisions = 0;
  double max_velocity = 0.0;
  double gravity_acceleration = 9.81;
  ProfileStats profile;
  void add_particle(particle &p) { particles.push_back(p); }
  int get_num_particles() { return particles.size(); }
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
    double contact_force_magnitude = max(0.0, normal_stiffness * overlap - damping_coefficient * relative_velocity);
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
      double Fn = max(0.0, normal_stiffness * overlap - damping_coefficient * relative_velocity);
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
    auto t0 = chrono::high_resolution_clock::now();
    for (auto &p : particles)
    {
      p.force = Vector3D(0, 0, 0);
    }
    auto t1 = chrono::high_resolution_clock::now();
    profile.reset_force_s += chrono::duration<double>(t1 - t0).count();

    long long pair_checks_local = 0;
    long long pair_contacts_local = 0;

    const int nthreads = omp_get_max_threads();
    vector<vector<Vector3D>> thread_forces(nthreads, vector<Vector3D>(num_particles, Vector3D(0, 0, 0)));
    vector<vector<int>> thread_contact_increments(nthreads, vector<int>(num_particles, 0));

#pragma omp parallel reduction(+ : pair_checks_local, pair_contacts_local)
    {
      const int tid = omp_get_thread_num();
      auto &local_forces = thread_forces[tid];
      auto &local_contacts = thread_contact_increments[tid];

#pragma omp for schedule(static)
      for (int i = 0; i < num_particles; i++)
      {
        for (int j = i + 1; j < num_particles; j++)
        {
          pair_checks_local++;
          ContactForceResult result = contactForce(particles[i], particles[j], normal_stiffness, damping_coefficient);
          if (result.is_contact)
          {
            local_forces[i] += result.force;
            local_forces[j] -= result.force;
            local_contacts[i]++;
            local_contacts[j]++;
            pair_contacts_local++;
          }
        }
      }
    }

    for (int t = 0; t < nthreads; t++)
    {
      for (int i = 0; i < num_particles; i++)
      {
        particles[i].force += thread_forces[t][i];
        particles[i].contact_count += thread_contact_increments[t][i];
      }
    }

    profile.pair_checks += pair_checks_local;
    profile.pair_contacts += pair_contacts_local;
    total_collisions += static_cast<int>(pair_contacts_local);

    auto t2 = chrono::high_resolution_clock::now();
    profile.pair_contact_s += chrono::duration<double>(t2 - t1).count();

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
      max_velocity = max(max_velocity, norm(p.velocity));
    }
    auto t3 = chrono::high_resolution_clock::now();
    profile.wall_and_integrate_s += chrono::duration<double>(t3 - t2).count();
    profile.steps++;
  }

  double kineticEnergy()
  {
    auto start = chrono::high_resolution_clock::now();
    double total_energy = 0.0;
    for (const auto &p : particles)
    {
      total_energy += 0.5 * p.mass * dot(p.velocity, p.velocity);
    }
    auto end = chrono::high_resolution_clock::now();
    profile.kinetic_energy_s += chrono::duration<double>(end - start).count();
    return total_energy;
  }

  double getMaxVelocity() { return max_velocity; }
  int getTotalCollisions() { return total_collisions; }
};

int run_dem_serial(const filesystem::path &testcase_dir,
                   const filesystem::path &output_dir,
                   const filesystem::path &profiling_dir,
                   const string &profiling_suffix)
{
  namespace fs = filesystem;
  if (!fs::exists(testcase_dir) || !fs::is_directory(testcase_dir))
  {
    cerr << "Error: testcases directory not found at " << testcase_dir.string() << "\n";
    return 1;
  }

  fs::create_directories(output_dir);
  fs::create_directories(profiling_dir);

  vector<fs::path> testcase_files;
  for (const auto &entry : fs::directory_iterator(testcase_dir))
  {
    if (!entry.is_regular_file())
    {
      continue;
    }
    if (entry.path().extension() != ".txt")
    {
      continue;
    }
    testcase_files.push_back(entry.path());
  }

  if (testcase_files.empty())
  {
    cerr << "Error: no .txt testcase files found in " << testcase_dir.string() << "\n";
    return 1;
  }

  vector<fs::path> n5000_testcase_files;
  for (const auto &path : testcase_files)
  {
    ifstream in(path);
    int n = 0;
    if (in >> n && n == 5000)
    {
      n5000_testcase_files.push_back(path);
    }
  }

  if (n5000_testcase_files.empty())
  {
    cerr << "Error: no testcase file with N=5000 found in " << testcase_dir.string() << "\n";
    return 1;
  }

  ProfileStats total_profile;
  auto program_start = chrono::high_resolution_clock::now();
  string last_profile_case_name = "N5000";

  for (const auto &testcase_path : n5000_testcase_files)
  {
    auto testcase_start = chrono::high_resolution_clock::now();
    ifstream in(testcase_path);
    if (!in)
    {
      cerr << "Skipping unreadable testcase file: " << testcase_path.string() << "\n";
      continue;
    }

    int num_particles = 0;
    double wall_length = 0.0;
    double wall_breadth = 0.0;
    double wall_height = 0.0;
    double time_step = 0.0;
    double normal_stiffness = 0.0;
    double damping_coefficient = 0.0;
    double gravity_input = 9.81;
    double total_time_simulated = 0.0;

    auto parse_start = chrono::high_resolution_clock::now();
    if (!(in >> num_particles))
    {
      cerr << "Skipping invalid testcase file (missing particle count): " << testcase_path.string() << "\n";
      continue;
    }
    if (!(in >> wall_length >> wall_breadth >> wall_height >> time_step >> normal_stiffness >> damping_coefficient >> gravity_input >> total_time_simulated))
    {
      cerr << "Skipping invalid testcase header: " << testcase_path.string() << "\n";
      continue;
    }

    DEM_solver solver;
    solver.set_gravity(gravity_input);

    bool read_error = false;
    for (int i = 0; i < num_particles; i++)
    {
      int id = 0;
      double px = 0.0, py = 0.0, pz = 0.0;
      double vx = 0.0, vy = 0.0, vz = 0.0;
      double mass = 0.0, radius = 0.0;
      if (!(in >> id >> px >> py >> pz >> vx >> vy >> vz >> mass >> radius))
      {
        read_error = true;
        break;
      }
      particle p(id, Vector3D(px, py, pz), Vector3D(vx, vy, vz), mass, radius);
      solver.add_particle(p);
    }

    if (read_error)
    {
      cerr << "Skipping invalid particle data in testcase: " << testcase_path.string() << "\n";
      continue;
    }
    auto parse_end = chrono::high_resolution_clock::now();
    solver.profile.input_parse_s += chrono::duration<double>(parse_end - parse_start).count();

    const fs::path output_file = output_dir / (testcase_path.stem().string() + "_result.txt");
    ofstream out(output_file);
    if (!out)
    {
      cerr << "Skipping testcase due to output write failure: " << testcase_path.string() << "\n";
      continue;
    }

    const long long steps = 1ll * (floor(total_time_simulated / time_step + 1e-9));
    for (long long step = 0; step < steps; ++step)
    {
      const double T = static_cast<double>(step) * time_step;
      solver.run_simulation(time_step, wall_length, wall_breadth, wall_height, normal_stiffness, damping_coefficient);
      double current_ke = solver.kineticEnergy();
      auto write_start = chrono::high_resolution_clock::now();
      out << fixed << setprecision(6)
          << "Time t= " << T
          << ", Total Kinetic Energy of the system: " << current_ke
          << ", Total Collisions: " << solver.getTotalCollisions()
          << ", Maximum Velocity: " << solver.getMaxVelocity() << '\n';
      for (const auto &p : solver.particles)
      {
        out << fixed << setprecision(6)
            << "Particle ID: " << p.id
            << ", Position: (" << p.position.x << ", " << p.position.y << ", " << p.position.z << ")"
            << ", Velocity: (" << p.velocity.x << ", " << p.velocity.y << ", " << p.velocity.z << ")"
            << ", Contact Count: " << p.contact_count
            << ", Kinetic Energy: " << 0.5 * p.mass * dot(p.velocity, p.velocity) << '\n';
      }
      auto write_end = chrono::high_resolution_clock::now();
      solver.profile.output_write_s += chrono::duration<double>(write_end - write_start).count();
    }

    auto testcase_end = chrono::high_resolution_clock::now();
    solver.profile.testcase_total_s += chrono::duration<double>(testcase_end - testcase_start).count();
    total_profile.add(solver.profile);
    last_profile_case_name = testcase_path.stem().string();

    cout << "Completed testcase: " << testcase_path.filename().string()
         << " -> " << output_file.string() << '\n';
  }

  auto program_end = chrono::high_resolution_clock::now();
  double program_total_s = chrono::duration<double>(program_end - program_start).count();
  const fs::path profiling_file = profiling_dir / (last_profile_case_name + "_profiling_report" + profiling_suffix + ".txt");
  ofstream profile_out(profiling_file);
  auto &p = total_profile;
  auto write_profile = [&](ostream &os)
  {
    os << fixed << setprecision(6);
    os << "=== Serial DEM Profiling Report ===\n";
    os << "Testcase runtime sum: " << p.testcase_total_s << " s\n";
    os << "Input parsing: " << p.input_parse_s << " s\n";
    os << "Force reset: " << p.reset_force_s << " s\n";
    os << "Pair contact loop: " << p.pair_contact_s << " s\n";
    os << "Wall+integration loop: " << p.wall_and_integrate_s << " s\n";
    os << "Kinetic energy calc: " << p.kinetic_energy_s << " s\n";
    os << "Simulation steps: " << p.steps << "\n";
    os << "Pair checks: " << p.pair_checks << "\n";
    os << "Pair contacts: " << p.pair_contacts << "\n";
    os << "Wall contacts: " << p.wall_contacts << "\n";

    double denom = max(program_total_s, 1e-12) - p.output_write_s;
    os << "\n--- Runtime Distribution (% of total runtime) ---\n";
    os << "Input parsing: " << 100.0 * p.input_parse_s / denom << "%\n";
    os << "Force reset: " << 100.0 * p.reset_force_s / denom << "%\n";
    os << "Pair contact loop: " << 100.0 * p.pair_contact_s / denom << "%\n";
    os << "Wall+integration loop: " << 100.0 * p.wall_and_integrate_s / denom << "%\n";
    os << "Kinetic energy calc: " << 100.0 * p.kinetic_energy_s / denom << "%\n";
  };

  write_profile(std::cout);
  if (profile_out)
  {
    write_profile(profile_out);
  }

  cout << "All testcase simulations finished. Results are in: " << output_dir.string() << '\n';
  cout << "Profiling report written to " << profiling_file.string() << "\n";
  return 0;
}

int main()
{
  namespace fs = filesystem;
  const fs::path testcase_dir = "testcases";
  const fs::path output_dir = "parallelized_simulation_results";
  const fs::path profiling_dir = "parallelized_profiling_results";
  const string profiling_suffix = "";
  return run_dem_serial(testcase_dir, output_dir, profiling_dir, profiling_suffix);
}
