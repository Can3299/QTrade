#include <cstdint>
#include <cmath>
#include <random>

class Random {
    protected:
        std::mt19937_64 rng;  // Random Number Generator

    public:
        Random(uint64_t seed = std::random_device{}()) : rng(seed) {

        }


        template<typename T> inline T getRangeUni(T start, T end) {
            return std::uniform_real_distribution<T>(start, end)(rng);
        }

        template<typename T> inline T getRangeUniInt(T start, T end) {
            return std::uniform_int_distribution<T>(start, end)(rng);
        }

        template<typename Real> inline Real getNormalGuss(Real mean, Real stddev) {
            return std::normal_distribution<Real>(mean, stddev)(rng);
        }

        template<typename Real> inline Real getNormalGussInt(Real mean, Real stddev) {
            Real val = getNormalGuss(static_cast<double>(mean), static_cast<double>(stddev));
            return static_cast<int>(std::round(val));
        }

        inline double getDoubleNormal() {
            return getRangeUni(0.0, 1.0);
        }
};