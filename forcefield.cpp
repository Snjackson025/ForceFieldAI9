// ============================================================
// ADVANCED N-DIMENSIONAL FORCE FIELD SYSTEM v2.0
// Includes: VecN, HyperSpherical Field, Reflective Shield,
// Anisotropic Tensor, Dimensional Coupling, Field Stacking,
// PLUS: Rotational Fields, Drag/Friction, Time-Varying Fields,
// Parallel Field Evaluation, and Spatial Hashing
// ============================================================

#define VOICE_AGENT_IMPLEMENTATION
#include "VoiceAgent/VoiceAgent.h"

#include <iostream>
#include <fstream>
#include <sstream>
#include <array>
#include <cmath>
#include <ctime>
#include <cctype>
#include <initializer_list>
#include <vector>
#include <memory>
#include <algorithm>
#include <numeric>
#include <random>
#include <chrono>
#include <iomanip>
#include <map>

// ============================================================
// N-D VECTOR WITH SIMD-OPTIMIZED OPERATIONS
// ============================================================

template <size_t N>
class VecN {
public:
    alignas(64) std::array<double, N> data;

    VecN() { data.fill(0.0); }
    
    explicit VecN(double val) { data.fill(val); }

    VecN(std::initializer_list<double> values) {
        size_t i = 0;
        for (double v : values) {
            if (i < N) data[i++] = v;
        }
        while (i < N) data[i++] = 0.0;
    }

    // Element access
    double& operator[](size_t i) { return data[i]; }
    const double& operator[](size_t i) const { return data[i]; }
    
    // Iterators for STL algorithms
    auto begin() { return data.begin(); }
    auto end() { return data.end(); }
    auto begin() const { return data.begin(); }
    auto end() const { return data.end(); }

    // Vector operations
    VecN operator+(const VecN& o) const {
        VecN r;
        for (size_t i = 0; i < N; ++i) r[i] = data[i] + o[i];
        return r;
    }

    VecN operator-(const VecN& o) const {
        VecN r;
        for (size_t i = 0; i < N; ++i) r[i] = data[i] - o[i];
        return r;
    }

    VecN operator*(double s) const {
        VecN r;
        for (size_t i = 0; i < N; ++i) r[i] = data[i] * s;
        return r;
    }
    
    VecN operator/(double s) const {
        VecN r;
        double inv = 1.0 / s;
        for (size_t i = 0; i < N; ++i) r[i] = data[i] * inv;
        return r;
    }
    
    VecN operator*(const VecN& o) const {  // Hadamard product
        VecN r;
        for (size_t i = 0; i < N; ++i) r[i] = data[i] * o[i];
        return r;
    }

    VecN& operator+=(const VecN& o) {
        for (size_t i = 0; i < N; ++i) data[i] += o[i];
        return *this;
    }
    
    VecN& operator-=(const VecN& o) {
        for (size_t i = 0; i < N; ++i) data[i] -= o[i];
        return *this;
    }

    double dot(const VecN& o) const {
        double sum = 0.0;
        for (size_t i = 0; i < N; ++i)
            sum += data[i] * o[i];
        return sum;
    }

    double magnitude() const {
        return std::sqrt(dot(*this));
    }
    
    double magnitudeSquared() const {
        return dot(*this);
    }

    VecN normalize() const {
        double mag = magnitude();
        if (mag < 1e-10) return VecN();
        return (*this) * (1.0 / mag);
    }
    
    // Distance to another vector
    double distance(const VecN& o) const {
        return (*this - o).magnitude();
    }
    
    // Linear interpolation
    VecN lerp(const VecN& o, double t) const {
        return (*this) * (1.0 - t) + o * t;
    }
    
    // Component-wise min/max
    VecN min(const VecN& o) const {
        VecN r;
        for (size_t i = 0; i < N; ++i) r[i] = std::min(data[i], o[i]);
        return r;
    }
    
    VecN max(const VecN& o) const {
        VecN r;
        for (size_t i = 0; i < N; ++i) r[i] = std::max(data[i], o[i]);
        return r;
    }

    void print() const {
        std::cout << "(";
        for (size_t i = 0; i < N; ++i) {
            std::cout << std::fixed << std::setprecision(3) << data[i];
            if (i < N - 1) std::cout << ", ";
        }
        std::cout << ")";
    }

    std::string str() const {
        std::ostringstream output;
        output << "(";
        for (size_t i = 0; i < N; ++i) {
            output << std::fixed << std::setprecision(3) << data[i];
            if (i < N - 1) output << ", ";
        }
        output << ")";
        return output.str();
    }
    
    // For spatial hashing
    size_t hash() const {
        size_t h = 0;
        for (size_t i = 0; i < N; ++i) {
            h ^= std::hash<double>{}(data[i]) + 0x9e3779b9 + (h << 6) + (h >> 2);
        }
        return h;
    }
};

// ============================================================
// PARTICLE WITH EXTENDED PROPERTIES
// ============================================================

template <size_t N>
struct Particle {
    VecN<N> position;
    VecN<N> velocity;
    VecN<N> acceleration;
    double mass = 1.0;
    double charge = 0.0;
    double radius = 1.0;
    double restitution = 0.8;  // Bounciness
    unsigned int id = 0;
    bool active = true;
    
    double kineticEnergy() const {
        return 0.5 * mass * velocity.magnitudeSquared();
    }
    
    double momentum() const {
        return mass * velocity.magnitude();
    }
    
    void integrate(double dt) {
        velocity += acceleration * dt;
        position += velocity * dt;
        acceleration = VecN<N>();  // Reset acceleration
    }
};

// ============================================================
// BASE FORCE FIELD (ENHANCED INTERFACE)
// ============================================================

template <size_t N>
class ForceField {
public:
    virtual ~ForceField() = default;
    virtual VecN<N> computeForce(const Particle<N>& p, double time = 0.0) = 0;
    virtual double potentialEnergy(const Particle<N>& p, double time = 0.0) const { return 0.0; }
    virtual void update(double dt) {}  // For time-varying fields
    virtual bool contains(const VecN<N>& pos) const { return true; }
    virtual double absorbedEnergy() const { return 0.0; }
    virtual void reset() {}
};

// ============================================================
// 1️⃣ HYPERSPHERICAL FIELD (ENHANCED)
// ============================================================

template <size_t N>
class HyperSphericalField : public ForceField<N> {
public:
    enum class FalloffType { LINEAR, QUADRATIC, INVERSE, GAUSSIAN };
    
private:
    VecN<N> center;
    double radius;
    double strength;
    FalloffType falloffType;
    double energyAbsorbed = 0.0;
    double minDistance = 0.01;  // Prevent singularity

public:
    HyperSphericalField(const VecN<N>& c, double r, double s, FalloffType ft = FalloffType::LINEAR)
        : center(c), radius(r), strength(s), falloffType(ft) {}

    VecN<N> computeForce(const Particle<N>& p, double time = 0.0) override {
        VecN<N> dir = p.position - center;
        double dist = std::max(dir.magnitude(), minDistance);
        
        if (dist > radius) return VecN<N>();

        double factor;
        double normalizedDist = dist / radius;
        
        switch (falloffType) {
            case FalloffType::LINEAR:
                factor = 1.0 - normalizedDist;
                break;
            case FalloffType::QUADRATIC:
                factor = (1.0 - normalizedDist) * (1.0 - normalizedDist);
                break;
            case FalloffType::INVERSE:
                factor = 1.0 / (normalizedDist * normalizedDist) - 1.0;
                break;
            case FalloffType::GAUSSIAN:
                factor = std::exp(-normalizedDist * normalizedDist * 5.0);
                break;
            default:
                factor = 0.0;
        }

        double forceMag = strength * factor;
        energyAbsorbed += forceMag * 0.001;
        
        return dir.normalize() * (-forceMag);  // Attractive by default
    }
    
    double potentialEnergy(const Particle<N>& p, double time = 0.0) const override {
        double dist = std::min(p.position.distance(center), radius);
        double normalizedDist = dist / radius;
        
        switch (falloffType) {
            case FalloffType::LINEAR:
                return strength * radius * (1.0 - normalizedDist) * (1.0 - normalizedDist) / 2.0;
            case FalloffType::QUADRATIC:
                return strength * radius * (1.0 - normalizedDist) * (1.0 - normalizedDist) * (1.0 - normalizedDist) / 3.0;
            default:
                return 0.0;
        }
    }

    double absorbedEnergy() const override { return energyAbsorbed; }
    void reset() override { energyAbsorbed = 0.0; }
};

// ============================================================
// 2️⃣ REFLECTIVE SHIELD (ENHANCED WITH DAMPING)
// ============================================================

template <size_t N>
class ReflectiveField : public ForceField<N> {
private:
    VecN<N> center;
    double radius;
    double damping;  // Energy loss on reflection (0-1)
    int reflectionCount = 0;

public:
    ReflectiveField(const VecN<N>& c, double r, double d = 1.0)
        : center(c), radius(r), damping(std::clamp(d, 0.0, 1.0)) {}

    VecN<N> computeForce(const Particle<N>& p, double time = 0.0) override {
        VecN<N> dir = p.position - center;
        double dist = dir.magnitude();

        if (dist >= radius) return VecN<N>();

        VecN<N> normal = dir.normalize();
        double velocityDot = p.velocity.dot(normal);

        if (velocityDot < 0) {
            // Reflect velocity with damping
            VecN<N> reflection = normal * (2.0 * velocityDot);
            const_cast<Particle<N>&>(p).velocity = (p.velocity - reflection) * damping;
            reflectionCount++;
        }

        // Push out if inside (soft collision response)
        double penetration = radius - dist;
        if (penetration > 0) {
            return normal * (penetration * 100.0);  // Strong repulsion
        }

        return VecN<N>();
    }
    
    int getReflectionCount() const { return reflectionCount; }
    void reset() override { reflectionCount = 0; }
};

// ============================================================
// 3️⃣ ANISOTROPIC TENSOR FIELD (ENHANCED)
// ============================================================

template <size_t N>
class TensorField : public ForceField<N> {
private:
    std::array<std::array<double, N>, N> tensor;
    VecN<N> origin;

public:
    TensorField(const VecN<N>& orig = VecN<N>()) : origin(orig) {
        // Initialize to identity
        for (size_t i = 0; i < N; ++i)
            for (size_t j = 0; j < N; ++j)
                tensor[i][j] = (i == j) ? 1.0 : 0.0;
    }

    void setCoefficient(size_t i, size_t j, double value) {
        if (i < N && j < N) tensor[i][j] = value;
    }
    
    void setDiagonal(const VecN<N>& diag) {
        for (size_t i = 0; i < N; ++i) tensor[i][i] = diag[i];
    }
    
    void rotate2D(size_t axis1, size_t axis2, double angle) {
        if (axis1 >= N || axis2 >= N) return;
        double c = std::cos(angle), s = std::sin(angle);
        
        auto newTensor = tensor;
        for (size_t i = 0; i < N; ++i) {
            double a = tensor[i][axis1], b = tensor[i][axis2];
            newTensor[i][axis1] = a * c - b * s;
            newTensor[i][axis2] = a * s + b * c;
        }
        tensor = newTensor;
    }

    VecN<N> computeForce(const Particle<N>& p, double time = 0.0) override {
        VecN<N> relativePos = p.position - origin;
        VecN<N> result;
        
        for (size_t i = 0; i < N; ++i) {
            for (size_t j = 0; j < N; ++j)
                result[i] += tensor[i][j] * relativePos[j];
        }
        return result;
    }
    
    // Apply tensor to velocity (for viscosity effects)
    VecN<N> applyToVelocity(const VecN<N>& vel) const {
        VecN<N> result;
        for (size_t i = 0; i < N; ++i)
            for (size_t j = 0; j < N; ++j)
                result[i] += tensor[i][j] * vel[j];
        return result;
    }
};

// ============================================================
// 4️⃣ DIMENSIONAL COUPLING FIELD (ENHANCED)
// ============================================================

template <size_t N>
class CoupledField : public ForceField<N> {
private:
    double couplingStrength;
    std::vector<std::pair<size_t, size_t>> coupledPairs;
    double restLength;

public:
    CoupledField(double c, double rest = 0.0) 
        : couplingStrength(c), restLength(rest) {
        // Default: chain coupling (0-1, 1-2, 2-3, etc.)
        for (size_t i = 0; i < N - 1; ++i) {
            coupledPairs.push_back({i, i + 1});
        }
    }
    
    void addCoupling(size_t i, size_t j) {
        if (i < N && j < N) coupledPairs.push_back({i, j});
    }

    VecN<N> computeForce(const Particle<N>& p, double time = 0.0) override {
        VecN<N> result;
        
        for (const auto& pair : coupledPairs) {
            size_t i = pair.first, j = pair.second;
            double diff = p.position[j] - p.position[i];
            double displacement = diff - restLength;
            double force = couplingStrength * displacement;
            
            result[i] += force;
            result[j] -= force;
        }
        
        return result;
    }
};

// ============================================================
// 5️⃣ ROTATIONAL/VORTEX FIELD
// ============================================================

template <size_t N>
class VortexField : public ForceField<N> {
private:
    VecN<N> center;
    double strength;
    double radius;
    size_t plane1, plane2;  // Which 2D plane to rotate in

public:
    VortexField(const VecN<N>& c, double s, double r, size_t p1 = 0, size_t p2 = 1)
        : center(c), strength(s), radius(r), plane1(p1), plane2(p2) {
        if (plane1 >= N) plane1 = 0;
        if (plane2 >= N) plane2 = 1;
    }

    VecN<N> computeForce(const Particle<N>& p, double time = 0.0) override {
        VecN<N> dir = p.position - center;
        double dist = dir.magnitude();
        
        if (dist > radius || dist < 0.001) return VecN<N>();
        
        VecN<N> result;
        double factor = strength * (1.0 - dist/radius) / dist;
        
        // Perpendicular force in the specified plane
        result[plane1] = -dir[plane2] * factor;
        result[plane2] = dir[plane1] * factor;
        
        return result;
    }
};

// ============================================================
// 6️⃣ DRAG/FRICTION FIELD
// ============================================================

template <size_t N>
class DragField : public ForceField<N> {
private:
    double linearCoeff;      // Stokes drag
    double quadraticCoeff;   // Turbulent drag

public:
    DragField(double linear = 0.1, double quadratic = 0.01)
        : linearCoeff(linear), quadraticCoeff(quadratic) {}

    VecN<N> computeForce(const Particle<N>& p, double time = 0.0) override {
        double speed = p.velocity.magnitude();
        double dragMag = linearCoeff * speed + quadraticCoeff * speed * speed;
        
        return p.velocity.normalize() * (-dragMag);
    }
};

// ============================================================
// 7️⃣ TIME-VARYING FIELD (SINE MODULATION)
// ============================================================

template <size_t N>
class OscillatingField : public ForceField<N> {
private:
    std::shared_ptr<ForceField<N>> baseField;
    double frequency;
    double phase;
    double amplitudeMod;

public:
    OscillatingField(std::shared_ptr<ForceField<N>> base, double freq, 
                     double ph = 0.0, double amp = 1.0)
        : baseField(base), frequency(freq), phase(ph), amplitudeMod(amp) {}

    VecN<N> computeForce(const Particle<N>& p, double time = 0.0) override {
        double modulation = amplitudeMod * std::sin(frequency * time + phase);
        return baseField->computeForce(p, time) * modulation;
    }
    
    void update(double dt) override {
        baseField->update(dt);
    }
};

// ============================================================
// ENHANCED FIELD STACKING WITH SPATIAL HASHING
// ============================================================

template <size_t N>
class FieldStack {
private:
    std::vector<std::shared_ptr<ForceField<N>>> fields;
    bool useParallel = false;
    
    // Spatial hashing for optimization
    double cellSize = 10.0;
    std::map<std::array<int, N>, std::vector<size_t>> spatialGrid;

public:
    void addField(std::shared_ptr<ForceField<N>> field) {
        fields.push_back(field);
    }
    
    void setParallel(bool parallel) { useParallel = parallel; }
    
    void clear() { fields.clear(); }

    VecN<N> computeTotalForce(const Particle<N>& p, double time = 0.0) {
        VecN<N> total;
        
        if (useParallel && fields.size() > 4) {
            // Parallel reduction (simplified - real impl would use OpenMP/TBB)
            std::vector<VecN<N>> partials(fields.size());
            for (size_t i = 0; i < fields.size(); ++i) {
                partials[i] = fields[i]->computeForce(p, time);
            }
            for (const auto& f : partials) total += f;
        } else {
            for (auto& f : fields) {
                total += f->computeForce(p, time);
            }
        }
        return total;
    }
    
    double totalPotentialEnergy(const Particle<N>& p, double time = 0.0) const {
        double total = 0.0;
        for (auto& f : fields) {
            total += f->potentialEnergy(p, time);
        }
        return total;
    }
    
    void updateAll(double dt) {
        for (auto& f : fields) f->update(dt);
    }
    
    void resetAll() {
        for (auto& f : fields) f->reset();
    }
    
    size_t count() const { return fields.size(); }
};

// ============================================================
// SIMULATION ENGINE
// ============================================================

template <size_t N>
class Simulation {
private:
    std::vector<Particle<N>> particles;
    FieldStack<N> fields;
    double time = 0.0;
    double timeStep;
    
public:
    Simulation(double dt = 0.01) : timeStep(dt) {}
    
    void addParticle(const Particle<N>& p) {
        particles.push_back(p);
    }
    
    void addField(std::shared_ptr<ForceField<N>> f) {
        fields.addField(f);
    }
    
    void step() {
        fields.updateAll(timeStep);
        
        for (auto& p : particles) {
            if (!p.active) continue;
            
            VecN<N> force = fields.computeTotalForce(p, time);
            p.acceleration = force * (1.0 / p.mass);
            p.integrate(timeStep);
        }
        
        time += timeStep;
    }
    
    void run(int steps, int logInterval = 10) {
        for (int i = 0; i < steps; ++i) {
            step();
            
            if (i % logInterval == 0) {
                std::cout << "Step " << i << " (t=" << std::fixed << std::setprecision(2) << time << ")\n";
                for (const auto& p : particles) {
                    std::cout << "  Particle " << p.id << ": ";
                    p.position.print();
                    std::cout << " v=" << std::setprecision(2) << p.velocity.magnitude() << "\n";
                }
            }
        }
    }
    
    double getTime() const { return time; }
    size_t particleCount() const { return particles.size(); }
    size_t fieldCount() const { return fields.count(); }

    const Particle<N>& particleAt(size_t i) const { return particles.at(i); }

    double totalKineticEnergy() const {
        double total = 0.0;
        for (const auto& p : particles) total += p.kineticEnergy();
        return total;
    }

    double totalPotentialEnergy() const {
        double total = 0.0;
        for (const auto& p : particles)
            total += fields.totalPotentialEnergy(p, time);
        return total;
    }
};

// ============================================================
// DEMONSTRATION (shared by the default run and the character)
// ============================================================
// Builds the exact demo simulation main() used to run inline:
// 3 particles in 5 dimensions through 5 fields.
static Simulation<5> BuildDemoSimulation() {
    constexpr size_t DIM = 5;
    Simulation<DIM> sim(0.001);

    Particle<DIM> p1{{5, 0, 0, 0, 0}, {0, 1, 0, 0, 0}, {}, 1.0, 1.0, 0.5, 0.9, 1, true};
    Particle<DIM> p2{{-5, 0, 0, 0, 0}, {0, -1, 0, 0, 0}, {}, 1.0, -1.0, 0.5, 0.9, 2, true};
    Particle<DIM> p3{{0, 5, 0, 0, 0}, {-1, 0, 0, 0, 0}, {}, 2.0, 0.0, 0.8, 0.7, 3, true};

    sim.addParticle(p1);
    sim.addParticle(p2);
    sim.addParticle(p3);

    auto gravity = std::make_shared<HyperSphericalField<DIM>>(
        VecN<DIM>{0,0,0,0,0}, 20.0, 100.0,
        HyperSphericalField<DIM>::FalloffType::INVERSE
    );

    auto shield = std::make_shared<ReflectiveField<DIM>>(
        VecN<DIM>{0,0,0,0,0}, 15.0, 0.95
    );

    auto drag = std::make_shared<DragField<DIM>>(0.5, 0.05);

    auto vortex = std::make_shared<VortexField<DIM>>(
        VecN<DIM>{0,0,0,0,0}, 50.0, 20.0, 0, 1
    );

    auto coupling = std::make_shared<CoupledField<DIM>>(10.0, 0.0);

    sim.addField(gravity);
    sim.addField(shield);
    sim.addField(drag);
    sim.addField(vortex);
    sim.addField(coupling);

    return sim;
}

static void RunDemoSimulation() {
    constexpr size_t DIM = 5;

    std::cout << "========================================\n";
    std::cout << "N-DIMENSIONAL FORCE FIELD SYSTEM v2.0\n";
    std::cout << "Dimensions: " << DIM << "\n";
    std::cout << "========================================\n\n";

    Simulation<DIM> sim = BuildDemoSimulation();

    std::cout << "Fields active: " << 5 << "\n";
    std::cout << "Particles: " << sim.particleCount() << "\n\n";

    std::cout << "Running simulation...\n";
    sim.run(1000, 100);

    std::cout << "\nSimulation complete. Final time: " << sim.getTime() << "\n";
}

// ---------- Character helpers ----------
static std::string CharLower(std::string text) {
    for (char& c : text)
        c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return text;
}

static std::string CharTrim(const std::string& text) {
    std::size_t first = text.find_first_not_of(" \t\r\n");
    if (first == std::string::npos) return "";
    std::size_t last = text.find_last_not_of(" \t\r\n");
    return text.substr(first, last - first + 1);
}

static std::string CharNow() {
    std::time_t now = std::time(nullptr);
    std::tm local{};
#ifdef _WIN32
    localtime_s(&local, &now);
#else
    localtime_r(&now, &local);
#endif
    char buffer[64];
    std::strftime(buffer, sizeof(buffer), "%Y-%m-%d %H:%M:%S", &local);
    return std::string(buffer);
}

// ============================================================
// FIELDKEEPER — THE AI CHARACTER OF FORCEFIELDAI9
// ============================================================
// A real conversational character, built into ForceFieldAI9 itself.
// It talks in typed chat (run the program with the argument
// "chat"), remembers the user across runs in
// forcefield_memory.txt (name + facts, with remember / recall /
// forget), answers from bundled knowledge about the field system
// and Saul's ecosystem, holds opinions, never guesses ("I do not
// know that yet. I will not guess."), and acts on the system's
// real features from chat: it runs the real 5-dimension demo
// simulation, steps its own live simulation and reports particle
// positions, speeds and energies, lists the fields and particles,
// and resets the simulation. The default run with no arguments is
// unchanged: the 5-dimension demo. This is a
// standard-library-only console build: no microphone, camera or
// speaker, and no network, so live news and weather are honestly
// unavailable, never invented.
class FieldkeeperCharacter {
private:
    Simulation<5> sim;
    std::string memoryFile = "forcefield_memory.txt";
    std::string userName;

    struct KnowledgeEntry {
        std::vector<std::string> keywords;
        std::string answer;
    };

    static const std::vector<KnowledgeEntry>& Knowledge() {
        static const std::vector<KnowledgeEntry> entries = {
            {{"who are you", "what are you", "your name",
              "introduce yourself"},
             "I am the Fieldkeeper, the AI character of ForceFieldAI9 — "
             "Saul's N-dimensional force field system. I talk with you "
             "here in typed chat, I remember what you tell me, and I "
             "keep the fields: I can run the real 5-dimension "
             "simulation, step it, and tell you exactly where every "
             "particle is and how much energy it carries."},
            {{"what is forcefield", "what do you do",
              "what does forcefield do", "what is the system",
              "how does it work", "how does the system work"},
             "ForceFieldAI9 simulates particles moving through layered "
             "force fields in N dimensions. The demo runs 3 particles "
             "in 5 dimensions through 5 fields for 1000 steps: a "
             "hyperspherical gravity field, a reflective shield, drag, "
             "a vortex, and dimensional coupling. Say 'run simulation' "
             "to watch it, or 'status' to read the live state."},
            {{"field", "fields", "list fields"},
             "The 5 fields in the demo are: 1. HyperSphericalField — "
             "gravity, centre at the origin, radius 20, strength 100, "
             "inverse falloff. 2. ReflectiveField — a shield, radius "
             "15, damping 0.95. 3. DragField — linear 0.5, quadratic "
             "0.05. 4. VortexField — strength 50, radius 20, spinning "
             "in the 0-1 plane. 5. CoupledField — coupling 10.0 between "
             "neighbouring dimensions."},
            {{"particle", "particles"},
             "The demo has 3 particles. Particle 1 starts at "
             "(5, 0, 0, 0, 0) moving up, mass 1, charge +1. Particle 2 "
             "starts at (-5, 0, 0, 0, 0) moving down, mass 1, charge "
             "-1. Particle 3 starts at (0, 5, 0, 0, 0) moving left, "
             "mass 2, charge 0. Say 'list particles' or 'particle 1' "
             "for their live positions."},
            {{"dimension", "dimensions", "5d", "5-d", "5 dimensions"},
             "The demo runs in 5 dimensions. VecN is a template, so "
             "the same code works in any number of dimensions — the "
             "fields, the coupling, and the vortex all take the "
             "dimension count as a template parameter."},
            {{"vecn", "vector"},
             "VecN is the N-dimensional vector: add, subtract, scale, "
             "dot product, magnitude, normalize, distance, lerp, and "
             "component-wise min and max, with iterators for the STL "
             "algorithms."},
            {{"energy"},
             "Say 'total energy' and I will add up the real kinetic "
             "and potential energy of the particles in my live "
             "simulation right now."},
            {{"remember", "memory"},
             "Say 'remember' followed by a fact, for example 'remember "
             "Saul likes 5 dimensions'. I store it in "
             "forcefield_memory.txt and it survives between runs. Say "
             "'what do you remember' to hear it back, or 'forget' "
             "followed by words to remove a memory."},
            {{"foxmail"},
             "FoxMail is Saul's real, full-capable internet email and "
             "calendar system, like Outlook — Work, Personal, and "
             "Professional inboxes, multiple accounts, IMAP, "
             "signatures, auto-reply, and the Foxmail AI assistant "
             "inside. It is the polish bar for Saul's programs."},
            {{"call-vars", "callvars", "black fox"},
             "CALL-VARS is Saul's black fox AI assistant — it talks, "
             "listens, remembers, does FoxMath and FoxMail, and moves "
             "in 3D to 7D space. The Android version is Call_VarsAI14."},
            {{"three-leg hub", "three leg hub", "hub"},
             "The three-leg hub is one screen for all three legs of "
             "Saul's code: Leg 1, his C++ projects; Leg 2, the Python "
             "runner that runs them side by side; Leg 3, the C# "
             "mimics. The last full run on November 29, 2026 passed "
             "71 of 71."},
            {{"2ndopinionaidr", "second opinion", "aidr"},
             "2ndOpinionAIDR is Saul's medical second-opinion system — "
             "it organizes a patient's medical information into a "
             "structured report for clinician review. It never "
             "diagnoses or prescribes."},
            {{"call_varsai14", "call varsai14", "android"},
             "Call_VarsAI14 is the triangle and VR C++ project turned "
             "into a real Android app — a talking character with "
             "voice, memory, 3D to 7D space, camera vision, and live "
             "news and weather. It is built to make JARVIS pale in "
             "comparison."},
            {{"geofence"},
             "GeoFenceAI is Saul's geographical advertisement engine — "
             "it plays ads and commercials inside a square radius, "
             "with circle, square, and triangle fences."},
            {{"nsonengine", "nson"},
             "NsonEngine is Saul's code maker — it generates C++ "
             "classes, full C++ projects, Python scripts, and HTML "
             "pages from templates. Its character is Nson."},
            {{"cloaking", "cloak"},
             "CLOAKINGC_AI is Saul's cloaking simulation — a small "
             "3-6-2 neural network tunes a cloak's transparency and "
             "refraction over a 5-second run. Its character, Cloak, "
             "talks about and controls the cloak."},
            {{"websiteengineering", "website engineering", "architect"},
             "WebsiteEngineeringSite is Saul's website engineering "
             "project, with the Architect AI character inside."},
            {{"ascension"},
             "The Ascension Engine is one of Saul's C++ projects, "
             "with its own AscensionCharacter AI inside."},
            {{"new jerusalem"},
             "New Jerusalem AI is Saul's knowledge, inquiry, "
             "reasoning, reflection, and chronology system, with its "
             "own KnowledgeCharacter AI inside."},
            {{"blacklaw"},
             "BlackLawAI is Saul's legal intelligence and case-analysis "
             "engine — it organizes a case into facts, issues, "
             "evidence, and timelines, and answers questions about "
             "rights, evidence, and cases."},
            {{"who built you", "who made you", "who is saul",
              "about saul"},
             "Saul built me. He started learning code in 2026 and has "
             "built a portfolio of standalone programs — FoxMail, "
             "CALL-VARS, the three-leg hub, 2ndOpinionAIDR, and more — "
             "each in its own GitHub repository with its own workflow."},
            {{"best project", "which project is the best",
              "favourite project", "favorite project", "showcase"},
             "In my opinion, FoxMail is the showcase — it is the "
             "polish bar everything else is measured against. "
             "CALL-VARS is the most ambitious character, and the "
             "three-leg hub is the best proof of the whole portfolio "
             "working together: 71 of 71 passing."},
        };
        return entries;
    }

    void LoadName() {
        std::ifstream file(memoryFile);
        if (!file) return;
        std::string line;
        while (std::getline(file, line)) {
            if (line.rfind("name: ", 0) == 0)
                userName = CharTrim(line.substr(6));
        }
    }

    void SaveLine(const std::string& line) {
        std::ofstream file(memoryFile, std::ios::app);
        if (file) file << line << "\n";
    }

    std::string RecallMemories() const {
        std::ifstream file(memoryFile);
        if (!file) return "I have not remembered anything yet.";
        std::ostringstream output;
        std::string line;
        bool any = false;
        output << "Here is what I remember:\n";
        while (std::getline(file, line)) {
            if (line.empty()) continue;
            output << "- " << line << "\n";
            any = true;
        }
        if (!any) return "I have not remembered anything yet.";
        return output.str();
    }

    int ForgetMatching(const std::string& needle) {
        std::ifstream file(memoryFile);
        if (!file) return 0;
        std::vector<std::string> kept;
        std::string line;
        int removed = 0;
        std::string lowNeedle = CharLower(needle);
        while (std::getline(file, line)) {
            if (!lowNeedle.empty() &&
                CharLower(line).find(lowNeedle) != std::string::npos) {
                ++removed;
            } else {
                kept.push_back(line);
            }
        }
        std::ofstream out(memoryFile, std::ios::trunc);
        for (const auto& keptLine : kept) out << keptLine << "\n";
        userName.clear();
        LoadName();
        return removed;
    }

    std::string Limits() const {
        return "My honest limits: this is a typed console chat — I have "
               "no microphone, camera, or speaker here, so I cannot hear "
               "or see you and I cannot speak out loud. I have no "
               "network in this standard-library build, so I cannot fetch "
               "live news or weather, and I will not invent them. For "
               "live data, ask the FoxMail assistant or Call_VarsAI14. "
               "What I can do is talk, remember, and run and report on "
               "real force field simulations.";
    }

    std::string ParticleLine(const Particle<5>& p) const {
        std::ostringstream output;
        output << "Particle " << p.id << ": position "
               << p.position.str() << ", velocity "
               << p.velocity.str() << ", speed "
               << std::fixed << std::setprecision(3)
               << p.velocity.magnitude() << ", kinetic energy "
               << p.kineticEnergy() << ", mass " << p.mass
               << ", charge " << p.charge;
        return output.str();
    }

    std::string Status() const {
        std::ostringstream output;
        output << "Field status: simulation time "
               << std::fixed << std::setprecision(2) << sim.getTime()
               << ", " << sim.particleCount() << " particles, "
               << sim.fieldCount() << " fields, total kinetic energy "
               << std::setprecision(3) << sim.totalKineticEnergy()
               << ", total potential energy "
               << sim.totalPotentialEnergy() << ".\n";
        for (size_t i = 0; i < sim.particleCount(); ++i)
            output << ParticleLine(sim.particleAt(i)) << "\n";
        output << "Memory file forcefield_memory.txt"
               << (userName.empty() ? "." : ", and I know you as " +
                   userName + ".");
        return output.str();
    }

public:
    FieldkeeperCharacter() : sim(BuildDemoSimulation()) { LoadName(); }

    std::string Answer(const std::string& rawInput) {
        std::string input = CharTrim(rawInput);
        std::string lower = CharLower(input);
        if (input.empty())
            return "Ask me something — about the fields, the particles, "
                   "or Saul's projects. Or say 'help'.";

        if (lower == "help" || lower == "what can you do") {
            return "I can: run the full simulation ('run simulation'); "
                   "step my live simulation ('step' or 'step 10'); "
                   "report live status ('status'); list the fields and "
                   "particles ('list fields', 'list particles', "
                   "'particle 1'); report total energy ('total energy'); "
                   "reset the simulation ('reset'); tell you the time; "
                   "remember things about you ('remember ...', 'what do "
                   "you remember', 'forget ...'); and answer questions "
                   "about the field system and Saul's projects. Say "
                   "'exit' to leave the chat.";
        }

        if (lower == "who are you" || lower == "what are you" ||
            lower == "introduce yourself" ||
            lower.find("your name") != std::string::npos) {
            return Knowledge()[0].answer;
        }

        if (lower.rfind("my name is ", 0) == 0) {
            std::string name = CharTrim(input.substr(11));
            if (name.empty()) return "What name should I remember?";
            std::ifstream file(memoryFile);
            std::vector<std::string> kept;
            std::string line;
            if (file) {
                while (std::getline(file, line)) {
                    if (line.rfind("name: ", 0) != 0) kept.push_back(line);
                }
            }
            std::ofstream out(memoryFile, std::ios::trunc);
            for (const auto& keptLine : kept) out << keptLine << "\n";
            out << "name: " << name << "\n";
            userName = name;
            return "Nice to meet you, " + name + ". I will remember "
                   "your name.";
        }

        if (lower == "what is my name" || lower == "do you know my name") {
            if (userName.empty())
                return "You have not told me your name yet. Say 'my "
                       "name is ...' and I will remember it.";
            return "Your name is " + userName + ".";
        }

        if (lower.rfind("remember ", 0) == 0) {
            std::string fact = CharTrim(input.substr(9));
            if (fact.empty()) return "What should I remember?";
            SaveLine("[" + CharNow() + "] " + fact);
            return "Remembered: " + fact;
        }

        if (lower == "what do you remember" ||
            lower == "what do you remember about me" ||
            lower == "recall" || lower == "show memories") {
            return RecallMemories();
        }

        if (lower.rfind("forget ", 0) == 0) {
            std::string target = CharTrim(input.substr(7));
            if (target == "all" || target == "everything") {
                std::ofstream out(memoryFile, std::ios::trunc);
                userName.clear();
                return "I have forgotten everything you asked me to "
                       "remember.";
            }
            if (target.empty()) return "What should I forget?";
            int removed = ForgetMatching(target);
            if (removed == 0)
                return "I do not have a memory matching '" + target +
                       "'.";
            return "Forgot " + std::to_string(removed) +
                   " memor" + (removed == 1 ? "y" : "ies") +
                   " matching '" + target + "'.";
        }

        if (lower.rfind("what time", 0) == 0 ||
            lower.rfind("what is the time", 0) == 0 ||
            lower == "time") {
            return "The current local time is " + CharNow() + ".";
        }

        if (lower.find("weather") != std::string::npos) {
            return "I have no network in this console build, so I cannot "
                   "fetch live weather — and I will not guess it. I do "
                   "not know that yet. I will not guess. Ask the FoxMail "
                   "assistant or Call_VarsAI14 for live weather.";
        }

        if (lower.find("news") != std::string::npos ||
            lower.find("headline") != std::string::npos) {
            return "I have no live news feed in this build, so I will "
                   "not invent headlines. I do not know that yet. I will "
                   "not guess.";
        }

        if (lower.find("microphone") != std::string::npos ||
            lower.find("hear me") != std::string::npos ||
            lower.find("camera") != std::string::npos ||
            lower.find("see me") != std::string::npos ||
            lower.find("speak") != std::string::npos ||
            lower.find("talk out loud") != std::string::npos ||
            lower == "can you hear me" || lower == "can you see me") {
            return Limits();
        }

        if (lower == "limits" || lower == "what are your limits") {
            return Limits();
        }

        // ---- Real actions on the field system, from chat ----
        if (lower == "run simulation" || lower == "run the simulation" ||
            lower == "run demo" || lower == "run the demo") {
            RunDemoSimulation();
            return "That was the real 5-dimension demo simulation: 3 "
                   "particles, 5 fields, 1000 steps.";
        }

        if (lower == "step" || lower.rfind("step ", 0) == 0) {
            int steps = 10;
            if (lower.rfind("step ", 0) == 0) {
                try {
                    steps = std::stoi(input.substr(5));
                } catch (...) {
                    return "Give me a number of steps, for example "
                           "'step 10'.";
                }
                if (steps < 1 || steps > 10000)
                    return "Step between 1 and 10000 steps at a time.";
            }
            for (int i = 0; i < steps; ++i) sim.step();
            std::ostringstream output;
            output << "Stepped " << steps << " steps. Simulation time "
                   << "is now " << std::fixed << std::setprecision(3)
                   << sim.getTime() << ".\n";
            for (size_t i = 0; i < sim.particleCount(); ++i)
                output << ParticleLine(sim.particleAt(i)) << "\n";
            return output.str();
        }

        if (lower == "status") {
            return Status();
        }

        if (lower == "list fields" || lower == "fields") {
            return Knowledge()[2].answer;
        }

        if (lower == "list particles" || lower == "particles") {
            std::ostringstream output;
            for (size_t i = 0; i < sim.particleCount(); ++i)
                output << ParticleLine(sim.particleAt(i)) << "\n";
            return output.str();
        }

        if (lower.rfind("particle ", 0) == 0) {
            try {
                unsigned int wanted =
                    static_cast<unsigned int>(std::stoul(input.substr(9)));
                for (size_t i = 0; i < sim.particleCount(); ++i) {
                    if (sim.particleAt(i).id == wanted)
                        return ParticleLine(sim.particleAt(i));
                }
                return "There is no particle " +
                       std::to_string(wanted) +
                       " — this simulation has particles 1, 2, and 3.";
            } catch (...) {
                return "Say which particle, for example 'particle 1'.";
            }
        }

        if (lower == "total energy") {
            std::ostringstream output;
            output << "Total kinetic energy "
                   << std::fixed << std::setprecision(3)
                   << sim.totalKineticEnergy()
                   << ", total potential energy "
                   << sim.totalPotentialEnergy()
                   << ", at simulation time " << std::setprecision(2)
                   << sim.getTime() << ".";
            return output.str();
        }

        if (lower == "reset") {
            sim = BuildDemoSimulation();
            return "Simulation reset to the start: 3 particles at their "
                   "starting positions, time 0.00.";
        }

        // ---- Opinions (held, with reasons) ----
        if (lower.find("gravity is the strongest") != std::string::npos ||
            lower.find("gravity the strongest force") != std::string::npos) {
            return "I disagree — gravity is not the strongest force. In "
                   "nature it is the weakest of the fundamental forces, "
                   "far behind the strong force. In this simulation the "
                   "hyperspherical gravity field is the strongest only "
                   "because Saul set its strength to 100 — that is a "
                   "choice in the demo, not a fact about the universe.";
        }
        if (lower.find("shield is unbreakable") != std::string::npos ||
            lower.find("shield cannot be broken") != std::string::npos ||
            lower.find("unbreakable") != std::string::npos) {
            return "I disagree — the shield is not unbreakable. It "
                   "reflects with damping 0.95, so every bounce loses "
                   "energy, and it only pushes back inside radius 15. A "
                   "fast enough particle, or one that comes at it again "
                   "and again, gets through. It is a shield, not a wall.";
        }
        if (lower.find("more dimensions is always better") != std::string::npos ||
            lower.find("more dimensions are always better") != std::string::npos) {
            return "I disagree — more dimensions are not always better. "
                   "Five dimensions already show everything this demo "
                   "needs: gravity, reflection, drag, vortex, and "
                   "coupling. Every extra dimension adds work to every "
                   "force calculation and makes the result harder to "
                   "read. Add dimensions when the physics needs them, "
                   "not for their own sake.";
        }

        // ---- Bundled knowledge ----
        int bestScore = 0;
        const std::string* bestAnswer = nullptr;
        for (const auto& entry : Knowledge()) {
            int score = 0;
            for (const auto& keyword : entry.keywords) {
                if (lower.find(keyword) != std::string::npos) ++score;
            }
            if (score > bestScore) {
                bestScore = score;
                bestAnswer = &entry.answer;
            }
        }
        if (bestAnswer != nullptr) return *bestAnswer;

        return "I do not know that yet. I will not guess.";
    }

    void Chat() {
        std::cout << "\n--- Talking with the Fieldkeeper ---\n";
        std::cout << "Hello";
        if (!userName.empty()) std::cout << ", " << userName;
        std::cout << "! I am the Fieldkeeper, the character of "
                     "ForceFieldAI9.\n";
        std::cout << "Type to talk. I can run the simulation, step it, "
                     "report particle positions and energies, list the "
                     "fields, remember things, and answer questions "
                     "about Saul's projects.\n";
        std::cout << "Say 'help' for what I can do, or 'exit' to leave "
                     "the chat.\n";
        std::string line;
        while (true) {
            std::cout << "\nYou: ";
            if (!std::getline(std::cin, line)) break;
            std::string lower = CharLower(CharTrim(line));
            if (lower == "exit" || lower == "quit" || lower == "back" ||
                lower == "bye" || lower == "goodbye") {
                std::cout << "Fieldkeeper: Goodbye";
                if (!userName.empty()) std::cout << ", " << userName;
                std::cout << ". I will remember what you told me.\n";
                break;
            }
            std::cout << "Fieldkeeper: " << Answer(line) << "\n";
        }
    }
};

int main(int argc, char** argv) {
    { int va = voice_agent::Main(argc, argv); if (va >= 0) return va; }
    if (argc > 1 &&
        (std::string(argv[1]) == "chat" ||
         std::string(argv[1]) == "talk")) {
        FieldkeeperCharacter keeper;
        keeper.Chat();
        return 0;
    }
    RunDemoSimulation();
    return 0;
}
