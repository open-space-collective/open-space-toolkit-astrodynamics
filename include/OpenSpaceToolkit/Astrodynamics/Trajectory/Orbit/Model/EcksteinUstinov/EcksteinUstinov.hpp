/// Apache License 2.0

#ifndef __OpenSpaceToolkit_Astrodynamics_Trajectory_Orbit_Model_EcksteinUstinov_EcksteinUstinov__
#define __OpenSpaceToolkit_Astrodynamics_Trajectory_Orbit_Model_EcksteinUstinov_EcksteinUstinov__

#include <OpenSpaceToolkit/Core/Type/Shared.hpp>

#include <OpenSpaceToolkit/Mathematics/Object/Vector.hpp>

#include <OpenSpaceToolkit/Physics/Coordinate/Frame.hpp>
#include <OpenSpaceToolkit/Physics/Unit/Derived.hpp>
#include <OpenSpaceToolkit/Physics/Unit/Derived/Angle.hpp>
#include <OpenSpaceToolkit/Physics/Unit/Length.hpp>

#include <OpenSpaceToolkit/Astrodynamics/Trajectory/Orbit/Model/Kepler/COE.hpp>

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

using ostk::core::type::Shared;

using ostk::mathematics::object::Vector6d;

using ostk::physics::coordinate::Frame;
using ostk::physics::unit::Angle;
using ostk::physics::unit::Derived;
using ostk::physics::unit::Length;

using classicalOE = ostk::astrodynamics::trajectory::orbit::model::kepler::COE;

/// @brief Eckstein-Ustinov (EU) mean orbital elements, also called J2-mean elements.
///
/// Mean elements for near-circular orbits, obtained by removing the short-periodic J2 perturbations of the
/// Eckstein-Ustinov theory: first order in every element, and second order in the semi-major axis. The expressions are
/// the ones given in Spiridonova, Kirschner and Hugentobler (2014), Section 2.2, with two remarks:
/// - the factor lambda' uses sin^2(i) (instead of sin(i), a misprint), as in the Eckstein-Hechler theory: at moderate
///   inclinations, sin(i) leaves meter-level short-periodic residuals in the mean semi-major axis;
/// - the inclination and right ascension of the ascending node perturbations use cos(i) (instead of sqrt(1 -
/// sin^2(i))),
///   so that they also hold for retrograde orbits.
///
/// The elements are non-singular for near-circular orbits:
/// - a: semi-major axis
/// - u: mean argument of latitude (argument of periapsis + mean anomaly)
/// - ex: x-component of the eccentricity vector (e cos(argument of periapsis))
/// - ey: y-component of the eccentricity vector (e sin(argument of periapsis))
/// - i: inclination
/// - raan: right ascension of the ascending node
///
/// The theory is singular for equatorial orbits, and is intended for near-circular orbits (e << 0.1).
///
/// The conversion from osculating to mean elements is a fixed-point iteration on the mean elements.
///
/// J2 acts about the Earth's rotation pole: the cartesian states should be expressed in a frame whose z-axis is the
/// true pole of date (e.g. the TOD frame). In GCRF, the pole offset (about 0.3 deg in 2025) leaves short-periodic
/// residuals of a few tens of meters in the mean elements.
///
/// @ref Spiridonova, S., Kirschner, M. and Hugentobler, U., 2014. Precise mean orbital elements determination for LEO
/// monitoring and maintenance. 24th International Symposium on Space Flight Dynamics (ISSFD), Laurel, MD, USA.
/// https://www.issfd.org/ISSFD_2014/ISSFD24_Paper_S8-2_Spiridonova.pdf
/// @ref Eckstein, M.C. and Hechler, H., 1970. A reliable derivation of the perturbations due to any zonal and tesseral
/// harmonics of the geopotential for nearly-circular satellite orbits. ESOC, ESRO SR-13.
/// @ref Ustinov, B.A., 1967. Motion of satellites along low-eccentricity orbits in a noncentral terrestrial
/// gravitational field. Cosmic Research 5, p. 159.
class EcksteinUstinov
{
   public:
    /// @brief Constructor.
    ///
    /// @code{.cpp}
    ///     EcksteinUstinov eu = {
    ///         Length::Kilometers(6900.0),
    ///         Angle::Degrees(45.0),
    ///         0.0001,
    ///         0.0002,
    ///         Angle::Degrees(53.0),
    ///         Angle::Degrees(10.0)
    ///     } ;
    /// @endcode
    ///
    /// @param aSemiMajorAxis A mean semi-major axis.
    /// @param anArgumentOfLatitude A mean argument of latitude (argument of periapsis + mean anomaly).
    /// @param anEccentricityX A mean x-component of the eccentricity vector (e cos(argument of periapsis)).
    /// @param anEccentricityY A mean y-component of the eccentricity vector (e sin(argument of periapsis)).
    /// @param anInclination A mean inclination.
    /// @param aRaan A mean right ascension of the ascending node.
    EcksteinUstinov(
        const Length& aSemiMajorAxis,
        const Angle& anArgumentOfLatitude,
        const double& anEccentricityX,
        const double& anEccentricityY,
        const Angle& anInclination,
        const Angle& aRaan
    );

    /// @brief Destructor.
    virtual ~EcksteinUstinov() = default;

    /// @brief Equal to operator.
    ///
    /// @param anEcksteinUstinov A set of Eckstein-Ustinov mean elements.
    /// @return True if equal.
    bool operator==(const EcksteinUstinov& anEcksteinUstinov) const;

    /// @brief Not equal to operator.
    ///
    /// @param anEcksteinUstinov A set of Eckstein-Ustinov mean elements.
    /// @return True if not equal.
    bool operator!=(const EcksteinUstinov& anEcksteinUstinov) const;

    /// @brief Output stream operator.
    ///
    /// @param anOutputStream An output stream.
    /// @param anEcksteinUstinov A set of Eckstein-Ustinov mean elements.
    /// @return A reference to the output stream.
    friend std::ostream& operator<<(std::ostream& anOutputStream, const EcksteinUstinov& anEcksteinUstinov);

    /// @brief Get the mean semi-major axis.
    ///
    /// @return The mean semi-major axis.
    const Length& getSemiMajorAxis() const;

    /// @brief Get the mean argument of latitude (argument of periapsis + mean anomaly).
    ///
    /// @return The mean argument of latitude.
    const Angle& getArgumentOfLatitude() const;

    /// @brief Get the mean x-component of the eccentricity vector (e cos(argument of periapsis)).
    ///
    /// @return The mean x-component of the eccentricity vector.
    double getEccentricityX() const;

    /// @brief Get the mean y-component of the eccentricity vector (e sin(argument of periapsis)).
    ///
    /// @return The mean y-component of the eccentricity vector.
    double getEccentricityY() const;

    /// @brief Get the mean eccentricity.
    ///
    /// @return The mean eccentricity.
    double getEccentricity() const;

    /// @brief Get the mean inclination.
    ///
    /// @return The mean inclination.
    const Angle& getInclination() const;

    /// @brief Get the mean right ascension of the ascending node.
    ///
    /// @return The mean right ascension of the ascending node.
    const Angle& getRaan() const;

    /// @brief Get the mean argument of periapsis.
    ///
    /// @return The mean argument of periapsis, in [0, 2pi) (zero for a circular orbit).
    Angle getAop() const;

    /// @brief Get the mean mean anomaly.
    ///
    /// @return The mean mean anomaly, in [0, 2pi).
    Angle getMeanAnomaly() const;

    /// @brief Get the mean elements as a vector in SI units.
    ///
    /// @return The vector [a [m], u [rad], ex [-], ey [-], i [rad], raan [rad]].
    Vector6d getSIVector() const;

    /// @brief Convert to osculating classical orbital elements (COE).
    ///
    /// @code{.cpp}
    ///     EcksteinUstinov eu = { ... } ;
    ///     COE coe = eu.toCOE() ;
    /// @endcode
    ///
    /// @return The osculating classical orbital elements (with a mean anomaly).
    virtual classicalOE toCOE() const;

    /// @brief Get the osculating cartesian state (position, velocity).
    ///
    /// @code{.cpp}
    ///     EcksteinUstinov eu = { ... } ;
    ///     COE::CartesianState cartesianState =
    ///     eu.getCartesianState(EarthGravitationalModel::EGM2008.gravitationalParameter_, Frame::GCRF()) ;
    /// @endcode
    ///
    /// @param aGravitationalParameter A gravitational parameter.
    /// @param aFrameSPtr A (quasi-inertial) frame.
    /// @return The osculating cartesian state.
    virtual classicalOE::CartesianState getCartesianState(
        const Derived& aGravitationalParameter, const Shared<const Frame>& aFrameSPtr
    ) const;

    /// @brief Print the mean elements.
    ///
    /// @param anOutputStream An output stream.
    /// @param displayDecorator If true, display the decorator.
    virtual void print(std::ostream& anOutputStream, bool displayDecorator = true) const;

    /// @brief Construct from osculating classical orbital elements (COE).
    ///
    /// @code{.cpp}
    ///     COE coe = { ... } ;
    ///     EcksteinUstinov eu = EcksteinUstinov::COE(coe) ;
    /// @endcode
    ///
    /// @param aCOE A set of osculating classical orbital elements.
    /// @return The Eckstein-Ustinov mean elements.
    static EcksteinUstinov COE(const classicalOE& aCOE);

    /// @brief Construct from an osculating cartesian state.
    ///
    /// @code{.cpp}
    ///     COE::CartesianState cartesianState = { position, velocity } ;
    ///     EcksteinUstinov eu = EcksteinUstinov::Cartesian(cartesianState,
    ///     EarthGravitationalModel::EGM2008.gravitationalParameter_) ;
    /// @endcode
    ///
    /// @param aCartesianState An osculating cartesian state, expressed in a (quasi-inertial) frame.
    /// @param aGravitationalParameter A gravitational parameter.
    /// @return The Eckstein-Ustinov mean elements.
    static EcksteinUstinov Cartesian(
        const classicalOE::CartesianState& aCartesianState, const Derived& aGravitationalParameter
    );

    /// @brief Construct from a vector in SI units.
    ///
    /// @param aVector A vector [a [m], u [rad], ex [-], ey [-], i [rad], raan [rad]].
    /// @return The Eckstein-Ustinov mean elements.
    static EcksteinUstinov FromSIVector(const Vector6d& aVector);

    /// @brief Compute the Eckstein-Ustinov short-periodic J2 variations (osculating - mean) of the non-singular
    /// elements.
    ///
    /// @param aMeanElementsVector Mean elements [a [m], u [rad], ex [-], ey [-], i [rad], raan [rad]].
    /// @return The variations [da [m], du [rad], dex [-], dey [-], di [rad], draan [rad]].
    static Vector6d ComputeShortPeriodicVariations(const Vector6d& aMeanElementsVector);

    /// @brief Convert a set of classical orbital elements to non-singular elements.
    ///
    /// @param aCOE A set of classical orbital elements.
    /// @return The vector [a [m], u [rad], ex [-], ey [-], i [rad], raan [rad]], u being the mean argument of
    /// latitude.
    static Vector6d NonSingularVectorFromCOE(const classicalOE& aCOE);

    /// @brief Convert non-singular elements to a set of classical orbital elements.
    ///
    /// @param aVector A vector [a [m], u [rad], ex [-], ey [-], i [rad], raan [rad]], u being the mean argument of
    /// latitude.
    /// @return The classical orbital elements (with a mean anomaly).
    static classicalOE COEFromNonSingularVector(const Vector6d& aVector);

   protected:
    Length semiMajorAxis_;
    Angle argumentOfLatitude_;
    double eccentricityX_;
    double eccentricityY_;
    Angle inclination_;
    Angle raan_;

    /// @brief Compute the mean elements whose image through a mean-to-osculating mapping matches a set of osculating
    /// elements, through fixed-point iteration.
    ///
    /// @param anOsculatingVector Osculating elements [a, u, ex, ey, i, raan].
    /// @param anInitialMeanVector Initial guess of the mean elements [a, u, ex, ey, i, raan].
    /// @param aVariationsFunction A function returning the (osculating - mean) variations given mean elements.
    /// @return The mean elements [a, u, ex, ey, i, raan].
    static Vector6d SolveMeanElements(
        const Vector6d& anOsculatingVector,
        const Vector6d& anInitialMeanVector,
        const std::function<Vector6d(const Vector6d&)>& aVariationsFunction
    );

    /// @brief Apply variations to mean elements, wrapping the angles in [0, 2pi).
    ///
    /// @param aMeanVector Mean elements [a, u, ex, ey, i, raan].
    /// @param aVariationsVector Variations [da, du, dex, dey, di, draan].
    /// @return The osculating elements [a, u, ex, ey, i, raan].
    static Vector6d ApplyVariations(const Vector6d& aMeanVector, const Vector6d& aVariationsVector);
};

}  // namespace eu
}  // namespace model
}  // namespace orbit
}  // namespace trajectory
}  // namespace astrodynamics
}  // namespace ostk

#endif
