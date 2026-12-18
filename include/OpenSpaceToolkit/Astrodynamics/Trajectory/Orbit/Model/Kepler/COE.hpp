/// Apache License 2.0

#ifndef __OpenSpaceToolkit_Astrodynamics_Trajectory_Orbit_Model_Kepler_COE__
#define __OpenSpaceToolkit_Astrodynamics_Trajectory_Orbit_Model_Kepler_COE__

#include <limits>
#include <optional>

#include <OpenSpaceToolkit/Core/Container/Pair.hpp>
#include <OpenSpaceToolkit/Core/Type/Shared.hpp>
#include <OpenSpaceToolkit/Core/Type/String.hpp>

#include <OpenSpaceToolkit/Mathematics/Object/Vector.hpp>

#include <OpenSpaceToolkit/Physics/Coordinate/Frame.hpp>
#include <OpenSpaceToolkit/Physics/Coordinate/Position.hpp>
#include <OpenSpaceToolkit/Physics/Coordinate/Velocity.hpp>
#include <OpenSpaceToolkit/Physics/Environment/Object/Celestial/Sun.hpp>
#include <OpenSpaceToolkit/Physics/Time/Duration.hpp>
#include <OpenSpaceToolkit/Physics/Unit/Derived.hpp>
#include <OpenSpaceToolkit/Physics/Unit/Derived/Angle.hpp>
#include <OpenSpaceToolkit/Physics/Unit/Length.hpp>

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
namespace kepler
{

using ostk::core::container::Pair;
using ostk::core::type::Shared;
using ostk::core::type::String;

using ostk::mathematics::object::Vector6d;

using ostk::physics::coordinate::Frame;
using ostk::physics::coordinate::Position;
using ostk::physics::coordinate::Velocity;
using ostk::physics::environment::object::Celestial;
using ostk::physics::environment::object::celestial::Sun;
using ostk::physics::time::Duration;
using ostk::physics::time::Instant;
using ostk::physics::time::Time;
using ostk::physics::unit::Angle;
using ostk::physics::unit::Derived;
using ostk::physics::unit::Length;

/// @brief Classical Orbital Elements (COE)
///
/// @ref https://en.wikipedia.org/wiki/Orbital_elements
/// @ref http://help.agi.com/stk/index.htm#stk/vehSat_coordType_classical.htm
class COE
{
   public:
    enum class Element
    {
        SemiMajorAxis,      ///< Semi-major axis (a)
        Eccentricity,       ///< Eccentricity (e)
        Inclination,        ///< Inclination (i)
        Raan,               ///< Right Ascension of the Ascending Node (RAAN)
        Aop,                ///< Argument of Periapsis (AoP)
        TrueAnomaly,        ///< True anomaly
        MeanAnomaly,        ///< Mean anomaly
        EccentricAnomaly,   ///< Eccentric anomaly
        ArgumentOfLatitude  ///< Argument of latitude
    };

    enum class AnomalyType
    {
        True,       ///< True anomaly
        Mean,       ///< Mean anomaly
        Eccentric,  ///< Eccentric anomaly
    };

    typedef Pair<Position, Velocity> CartesianState;

    /// @brief Constructor
    ///
    /// @code{.cpp}
    ///     COE coe = {
    ///         Length::Kilometers(7000.0),
    ///         0.001,
    ///         Angle::Degrees(97.4),
    ///         Angle::Degrees(0.0),
    ///         Angle::Degrees(0.0),
    ///         Angle::Degrees(0.0)
    ///     } ;
    /// @endcode
    ///
    /// @param aSemiMajorAxis A semi-major axis
    /// @param anEccentricity An eccentricity
    /// @param anInclination An inclination
    /// @param aRaan A raan
    /// @param anAop An aop
    /// @param aTrueAnomaly A true anomaly
    COE(const Length& aSemiMajorAxis,
        double anEccentricity,
        const Angle& anInclination,
        const Angle& aRaan,
        const Angle& anAop,
        const Angle& aTrueAnomaly);

    /// @brief Equal to operator
    ///
    /// @param aCOE A set of COE
    /// @return True if COEs are equal
    bool operator==(const COE& aCOE) const;

    /// @brief Not Equal to operator
    ///
    /// @param aCOE A set of COE
    /// @return True if COEs are not equal
    bool operator!=(const COE& aCOE) const;

    /// @brief Output stream operator
    ///
    /// @code{.cpp}
    ///                  std::cout << COE(...);
    /// @endcode
    ///
    /// @param anOutputStream An output stream
    /// @param aCOE A set of COE
    /// @return A reference to output stream
    friend std::ostream& operator<<(std::ostream& anOutputStream, const COE& aCOE);

    /// @brief Get Semi Major Axis
    ///
    /// @return Semi Major Axis
    const Length& getSemiMajorAxis() const;

    /// @brief Get Eccentricity
    ///
    /// @return Eccentricity
    double getEccentricity() const;

    /// @brief Get Inclination
    ///
    /// @return Inclination
    const Angle& getInclination() const;

    /// @brief Get Right ascenscion of the ascending node
    ///
    /// @return Right ascenscion of the ascending node
    const Angle& getRaan() const;

    /// @brief Get Argument of periapsis
    ///
    /// @return Argument of periapsis
    const Angle& getAop() const;

    /// @brief Get Argument of latitude
    ///
    /// @return Argument of latitude
    Angle getArgumentOfLatitude() const;

    /// @brief Get True anomaly
    ///
    /// @return True anomaly
    virtual Angle getTrueAnomaly() const;

    /// @brief Get Mean anomaly
    ///
    /// @return Mean anomaly
    virtual Angle getMeanAnomaly() const;

    /// @brief Get Eccentric anomaly
    ///
    /// @return Eccentric anomaly
    virtual Angle getEccentricAnomaly() const;

    /// @brief Get Periapsis radius
    ///
    /// @return Periapsis radius
    Length getPeriapsisRadius() const;

    /// @brief Get Apoapsis radius
    ///
    /// @return Apoapsis radius
    Length getApoapsisRadius() const;

    /// @brief Get Semi-Latus Rectum
    ///
    /// @return Semi-Latus Rectum
    Length getSemiLatusRectum() const;

    /// @brief Get Radial Distance
    ///
    /// @return Radiaul Distance
    Length getRadialDistance() const;

    /// @brief Get Angular Momentum
    ///
    /// @param aGravitationalParameter A gravitational parameter
    /// @return Angular Momentum
    Derived getAngularMomentum(const Derived& aGravitationalParameter) const;

    /// @brief Get Mean motion
    ///
    /// @param aGravitationalParameter A gravitational parameter
    /// @return Mean motion
    Derived getMeanMotion(const Derived& aGravitationalParameter) const;

    /// @brief Get Nodal precession rate
    ///
    /// @param aGravitationalParameter A gravitational parameter
    /// @param anEquatorialRadius An equatorial radius
    /// @param aJ2Parameter
    /// @return Nodal precession rate
    Derived getNodalPrecessionRate(
        const Derived& aGravitationalParameter, const Length& anEquatorialRadius, double aJ2Parameter
    ) const;

    /// @brief Get the along-track angular rate (argument of latitude angular rate) including J2 perturbations
    ///
    /// @param aGravitationalParameter A gravitational parameter
    /// @param anEquatorialRadius An equatorial radius
    /// @param aJ2Parameter A J2 parameter
    /// @return Argument of latitude angular rate
    Derived getArgumentOfLatitudeAngularRate(
        const Derived& aGravitationalParameter, const Length& anEquatorialRadius, double aJ2Parameter
    ) const;

    /// @brief Get Keplerian orbital period, computed from the semi-major axis using two-body dynamics only
    ///
    /// Does not account for any perturbations (e.g. J2, drag, third bodies).
    ///
    /// Ref: https://en.wikipedia.org/wiki/Orbital_period
    ///
    /// @param aGravitationalParameter A gravitational parameter
    /// @return Orbital period
    Duration getOrbitalPeriod(const Derived& aGravitationalParameter) const;

    /// @brief Get Nodal period (time between successive ascending node crossings) including J2 perturbations
    ///
    /// Accounts for J2 perturbations, including the J2-induced precession of the node.
    ///
    /// Ref: https://en.wikipedia.org/wiki/Nodal_period
    ///
    /// @param aGravitationalParameter A gravitational parameter
    /// @param anEquatorialRadius An equatorial radius
    /// @param aJ2Parameter A J2 parameter
    /// @return Nodal period
    Duration getNodalPeriod(
        const Derived& aGravitationalParameter, const Length& anEquatorialRadius, double aJ2Parameter
    ) const;

    /// @brief Get Cartesian state
    ///
    /// @code{.cpp}
    ///     COE coe = { ... } ;
    ///     Derived mu = EarthGravitationalModel::EGM2008.gravitationalParameter ;
    ///     COE::CartesianState cartesianState = coe.getCartesianState(mu, Frame::GCRF()) ;
    /// @endcode
    ///
    /// @param aGravitationalParameter A gravitational parameter
    /// @param aFrameSPtr A frame
    /// @return Cartesian state
    COE::CartesianState getCartesianState(const Derived& aGravitationalParameter, const Shared<const Frame>& aFrameSPtr)
        const;

    /// @brief Get vector of elements in SI units
    ///
    /// The vector is [a (meters), e, i (radians), raan (radians), aop (radians), anomaly (radians)].
    ///
    /// @param anAnomalyType An anomaly type
    /// @return Vector
    Vector6d getSIVector(const AnomalyType& anAnomalyType) const;

    /// @brief Print COE
    ///
    /// @param anOutputStream An output stream
    /// @param (optional) displayDecorators If true, display decorators
    void print(std::ostream& anOutputStream, bool displayDecorator = true) const;

    /// @brief Construct a COE from a cartesian state
    ///
    /// @code{.cpp}
    ///     COE::CartesianState cartesianState = { position, velocity } ;
    ///     Derived mu = Derived(3.986004418e14, Derived::Unit::GravitationalParameter()) ;
    ///     COE coe = COE::Cartesian(cartesianState, mu) ;
    /// @endcode
    ///
    /// @param aCartesianState A cartesian state
    /// @param aGravitationalParameter A gravitational parameter
    /// @return COE
    static COE Cartesian(const COE::CartesianState& aCartesianState, const Derived& aGravitationalParameter);

    /// @brief Construct a COE from a vector
    ///
    /// @code{.cpp}
    ///     Vector6d coeVector = { 7000000.0, 0.001, 1.7, 0.0, 0.0, 0.0 } ;
    ///     COE coe = COE::FromSIVector(coeVector, COE::AnomalyType::True) ;
    /// @endcode
    ///
    /// @param aCOEVector A vector [a (meters), e, i (radians), raan (radians), aop (radians), anomaly (radians)]
    /// @param anAnomalyType An anomaly type
    /// @return COE
    static COE FromSIVector(const Vector6d& aCOEVector, const AnomalyType& anAnomalyType);

    /// @brief Construct a frozen orbit from an incomplete set of COEs
    ///
    /// The critical angles for inclination are 63.4349 degrees and 116.5651 degrees.
    /// The critical angles for AoP are 90.0 degrees and 270.0 degrees.
    ///
    /// At a minimum, a semi-major axis and shared pointer to a central celestial body with a defined J2 and J3
    /// must be provided. In this case, the inclination and AoP are set to critical angles, and the eccentricity
    /// is derived from inclination. RAAN and true anomaly default to zero degrees.
    ///
    /// Additionally, the following combinations of inputs are supported:
    /// - AoP (inclination set to critical value, eccentricity derived)
    /// - AoP and eccentricity (inclination derived)
    /// - AoP and inclination, but at least one of them must be a critical value (eccentricity derived)
    /// - Inclination (AoP set to critical value, eccentricity derived)
    /// - Eccentricity (AoP set to critical value, inclination derived)
    ///
    /// Note that inclination and eccentricity cannot both be provided.
    ///
    /// RAAN and True Anomaly may be provided alongside any of these arguments, and will be passed through
    /// to the resulting COE as they do not impact the frozen orbit condition.
    ///
    /// @param aSemiMajorAxis A semi-major axis
    /// @param aCelestialObjectSPtr A shared pointer to a central celestial body
    /// @param anEccentricity An eccentricity
    /// @param anInclination An inclination (std::nullopt if not provided)
    /// @param aRaan A raan
    /// @param anAop An aop (std::nullopt if not provided)
    /// @param aTrueAnomaly A true anomaly
    /// @return COE
    static COE FrozenOrbit(
        const Length& aSemiMajorAxis,
        const Shared<const Celestial>& aCelestialObjectSPtr,
        const std::optional<double>& anEccentricity = std::nullopt,
        const std::optional<Angle>& anInclination = std::nullopt,
        const Angle& aRaan = Angle::Degrees(0.0),
        const std::optional<Angle>& anAop = std::nullopt,
        const Angle& aTrueAnomaly = Angle::Degrees(0.0)
    );

    /// @brief Construct a frozen orbit from an incomplete set of COEs
    ///
    /// The critical angles for inclination are 63.4349 degrees and 116.5651 degrees.
    /// The critical angles for AoP are 90.0 degrees and 270.0 degrees.
    ///
    /// At a minimum, a semi-major axis, equatorial radius, J2, and J3 must be provided. In this case,
    /// the inclination and AoP are set to critical angles, and the eccentricity is derived from inclination.
    /// RAAN and true anomaly default to zero degrees.
    ///
    /// Additionally, the following combinations of inputs are supported:
    /// - AoP (inclination set to critical value, eccentricity derived)
    /// - AoP and eccentricity (inclination derived)
    /// - AoP and inclination, but at least one of them must be a critical value (eccentricity derived)
    /// - Inclination (AoP set to critical value, eccentricity derived)
    /// - Eccentricity (AoP set to critical value, inclination derived)
    ///
    /// Note that inclination and eccentricity cannot both be provided.
    ///
    /// RAAN and True Anomaly may be provided alongside any of these arguments, and will be passed through
    /// to the resulting COE as they do not impact the frozen orbit condition.
    ///
    /// @param aSemiMajorAxis A semi-major axis
    /// @param anEquatorialRadius An equatorial radius
    /// @param aJ2 A J2
    /// @param aJ3 A J3
    /// @param anEccentricity An eccentricity
    /// @param anInclination An inclination (std::nullopt if not provided)
    /// @param aRaan A raan
    /// @param anAop An aop (std::nullopt if not provided)
    /// @param aTrueAnomaly A true anomaly
    /// @return COE
    static COE FrozenOrbit(
        const Length& aSemiMajorAxis,
        const Length& anEquatorialRadius,
        double aJ2,
        double aJ3,
        const std::optional<double>& anEccentricity = std::nullopt,
        const std::optional<Angle>& anInclination = std::nullopt,
        const Angle& aRaan = Angle::Degrees(0.0),
        const std::optional<Angle>& anAop = std::nullopt,
        const Angle& aTrueAnomaly = Angle::Degrees(0.0)
    );

    /// @brief Convert True anomaly to Eccentric anomaly
    ///
    /// @param aTrueAnomaly A true anomaly
    /// @param anEccentricity An eccentricity
    /// @return Eccentric anomaly
    static Angle EccentricAnomalyFromTrueAnomaly(const Angle& aTrueAnomaly, double anEccentricity);

    /// @brief Convert Eccentric anomaly to True anomaly
    ///
    /// @param anEccentricAnomaly An eccentric anomaly
    /// @param anEccentricity An eccentricity
    /// @return True anomaly
    static Angle TrueAnomalyFromEccentricAnomaly(const Angle& anEccentricAnomaly, double anEccentricity);

    /// @brief Convert Mean anomaly to Eccentric anomaly
    ///
    /// @param aMeanAnomaly A mean anomaly
    /// @param anEccentricity An eccentricity
    /// @return Eccentric anomaly
    static Angle MeanAnomalyFromEccentricAnomaly(const Angle& anEccentricAnomaly, double anEccentricity);

    /// @brief Convert Eccentric anomaly to Mean anomaly
    ///
    /// @param anEccentricAnomaly An eccentric anomaly
    /// @param anEccentricity An eccentricity
    /// @param aTolerance a tolerance
    /// @return Mean anomaly
    static Angle EccentricAnomalyFromMeanAnomaly(const Angle& aMeanAnomaly, double anEccentricity, double aTolerance);

    /// @brief Convert Mean anomaly to True anomaly
    ///
    /// @param aMeanAnomaly A mean anomaly
    /// @param anEccentricity An eccentricity
    /// @param aTolerance a tolerance
    /// @return True anomaly
    static Angle TrueAnomalyFromMeanAnomaly(const Angle& aMeanAnomly, double anEccentricity, double aTolerance);

    /// @brief Compute the semi-latus rectum of the orbit.
    ///
    /// @param aSemiMajorAxis Semi-major axis of the orbit in meters.
    /// @param anEccentricity Eccentricity of the orbit.
    /// @return Semi-latus rectum in meters.
    static double ComputeSemiLatusRectum(double aSemiMajorAxis, double anEccentricity);

    /// @brief Compute the angular momentum of the orbit.
    ///
    /// @param aSemiMajorAxis Semi-major axis of the orbit in meters.
    /// @param anEccentricity Eccentricity of the orbit.
    /// @param aGravitationalParameter Gravitational parameter.
    /// @return Angular momentum.
    static double ComputeAngularMomentum(
        double aSemiMajorAxis, double anEccentricity, const Derived& aGravitationalParameter
    );

    /// @brief Compute the angular momentum of the orbit.
    ///
    /// @param aSemiLatusRectum Semi-latus rectum of the orbit in meters.
    /// @param aGravitationalParameter Gravitational parameter.
    /// @return Angular momentum.
    static double ComputeAngularMomentum(double aSemiLatusRectum, const Derived& aGravitationalParameter);

    /// @brief Compute the radial distance at a given true anomaly.
    ///
    /// @param aSemiMajorAxis Semi-major axis of the orbit in meters.
    /// @param anEccentricity Eccentricity of the orbit.
    /// @param aTrueAnomaly True anomaly in radians.
    /// @return Radial distance in meters.
    static double ComputeRadialDistance(double aSemiMajorAxis, double anEccentricity, double aTrueAnomaly);

    /// @brief Compute the periapsis radius of the orbit.
    ///
    /// @param aSemiMajorAxis Semi-major axis of the orbit in meters.
    /// @param anEccentricity Eccentricity of the orbit.
    /// @return Periapsis radius in meters.
    static double ComputePeriapsisRadius(double aSemiMajorAxis, double anEccentricity);

    /// @brief Compute the apoapsis radius of the orbit.
    ///
    /// @param aSemiMajorAxis Semi-major axis of the orbit in meters.
    /// @param anEccentricity Eccentricity of the orbit.
    /// @return Apoapsis radius in meters.
    static double ComputeApoapsisRadius(double aSemiMajorAxis, double anEccentricity);

    /// @brief Compute the mean motion of the orbit.
    ///
    /// @param aSemiMajorAxis Semi-major axis of the orbit in meters.
    /// @param aGravitationalParameter Gravitational parameter.
    /// @return Mean motion in radians per second.
    static double ComputeMeanMotion(double aSemiMajorAxis, const Derived& aGravitationalParameter);

    /// @brief Compute the Keplerian orbital period of the orbit, using two-body dynamics only.
    ///
    /// Does not account for any perturbations (e.g. J2, drag, third bodies).
    ///
    /// Ref: https://en.wikipedia.org/wiki/Orbital_period
    ///
    /// @param aSemiMajorAxis Semi-major axis of the orbit in meters.
    /// @param aGravitationalParameter Gravitational parameter.
    /// @return Orbital period in seconds.
    static double ComputeOrbitalPeriod(double aSemiMajorAxis, const Derived& aGravitationalParameter);

    /// @brief Compute the nodal precession rate of the orbit.
    ///
    /// @param aSemiMajorAxis Semi-major axis of the orbit in meters.
    /// @param anEccentricity Eccentricity of the orbit.
    /// @param anInclination Inclination of the orbit in radians.
    /// @param aGravitationalParameter Gravitational parameter.
    /// @param anEquatorialRadius Equatorial radius of the central body in meters.
    /// @param aJ2Parameter Second zonal harmonic coefficient.
    /// @return Nodal precession rate in radians per second.
    static double ComputeNodalPrecessionRate(
        double aSemiMajorAxis,
        double anEccentricity,
        double anInclination,
        const Derived& aGravitationalParameter,
        double anEquatorialRadius,
        double aJ2Parameter
    );

    /// @brief Compute the along-track angular rate (argument of latitude angular rate) including J2 perturbations.
    ///
    /// Sums the unperturbed mean motion with the secular J2 rates of the mean anomaly and the argument of periapsis.
    ///
    /// @param aSemiMajorAxis Semi-major axis of the orbit in meters.
    /// @param anEccentricity Eccentricity of the orbit.
    /// @param anInclination Inclination of the orbit in radians.
    /// @param aGravitationalParameter Gravitational parameter.
    /// @param anEquatorialRadius Equatorial radius of the central body in meters.
    /// @param aJ2Parameter Second zonal harmonic coefficient.
    /// @return Argument of latitude angular rate in radians per second.
    static double ComputeArgumentOfLatitudeAngularRate(
        double aSemiMajorAxis,
        double anEccentricity,
        double anInclination,
        const Derived& aGravitationalParameter,
        double anEquatorialRadius,
        double aJ2Parameter
    );

    /// @brief Compute the nodal period (time between successive ascending node crossings) including J2 perturbations.
    ///
    /// Accounts for J2 perturbations, including the J2-induced precession of the node.
    /// Valid for near-circular orbits (eccentricity close to, but not equal to, zero).
    ///
    /// Ref: https://en.wikipedia.org/wiki/Nodal_period
    ///
    /// @param aSemiMajorAxis Semi-major axis of the orbit in meters.
    /// @param anEccentricity Eccentricity of the orbit.
    /// @param anInclination Inclination of the orbit in radians.
    /// @param anArgumentOfPeriapsis Argument of periapsis of the orbit in radians.
    /// @param aGravitationalParameter Gravitational parameter.
    /// @param anEquatorialRadius Equatorial radius of the central body in meters.
    /// @param aJ2Parameter Second zonal harmonic coefficient.
    /// @return Nodal period in seconds.
    static double ComputeNodalPeriod(
        double aSemiMajorAxis,
        double anEccentricity,
        double anInclination,
        double anArgumentOfPeriapsis,
        const Derived& aGravitationalParameter,
        double anEquatorialRadius,
        double aJ2Parameter
    );

    /// @brief Compute Mean Local Time of the Ascending Node (MLTAN) from the RAAN and instant
    ///
    /// @note It is recommended to use the BrouwerLyddaneMean RAAN instead of the osculating RAAN for this computation
    /// to get a more stable result.
    ///
    /// @param raan Right Ascension of the Ascending Node
    /// @param anInstant The instant at which to compute LTAN
    /// @param sun A Sun model
    /// @param aFrameSPtr The frame in which the RAAN is measured (its Z axis is the reference pole). Defaults to
    /// GCRF. Use a frame aligned with the true pole (e.g. CIRF or TEME) when working with mean elements.
    /// @return Mean Local Time of the Ascending Node (MLTAN) in hours
    static Time ComputeMeanLTAN(
        const Angle& raan,
        const Instant& anInstant,
        const Sun& sun = Sun::Default(),
        const Shared<const Frame>& aFrameSPtr = Frame::GCRF()
    );

    /// @brief Compute Mean Local Time of the Descending Node (MLTDN) from the RAAN and instant
    ///
    /// @note It is recommended to use the BrouwerLyddaneMean RAAN instead of the osculating RAAN for this computation
    /// to get a more stable result.
    ///
    /// @param raan Right Ascension of the Ascending Node
    /// @param anInstant The instant at which to compute LTAN
    /// @param sun A Sun model
    /// @param aFrameSPtr The frame in which the RAAN is measured (its Z axis is the reference pole). Defaults to
    /// GCRF. Use a frame aligned with the true pole (e.g. CIRF or TEME) when working with mean elements.
    /// @return Mean Local Time of the Descending Node (MLTDN) in hours
    static Time ComputeMeanLTDN(
        const Angle& raan,
        const Instant& anInstant,
        const Sun& sun = Sun::Default(),
        const Shared<const Frame>& aFrameSPtr = Frame::GCRF()
    );

    /// @brief Compute Local Time of the Ascending Node (LTAN) from the RAAN and instant
    ///
    /// @note It is recommended to use the BrouwerLyddaneMean RAAN instead of the osculating RAAN for this computation
    /// to get a more stable result.
    ///
    /// @param raan Right Ascension of the Ascending Node
    /// @param anInstant The instant at which to compute LTAN
    /// @param sun A Sun model
    /// @param aFrameSPtr The frame in which the RAAN is measured (its Z axis is the reference pole). Defaults to
    /// GCRF. Use a frame aligned with the true pole (e.g. CIRF or TEME) when working with mean elements.
    /// @return Local Time of the Ascending Node (LTAN) in hours
    static Time ComputeLTAN(
        const Angle& raan,
        const Instant& anInstant,
        const Sun& sun = Sun::Default(),
        const Shared<const Frame>& aFrameSPtr = Frame::GCRF()
    );

    /// @brief Compute Local Time of the Descending Node (LTDN) from the RAAN and instant
    ///
    /// @note It is recommended to use the BrouwerLyddaneMean RAAN instead of the osculating RAAN for this computation
    /// to get a more stable result.
    ///
    /// @param raan Right Ascension of the Ascending Node
    /// @param anInstant The instant at which to compute LTAN
    /// @param sun A Sun model
    /// @param aFrameSPtr The frame in which the RAAN is measured (its Z axis is the reference pole). Defaults to
    /// GCRF. Use a frame aligned with the true pole (e.g. CIRF or TEME) when working with mean elements.
    /// @return Local Time of the Descending Node (LTDN) in hours
    static Time ComputeLTDN(
        const Angle& raan,
        const Instant& anInstant,
        const Sun& sun = Sun::Default(),
        const Shared<const Frame>& aFrameSPtr = Frame::GCRF()
    );

    /// @brief Compute the Sun-synchronous inclination for a given semi-major axis and eccentricity
    ///
    /// @ref https://github.com/JuliaSpace/SatelliteAnalysis.jl/blob/main/src/sun_synchronous_orbits.jl
    ///
    /// @param aSemiMajorAxis A semi-major axis
    /// @param anEccentricity An eccentricity
    /// @param aCelestialObjectSPtr A shared pointer to a central celestial body
    /// @return Sun-synchronous inclination
    static Angle ComputeSunSynchronousInclination(
        const Length& aSemiMajorAxis, double anEccentricity, const Shared<const Celestial>& aCelestialObjectSPtr
    );

    /// @brief Compute the Right Ascension of the Ascending Node (RAAN) from Local Time of the Ascending Node (LTAN)
    ///
    /// @param aLocalTimeAtAscendingNode A local time at ascending node
    /// @param anEpoch An epoch
    /// @param aCelestialObjectSPtr A shared pointer to a central celestial body
    /// @param sun A Sun model
    /// @param aFrameSPtr The frame in which the RAAN is measured (its Z axis is the reference pole). Defaults to
    /// GCRF. Use a frame aligned with the true pole (e.g. CIRF or TEME) when working with mean elements.
    /// @return Right Ascension of the Ascending Node, measured in the provided frame
    static Angle ComputeRaanFromLTAN(
        const Time& aLocalTimeAtAscendingNode,
        const Instant& anEpoch,
        const Shared<const Celestial>& aCelestialObjectSPtr,
        const Sun& sun = Sun::Default(),
        const Shared<const Frame>& aFrameSPtr = Frame::GCRF()
    );

    /// @brief Construct a Sun-synchronous COE
    ///
    /// @code{.cpp}
    ///     COE coe = COE::SunSynchronous(
    ///         Length::Kilometers(6878.0), Time(10, 30, 0), anEpoch, Earth::Default()
    ///     ) ;
    /// @endcode
    ///
    /// @param aSemiMajorAxis A semi-major axis
    /// @param aLocalTimeAtAscendingNode A local time at ascending node
    /// @param anEpoch An epoch
    /// @param aCelestialObjectSPtr A shared pointer to a central celestial body
    /// @param anEccentricity An eccentricity
    /// @param anArgumentOfLatitude An argument of latitude
    /// @param aFrameSPtr The frame in which the RAAN of the resulting COE is measured. Defaults to GCRF.
    /// @return Sun-synchronous COE
    static COE SunSynchronous(
        const Length& aSemiMajorAxis,
        const Time& aLocalTimeAtAscendingNode,
        const Instant& anEpoch,
        const Shared<const Celestial>& aCelestialObjectSPtr,
        double anEccentricity = 0.0,
        const Angle& anArgumentOfLatitude = Angle::Zero(),
        const Shared<const Frame>& aFrameSPtr = Frame::GCRF()
    );

    /// @brief Construct a Geo-synchronous COE
    ///
    /// @param anEpoch An epoch
    /// @param anInclination An inclination
    /// @param aLongitude A longitude above the surface
    /// @param aCelestialObjectSPtr A shared pointer to a central celestial body
    /// @param aFrameSPtr The frame in which the RAAN of the resulting COE is measured. Defaults to GCRF.
    /// @return Geo-synchronous COE
    static COE GeoSynchronous(
        const Instant& anEpoch,
        const Angle& anInclination,
        const Angle& aLongitude,
        const Shared<const Celestial>& aCelestialObjectSPtr,
        const Shared<const Frame>& aFrameSPtr = Frame::GCRF()
    );

    /// @brief Construct a Circular COE
    ///
    /// Creates a circular orbit (eccentricity = 0) with the specified semi-major axis and inclination.
    /// RAAN and AoP are set to zero (AoP is indeterminate for circular orbits).
    ///
    /// @param aSemiMajorAxis A semi-major axis
    /// @param anInclination An inclination (defaults to zero)
    /// @param anArgumentOfLatitude An argument of latitude (defaults to zero)
    /// @return Circular COE
    static COE Circular(
        const Length& aSemiMajorAxis,
        const Angle& anInclination = Angle::Zero(),
        const Angle& anArgumentOfLatitude = Angle::Zero()
    );

    /// @brief Construct an Equatorial COE
    ///
    /// Creates an equatorial orbit (inclination = 0) with the specified semi-major axis and eccentricity.
    /// RAAN is set to zero (indeterminate for equatorial orbits).
    ///
    /// @param aSemiMajorAxis A semi-major axis
    /// @param anEccentricity An eccentricity
    /// @param aTrueAnomaly A true anomaly (defaults to zero)
    /// @return Equatorial COE
    static COE Equatorial(
        const Length& aSemiMajorAxis, double anEccentricity = 0.0, const Angle& aTrueAnomaly = Angle::Zero()
    );

    /// @brief Convert element to string
    ///
    /// @code{.cpp}
    ///     String str = COE::StringFromElement(COE::Element::SemiMajorAxis) ;
    /// @endcode
    ///
    /// @param anElement An element
    /// @return String representing the element
    static String StringFromElement(const COE::Element& anElement);

   protected:
    Length semiMajorAxis_;
    double eccentricity_;
    Angle inclination_;
    Angle raan_;
    Angle aop_;
    Angle anomaly_;
    AnomalyType anomalyType_;

    /// @brief Constructor
    ///
    /// @param aSemiMajorAxis A semi-major axis
    /// @param anEccentricity An eccentricity
    /// @param anInclination An inclination
    /// @param aRaan A raan
    /// @param anAop An aop
    /// @param anAnomaly An anomaly
    /// @param anAnomalyType An anomaly type
    COE(const Length& aSemiMajorAxis,
        double anEccentricity,
        const Angle& anInclination,
        const Angle& aRaan,
        const Angle& anAop,
        const Angle& anAnomaly,
        const AnomalyType& anAnomalyType);

   private:
    /// @brief Convert anomaly
    ///
    /// @param anAnomaly An anomaly
    /// @param anEccentricity An eccentricity
    /// @param fromAnomalyType An anomaly type
    /// @param toAnomalyType An anomaly type
    /// @param aTolerance a tolerance
    /// @return Anomaly
    static Angle ConvertAnomaly(
        const Angle& anAnomaly,
        double anEccentricity,
        const AnomalyType& fromAnomalyType,
        const AnomalyType& toAnomalyType,
        double aTolerance
    );

    /// @brief Compute the equation of time
    ///
    /// @param anInstant The instant at which to compute the equation of time
    /// @return The equation of time as an angle
    static Angle ComputeEquationOfTime(const Instant& anInstant);
};

}  // namespace kepler
}  // namespace model
}  // namespace orbit
}  // namespace trajectory
}  // namespace astrodynamics
}  // namespace ostk

#endif
