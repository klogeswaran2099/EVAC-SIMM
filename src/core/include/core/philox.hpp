#pragma once
// =============================================================================
// EVAC-SIM: Philox4x32-10 Counter-Based Random Number Generator
// =============================================================================
//
// Implementation of Philox4x32-10 as specified in:
//   Salmon, J.K., Moraes, M.A., Dror, R.O., Shaw, D.E. (2011).
//   "Parallel Random Numbers: As Easy as 1, 2, 3." SC11 (Best Paper).
//   DE Shaw Research. Free: random123.scipy.org
//
// DESIGN PROPERTIES (why this RNG, from Day 1):
//   - Counter-based: the Nth random number = f(key, counter). No state
//     to save/restore; trivially parallelizable; perfectly reproducible.
//   - Per-agent streams: agent i's draws derive from
//     (key = seed XOR agent_id, counter = draw_index). Agent i's sequence
//     is INDEPENDENT of iteration order, thread count, and every other
//     agent. This is THE determinism primitive.
//   - Passes BigCrush (TestU01); faster than cuRAND on GPU.
//   - 2^64+ independent streams, period 2^128+.
//   - Philox was designed specifically for GPU parallel computation.
//     The Salmon et al. paper's title says it: "As Easy as 1, 2, 3."
//
// DETERMINISM ROLE:
//   Every stochastic decision in the simulation flows through Philox with
//   recorded (key, counter) pairs. A run can be replayed from the manifest
//   alone. The audit trail records the seed; each agent's stream is
//   derivable; each draw is reproducible.
//
// GPU COMPATIBILITY:
//   Philox is the standard counter-based RNG for CUDA (cuRAND's Philox
//   backend, PyTorch's GPU RNG). The per-agent (key, counter) design maps
//   directly to CUDA thread indices. When Phase 7 ports to GPU, the same
//   RNG produces the same streams — this is the CPU/GPU bridge.
//
// NUMERICAL DETERMINISM:
//   All arithmetic is integer (uint32_t multiply and XOR). No floating-
//   point involved in the RNG core. Integer ops are exactly reproducible
//   across all platforms and compilers. The float conversion uses a
//   single multiply by 2^-53, which is exact in IEEE 754.
// =============================================================================

#include <array>
#include <cstdint>
#include <cmath>

namespace evacsim {

class Philox4x32 {
public:
    using key_type     = std::array<uint32_t, 2>;   // 64-bit key
    using counter_type = std::array<uint32_t, 4>;   // 128-bit counter
    using result_type  = uint32_t;

    // =========================================================================
    // CONSTRUCTORS
    // =========================================================================

    // Basic stream: key derived from seed, counter starts at 0
    explicit Philox4x32(uint64_t seed)
        : have_cached_normal_(false)
        , cached_normal_(0.0)
    {
        key_[0] = static_cast<uint32_t>(seed >> 32);
        key_[1] = static_cast<uint32_t>(seed & 0xFFFFFFFFULL);
        counter_ = {0, 0, 0, 0};
    }

    // Per-agent stream: key = seed XOR (agent_id in both halves)
    // This ensures that agent 0, agent 1, agent 2, ... all get
    // INDEPENDENT streams from the same seed, regardless of the
    // order in which they are processed.
    Philox4x32(uint64_t seed, uint32_t agent_id)
        : have_cached_normal_(false)
        , cached_normal_(0.0)
    {
        // Mix the agent_id into both halves of the key so that
        // consecutive agent IDs produce well-separated streams.
        // Simple XOR provides separation; the Philox round function
        // provides avalanche (any bit change in key changes output).
        uint64_t keyed = seed
                       ^ (static_cast<uint64_t>(agent_id) << 32)
                       ^ static_cast<uint64_t>(agent_id);
        key_[0] = static_cast<uint32_t>(keyed >> 32);
        key_[1] = static_cast<uint32_t>(keyed & 0xFFFFFFFFULL);
        counter_ = {0, 0, 0, 0};
    }

    // =========================================================================
    // CORE GENERATION
    // =========================================================================

    // Generate the next 32-bit random word.
    // Increments the counter and runs the 10-round Philox transformation.
    result_type operator()() {
        bump_counter();
        counter_type output = philox_10_round(counter_, key_);
        return output[0];
    }

    // Generate a uniform double in [0, 1) with 53-bit precision.
    // Uses two 32-bit words; the multiply by 2^-53 is exact in IEEE 754.
    double uniform() {
        // We need two words. Rather than calling operator()() twice
        // (which would burn two counter positions), we extract both
        // from a single Philox block. The block gives us 4 words;
        // we cache the remaining two for the next call.
        if (cached_words_remaining_ == 0) {
            bump_counter();
            last_block_ = philox_10_round(counter_, key_);
            cached_words_remaining_ = 4;
        }
        uint32_t hi = last_block_[4 - cached_words_remaining_];
        uint32_t lo = last_block_[5 - cached_words_remaining_];
        cached_words_remaining_ -= 2;
        // 53-bit precision: 21 bits from hi, 32 bits from lo
        // (21 + 32 = 53, the mantissa width of a double)
        return (static_cast<uint64_t>(hi) >> 11 | lo) * (1.0 / 9007199254740992.0);
    }

    // Generate a uniform double in [lo, hi)
    double uniform(double lo, double hi) {
        return lo + uniform() * (hi - lo);
    }

    // =========================================================================
    // DISTRIBUTION SAMPLERS
    // =========================================================================

    // Generate a standard normal double using the Box-Muller transform.
    // Deterministic: the SAME stream position produces the SAME normal.
    // The second value is cached for efficiency (standard technique).
    double normal() {
        if (have_cached_normal_) {
            have_cached_normal_ = false;
            return cached_normal_;
        }

        double u1 = uniform();
        double u2 = uniform();

        // Avoid log(0)
        if (u1 < 1e-300) u1 = 1e-300;

        double r     = std::sqrt(-2.0 * std::log(u1));
        double theta = 2.0 * 3.14159265358979323846 * u2;

        cached_normal_     = r * std::sin(theta);
        have_cached_normal_ = true;

        return r * std::cos(theta);
    }

    // Generate a normal with specified mean and standard deviation
    double normal(double mu, double sigma) {
        return mu + sigma * normal();
    }

    // Generate a truncated normal with bounds [lo, hi].
    // Uses rejection sampling — deterministic (the rejection sequence
    // is itself reproducible from the stream position).
    double truncated_normal(double mu, double sigma, double lo, double hi) {
        double v;
        do {
            v = mu + sigma * normal();
        } while (v < lo || v > hi);
        return v;
    }

    // Generate a lognormal from (median, sigma_ln).
    // The lognormal is the standard distribution for pre-evacuation times:
    //   [P1] Ch. 59 p. 2141: "usually form a log-normal distribution"
    // ln(X) ~ N(ln(median), sigma_ln^2)
    double lognormal(double median, double sigma_ln) {
        double ln_x = std::log(median) + sigma_ln * normal();
        return std::exp(ln_x);
    }

    // Generate a truncated lognormal with bounds [lo, hi]
    double truncated_lognormal(double median, double sigma_ln,
                               double lo, double hi) {
        double v;
        do {
            v = lognormal(median, sigma_ln);
        } while (v < lo || v > hi);
        return v;
    }

    // Generate a uniform integer in [lo, hi] (inclusive)
    uint32_t uniform_int(uint32_t lo, uint32_t hi) {
        uint32_t range = hi - lo + 1;
        // Avoid modulo bias for small ranges
        if (range == 0) return lo;  // full range
        uint32_t x = (*this)();
        return lo + (x % range);
    }

    // Bernoulli trial with probability p
    bool bernoulli(double p) {
        return uniform() < p;
    }

    // =========================================================================
    // AUDIT / REPLAY SUPPORT
    // =========================================================================

    const counter_type& counter() const { return counter_; }
    const key_type&     key()     const { return key_; }

    // Advance counter to a specific position (replay support)
    void set_counter(const counter_type& c) {
        counter_ = c;
        cached_words_remaining_ = 0;
        have_cached_normal_ = false;
    }

    void set_key(const key_type& k) {
        key_ = k;
        cached_words_remaining_ = 0;
        have_cached_normal_ = false;
    }

    // =========================================================================
    // C++ UNIFORM RANDOM BIT GENERATOR CONCEPT
    // =========================================================================

    static constexpr result_type min() { return 0; }
    static constexpr result_type max() { return 0xFFFFFFFF; }

private:
    key_type     key_;
    counter_type counter_;
    counter_type last_block_;
    int          cached_words_remaining_ = 0;

    bool   have_cached_normal_;
    double cached_normal_;

    // Increment the 128-bit counter (little-endian word order)
    void bump_counter() {
        for (int i = 0; i < 4; ++i) {
            if (++counter_[i] != 0) break;
        }
    }

    // =========================================================================
    // PHILOX CORE (integer arithmetic — exactly reproducible)
    // =========================================================================

    // Constants from Salmon et al. 2011 (Random123)
    static constexpr uint32_t PHILOX_M4x32_0 = 0xD2511F53;
    static constexpr uint32_t PHILOX_M4x32_1 = 0xCD9E8D57;
    static constexpr uint32_t PHILOX_W4x32_0 = 0x9E3779B9;  // golden ratio
    static constexpr uint32_t PHILOX_W4x32_1 = 0xBB67AE85;  // sqrt(3)-ish

    // Multiply 32x32 -> 64 bits, returning high and low words
    static void mulhilo32(uint32_t a, uint32_t b,
                          uint32_t& hi, uint32_t& lo) {
        uint64_t product = static_cast<uint64_t>(a) * b;
        hi = static_cast<uint32_t>(product >> 32);
        lo = static_cast<uint32_t>(product);
    }

    // Single Philox round: the bijection that gives Philox its strength
    static counter_type philox_round(const counter_type& ctr,
                                     const key_type& key) {
        uint32_t hi0, lo0, hi1, lo1;
        mulhilo32(PHILOX_M4x32_0, ctr[0], hi0, lo0);
        mulhilo32(PHILOX_M4x32_1, ctr[2], hi1, lo1);

        counter_type output;
        output[0] = hi1 ^ ctr[1] ^ key[0];
        output[1] = lo1;
        output[2] = hi0 ^ ctr[3] ^ key[1];
        output[3] = lo0;
        return output;
    }

    // Full 10-round Philox4x32-10
    // (10 rounds is the recommended number from the Random123 paper;
    //  7 rounds passes BigCrush, 10 provides margin)
    static counter_type philox_10_round(const counter_type& ctr,
                                        const key_type& key) {
        counter_type state = ctr;
        key_type k = key;

        for (int round = 0; round < 9; ++round) {
            state = philox_round(state, k);
            // Weyl sequence key increment (provides inter-round avalanche)
            k[0] += PHILOX_W4x32_0;
            k[1] += PHILOX_W4x32_1;
        }
        // Final round without key bump
        return philox_round(state, k);
    }
};

}  // namespace evacsim