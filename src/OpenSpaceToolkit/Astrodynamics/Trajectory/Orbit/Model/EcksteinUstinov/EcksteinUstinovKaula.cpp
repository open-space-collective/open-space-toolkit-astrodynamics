/// Apache License 2.0

#include <cmath>
#include <cstdint>
#include <fstream>
#include <limits>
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

/// @brief Normalized inclination functions F(l, m, p)(i) and their derivatives with respect to the inclination.
///
/// Port of FLMPCC / NFACT / BINO (Y.M. Wang 1990, modified by C. Hwang 1999).
///
/// @ref N.V. Emeljanov et al., Manuscripta Geodaetica, 1989, Vol. 14, No. 2, Eq. (2), p. 78.
class InclinationFunctions
{
   public:
    InclinationFunctions(const double& anInclination, const Size& aDegree)
        : degree_(aDegree),
          values_(Count(aDegree), 0.0),
          derivatives_(Count(aDegree), 0.0)
    {
        const Size L = aDegree;

        const double phi = anInclination / 2.0;
        const double S = std::sin(phi);
        const double C = std::cos(phi);
        const double T = std::tan(phi);

        // Normalized factor D(l, m, p) = (l + m)! / 2^l / p! / (l - p)! * N(l, m) * C^(3l - m - 2p) * S^(m - l + 2p)

        std::vector<double> D(Count(L), 0.0);

        D[index(0, 0, 0)] = std::sqrt(2.0);

        for (Size l = 1; l <= L; ++l)
        {
            const double ld = static_cast<double>(l);

            D[index(l, 0, 0)] =
                D[index(l - 1, 0, 0)] / 2.0 * C * C / T * std::sqrt((2.0 * ld + 1.0) / (2.0 * ld - 1.0));

            for (Size m = 0; m <= l; ++m)
            {
                const double md = static_cast<double>(m);

                if (m > 0)
                {
                    D[index(l, m, 0)] = D[index(l, m - 1, 0)] * T * std::sqrt((ld + md) / (ld - md + 1.0));
                }

                for (Size p = 1; p <= l; ++p)
                {
                    const double pd = static_cast<double>(p);

                    D[index(l, m, p)] = D[index(l, m, p - 1)] * (ld - pd + 1.0) / pd * T * T;
                }
            }
        }

        for (Size l = 0; l <= L; ++l)
        {
            for (Size p = 0; p <= l; ++p)
            {
                D[index(l, 0, p)] /= std::sqrt(2.0);
            }
        }

        // Binomial coefficients C(n, k), n <= 2L

        const Size binomialSize = 2 * L + 1;
        std::vector<double> binomial(binomialSize * binomialSize, 0.0);

        const auto binomialCoefficient = [&binomial, binomialSize](const Size& n, const Size& k) -> double
        {
            return binomial[n * binomialSize + k];
        };

        for (Size n = 0; n <= 2 * L; ++n)
        {
            binomial[n * binomialSize] = 1.0;

            for (Size k = 1; k <= n; ++k)
            {
                binomial[n * binomialSize + k] =
                    binomial[n * binomialSize + k - 1] * static_cast<double>(n - k + 1) / static_cast<double>(k);
            }
        }

        for (Size l = 2; l <= L; ++l)
        {
            const int li = static_cast<int>(l);

            for (Size p = 0; p <= l; ++p)
            {
                const int pi = static_cast<int>(p);
                const int j2 = 2 * li - 2 * pi;

                for (Size m = 0; m <= l; ++m)
                {
                    const int mi = static_cast<int>(m);

                    const int ie = (li - mi + 1) / 2;
                    const int j0 = std::max(li - 2 * pi - mi, 0);
                    const int j1 = std::min(li - mi, j2);

                    double s0 = std::pow(S, 2 * j0);
                    double c0 = std::pow(C, 2 * j0);

                    double sum = 0.0;
                    double derivativeSum = 0.0;

                    for (int j = j0; j <= j1; ++j)
                    {
                        const double xx = ((j % 2 == 0) ? 1.0 : -1.0) * binomialCoefficient(j2, j) *
                                          binomialCoefficient(2 * pi, li - mi - j) * s0 / c0;

                        sum += xx;

                        const double cc = -static_cast<double>(3 * li - mi - 2 * pi - 2 * j) * S / C / 2.0 +
                                          static_cast<double>(mi - li + 2 * pi + 2 * j) * C / S / 2.0;

                        derivativeSum += xx * cc;

                        s0 *= S * S;
                        c0 *= C * C;
                    }

                    const double sign = (ie % 2 == 0) ? 1.0 : -1.0;

                    values_[index(l, m, p)] = sign * sum * D[index(l, m, p)];
                    derivatives_[index(l, m, p)] = sign * derivativeSum * D[index(l, m, p)];
                }
            }
        }
    }

    double value(const Size& l, const Size& m, const Size& p) const
    {
        return values_[index(l, m, p)];
    }

    double derivative(const Size& l, const Size& m, const Size& p) const
    {
        return derivatives_[index(l, m, p)];
    }

   private:
    Size degree_;
    std::vector<double> values_;
    std::vector<double> derivatives_;

    static Size Count(const Size& aDegree)
    {
        return (aDegree + 1) * (aDegree + 1) * (aDegree + 1);
    }

    Size index(const Size& l, const Size& m, const Size& p) const
    {
        return (l * (degree_ + 1) + m) * (degree_ + 1) + p;
    }
};

/// @brief Eccentricity (Hansen-Kaula) functions G(l, p, q)(e), q in {-1, 0, 1}, and their derivatives with respect to
/// the eccentricity, computed by discrete Fourier transform.
///
/// Port of GKAULAF / CFOUR (G. Balmino 1990), in double precision.
class EccentricityFunctions
{
   public:
    static constexpr int qMaximum = 1;

    EccentricityFunctions(const double& anEccentricity, const Size& aDegree)
        : degree_(aDegree),
          values_((aDegree + 1) * (aDegree + 1) * (2 * qMaximum + 1), 0.0),
          derivatives_((aDegree + 1) * (aDegree + 1) * (2 * qMaximum + 1), 0.0)
    {
        const double e = anEccentricity;

        const Size pointCount =
            static_cast<Size>(2 * qMaximum + 4 * (static_cast<int>(aDegree) + 1) + 2 + 2 * static_cast<int>(50.0 * e));

        const double meanAnomalyStep = 2.0 * M_PI / static_cast<double>(pointCount);
        const double oneMinusESquared = 1.0 - e * e;
        const double rac = std::sqrt(oneMinusESquared);

        std::vector<double> aOverR(pointCount);
        std::vector<double> equationOfCenter(pointCount);  // v - M
        std::vector<double> dvde(pointCount);              // dv/de
        std::vector<double> dLogAOverRde(pointCount);      // d(log(a/r))/de
        std::vector<double> cosM(pointCount);
        std::vector<double> sinM(pointCount);

        for (Size i = 0; i < pointCount; ++i)
        {
            const double M = static_cast<double>(i) * meanAnomalyStep;

            const double E = SolveKeplerEquation(M, e);
            const double cosE = std::cos(E);
            const double sinE = std::sin(E);

            aOverR[i] = 1.0 / (1.0 - e * cosE);

            const double cosV = (cosE - e) * aOverR[i];
            const double sinV = rac * sinE * aOverR[i];

            dvde[i] = sinV * (aOverR[i] + 1.0 / oneMinusESquared);
            dLogAOverRde[i] = aOverR[i] * cosV;
            equationOfCenter[i] = std::atan2(sinV, cosV) - M;

            cosM[i] = std::cos(M);
            sinM[i] = std::sin(M);
        }

        std::vector<double> f(pointCount);
        std::vector<double> fPrime(pointCount);

        for (Size l = 2; l <= aDegree; ++l)
        {
            const double lPlusOne = static_cast<double>(l + 1);

            for (Size p = 0; p <= l; ++p)
            {
                const double k = static_cast<double>(static_cast<int>(l) - 2 * static_cast<int>(p));

                for (Size i = 0; i < pointCount; ++i)
                {
                    const double argument = k * equationOfCenter[i];
                    const double cosArgument = std::cos(argument);
                    const double sinArgument = std::sin(argument);
                    const double aOverRPower = std::pow(aOverR[i], lPlusOne);

                    f[i] = aOverRPower * (cosArgument + sinArgument);
                    fPrime[i] = aOverRPower * (k * (cosArgument - sinArgument) * dvde[i] +
                                               lPlusOne * (cosArgument + sinArgument) * dLogAOverRde[i]);
                }

                // Fourier coefficients: f = a0 + a1 cos(M) + b1 sin(M) + ...

                double a0 = 0.0;
                double a1 = 0.0;
                double b1 = 0.0;
                double a0Prime = 0.0;
                double a1Prime = 0.0;
                double b1Prime = 0.0;

                for (Size i = 0; i < pointCount; ++i)
                {
                    a0 += f[i];
                    a1 += f[i] * cosM[i];
                    b1 += f[i] * sinM[i];
                    a0Prime += fPrime[i];
                    a1Prime += fPrime[i] * cosM[i];
                    b1Prime += fPrime[i] * sinM[i];
                }

                const double n = static_cast<double>(pointCount);

                a0 /= n;
                a1 *= 2.0 / n;
                b1 *= 2.0 / n;
                a0Prime /= n;
                a1Prime *= 2.0 / n;
                b1Prime *= 2.0 / n;

                values_[index(l, p, 0)] = a0;
                values_[index(l, p, 1)] = (a1 + b1) / 2.0;
                values_[index(l, p, -1)] = (a1 - b1) / 2.0;

                derivatives_[index(l, p, 0)] = a0Prime;
                derivatives_[index(l, p, 1)] = (a1Prime + b1Prime) / 2.0;
                derivatives_[index(l, p, -1)] = (a1Prime - b1Prime) / 2.0;
            }
        }
    }

    double value(const Size& l, const Size& p, const int& q) const
    {
        return values_[index(l, p, q)];
    }

    double derivative(const Size& l, const Size& p, const int& q) const
    {
        return derivatives_[index(l, p, q)];
    }

   private:
    Size degree_;
    std::vector<double> values_;
    std::vector<double> derivatives_;

    Size index(const Size& l, const Size& p, const int& q) const
    {
        return (l * (degree_ + 1) + p) * (2 * qMaximum + 1) + static_cast<Size>(q + qMaximum);
    }

    static double SolveKeplerEquation(const double& aMeanAnomaly, const double& anEccentricity)
    {
        double E = aMeanAnomaly + anEccentricity * std::sin(aMeanAnomaly);

        for (Size iteration = 0; iteration < 50; ++iteration)
        {
            const double delta =
                (E - anEccentricity * std::sin(E) - aMeanAnomaly) / (1.0 - anEccentricity * std::cos(E));

            E -= delta;

            if (std::abs(delta) < 1e-15)
            {
                break;
            }
        }

        return E;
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
    // the osculating elements. The iteration stops when the update is below 1e-6 m, or when it stops decreasing: the
    // update has then reached the numerical noise of the high-degree inclination functions (below 1e-6 m up to degree
    // 30, about 1e-5 m at degree 40 and 1e-2 m at degree 50).

    static const Size maximumIterationCount = 50;
    static const double tolerance = 1e-6;           // [m]
    static const double noiseFloorTolerance = 1.0;  // [m]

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

    double previousUpdateMagnitude = std::numeric_limits<double>::infinity();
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

        if ((updateMagnitude < tolerance) ||
            ((updateMagnitude >= previousUpdateMagnitude) && (updateMagnitude < noiseFloorTolerance)))
        {
            isConverged = true;
            break;
        }

        previousUpdateMagnitude = updateMagnitude;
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
    // Kaula's linear perturbation theory: Spiridonova, Kirschner and Hugentobler (2014), Section 2.1 (Kaula, 1966).
    // Inclination and eccentricity functions after C. Hwang (1999), eccentricity functions truncated to |q| <= 1.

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

    const double meanAnomaly = WrapTwoPi(u - std::atan2(ey, ex));

    const double greenwichMeanSiderealTime = ComputeGreenwichMeanSiderealTime(anEpoch).inRadians();

    // Secular J2 rates of the argument of periapsis, mean anomaly and raan

    const double mu = coefficients.gravitationalParameter;
    const double re = coefficients.equatorialRadius;
    const double J2 = -std::sqrt(5.0) * coefficients.c(2, 0);

    const double meanMotion = std::sqrt(mu / (a * a * a));
    const double oneMinusESquared = 1.0 - e * e;
    const double eta = std::sqrt(oneMinusESquared);
    const double j2Factor = J2 * 3.0 * meanMotion * re * re / (4.0 * a * a);

    const double aopRate = -j2Factor * (1.0 - 5.0 * cosI * cosI) / (oneMinusESquared * oneMinusESquared);
    const double meanAnomalyRate = meanMotion + j2Factor * (-1.0 + 3.0 * cosI * cosI) / (oneMinusESquared * eta);
    const double raanRate = -2.0 * j2Factor * cosI / (oneMinusESquared * oneMinusESquared);

    const double argumentOfLatitudeRate = aopRate + meanAnomalyRate;

    // Inclination and eccentricity functions

    const InclinationFunctions inclinationFunctions(inclination, aDegree);
    const EccentricityFunctions eccentricityFunctions(e, aDegree);

    double da = 0.0;
    double du = 0.0;
    double de = 0.0;
    double eDaop = 0.0;  // e * daop, regular for e -> 0
    double di = 0.0;
    double dRaan = 0.0;

    double radiusRatio = re / a;  // (re / a)^l

    for (Size l = 2; l <= aDegree; ++l)
    {
        radiusRatio *= re / a;

        const int li = static_cast<int>(l);

        for (Size m = 0; m <= l; ++m)
        {
            const int mi = static_cast<int>(m);
            const bool isEven = ((l - m) % 2) == 0;

            // The C20 perturbations are handled by the Eckstein-Ustinov theory
            const double Clm = ((l == 2) && (m == 0)) ? 0.0 : coefficients.c(l, m);
            const double Slm = coefficients.s(l, m);

            if ((Clm == 0.0) && (Slm == 0.0))
            {
                continue;
            }

            for (Size p = 0; p <= l; ++p)
            {
                const int pi = static_cast<int>(p);
                const int k = li - 2 * pi;

                const double F = inclinationFunctions.value(l, m, p);
                const double dF = inclinationFunctions.derivative(l, m, p);

                for (int q = -EccentricityFunctions::qMaximum; q <= EccentricityFunctions::qMaximum; ++q)
                {
                    const double frequency = static_cast<double>(k + q) * argumentOfLatitudeRate -
                                             static_cast<double>(q) * aopRate +
                                             static_cast<double>(mi) * (raanRate - earthRotationRate);

                    // Secular and resonant terms are not periodic perturbations
                    if (std::abs(frequency) / argumentOfLatitudeRate < resonanceTolerance)
                    {
                        continue;
                    }

                    const double G = eccentricityFunctions.value(l, p, q);
                    const double dG = eccentricityFunctions.derivative(l, p, q);

                    const double t = meanMotion / frequency;
                    const double f = radiusRatio;

                    // Amplitudes
                    const double aAmplitude = 2.0 * a * f * F * G * static_cast<double>(k + q) * t;
                    const double iAmplitude =
                        f * F * G / sinI / eta * (static_cast<double>(k) * cosI - static_cast<double>(mi)) * t;
                    const double raanAmplitude = f * dF * G / sinI / eta * t;
                    // Argument of periapsis + mean anomaly, written in a non-singular form for e -> 0:
                    // eta / e - eta^2 / e = eta * e / (1 + eta)
                    const double uAmplitude =
                        f * t *
                        (F * dG * eta * e / (1.0 + eta) - cosI / sinI / eta * dF * G +
                         F * (2.0 * static_cast<double>(l + 1) * G - 3.0 * G * static_cast<double>(k + q) * t));

                    // Eccentricity: (eta^2 (k + q) - eta k) / e = eta^2 q / e - eta k e / (1 + eta), where G / e is
                    // regular for e -> 0 (G = O(e) for |q| = 1, and the q = 0 term vanishes)
                    const double gOverE = (e > 1e-8) ? (G / e) : dG;
                    const double eAmplitude = f * t * F *
                                              (eta * eta * static_cast<double>(q) * gOverE -
                                               eta * static_cast<double>(k) * e / (1.0 + eta) * G);
                    // e * argument of periapsis
                    const double eAopAmplitude = f * t * (eta * F * dG - e * cosI / sinI / eta * dF * G);

                    const double argument = static_cast<double>(k) * u + static_cast<double>(q) * meanAnomaly +
                                            static_cast<double>(mi) * (raan - greenwichMeanSiderealTime);

                    const double cosArgument = std::cos(argument);
                    const double sinArgument = std::sin(argument);

                    // Contributions of Clm and Slm, for (a, e, i) and (raan, aop, u)
                    double cTermA;
                    double sTermA;
                    double cTermB;
                    double sTermB;

                    if (isEven)
                    {
                        cTermA = cosArgument;
                        sTermA = sinArgument;
                        cTermB = sinArgument;
                        sTermB = -cosArgument;
                    }
                    else
                    {
                        cTermA = sinArgument;
                        sTermA = -cosArgument;
                        cTermB = -cosArgument;
                        sTermB = -sinArgument;
                    }

                    const double termA = Clm * cTermA + ((m != 0) ? (Slm * sTermA) : 0.0);
                    const double termB = Clm * cTermB + ((m != 0) ? (Slm * sTermB) : 0.0);

                    da += aAmplitude * termA;
                    de += eAmplitude * termA;
                    di += iAmplitude * termA;
                    dRaan += raanAmplitude * termB;
                    eDaop += eAopAmplitude * termB;
                    du += uAmplitude * termB;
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
