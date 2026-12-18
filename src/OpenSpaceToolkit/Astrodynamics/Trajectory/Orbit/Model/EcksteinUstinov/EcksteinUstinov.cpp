/// Apache License 2.0

#include <cmath>

#include <OpenSpaceToolkit/Core/Error.hpp>
#include <OpenSpaceToolkit/Core/Type/Size.hpp>
#include <OpenSpaceToolkit/Core/Type/String.hpp>
#include <OpenSpaceToolkit/Core/Utility.hpp>

#include <OpenSpaceToolkit/Physics/Environment/Gravitational/Earth.hpp>

#include <OpenSpaceToolkit/Astrodynamics/Trajectory/Orbit/Model/EcksteinUstinov/EcksteinUstinov.hpp>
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

using ostk::core::type::Size;
using ostk::core::type::String;

using EarthGravitationalModel = ostk::physics::environment::gravitational::Earth;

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

}  // namespace

EcksteinUstinov::EcksteinUstinov(
    const Length& aSemiMajorAxis,
    const Angle& anArgumentOfLatitude,
    const double& anEccentricityX,
    const double& anEccentricityY,
    const Angle& anInclination,
    const Angle& aRaan
)
    : semiMajorAxis_(aSemiMajorAxis),
      argumentOfLatitude_(anArgumentOfLatitude),
      eccentricityX_(anEccentricityX),
      eccentricityY_(anEccentricityY),
      inclination_(anInclination),
      raan_(aRaan)
{
}

bool EcksteinUstinov::operator==(const EcksteinUstinov& anEcksteinUstinov) const
{
    return (semiMajorAxis_ == anEcksteinUstinov.semiMajorAxis_) &&
           (argumentOfLatitude_ == anEcksteinUstinov.argumentOfLatitude_) &&
           (eccentricityX_ == anEcksteinUstinov.eccentricityX_) &&
           (eccentricityY_ == anEcksteinUstinov.eccentricityY_) && (inclination_ == anEcksteinUstinov.inclination_) &&
           (raan_ == anEcksteinUstinov.raan_);
}

bool EcksteinUstinov::operator!=(const EcksteinUstinov& anEcksteinUstinov) const
{
    return !((*this) == anEcksteinUstinov);
}

std::ostream& operator<<(std::ostream& anOutputStream, const EcksteinUstinov& anEcksteinUstinov)
{
    anEcksteinUstinov.print(anOutputStream);

    return anOutputStream;
}

const Length& EcksteinUstinov::getSemiMajorAxis() const
{
    return semiMajorAxis_;
}

const Angle& EcksteinUstinov::getArgumentOfLatitude() const
{
    return argumentOfLatitude_;
}

double EcksteinUstinov::getEccentricityX() const
{
    return eccentricityX_;
}

double EcksteinUstinov::getEccentricityY() const
{
    return eccentricityY_;
}

double EcksteinUstinov::getEccentricity() const
{
    return std::hypot(eccentricityX_, eccentricityY_);
}

const Angle& EcksteinUstinov::getInclination() const
{
    return inclination_;
}

const Angle& EcksteinUstinov::getRaan() const
{
    return raan_;
}

Angle EcksteinUstinov::getAop() const
{
    return Angle::Radians(WrapTwoPi(std::atan2(eccentricityY_, eccentricityX_)));
}

Angle EcksteinUstinov::getMeanAnomaly() const
{
    return Angle::Radians(WrapTwoPi(argumentOfLatitude_.inRadians() - std::atan2(eccentricityY_, eccentricityX_)));
}

Vector6d EcksteinUstinov::getSIVector() const
{
    return {
        semiMajorAxis_.inMeters(),
        argumentOfLatitude_.inRadians(),
        eccentricityX_,
        eccentricityY_,
        inclination_.inRadians(),
        raan_.inRadians(),
    };
}

classicalOE EcksteinUstinov::toCOE() const
{
    const Vector6d meanVector = this->getSIVector();

    return COEFromNonSingularVector(ApplyVariations(meanVector, ComputeShortPeriodicVariations(meanVector)));
}

classicalOE::CartesianState EcksteinUstinov::getCartesianState(
    const Derived& aGravitationalParameter, const Shared<const Frame>& aFrameSPtr
) const
{
    return this->toCOE().getCartesianState(aGravitationalParameter, aFrameSPtr);
}

void EcksteinUstinov::print(std::ostream& anOutputStream, bool displayDecorator) const
{
    displayDecorator ? ostk::core::utils::Print::Header(anOutputStream, "Eckstein-Ustinov Mean Orbital Elements")
                     : void();

    ostk::core::utils::Print::Line(anOutputStream)
        << "Semi-major axis:" << String::Format("{} [m]", utility::DoubleToString(semiMajorAxis_.inMeters()));
    ostk::core::utils::Print::Line(anOutputStream)
        << "Argument of latitude:"
        << String::Format("{} [deg]", utility::DoubleToString(argumentOfLatitude_.inDegrees(0.0, 360.0)));
    ostk::core::utils::Print::Line(anOutputStream)
        << "Eccentricity vector x-component:" << utility::DoubleToString(eccentricityX_);
    ostk::core::utils::Print::Line(anOutputStream)
        << "Eccentricity vector y-component:" << utility::DoubleToString(eccentricityY_);
    ostk::core::utils::Print::Line(anOutputStream)
        << "Inclination:" << String::Format("{} [deg]", utility::DoubleToString(inclination_.inDegrees(0.0, 360.0)));
    ostk::core::utils::Print::Line(anOutputStream)
        << "Right ascension of the ascending node:"
        << String::Format("{} [deg]", utility::DoubleToString(raan_.inDegrees(0.0, 360.0)));

    displayDecorator ? ostk::core::utils::Print::Footer(anOutputStream) : void();
}

EcksteinUstinov EcksteinUstinov::COE(const classicalOE& aCOE)
{
    const Vector6d osculatingVector = NonSingularVectorFromCOE(aCOE);

    return FromSIVector(SolveMeanElements(osculatingVector, osculatingVector, ComputeShortPeriodicVariations));
}

EcksteinUstinov EcksteinUstinov::Cartesian(
    const classicalOE::CartesianState& aCartesianState, const Derived& aGravitationalParameter
)
{
    return EcksteinUstinov::COE(classicalOE::Cartesian(aCartesianState, aGravitationalParameter));
}

EcksteinUstinov EcksteinUstinov::FromSIVector(const Vector6d& aVector)
{
    return {
        Length::Meters(aVector[0]),
        Angle::Radians(aVector[1]),
        aVector[2],
        aVector[3],
        Angle::Radians(aVector[4]),
        Angle::Radians(aVector[5]),
    };
}

Vector6d EcksteinUstinov::ComputeShortPeriodicVariations(const Vector6d& aMeanElementsVector)
{
    // Spiridonova, Kirschner and Hugentobler (2014), Section 2.2 (simplified expressions of Eckstein and Hechler,
    // 1970). The J2 first-order perturbations, and the J2 second-order perturbations of the semi-major axis.

    static const double equatorialRadius = EarthGravitationalModel::EGM2008.equatorialRadius_.inMeters();
    static const double J2 = EarthGravitationalModel::EGM2008.J2_;

    const double a0 = aMeanElementsVector[0];
    const double lambda0 = aMeanElementsVector[1];
    const double l0 = aMeanElementsVector[2];  // ex
    const double h0 = aMeanElementsVector[3];  // ey
    const double i0 = aMeanElementsVector[4];

    if (a0 <= 0.0)
    {
        throw ostk::core::error::RuntimeError("Semi-major axis [{}] must be positive.", a0);
    }

    const double G2 = -J2 * (equatorialRadius / a0) * (equatorialRadius / a0);
    const double beta0 = std::sin(i0);
    const double beta0Squared = beta0 * beta0;
    // lambda': ratio of the J2-perturbed argument of latitude rate to the mean motion. The paper prints sin(i) instead
    // of sin^2(i) in this factor, a misprint (the Eckstein-Hechler theory uses sin^2(i), see e.g. the `rdl` factor of
    // Orekit's EcksteinHechlerPropagator): at moderate inclinations, sin(i) leaves meter-level 2/rev residuals in the
    // mean semi-major axis.
    const double lambdaStar = 1.0 - (3.0 / 2.0) * G2 * (3.0 - 4.0 * beta0Squared);
    // The paper writes sqrt(1 - beta0^2) for cos(i), which only holds for prograde orbits
    const double xi0 = std::cos(i0);

    const double cosLambda = std::cos(lambda0);
    const double sinLambda = std::sin(lambda0);
    const double cos2Lambda = std::cos(2.0 * lambda0);
    const double sin2Lambda = std::sin(2.0 * lambda0);
    const double cos3Lambda = std::cos(3.0 * lambda0);
    const double sin3Lambda = std::sin(3.0 * lambda0);
    const double cos4Lambda = std::cos(4.0 * lambda0);
    const double sin4Lambda = std::sin(4.0 * lambda0);

    const double da =
        -(3.0 / 2.0) * (a0 / lambdaStar) * G2 *
            ((2.0 - (7.0 / 2.0) * beta0Squared) * l0 * cosLambda + (2.0 - (5.0 / 2.0) * beta0Squared) * h0 * sinLambda +
             beta0Squared * cos2Lambda + (7.0 / 2.0) * beta0Squared * (l0 * cos3Lambda + h0 * sin3Lambda)) +
        (3.0 / 4.0) * a0 * G2 * G2 * beta0Squared *
            (7.0 * (2.0 - 3.0 * beta0Squared) * cos2Lambda + beta0Squared * cos4Lambda);

    const double dh =
        -(3.0 / (2.0 * lambdaStar)) * G2 *
        ((1.0 - (7.0 / 4.0) * beta0Squared) * sinLambda + (1.0 - 3.0 * beta0Squared) * l0 * sin2Lambda +
         (-(3.0 / 2.0) + 2.0 * beta0Squared) * h0 * cos2Lambda + (7.0 / 12.0) * beta0Squared * sin3Lambda +
         (17.0 / 8.0) * beta0Squared * (l0 * sin4Lambda - h0 * cos4Lambda));

    const double dl =
        -(3.0 / (2.0 * lambdaStar)) * G2 *
        ((1.0 - (5.0 / 4.0) * beta0Squared) * cosLambda + (1.0 / 2.0) * (3.0 - 5.0 * beta0Squared) * l0 * cos2Lambda +
         (2.0 - (3.0 / 2.0) * beta0Squared) * h0 * sin2Lambda + (7.0 / 12.0) * beta0Squared * cos3Lambda +
         (17.0 / 8.0) * beta0Squared * (l0 * cos4Lambda + h0 * sin4Lambda));

    const double di =
        -(3.0 / (4.0 * lambdaStar)) * G2 * beta0 * xi0 *
        (-l0 * cosLambda + h0 * sinLambda + cos2Lambda + (7.0 / 3.0) * l0 * cos3Lambda + (7.0 / 3.0) * h0 * sin3Lambda);

    const double dRaan = (3.0 / (2.0 * lambdaStar)) * G2 * xi0 *
                         ((7.0 / 2.0) * l0 * sinLambda - (5.0 / 2.0) * h0 * cosLambda - (1.0 / 2.0) * sin2Lambda -
                          (7.0 / 6.0) * l0 * sin3Lambda + (7.0 / 6.0) * h0 * cos3Lambda);

    const double dLambda =
        -(3.0 / (2.0 * lambdaStar)) * G2 *
        ((10.0 - (119.0 / 8.0) * beta0Squared) * l0 * sinLambda + ((85.0 / 8.0) * beta0Squared - 9.0) * h0 * cosLambda +
         (2.0 * beta0Squared - (1.0 / 2.0)) * sin2Lambda +
         (-(7.0 / 6.0) + (119.0 / 24.0) * beta0Squared) * (l0 * sin3Lambda - h0 * cos3Lambda) -
         (3.0 - (21.0 / 4.0) * beta0Squared) * l0 * sinLambda + (3.0 - (15.0 / 4.0) * beta0Squared) * h0 * cosLambda -
         (3.0 / 4.0) * beta0Squared * sin2Lambda - (21.0 / 12.0) * beta0Squared * (l0 * sin3Lambda - h0 * cos3Lambda));

    return {da, dLambda, dl, dh, di, dRaan};
}

Vector6d EcksteinUstinov::NonSingularVectorFromCOE(const classicalOE& aCOE)
{
    const double eccentricity = aCOE.getEccentricity();
    const double aop = aCOE.getAop().inRadians();

    return {
        aCOE.getSemiMajorAxis().inMeters(),
        WrapTwoPi(aop + aCOE.getMeanAnomaly().inRadians()),
        eccentricity * std::cos(aop),
        eccentricity * std::sin(aop),
        aCOE.getInclination().inRadians(),
        WrapTwoPi(aCOE.getRaan().inRadians()),
    };
}

classicalOE EcksteinUstinov::COEFromNonSingularVector(const Vector6d& aVector)
{
    const double eccentricity = std::hypot(aVector[2], aVector[3]);
    const double aop = WrapTwoPi(std::atan2(aVector[3], aVector[2]));

    return classicalOE::FromSIVector(
        {
            aVector[0],
            eccentricity,
            aVector[4],
            WrapTwoPi(aVector[5]),
            aop,
            WrapTwoPi(aVector[1] - aop),
        },
        classicalOE::AnomalyType::Mean
    );
}

Vector6d EcksteinUstinov::SolveMeanElements(
    const Vector6d& anOsculatingVector,
    const Vector6d& anInitialMeanVector,
    const std::function<Vector6d(const Vector6d&)>& aVariationsFunction
)
{
    // Fixed-point iteration: mean_{k+1} = osculating - variations(mean_k)

    static const Size maximumIterationCount = 100;
    static const double tolerance = 1e-6;  // [m]

    const double semiMajorAxis = anOsculatingVector[0];

    Vector6d meanVector = anInitialMeanVector;

    for (Size iteration = 0; iteration < maximumIterationCount; ++iteration)
    {
        const Vector6d osculatingVector = ApplyVariations(meanVector, aVariationsFunction(meanVector));

        Vector6d residual = anOsculatingVector - osculatingVector;
        residual[1] = WrapPi(residual[1]);
        residual[5] = WrapPi(residual[5]);

        meanVector += residual;
        meanVector[1] = WrapTwoPi(meanVector[1]);
        meanVector[5] = WrapTwoPi(meanVector[5]);

        // Residual expressed as a distance [m]
        const double residualMagnitude =
            std::max(std::abs(residual[0]), semiMajorAxis * residual.segment(1, 5).cwiseAbs().maxCoeff());

        if (residualMagnitude < tolerance)
        {
            return meanVector;
        }
    }

    throw ostk::core::error::RuntimeError(
        "Conversion from osculating to mean elements did not converge after [{}] iterations.", maximumIterationCount
    );
}

Vector6d EcksteinUstinov::ApplyVariations(const Vector6d& aMeanVector, const Vector6d& aVariationsVector)
{
    Vector6d osculatingVector = aMeanVector + aVariationsVector;

    osculatingVector[1] = WrapTwoPi(osculatingVector[1]);
    osculatingVector[5] = WrapTwoPi(osculatingVector[5]);

    return osculatingVector;
}

}  // namespace eu
}  // namespace model
}  // namespace orbit
}  // namespace trajectory
}  // namespace astrodynamics
}  // namespace ostk
