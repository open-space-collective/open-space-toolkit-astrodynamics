/// Apache License 2.0

#include <cmath>
#include <complex>
#include <cstdint>
#include <fstream>
#include <map>
#include <mutex>
#include <vector>

#include <OpenSpaceToolkit/Core/Container/Array.hpp>
#include <OpenSpaceToolkit/Core/Error.hpp>
#include <OpenSpaceToolkit/Core/FileSystem/File.hpp>
#include <OpenSpaceToolkit/Core/Type/String.hpp>
#include <OpenSpaceToolkit/Core/Utility.hpp>

#include <OpenSpaceToolkit/Physics/Coordinate/Frame/Provider/IAU/Theory.hpp>
#include <OpenSpaceToolkit/Physics/Coordinate/Frame/Provider/IERS/Manager.hpp>
#include <OpenSpaceToolkit/Physics/Coordinate/Position.hpp>
#include <OpenSpaceToolkit/Physics/Coordinate/Velocity.hpp>
#include <OpenSpaceToolkit/Physics/Environment/Gravitational/Earth/Manager.hpp>
#include <OpenSpaceToolkit/Physics/Time/Scale.hpp>

#include <OpenSpaceToolkit/Astrodynamics/Trajectory/Orbit/Model/EcksteinUstinov/EcksteinUstinovKaula.hpp>
#include <OpenSpaceToolkit/Astrodynamics/Utility/String.hpp>

namespace ostk
{
namespace astrodynamics
{
namespace trajectory
{
namespace orbit
{
namespace model
{
namespace eu
{

using ostk::core::container::Array;
using ostk::core::filesystem::File;
using ostk::core::type::String;

using ostk::physics::coordinate::Position;
using ostk::physics::coordinate::Velocity;
using ostk::physics::time::Scale;
using EarthGravitationalModelManager = ostk::physics::environment::gravitational::earth::Manager;
using IERSManager = ostk::physics::coordinate::frame::provider::iers::Manager;

namespace
{

double WrapTwoPi(const double& anAngle)
{
    const double wrapped = std::fmod(anAngle, 2.0 * M_PI);
    return (wrapped < 0.0) ? (wrapped + 2.0 * M_PI) : wrapped;
}

double WrapPi(const double& anAngle)
{
    const double wrapped = WrapTwoPi(anAngle);
    return (wrapped > M_PI) ? (wrapped - 2.0 * M_PI) : wrapped;
}

/// @brief Fully normalized spherical harmonics coefficients of a geopotential model, up to a maximum degree.
struct GeopotentialCoefficients
{
    double gravitationalParameter;  // [m^3/s^2]
    double equatorialRadius;        // [m]
    Size degree;
    std::vector<double> C;  // (degree + 1) x (degree + 1), row-major (n, m)
    std::vector<double> S;  // (degree + 1) x (degree + 1), row-major (n, m)

    double c(const Size& n, const Size& m) const
    {
        return C[n * (degree + 1) + m];
    }

    double s(const Size& n, const Size& m) const
    {
        return S[n * (degree + 1) + m];
    }
};

/// @brief Read the coefficients of a GeographicLib gravity model (.egm.cof file), up to a maximum degree.
///
/// File format (little-endian): 8-character identifier, int32 N, int32 M, then the C coefficients (column-major by
/// order: m = 0, n = 0..N; m = 1, n = 1..N; ...), then the S coefficients (m = 1, n = 1..N; m = 2, n = 2..N; ...).
///
/// @ref https://geographiclib.sourceforge.io/C++/doc/gravity.html#gravityformat
GeopotentialCoefficients ReadGeopotentialCoefficients(
    const File& aCoefficientsFile, const double& aGravitationalParameter, const double& anEquatorialRadius
)
{
    const Size degree = EcksteinUstinovKaula::MaximumDegree;

    std::ifstream stream(aCoefficientsFile.getPath().toString(), std::ios::binary);

    if (!stream.is_open())
    {
        throw ostk::core::error::RuntimeError(
            "Cannot open gravitational model coefficients file [{}].", aCoefficientsFile.toString()
        );
    }

    char identifier[8];
    std::int32_t fileDegree = 0;
    std::int32_t fileOrder = 0;

    stream.read(identifier, 8);
    stream.read(reinterpret_cast<char*>(&fileDegree), sizeof(std::int32_t));
    stream.read(reinterpret_cast<char*>(&fileOrder), sizeof(std::int32_t));

    if ((!stream) || (fileDegree < 0) || (fileOrder < 0) || (fileOrder > fileDegree))
    {
        throw ostk::core::error::RuntimeError(
            "Invalid gravitational model coefficients file [{}].", aCoefficientsFile.toString()
        );
    }

    const std::streamoff headerSize = 8 + 2 * sizeof(std::int32_t);
    const std::streamoff N = fileDegree;
    const std::streamoff M = fileOrder;
    const std::streamoff cSize = (M + 1) * (2 * N - M + 2) / 2;

    GeopotentialCoefficients coefficients = {
        aGravitationalParameter,
        anEquatorialRadius,
        degree,
        std::vector<double>((degree + 1) * (degree + 1), 0.0),
        std::vector<double>((degree + 1) * (degree + 1), 0.0),
    };

    const auto readValue = [&stream, &aCoefficientsFile](const std::streamoff& anIndex) -> double
    {
        double value = 0.0;
        stream.seekg(anIndex * static_cast<std::streamoff>(sizeof(double)), std::ios::beg);
        stream.read(reinterpret_cast<char*>(&value), sizeof(double));

        if (!stream)
        {
            throw ostk::core::error::RuntimeError(
                "Cannot read gravitational model coefficients file [{}].", aCoefficientsFile.toString()
            );
        }

        return value;
    };

    const Size maximumDegree = std::min(static_cast<Size>(N), degree);
    const Size maximumOrder = std::min(static_cast<Size>(M), degree);

    for (Size m = 0; m <= maximumOrder; ++m)
    {
        const std::streamoff mm = static_cast<std::streamoff>(m);

        // Offset of the first coefficient (n = m) of column m, in number of doubles
        const std::streamoff cColumnOffset = mm * (N + 1) - mm * (mm - 1) / 2;
        const std::streamoff sColumnOffset = cSize + (mm - 1) * (N + 1) - (mm - 1) * mm / 2;

        for (Size n = std::max<Size>(m, 2); n <= maximumDegree; ++n)
        {
            const std::streamoff nn = static_cast<std::streamoff>(n);
            const std::streamoff byteOffset = headerSize / static_cast<std::streamoff>(sizeof(double));

            // headerSize (16 bytes) is a multiple of sizeof(double)
            coefficients.C[n * (degree + 1) + m] = readValue(byteOffset + cColumnOffset + (nn - mm));

            if (m > 0)
            {
                coefficients.S[n * (degree + 1) + m] = readValue(byteOffset + sColumnOffset + (nn - mm));
            }
        }
    }

    return coefficients;
}

/// @brief Get the (cached) geopotential coefficients of an Earth gravitational model, up to degree 50.
const GeopotentialCoefficients& GetGeopotentialCoefficients(const EarthGravitationalModel::Type& aType)
{
    static std::mutex mutex;
    static std::map<EarthGravitationalModel::Type, GeopotentialCoefficients> cache;

    const std::lock_guard<std::mutex> lock(mutex);

    const auto iterator = cache.find(aType);

    if (iterator != cache.end())
    {
        return iterator->second;
    }

    switch (aType)
    {
        case EarthGravitationalModel::Type::EGM2008:
        case EarthGravitationalModel::Type::EGM96:
        case EarthGravitationalModel::Type::WGS84_EGM96:
        case EarthGravitationalModel::Type::EGM84:
            break;

        default:
            throw ostk::core::error::runtime::Wrong("Earth gravitational model type (no coefficient data files)");
    }

    const EarthGravitationalModelManager& manager = EarthGravitationalModelManager::Get();

    if (!manager.hasDataFilesForType(aType))
    {
        manager.fetchDataFilesForType(aType);
    }

    const Array<File> files = manager.localDataFilesForType(aType);

    const File* coefficientsFilePtr = nullptr;

    for (const File& file : files)
    {
        if (file.getExtension() == "cof")
        {
            coefficientsFilePtr = &file;
        }
    }

    if (coefficientsFilePtr == nullptr)
    {
        throw ostk::core::error::RuntimeError("Cannot find the coefficients data file of the gravitational model.");
    }

    const EarthGravitationalModel::Parameters parameters = EarthGravitationalModel::ParametersFromType(aType);

    return cache
        .emplace(
            aType,
            ReadGeopotentialCoefficients(
                *coefficientsFilePtr,
                parameters.gravitationalParameter_.in(
                    Derived::Unit::GravitationalParameter(Length::Unit::Meter, ostk::physics::unit::Time::Unit::Second)
                ),
                parameters.equatorialRadius_.inMeters()
            )
        )
        .first->second;
}

/// @brief Fully normalized inclination functions F(l, m, p)(i) and their derivatives with respect to the inclination.
///
/// On a circular orbit of inclination i, a fully normalized solid harmonic of degree l and order m, evaluated at the
/// argument of latitude u, is a trigonometric polynomial of degree l in u (Kaula, 1966, Section 3.2):
///
///   Pbar(l, m)(sin(phi)) exp(j m (lambda - lambda_node)) = sum_k c(l, m, k)(i) exp(j k u),  k = l - 2p,
///
/// where phi and lambda are the latitude and longitude of the point and lambda_node the longitude of the ascending
/// node. The normalized inclination functions are F(l, m, p) = c(l, m, l - 2p) for l - m even and j c(l, m, l - 2p) for
/// l - m odd. They are obtained exactly (to rounding) from a discrete Fourier transform of the left-hand side on 2 (L +
/// 1) points, which is evaluated with the stable three-term recursion of the normalized Legendre functions. Unlike the
/// explicit sum over binomial coefficients, this does not lose accuracy with the degree.
class InclinationFunctions
{
   public:
    InclinationFunctions(const double& anInclination, const Size& aDegree)
        : degree_(aDegree),
          values_(Offset(aDegree + 1, 0, aDegree), 0.0),
          derivatives_(Offset(aDegree + 1, 0, aDegree), 0.0)
    {
        using Complex = std::complex<double>;

        const Size L = aDegree;
        const Size stride = L + 1;

        const double sinI = std::sin(anInclination);
        const double cosI = std::cos(anInclination);

        // Q(l, m) = Pbar(l, m)(z) / cos(phi)^m, with z = sin(phi), follows the same three-term recursion in l as
        // Pbar(l, m): Q(l, m) = alpha(l, m) z Q(l - 1, m) - beta(l, m) Q(l - 2, m), starting from Q(m, m)

        std::vector<double> diagonal(stride, 1.0);  // Q(m, m)
        std::vector<double> alpha(stride * stride, 0.0);
        std::vector<double> beta(stride * stride, 0.0);

        for (Size m = 0; m <= L; ++m)
        {
            const double mf = static_cast<double>(m);

            if (m > 0)
            {
                diagonal[m] = diagonal[m - 1] * ((m == 1) ? std::sqrt(3.0) : std::sqrt((2.0 * mf + 1.0) / (2.0 * mf)));
            }

            for (Size l = m + 1; l <= L; ++l)
            {
                const double lf = static_cast<double>(l);

                alpha[l * stride + m] = std::sqrt((2.0 * lf - 1.0) * (2.0 * lf + 1.0) / ((lf - mf) * (lf + mf)));
                beta[l * stride + m] = (l == m + 1) ? 0.0
                                                    : std::sqrt(
                                                          (2.0 * lf + 1.0) * (lf + mf - 1.0) * (lf - mf - 1.0) /
                                                          ((lf - mf) * (lf + mf) * (2.0 * lf - 3.0))
                                                      );
            }
        }

        std::vector<double> q(stride * stride, 0.0);   // Q(l, m)
        std::vector<double> dq(stride * stride, 0.0);  // dQ(l, m) / dz
        std::vector<Complex> xPowers(stride);
        std::vector<Complex> phases(2 * L + 1);  // exp(-j k u), k = -L..L

        // The 2 (L + 1) nodes u = -pi/2 + pi (n + 1/2) / (L + 1) resolve trigonometric polynomials of degree L exactly.
        // Since u -> pi - u leaves z unchanged and maps x to -conj(x), the left-hand side satisfies
        // f(pi - u) = (-1)^m conj(f(u)), so that the nodes in (-pi/2, pi/2) suffice: their contribution is doubled,
        // keeping the real part for l - m even and the imaginary part for l - m odd.

        const double weight = 1.0 / static_cast<double>(L + 1);  // 2 / (number of nodes)

        for (Size node = 0; node <= L; ++node)
        {
            const double u = -0.5 * M_PI + M_PI * (static_cast<double>(node) + 0.5) / static_cast<double>(L + 1);
            const double sinU = std::sin(u);
            const double cosU = std::cos(u);

            // Unit position in the frame of the ascending node: x = cos(phi) exp(j (lambda - lambda_node))
            const double z = sinI * sinU;
            const Complex x = {cosU, cosI * sinU};
            const double dzdi = cosI * sinU;
            const Complex dxdi = {0.0, -sinI * sinU};

            xPowers[0] = 1.0;
            for (Size m = 1; m <= L; ++m)
            {
                xPowers[m] = xPowers[m - 1] * x;
            }

            const Complex phaseStep = std::polar(1.0, -u);
            phases[L] = 1.0;
            for (Size k = 1; k <= L; ++k)
            {
                phases[L + k] = phases[L + k - 1] * phaseStep;
                phases[L - k] = std::conj(phases[L + k]);
            }

            for (Size m = 0; m <= L; ++m)
            {
                q[m * stride + m] = diagonal[m];
                dq[m * stride + m] = 0.0;

                for (Size l = m + 1; l <= L; ++l)
                {
                    const double qPrevious = q[(l - 1) * stride + m];
                    const double qPreviousPrevious = (l == m + 1) ? 0.0 : q[(l - 2) * stride + m];
                    const double dqPrevious = dq[(l - 1) * stride + m];
                    const double dqPreviousPrevious = (l == m + 1) ? 0.0 : dq[(l - 2) * stride + m];

                    q[l * stride + m] =
                        alpha[l * stride + m] * z * qPrevious - beta[l * stride + m] * qPreviousPrevious;
                    dq[l * stride + m] = alpha[l * stride + m] * (qPrevious + z * dqPrevious) -
                                         beta[l * stride + m] * dqPreviousPrevious;
                }
            }

            for (Size l = 2; l <= L; ++l)
            {
                for (Size m = 0; m <= l; ++m)
                {
                    const bool isEven = ((l - m) % 2) == 0;

                    const double qlm = q[l * stride + m];
                    const double dqlm = dq[l * stride + m];

                    // f = Q x^m and df/di
                    const Complex value = qlm * xPowers[m];
                    const Complex derivative =
                        dqlm * dzdi * xPowers[m] +
                        ((m > 0) ? (qlm * static_cast<double>(m) * xPowers[m - 1] * dxdi) : Complex(0.0));

                    double* valueRow = &values_[Offset(l, m, L)];
                    double* derivativeRow = &derivatives_[Offset(l, m, L)];

                    for (Size p = 0; p <= l; ++p)
                    {
                        // F = Re(c) for l - m even, F = -Im(c) for l - m odd, with c = sum of f exp(-j k u)
                        const Complex& phase = phases[L + l - 2 * p];

                        if (isEven)
                        {
                            valueRow[p] += weight * (value.real() * phase.real() - value.imag() * phase.imag());
                            derivativeRow[p] +=
                                weight * (derivative.real() * phase.real() - derivative.imag() * phase.imag());
                        }
                        else
                        {
                            valueRow[p] -= weight * (value.real() * phase.imag() + value.imag() * phase.real());
                            derivativeRow[p] -=
                                weight * (derivative.real() * phase.imag() + derivative.imag() * phase.real());
                        }
                    }
                }
            }
        }
    }

    double value(const Size& aDegree, const Size& anOrder, const Size& anIndex) const
    {
        return values_[Offset(aDegree, anOrder, degree_) + anIndex];
    }

    double derivative(const Size& aDegree, const Size& anOrder, const Size& anIndex) const
    {
        return derivatives_[Offset(aDegree, anOrder, degree_) + anIndex];
    }

   private:
    Size degree_;
    std::vector<double> values_;
    std::vector<double> derivatives_;

    // Index of F(l, m, 0) in a table up to degree L: (L + 1) values of p per (l, m), for every l' < l and m <= l'
    static Size Offset(const Size& aDegree, const Size& anOrder, const Size& aMaximumDegree)
    {
        return ((aDegree * (aDegree + 1)) / 2 + anOrder) * (aMaximumDegree + 1);
    }
};

/// @brief Eccentricity functions G(l, p, q)(e) and their derivatives with respect to the eccentricity, for |q| <= 1.
///
/// The eccentricity functions are the Hansen coefficients X(n = -(l + 1), k = l - 2p)(k + q)(e) (Kaula, 1966, Section
/// 3.3):
///
///   G(l, p, q) = 1 / (2 pi) integral over M of (a / r)^(l + 1) cos(k f - (k + q) M) dM
///              = 1 / (2 pi) integral over E of (a / r)^l     cos(k f - (k + q) M) dE,
///
/// with f, E and M the true, eccentric and mean anomalies. The integrand is a smooth periodic function of E, so the
/// trapezoidal rule on uniformly spaced eccentric anomalies converges geometrically, and no Kepler equation is solved.
/// The derivatives are obtained by differentiating the integrand at constant E.
class EccentricityFunctions
{
   public:
    static constexpr int qMaximum = 1;

    EccentricityFunctions(const double& anEccentricity, const Size& aDegree)
        : degree_(aDegree),
          values_(Offset(aDegree + 1), 0.0),
          derivatives_(Offset(aDegree + 1), 0.0)
    {
        using Complex = std::complex<double>;

        const Size L = aDegree;
        const double e = anEccentricity;
        const double eta = std::sqrt(1.0 - e * e);

        // The integrand has frequencies up to about (k + q) + (k + q) e (from exp(j (k + q) e sin(E))) and decays as
        // (e / (1 + eta))^|j| beyond them: 2 (L + 2) nodes resolve the leading frequencies, the rest bounds the tail
        const Size nodeCount = 2 * (L + 2) + 16 + static_cast<Size>(std::ceil(4.0 * static_cast<double>(L + 2) * e));

        std::vector<double> radiusPowers(nodeCount, 1.0);  // (a / r)^l
        std::vector<double> inverseRadius(nodeCount);      // a / r
        std::vector<double> cosE(nodeCount);
        std::vector<double> sinE(nodeCount);
        std::vector<Complex> trueAnomalyPhase(nodeCount);  // exp(j f)
        std::vector<Complex> meanAnomalyPhase(nodeCount);  // exp(-j M)

        for (Size node = 0; node < nodeCount; ++node)
        {
            const double E = 2.0 * M_PI * static_cast<double>(node) / static_cast<double>(nodeCount);

            cosE[node] = std::cos(E);
            sinE[node] = std::sin(E);
            inverseRadius[node] = 1.0 / (1.0 - e * cosE[node]);
            trueAnomalyPhase[node] = Complex(cosE[node] - e, eta * sinE[node]) * inverseRadius[node];
            meanAnomalyPhase[node] = std::polar(1.0, -(E - e * sinE[node]));
            radiusPowers[node] = inverseRadius[node];  // (a / r)^(l - 1) before the first degree
        }

        // exp(j k f) for k = 0..L and exp(-j n M) for n = 0..L + 1, per node
        std::vector<Complex> trueAnomalyPowers((L + 1) * nodeCount, 1.0);
        std::vector<Complex> meanAnomalyPowers((L + 2) * nodeCount, 1.0);

        for (Size node = 0; node < nodeCount; ++node)
        {
            for (Size k = 1; k <= L; ++k)
            {
                trueAnomalyPowers[k * nodeCount + node] =
                    trueAnomalyPowers[(k - 1) * nodeCount + node] * trueAnomalyPhase[node];
            }
            for (Size n = 1; n <= L + 1; ++n)
            {
                meanAnomalyPowers[n * nodeCount + node] =
                    meanAnomalyPowers[(n - 1) * nodeCount + node] * meanAnomalyPhase[node];
            }
        }

        // exp(j k f) and exp(-j n M) for any sign of k and n
        const auto trueAnomalyPower = [&](const int k, const Size node) -> Complex
        {
            const Complex power = trueAnomalyPowers[static_cast<Size>(std::abs(k)) * nodeCount + node];
            return (k >= 0) ? power : std::conj(power);
        };
        const auto meanAnomalyPower = [&](const int n, const Size node) -> Complex
        {
            const Complex power = meanAnomalyPowers[static_cast<Size>(std::abs(n)) * nodeCount + node];
            return (n >= 0) ? power : std::conj(power);
        };

        for (Size l = 2; l <= L; ++l)
        {
            const double lf = static_cast<double>(l);

            for (Size node = 0; node < nodeCount; ++node)
            {
                radiusPowers[node] *= inverseRadius[node];
            }

            for (Size p = 0; p <= l; ++p)
            {
                const int k = static_cast<int>(l) - 2 * static_cast<int>(p);

                for (int q = -qMaximum; q <= qMaximum; ++q)
                {
                    const int n = k + q;

                    double value = 0.0;
                    double derivative = 0.0;

                    for (Size node = 0; node < nodeCount; ++node)
                    {
                        // exp(j (k f - n M))
                        const Complex phase = trueAnomalyPower(k, node) * meanAnomalyPower(n, node);

                        // d(k f - n M) / de at constant E, with df/de = (a / r) sin(E) / eta and dM/de = -sin(E)
                        const double phaseDerivative = static_cast<double>(k) * inverseRadius[node] * sinE[node] / eta +
                                                       static_cast<double>(n) * sinE[node];

                        value += radiusPowers[node] * phase.real();
                        // d(a / r)^l / de = l (a / r)^(l + 1) cos(E)
                        derivative += radiusPowers[node] * (lf * inverseRadius[node] * cosE[node] * phase.real() -
                                                            phaseDerivative * phase.imag());
                    }

                    const Size index = Offset(l) + 3 * p + static_cast<Size>(q + qMaximum);

                    values_[index] = value / static_cast<double>(nodeCount);
                    derivatives_[index] = derivative / static_cast<double>(nodeCount);
                }
            }
        }
    }

    double value(const Size& aDegree, const Size& anIndex, const int& aQ) const
    {
        return values_[Offset(aDegree) + 3 * anIndex + static_cast<Size>(aQ + qMaximum)];
    }

    double derivative(const Size& aDegree, const Size& anIndex, const int& aQ) const
    {
        return derivatives_[Offset(aDegree) + 3 * anIndex + static_cast<Size>(aQ + qMaximum)];
    }

   private:
    Size degree_;
    std::vector<double> values_;
    std::vector<double> derivatives_;

    // Index of G(l, 0, -qMaximum): 3 values of q for each p <= l', for every l' < l
    static Size Offset(const Size& aDegree)
    {
        return 3 * (aDegree * (aDegree + 1)) / 2;
    }
};

void ValidateDegree(const Size& aDegree)
{
    if ((aDegree < 2) || (aDegree > EcksteinUstinovKaula::MaximumDegree))
    {
        throw ostk::core::error::RuntimeError(
            "Degree [{}] must be in [2, {}].", aDegree, EcksteinUstinovKaula::MaximumDegree
        );
    }
}

}  // namespace

EcksteinUstinovKaula::EcksteinUstinovKaula(
    const Length& aSemiMajorAxis,
    const Angle& anArgumentOfLatitude,
    const double& anEccentricityX,
    const double& anEccentricityY,
    const Angle& anInclination,
    const Angle& aRaan,
    const Instant& anEpoch,
    const Size& aDegree,
    const EarthGravitationalModel::Type& aGravitationalModelType
)
    : EcksteinUstinov(aSemiMajorAxis, anArgumentOfLatitude, anEccentricityX, anEccentricityY, anInclination, aRaan),
      epoch_(anEpoch),
      degree_(aDegree),
      gravitationalModelType_(aGravitationalModelType)
{
    ValidateDegree(degree_);
}

bool EcksteinUstinovKaula::operator==(const EcksteinUstinovKaula& anEcksteinUstinovKaula) const
{
    return EcksteinUstinov::operator==(anEcksteinUstinovKaula) && (epoch_ == anEcksteinUstinovKaula.epoch_) &&
           (degree_ == anEcksteinUstinovKaula.degree_) &&
           (gravitationalModelType_ == anEcksteinUstinovKaula.gravitationalModelType_);
}

bool EcksteinUstinovKaula::operator!=(const EcksteinUstinovKaula& anEcksteinUstinovKaula) const
{
    return !((*this) == anEcksteinUstinovKaula);
}

const Instant& EcksteinUstinovKaula::getEpoch() const
{
    return epoch_;
}

Size EcksteinUstinovKaula::getDegree() const
{
    return degree_;
}

EarthGravitationalModel::Type EcksteinUstinovKaula::getGravitationalModelType() const
{
    return gravitationalModelType_;
}

classicalOE EcksteinUstinovKaula::toCOE() const
{
    const Vector6d meanVector = this->getSIVector();

    // Mean -> J2-mean (Kaula perturbations of all harmonics but C20) -> osculating (Eckstein-Ustinov)

    const Vector6d j2MeanVector =
        ApplyVariations(meanVector, ComputeKaulaPerturbations(meanVector, epoch_, degree_, gravitationalModelType_));

    return COEFromNonSingularVector(
        ApplyVariations(j2MeanVector, EcksteinUstinov::ComputeShortPeriodicVariations(j2MeanVector))
    );
}

classicalOE::CartesianState EcksteinUstinovKaula::getCartesianState(
    const Derived& aGravitationalParameter, const Shared<const Frame>& aFrameSPtr
) const
{
    if (aFrameSPtr == nullptr)
    {
        throw ostk::core::error::runtime::Undefined("Frame");
    }

    const classicalOE::CartesianState cartesianState =
        this->toCOE().getCartesianState(aGravitationalParameter, ElementsFrame(epoch_));

    const Position position = cartesianState.first.inFrame(aFrameSPtr, epoch_);
    const Velocity velocity = cartesianState.second.inFrame(cartesianState.first, aFrameSPtr, epoch_);

    return {position, velocity};
}

void EcksteinUstinovKaula::print(std::ostream& anOutputStream, bool displayDecorator) const
{
    displayDecorator ? ostk::core::utils::Print::Header(anOutputStream, "Eckstein-Ustinov-Kaula Mean Orbital Elements")
                     : void();

    EcksteinUstinov::print(anOutputStream, false);

    ostk::core::utils::Print::Line(anOutputStream) << "Epoch:" << epoch_.toString();
    ostk::core::utils::Print::Line(anOutputStream) << "Degree:" << degree_;

    displayDecorator ? ostk::core::utils::Print::Footer(anOutputStream) : void();
}

EcksteinUstinovKaula EcksteinUstinovKaula::COE(
    const classicalOE& aCOE,
    const Instant& anEpoch,
    const Size& aDegree,
    const EarthGravitationalModel::Type& aGravitationalModelType
)
{
    ValidateDegree(aDegree);

    // Spiridonova, Kirschner and Hugentobler (2014), Section 2.3

    // 1. J2-mean elements (Eckstein-Ustinov theory, computed iteratively)
    const Vector6d j2MeanVector = EcksteinUstinov::COE(aCOE).getSIVector();

    // 2. Removal of the Kaula perturbations of all the other harmonics, first evaluated at the J2-mean elements (as in
    // the paper), then iterated to the fixed point mean = J2-mean - Kaula(mean), so that the mean elements map back to
    // the osculating elements.

    static const Size maximumIterationCount = 50;
    static const double tolerance = 1e-6;  // [m]

    const auto subtractKaulaPerturbations =
        [&j2MeanVector, &anEpoch, &aDegree, &aGravitationalModelType](const Vector6d& aMeanVector) -> Vector6d
    {
        Vector6d meanVector =
            j2MeanVector - ComputeKaulaPerturbations(aMeanVector, anEpoch, aDegree, aGravitationalModelType);
        meanVector[1] = WrapTwoPi(meanVector[1]);
        meanVector[5] = WrapTwoPi(meanVector[5]);
        return meanVector;
    };

    Vector6d meanVector = subtractKaulaPerturbations(j2MeanVector);

    bool isConverged = false;

    for (Size iteration = 0; iteration < maximumIterationCount; ++iteration)
    {
        const Vector6d nextMeanVector = subtractKaulaPerturbations(meanVector);

        Vector6d update = nextMeanVector - meanVector;
        update[1] = WrapPi(update[1]);
        update[5] = WrapPi(update[5]);

        meanVector = nextMeanVector;

        // Update expressed as a distance [m]
        const double updateMagnitude =
            std::max(std::abs(update[0]), j2MeanVector[0] * update.segment(1, 5).cwiseAbs().maxCoeff());

        if (updateMagnitude < tolerance)
        {
            isConverged = true;
            break;
        }
    }

    if (!isConverged)
    {
        throw ostk::core::error::RuntimeError(
            "Conversion from osculating to mean elements did not converge after [{}] iterations.", maximumIterationCount
        );
    }

    return {
        Length::Meters(meanVector[0]),
        Angle::Radians(meanVector[1]),
        meanVector[2],
        meanVector[3],
        Angle::Radians(meanVector[4]),
        Angle::Radians(meanVector[5]),
        anEpoch,
        aDegree,
        aGravitationalModelType,
    };
}

EcksteinUstinovKaula EcksteinUstinovKaula::Cartesian(
    const classicalOE::CartesianState& aCartesianState,
    const Derived& aGravitationalParameter,
    const Instant& anEpoch,
    const Size& aDegree,
    const EarthGravitationalModel::Type& aGravitationalModelType
)
{
    const Shared<const Frame> elementsFrameSPtr = ElementsFrame(anEpoch);

    const Position position = aCartesianState.first.inFrame(elementsFrameSPtr, anEpoch);
    const Velocity velocity = aCartesianState.second.inFrame(aCartesianState.first, elementsFrameSPtr, anEpoch);

    return EcksteinUstinovKaula::COE(
        classicalOE::Cartesian({position, velocity}, aGravitationalParameter), anEpoch, aDegree, aGravitationalModelType
    );
}

Vector6d EcksteinUstinovKaula::ComputeKaulaPerturbations(
    const Vector6d& aMeanElementsVector,
    const Instant& anEpoch,
    const Size& aDegree,
    const EarthGravitationalModel::Type& aGravitationalModelType
)
{
    // First-order perturbations of the geopotential (Kaula, 1966, Section 3.4), as used by Spiridonova, Kirschner and
    // Hugentobler (2014), Section 2.1. Each term of the disturbing potential
    //
    //   V(l, m, p, q) = (mu / a) (re / a)^l F(l, m, p)(i) G(l, p, q)(e) Re(w(l, m) exp(j psi)),
    //   psi = k u + q M + m (raan - GMST),  k = l - 2p,
    //   w(l, m) = C(l, m) - j S(l, m) for l - m even, -S(l, m) - j C(l, m) for l - m odd,
    //
    // is integrated along the J2 secular motion, psi(t) = psi + psiRate t, through Lagrange's planetary equations. A
    // derivative of V with respect to an angle multiplies the phasor by j (its integral is Re(phasor) / psiRate), and
    // any other derivative keeps the phasor (its integral is Im(phasor) / psiRate). The eccentricity functions are
    // truncated to |q| <= 1, as appropriate for near-circular orbits.
    //
    // Two terms differ from the expressions printed in the paper, which simplify the integrated Lagrange equations: the
    // mean anomaly includes the effect of the semi-major axis perturbation on the mean motion (-3 (k + q) n / psiRate
    // relative to the other terms, of the same order for short-periodic terms), and the eccentricity keeps the exact
    // factor eta (eta (k + q) - k) / e instead of (eta (k + q) - k) / e.

    ValidateDegree(aDegree);

    static constexpr double earthRotationRate = 7.292115e-5;  // [rad/s]
    static constexpr double resonanceTolerance = 0.01;        // Minimum ratio of the term frequency to the orbital one

    const GeopotentialCoefficients& coefficients = GetGeopotentialCoefficients(aGravitationalModelType);

    const double a = aMeanElementsVector[0];
    const double u = aMeanElementsVector[1];
    const double ex = aMeanElementsVector[2];
    const double ey = aMeanElementsVector[3];
    const double inclination = aMeanElementsVector[4];
    const double raan = aMeanElementsVector[5];

    if (a <= 0.0)
    {
        throw ostk::core::error::RuntimeError("Semi-major axis [{}] must be positive.", a);
    }

    const double e = std::hypot(ex, ey);

    if (e >= 1.0)
    {
        throw ostk::core::error::RuntimeError("Eccentricity [{}] must be lower than 1.", e);
    }

    const double sinI = std::sin(inclination);
    const double cosI = std::cos(inclination);

    if (std::abs(sinI) < 1e-10)
    {
        throw ostk::core::error::RuntimeError(
            "The Kaula perturbations are singular for equatorial orbits (inclination [{}] rad).", inclination
        );
    }

    const double meanAnomaly = u - std::atan2(ey, ex);
    const double greenwichMeanSiderealTime = ComputeGreenwichMeanSiderealTime(anEpoch).inRadians();

    // Secular J2 rates

    const double mu = coefficients.gravitationalParameter;
    const double re = coefficients.equatorialRadius;
    const double J2 = -std::sqrt(5.0) * coefficients.c(2, 0);

    const double n = std::sqrt(mu / (a * a * a));
    const double eta = std::sqrt(1.0 - e * e);
    const double semiLatusRectumRatio = re / (a * eta * eta);  // re / p
    const double j2Rate = 0.75 * n * J2 * semiLatusRectumRatio * semiLatusRectumRatio;

    const double aopRate = j2Rate * (5.0 * cosI * cosI - 1.0);
    const double meanAnomalyRate = n + j2Rate * eta * (3.0 * cosI * cosI - 1.0);
    const double raanRate = -2.0 * j2Rate * cosI;
    const double argumentOfLatitudeRate = aopRate + meanAnomalyRate;

    const InclinationFunctions inclinationFunctions(inclination, aDegree);
    const EccentricityFunctions eccentricityFunctions(e, aDegree);

    // Perturbations of a, e, i, raan, e * aop (regular for e -> 0) and u = aop + M
    double da = 0.0;
    double de = 0.0;
    double di = 0.0;
    double dRaan = 0.0;
    double eDaop = 0.0;
    double du = 0.0;

    double radiusRatioPower = re / a;

    for (Size l = 2; l <= aDegree; ++l)
    {
        radiusRatioPower *= re / a;  // (re / a)^l

        for (Size m = 0; m <= l; ++m)
        {
            // The C20 perturbations are handled by the Eckstein-Ustinov theory
            const double Clm = ((l == 2) && (m == 0)) ? 0.0 : coefficients.c(l, m);
            const double Slm = (m == 0) ? 0.0 : coefficients.s(l, m);

            if ((Clm == 0.0) && (Slm == 0.0))
            {
                continue;
            }

            const bool isEven = ((l - m) % 2) == 0;
            const std::complex<double> w = isEven ? std::complex<double>(Clm, -Slm) : std::complex<double>(-Slm, -Clm);

            const double mf = static_cast<double>(m);

            for (Size p = 0; p <= l; ++p)
            {
                const double k = static_cast<double>(l) - 2.0 * static_cast<double>(p);

                const double F = inclinationFunctions.value(l, m, p);
                const double dFdi = inclinationFunctions.derivative(l, m, p);

                for (int qi = -EccentricityFunctions::qMaximum; qi <= EccentricityFunctions::qMaximum; ++qi)
                {
                    const double q = static_cast<double>(qi);

                    const double psiRate =
                        k * argumentOfLatitudeRate + q * meanAnomalyRate + mf * (raanRate - earthRotationRate);

                    // Secular and resonant terms are not periodic perturbations
                    if (std::abs(psiRate) < resonanceTolerance * argumentOfLatitudeRate)
                    {
                        continue;
                    }

                    const double G = eccentricityFunctions.value(l, p, qi);
                    const double dGde = eccentricityFunctions.derivative(l, p, qi);

                    // G / e is regular for e -> 0: G = O(e) for |q| = 1, and it only multiplies q
                    const double gOverE = (e > 1e-8) ? (G / e) : dGde;

                    const double psi = k * u + q * meanAnomaly + mf * (raan - greenwichMeanSiderealTime);
                    const std::complex<double> phasor = w * std::polar(1.0, psi);

                    // Integrals of the phasor along the secular motion, scaled by the mean motion:
                    // integral of Re(phasor) dt * n = Im(phasor) n / psiRate, and of Im(phasor) = -Re(phasor) n /
                    // psiRate
                    const double ratio = n / psiRate;
                    const double angular = radiusRatioPower * phasor.real() * ratio;  // derivatives by an angle
                    const double other = radiusRatioPower * phasor.imag() * ratio;    // derivatives by a, e or i

                    // Lagrange's planetary equations, with dV / d(angle) and dV / d(a, e, i) per unit mu / a
                    da += 2.0 * a * (k + q) * F * G * angular;
                    // (eta^2 (k + q) - eta k) G / e, written as eta^2 q G / e - eta k G e / (1 + eta)
                    de += F * (eta * eta * q * gOverE - eta * k * G * e / (1.0 + eta)) * angular;
                    di += (k * cosI - mf) * F * G / (eta * sinI) * angular;
                    dRaan += dFdi * G / (eta * sinI) * other;
                    eDaop += (eta * F * dGde - e * cosI / (eta * sinI) * dFdi * G) * other;
                    // u = aop + M: the 1 / e terms of aop and M combine into (eta - eta^2) / e = eta e / (1 + eta), and
                    // the perturbation of the mean motion by da adds -3 (k + q) n / psiRate
                    du += (eta * e / (1.0 + eta) * F * dGde - cosI / (eta * sinI) * dFdi * G +
                           2.0 * (static_cast<double>(l) + 1.0) * F * G - 3.0 * (k + q) * F * G * ratio) *
                          other;
                }
            }
        }
    }

    // Eccentricity vector: d(e cos(aop)) = de cos(aop) - e daop sin(aop), d(e sin(aop)) = de sin(aop) + e daop cos(aop)

    const double cosAop = (e > 0.0) ? (ex / e) : 1.0;
    const double sinAop = (e > 0.0) ? (ey / e) : 0.0;

    const double dex = de * cosAop - eDaop * sinAop;
    const double dey = de * sinAop + eDaop * cosAop;

    return {da, du, dex, dey, di, dRaan};
}

Shared<const Frame> EcksteinUstinovKaula::ElementsFrame(const Instant& anEpoch)
{
    return Frame::TOD(anEpoch, ostk::physics::coordinate::frame::provider::iau::Theory::IAU_2006);
}

Angle EcksteinUstinovKaula::ComputeGreenwichMeanSiderealTime(const Instant& anInstant)
{
    // IAU 1982 Greenwich mean sidereal time (MJD2GMST)

    // UT1 - UTC is set to zero when not tabulated (|UT1 - UTC| < 0.9 s, i.e. an Earth rotation angle error < 7e-5 rad)
    const double ut1MinusUtc = IERSManager::Get().getUt1MinusUtcAt(anInstant).value_or(0.0);  // [s]

    const double modifiedJulianDate = anInstant.getModifiedJulianDate(Scale::UTC) + ut1MinusUtc / 86400.0;

    const double dayCount = std::floor(modifiedJulianDate);
    const double dayFraction = modifiedJulianDate - dayCount;

    const double Tu = (dayCount - 51544.5) / 36525.0;

    double gmst = 24110.54841 + 8640184.812866 * Tu + 0.093104 * Tu * Tu - 6.2e-6 * Tu * Tu * Tu;  // [s]
    gmst = 1.002737909350795 * dayFraction + gmst / 86400.0;                                       // [rev]
    gmst -= std::floor(gmst);

    return Angle::Radians(gmst * 2.0 * M_PI);
}

}  // namespace eu
}  // namespace model
}  // namespace orbit
}  // namespace trajectory
}  // namespace astrodynamics
}  // namespace ostk
