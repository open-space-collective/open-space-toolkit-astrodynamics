/// Apache License 2.0

#ifndef __OpenSpaceToolkit_Astrodynamics_Trajectory_Orbit_Model_EcksteinUstinov_EcksteinUstinovKaula__
#define __OpenSpaceToolkit_Astrodynamics_Trajectory_Orbit_Model_EcksteinUstinov_EcksteinUstinovKaula__

#include <OpenSpaceToolkit/Core/Type/Size.hpp>

#include <OpenSpaceToolkit/Mathematics/Object/Vector.hpp>

#include <OpenSpaceToolkit/Physics/Environment/Gravitational/Earth.hpp>
#include <OpenSpaceToolkit/Physics/Time/Instant.hpp>
#include <OpenSpaceToolkit/Physics/Unit/Derived.hpp>
#include <OpenSpaceToolkit/Physics/Unit/Derived/Angle.hpp>
#include <OpenSpaceToolkit/Physics/Unit/Length.hpp>

#include <OpenSpaceToolkit/Astrodynamics/Trajectory/Orbit/Model/EcksteinUstinov/EcksteinUstinov.hpp>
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

using ostk::core::type::Size;

using ostk::mathematics::object::Vector6d;

using ostk::physics::time::Instant;
using ostk::physics::unit::Angle;
using ostk::physics::unit::Derived;
using ostk::physics::unit::Length;
using EarthGravitationalModel = ostk::physics::environment::gravitational::Earth;

/// @brief Eckstein-Ustinov-Kaula mean orbital elements.
///
/// Mean elements for near-circular orbits, obtained by removing the periodic perturbations of a spherical harmonics
/// geopotential model, following the approach of Spiridonova, Kirschner and Hugentobler (2014):
/// 1. the Eckstein-Ustinov mean elements are computed (J2 short-periodic perturbations removed);
/// 2. the Kaula first-order periodic perturbations of the geopotential (zonal and tesseral, up to a given degree and
///    order) are evaluated and removed from the semi-major axis, the argument of latitude, the inclination and the
///    right ascension of the ascending node;
/// 3. the eccentricity vector is kept from the Eckstein-Ustinov theory, as the Kaula eccentricity perturbations are
///    singular for near-circular orbits.
///
/// Secular and resonant terms (frequency below 1% of the orbital frequency) are not removed.
///
/// The mapping from mean to osculating elements is: osculating = mean + variations(mean), and the conversion from
/// osculating to mean elements is the fixed-point inverse of this mapping (the reference implementation stops after the
/// first iteration, which leaves a second-order inconsistency).
///
/// The tesseral perturbations depend on the Earth orientation: the Greenwich mean sidereal time (IAU 1982) at the
/// epoch is used, and the right ascension of the ascending node is assumed to be measured from the (quasi-inertial)
/// x-axis of the frame in which the cartesian state is expressed (e.g. GCRF).
///
/// @ref https://github.com/decenter2021/osculating2mean
/// @ref Spiridonova, S., Kirschner, M. and Hugentobler, U., 2014. Precise mean orbital elements determination for LEO
/// monitoring and maintenance.
/// @ref Kaula, W.M., 2013. Theory of satellite geodesy: applications of satellites to geodesy. Courier Corporation.
/// @ref Hwang, C. and Hwang, L.S., 2002. Satellite orbit error due to geopotential model error using perturbation
/// theory: applications to ROCSAT-2 and COSMIC missions. Computers & geosciences, 28(3), pp.357-367.
class EcksteinUstinovKaula : public EcksteinUstinov
{
   public:
    /// @brief Maximum degree of the geopotential model.
    static constexpr Size MaximumDegree = 50;

    /// @brief Default degree of the geopotential model (used e.g. by guidance laws and event conditions).
    static constexpr Size DefaultDegree = 10;

    /// @brief Constructor.
    ///
    /// @code{.cpp}
    ///     EcksteinUstinovKaula euk = {
    ///         Length::Kilometers(6900.0),
    ///         Angle::Degrees(45.0),
    ///         0.0001,
    ///         0.0002,
    ///         Angle::Degrees(53.0),
    ///         Angle::Degrees(10.0),
    ///         Instant::J2000(),
    ///         10
    ///     } ;
    /// @endcode
    ///
    /// @param aSemiMajorAxis A mean semi-major axis.
    /// @param anArgumentOfLatitude A mean argument of latitude (argument of periapsis + mean anomaly).
    /// @param anEccentricityX A mean x-component of the eccentricity vector (e cos(argument of periapsis)).
    /// @param anEccentricityY A mean y-component of the eccentricity vector (e sin(argument of periapsis)).
    /// @param anInclination A mean inclination.
    /// @param aRaan A mean right ascension of the ascending node.
    /// @param anEpoch The epoch of the elements.
    /// @param aDegree The maximum degree (and order) of the geopotential model, in [2, 50].
    /// @param aGravitationalModelType The Earth gravitational model type (one with coefficient data files: EGM2008,
    /// EGM96, WGS84_EGM96 or EGM84).
    EcksteinUstinovKaula(
        const Length& aSemiMajorAxis,
        const Angle& anArgumentOfLatitude,
        const double& anEccentricityX,
        const double& anEccentricityY,
        const Angle& anInclination,
        const Angle& aRaan,
        const Instant& anEpoch,
        const Size& aDegree,
        const EarthGravitationalModel::Type& aGravitationalModelType = EarthGravitationalModel::Type::EGM96
    );

    /// @brief Equal to operator.
    ///
    /// @param anEcksteinUstinovKaula A set of Eckstein-Ustinov-Kaula mean elements.
    /// @return True if equal.
    bool operator==(const EcksteinUstinovKaula& anEcksteinUstinovKaula) const;

    /// @brief Not equal to operator.
    ///
    /// @param anEcksteinUstinovKaula A set of Eckstein-Ustinov-Kaula mean elements.
    /// @return True if not equal.
    bool operator!=(const EcksteinUstinovKaula& anEcksteinUstinovKaula) const;

    /// @brief Get the epoch.
    ///
    /// @return The epoch.
    const Instant& getEpoch() const;

    /// @brief Get the maximum degree (and order) of the geopotential model.
    ///
    /// @return The degree.
    Size getDegree() const;

    /// @brief Get the Earth gravitational model type.
    ///
    /// @return The Earth gravitational model type.
    EarthGravitationalModel::Type getGravitationalModelType() const;

    /// @brief Convert to osculating classical orbital elements (COE).
    ///
    /// @return The osculating classical orbital elements (with a mean anomaly).
    virtual classicalOE toCOE() const override;

    /// @brief Print the mean elements.
    ///
    /// @param anOutputStream An output stream.
    /// @param displayDecorator If true, display the decorator.
    virtual void print(std::ostream& anOutputStream, bool displayDecorator = true) const override;

    /// @brief Construct from osculating classical orbital elements (COE).
    ///
    /// @code{.cpp}
    ///     COE coe = { ... } ;
    ///     EcksteinUstinovKaula euk = EcksteinUstinovKaula::COE(coe, Instant::J2000(), 10) ;
    /// @endcode
    ///
    /// @param aCOE A set of osculating classical orbital elements.
    /// @param anEpoch The epoch of the elements.
    /// @param aDegree The maximum degree (and order) of the geopotential model, in [2, 50].
    /// @param aGravitationalModelType The Earth gravitational model type.
    /// @return The Eckstein-Ustinov-Kaula mean elements.
    static EcksteinUstinovKaula COE(
        const classicalOE& aCOE,
        const Instant& anEpoch,
        const Size& aDegree,
        const EarthGravitationalModel::Type& aGravitationalModelType = EarthGravitationalModel::Type::EGM96
    );

    /// @brief Construct from an osculating cartesian state.
    ///
    /// @code{.cpp}
    ///     COE::CartesianState cartesianState = { position, velocity } ;
    ///     EcksteinUstinovKaula euk = EcksteinUstinovKaula::Cartesian(
    ///         cartesianState, EarthGravitationalModel::EGM96.gravitationalParameter_, Instant::J2000(), 10
    ///     ) ;
    /// @endcode
    ///
    /// @param aCartesianState An osculating cartesian state, expressed in a (quasi-inertial) frame.
    /// @param aGravitationalParameter A gravitational parameter.
    /// @param anEpoch The epoch of the cartesian state.
    /// @param aDegree The maximum degree (and order) of the geopotential model, in [2, 50].
    /// @param aGravitationalModelType The Earth gravitational model type.
    /// @return The Eckstein-Ustinov-Kaula mean elements.
    static EcksteinUstinovKaula Cartesian(
        const classicalOE::CartesianState& aCartesianState,
        const Derived& aGravitationalParameter,
        const Instant& anEpoch,
        const Size& aDegree,
        const EarthGravitationalModel::Type& aGravitationalModelType = EarthGravitationalModel::Type::EGM96
    );

    /// @brief Compute the Kaula first-order periodic geopotential perturbations of the non-singular elements.
    ///
    /// The eccentricity vector components are not computed (they are singular for near-circular orbits) and are set to
    /// zero.
    ///
    /// @param aMeanElementsVector Mean elements [a [m], u [rad], ex [-], ey [-], i [rad], raan [rad]].
    /// @param anEpoch The epoch.
    /// @param aDegree The maximum degree (and order) of the geopotential model, in [2, 50].
    /// @param aGravitationalModelType The Earth gravitational model type.
    /// @return The perturbations [da [m], du [rad], 0, 0, di [rad], draan [rad]].
    static Vector6d ComputeKaulaPerturbations(
        const Vector6d& aMeanElementsVector,
        const Instant& anEpoch,
        const Size& aDegree,
        const EarthGravitationalModel::Type& aGravitationalModelType = EarthGravitationalModel::Type::EGM96
    );

    /// @brief Compute the periodic variations (osculating - mean) of the non-singular elements: Kaula perturbations for
    /// a, u, i and raan, and Eckstein-Ustinov short-periodic J2 variations for ex and ey.
    ///
    /// @param aMeanElementsVector Mean elements [a [m], u [rad], ex [-], ey [-], i [rad], raan [rad]].
    /// @param anEpoch The epoch.
    /// @param aDegree The maximum degree (and order) of the geopotential model, in [2, 50].
    /// @param aGravitationalModelType The Earth gravitational model type.
    /// @return The variations [da [m], du [rad], dex [-], dey [-], di [rad], draan [rad]].
    static Vector6d ComputePeriodicVariations(
        const Vector6d& aMeanElementsVector,
        const Instant& anEpoch,
        const Size& aDegree,
        const EarthGravitationalModel::Type& aGravitationalModelType = EarthGravitationalModel::Type::EGM96
    );

    /// @brief Compute the Greenwich mean sidereal time (IAU 1982), as used by the reference implementation.
    ///
    /// @param anInstant An instant.
    /// @return The Greenwich mean sidereal time, in [0, 2pi).
    static Angle ComputeGreenwichMeanSiderealTime(const Instant& anInstant);

   private:
    Instant epoch_;
    Size degree_;
    EarthGravitationalModel::Type gravitationalModelType_;
};

}  // namespace eu
}  // namespace model
}  // namespace orbit
}  // namespace trajectory
}  // namespace astrodynamics
}  // namespace ostk

#endif
