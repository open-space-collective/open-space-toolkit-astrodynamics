/// Apache License 2.0

#ifndef __OpenSpaceToolkit_Astrodynamics_Trajectory_Orbit_Model_EcksteinUstinov_EcksteinUstinovKaula__
#define __OpenSpaceToolkit_Astrodynamics_Trajectory_Orbit_Model_EcksteinUstinov_EcksteinUstinovKaula__

#include <OpenSpaceToolkit/Core/Type/Size.hpp>

#include <OpenSpaceToolkit/Mathematics/Object/Vector.hpp>

#include <OpenSpaceToolkit/Physics/Coordinate/Frame.hpp>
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

/// @brief Eckstein-Ustinov-Kaula (EUK) mean orbital elements.
///
/// Mean elements for near-circular orbits, free from the periodic perturbations of a spherical harmonics geopotential
/// model, computed with the algorithm of Spiridonova, Kirschner and Hugentobler (2014), Section 2.3:
/// 1. the J2-mean elements are computed with the Eckstein-Ustinov theory, which removes the first-order and the
///    second-order (in the semi-major axis) short-periodic J2 perturbations (see EcksteinUstinov);
/// 2. the first-order periodic perturbations of all the other spherical harmonics (every zonal and tesseral term up to
///    the given degree and order, except C20), computed with Kaula's linear perturbation theory, are removed from the
///    J2-mean elements.
///
/// The Kaula perturbations of the eccentricity vector are computed in a form that is regular for e -> 0.
/// Secular, long-periodic and resonant terms (frequency below 1% of the orbital frequency) are not removed.
/// The eccentricity functions are truncated to |q| <= 1, as appropriate for near-circular orbits.
///
/// The normalized inclination functions are computed as the Fourier coefficients, in the argument of latitude, of the
/// normalized spherical harmonics along a circular orbit, evaluated with the stable recursion of the normalized
/// Legendre functions; they are accurate to rounding at every degree, unlike the explicit sum over binomial
/// coefficients. The eccentricity functions are computed as Hansen coefficients, by quadrature over the eccentric
/// anomaly.
///
/// The mapping from mean to osculating elements is: J2-mean = mean + Kaula(mean), then osculating = J2-mean +
/// Eckstein-Ustinov(J2-mean). The conversion from osculating to mean elements inverts it exactly: the J2-mean elements
/// are obtained iteratively (as in the paper), and the Kaula perturbations, first evaluated at the J2-mean elements (as
/// in the paper), are then iterated to a fixed point.
///
/// The perturbations are expressed with respect to the true equator and equinox of date (the Earth's rotation pole
/// and the Greenwich sidereal time). Hence, the elements are defined in the TOD frame at the epoch: cartesian states
/// are converted to (and from) this frame, and classical orbital elements passed to (or returned by) this class are
/// assumed to be expressed in this frame.
///
/// @ref Spiridonova, S., Kirschner, M. and Hugentobler, U., 2014. Precise mean orbital elements determination for LEO
/// monitoring and maintenance. 24th International Symposium on Space Flight Dynamics (ISSFD), Laurel, MD, USA.
/// https://www.issfd.org/ISSFD_2014/ISSFD24_Paper_S8-2_Spiridonova.pdf
/// @ref Kaula, W.M., 1966. Theory of satellite geodesy. Blaisdell Publishing Company, Waltham, MA.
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

    /// @brief Convert to osculating classical orbital elements (COE), expressed in the TOD frame at the epoch.
    ///
    /// @return The osculating classical orbital elements (with a mean anomaly).
    virtual classicalOE toCOE() const override;

    /// @brief Get the osculating cartesian state (position, velocity) at the epoch.
    ///
    /// @code{.cpp}
    ///     EcksteinUstinovKaula euk = { ... } ;
    ///     COE::CartesianState cartesianState =
    ///     euk.getCartesianState(EarthGravitationalModel::EGM96.gravitationalParameter_, Frame::GCRF()) ;
    /// @endcode
    ///
    /// @param aGravitationalParameter A gravitational parameter.
    /// @param aFrameSPtr A frame.
    /// @return The osculating cartesian state, expressed in the given frame.
    virtual classicalOE::CartesianState getCartesianState(
        const Derived& aGravitationalParameter, const Shared<const Frame>& aFrameSPtr
    ) const override;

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
    /// @param aCOE A set of osculating classical orbital elements, expressed in the TOD frame at the epoch.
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
    /// @param aCartesianState An osculating cartesian state (converted to the TOD frame at the epoch).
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

    /// @brief Compute the Kaula first-order periodic perturbations of the non-singular elements, due to all the
    /// spherical harmonics up to the given degree and order except C20 (whose effect is handled by the Eckstein-Ustinov
    /// theory).
    ///
    /// @param aMeanElementsVector Mean elements [a [m], u [rad], ex [-], ey [-], i [rad], raan [rad]], in the TOD
    /// frame.
    /// @param anEpoch The epoch.
    /// @param aDegree The maximum degree (and order) of the geopotential model, in [2, 50].
    /// @param aGravitationalModelType The Earth gravitational model type.
    /// @return The perturbations [da [m], du [rad], dex [-], dey [-], di [rad], draan [rad]].
    static Vector6d ComputeKaulaPerturbations(
        const Vector6d& aMeanElementsVector,
        const Instant& anEpoch,
        const Size& aDegree,
        const EarthGravitationalModel::Type& aGravitationalModelType = EarthGravitationalModel::Type::EGM96
    );

    /// @brief Get the frame in which the elements are defined: the true of date (TOD) frame at an epoch.
    ///
    /// @param anEpoch An epoch.
    /// @return The TOD frame at the epoch.
    static Shared<const Frame> ElementsFrame(const Instant& anEpoch);

    /// @brief Compute the Greenwich mean sidereal time (IAU 1982), from UT1.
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
