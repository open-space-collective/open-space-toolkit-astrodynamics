/// Apache License 2.0

#include <limits>
#include <optional>

#include <OpenSpaceToolkit/Astrodynamics/Trajectory/Orbit/Model/Kepler/COE.hpp>

inline void OpenSpaceToolkitAstrodynamicsPy_Trajectory_Orbit_Model_Kepler_COE(nanobind::module_& aModule)
{
    using namespace nanobind;

    using ostk::physics::coordinate::Frame;
    using ostk::physics::environment::object::Celestial;
    using ostk::physics::time::Instant;
    using ostk::physics::time::Time;
    using ostk::physics::unit::Angle;
    using ostk::physics::unit::Length;

    using ostk::astrodynamics::trajectory::orbit::model::kepler::COE;

    class_<COE> coe(
        aModule,
        "COE",
        R"doc(
            Classical orbital elements.

            Provides the classical orbital elements used to describe the orbit of a body around another.

            .. math::

                \begin{aligned}
                    a & = \text{semi-major axis} \\
                    e & = \text{eccentricity} \\
                    i & = \text{inclination} \\
                    \Omega & = \text{right ascension of the ascending node} \\
                    \omega & = \text{argument of periapsis} \\
                    \nu & = \text{true anomaly} \\
                    M & = \text{mean anomaly} \\
                    E & = \text{eccentric anomaly} \\
                    r_p & = \text{periapsis radius} \\
                    r_a & = \text{apoapsis radius}
                \end{aligned}

        )doc"
    );

    enum_<COE::Element>(
        coe,
        "Element",
        R"doc(
            Classical Orbital Element enumeration.

        )doc"
    )

        .value("SemiMajorAxis", COE::Element::SemiMajorAxis, "Semi-Major Axis")
        .value("Eccentricity", COE::Element::Eccentricity, "Eccentricity")
        .value("Inclination", COE::Element::Inclination, "Inclination")
        .value("Aop", COE::Element::Aop, "Argument of Perigee")
        .value("Raan", COE::Element::Raan, "Right Angle of the Ascending Node")
        .value("TrueAnomaly", COE::Element::TrueAnomaly, "True Anomaly")
        .value("MeanAnomaly", COE::Element::MeanAnomaly, "Mean Anomaly")
        .value("EccentricAnomaly", COE::Element::EccentricAnomaly, "Eccentric Anomaly")
        .value("ArgumentOfLatitude", COE::Element::ArgumentOfLatitude, "Argument of Latitude")

        ;

    enum_<COE::AnomalyType>(
        coe,
        "AnomalyType",
        R"doc(
            The type of Anomaly.
        )doc"
    )

        // Have to rename slightly as True is a keyword in Python
        .value("TrueAnomaly", COE::AnomalyType::True, "True Anomaly")
        .value("MeanAnomaly", COE::AnomalyType::Mean, "Mean Anomaly")
        .value("EccentricAnomaly", COE::AnomalyType::Eccentric, "Eccentric Anomaly")

        ;

    coe

        .def(
            init<const Length&, double, const Angle&, const Angle&, const Angle&, const Angle&>(),
            R"doc(
                Constructor.

                Args:
                    semi_major_axis (Length): The semi-major axis.
                    eccentricity (float): The eccentricity.
                    inclination (Angle): The inclination.
                    raan (Angle): The right ascension of the ascending node.
                    aop (Angle): The argument of periapsis.
                    true_anomaly (Angle): The true anomaly.

            )doc",
            arg("semi_major_axis"),
            arg("eccentricity"),
            arg("inclination"),
            arg("raan"),
            arg("aop"),
            arg("true_anomaly")
        )

        .def(
            "__eq__",
            [](const COE& self, const COE& other)
            {
                return self == other;
            },
            is_operator()
        )
        .def(
            "__ne__",
            [](const COE& self, const COE& other)
            {
                return self != other;
            },
            is_operator()
        )

        .def("__str__", &(shiftToString<COE>))
        .def("__repr__", &(shiftToString<COE>))

        .def(
            "get_semi_major_axis",
            &COE::getSemiMajorAxis,
            R"doc(
                Get the semi-major axis of the COE.

                Returns:
                    Length: The semi-major axis of the COE.
            )doc"
        )

        .def(
            "get_eccentricity",
            &COE::getEccentricity,
            R"doc(
                Get the eccentricity of the COE.

                Returns:
                    float: The eccentricity of the COE.
            )doc"
        )

        .def(
            "get_inclination",
            &COE::getInclination,
            R"doc(
                Get the inclination of the COE.

                Returns:
                    Angle: The inclination of the COE.
            )doc"
        )

        .def(
            "get_raan",
            &COE::getRaan,
            R"doc(
                Get the right ascension of the ascending node of the COE.

                Returns:
                    Angle: The right ascension of the ascending node of the COE.
            )doc"
        )

        .def(
            "get_aop",
            &COE::getAop,
            R"doc(
                Get the argument of periapsis of the COE.

                Returns:
                    Angle: The argument of periapsis of the COE.
            )doc"
        )

        .def(
            "get_argument_of_latitude",
            &COE::getArgumentOfLatitude,
            R"doc(
                Get the argument of latitude of the COE.

                Returns:
                    Angle: The argument of latitude (sum of argument of periapsis and true anomaly).
            )doc"
        )

        .def(
            "get_true_anomaly",
            &COE::getTrueAnomaly,
            R"doc(
                Get the true anomaly of the COE.

                Returns:
                    Angle: The true anomaly of the COE.
            )doc"
        )

        .def(
            "get_mean_anomaly",
            &COE::getMeanAnomaly,
            R"doc(
                Get the mean anomaly of the COE.

                Returns:
                    Angle: The mean anomaly of the COE.
            )doc"
        )

        .def(
            "get_eccentric_anomaly",
            &COE::getEccentricAnomaly,
            R"doc(
                Get the eccentric anomaly of the COE.

                Returns:
                    Angle: The eccentric anomaly of the COE.
            )doc"
        )

        .def(
            "get_periapsis_radius",
            &COE::getPeriapsisRadius,
            R"doc(
                Get the periapsis radius of the COE.

                Returns:
                    Length: The periapsis radius of the COE.
            )doc"
        )

        .def(
            "get_apoapsis_radius",
            &COE::getApoapsisRadius,
            R"doc(
                Get the apoapsis radius of the COE.

                Returns:
                    Length: The apoapsis radius of the COE.
            )doc"
        )

        .def(
            "get_semi_latus_rectum",
            &COE::getSemiLatusRectum,
            R"doc(
               Get the semi-latus rectum of the COE.

               Returns:
                  Length: The semilatus rectum of the COE.
            )doc"
        )

        .def(
            "get_radial_distance",
            &COE::getRadialDistance,
            R"doc(
               Get the radial distance of the COE.

               Returns:
                  Length: The radial distance of the COE.
            )doc"
        )

        .def(
            "get_angular_momentum",
            &COE::getAngularMomentum,
            R"doc(
                Get the angular momentum of the COE.

                Args:
                    gravitational_parameter (Derived): The gravitational parameter of the central body.

                Returns:
                    Derived: The angular momentum of the COE.
            )doc"
        )

        .def(
            "get_SI_vector",
            &COE::getSIVector,
            R"doc(
               Get the state vector of the COE in the specified anomaly type.

               Args:
                  anomaly_type (AnomalyType): The type of anomaly.

               Returns:
                  numpy.ndarray: The state vector of the COE in the specified anomaly type.
            )doc",
            arg("anomaly_type")
        )

        .def(
            "get_mean_motion",
            &COE::getMeanMotion,
            R"doc(
               Get the mean motion of the COE.

               Args:
                  gravitational_parameter (Derived): The gravitational parameter of the central body.

               Returns:
                  Derived: The mean motion of the COE.
            )doc",
            arg("gravitational_parameter")
        )

        .def(
            "get_nodal_precession_rate",
            &COE::getNodalPrecessionRate,
            R"doc(
               Get the nodal precession of the COE.

               Args:
                  gravitational_parameter (Derived): The gravitational parameter of the central body.
                  equatorial_radius (Length): The equatorial radius of the central body.
                  j2 (float): The second zonal harmonic coefficient of the central body.

               Returns:
                  Derived: The nodal precession of the COE.
            )doc",
            arg("gravitational_parameter"),
            arg("equatorial_radius"),
            arg("j2")
        )

        .def(
            "get_argument_of_latitude_angular_rate",
            &COE::getArgumentOfLatitudeAngularRate,
            R"doc(
               Get the along-track angular rate (argument of latitude angular rate) of the COE, including J2 perturbations.

               Args:
                  gravitational_parameter (Derived): The gravitational parameter of the central body.
                  equatorial_radius (Length): The equatorial radius of the central body.
                  j2 (float): The second zonal harmonic coefficient of the central body.

               Returns:
                  Derived: The argument of latitude angular rate of the COE.
            )doc",
            arg("gravitational_parameter"),
            arg("equatorial_radius"),
            arg("j2")
        )

        .def(
            "get_orbital_period",
            &COE::getOrbitalPeriod,
            R"doc(
               Get the Keplerian orbital period of the COE, computed from the semi-major axis using two-body dynamics only.

               Does not account for any perturbations (e.g. J2, drag, third bodies).

               Ref: https://en.wikipedia.org/wiki/Orbital_period

               Args:
                  gravitational_parameter (double): The gravitational parameter of the central body.

               Returns:
                  Duration: The orbital period of the COE.
            )doc",
            arg("gravitational_parameter")
        )

        .def(
            "get_nodal_period",
            &COE::getNodalPeriod,
            R"doc(
               Get the nodal period (time between successive ascending node crossings) of the COE.

               Accounts for J2 perturbations, including the J2-induced precession of the node.

               Ref: https://en.wikipedia.org/wiki/Nodal_period

               Args:
                  gravitational_parameter (Derived): The gravitational parameter of the central body.
                  equatorial_radius (Length): The equatorial radius of the central body.
                  j2 (float): The second zonal harmonic coefficient of the central body.

               Returns:
                  Duration: The nodal period of the COE.
            )doc",
            arg("gravitational_parameter"),
            arg("equatorial_radius"),
            arg("j2")
        )

        .def(
            "get_cartesian_state",
            &COE::getCartesianState,
            R"doc(
               Get the Cartesian state of the COE.

               Args:
                  gravitational_parameter (double): The gravitational parameter of the central body.
                  frame (Frame): The reference frame in which to express the Cartesian state.

               Returns:
                  CartesianState: The Cartesian state of the COE.
            )doc",
            arg("gravitational_parameter"),
            arg("frame")
        )

        .def_static(
            "cartesian",
            &COE::Cartesian,
            R"doc(
                Create a `COE` model from Cartesian state.

                Args:
                    cartesian_state (CartesianState): The Cartesian state.
                    gravitational_parameter (float): The gravitational parameter of the central body.

                Returns:
                    COE: The `COE` model.
            )doc",
            arg("cartesian_state"),
            arg("gravitational_parameter")
        )

        .def_static(
            "from_SI_vector",
            &COE::FromSIVector,
            R"doc(
                Create a `COE` model from a state vector in SI units.

                Args:
                    vector (numpy.ndarray): The state vector.
                    anomaly_type (AnomalyType): The type of anomaly.

                Returns:
                    COE: The `COE` model.
            )doc",
            arg("vector"),
            arg("anomaly_type")
        )

        .def_static(
            "frozen_orbit",
            overload_cast<
                const Length&,
                const Shared<const Celestial>&,
                const std::optional<double>&,
                const std::optional<Angle>&,
                const Angle&,
                const std::optional<Angle>&,
                const Angle&>(&COE::FrozenOrbit),
            R"doc(
                Build a `COE` model of a frozen orbit.

                The critical angles for inclination are 63.4349 degrees and 116.5651 degrees.
                The critical angles for AoP are 90.0 degrees and 270.0 degrees.

                At a minimum, a semi-major axis and shared pointer to a central celestial body with a defined J2 and J3
                must be provided. In this case, the inclination and AoP are set to critical angles, and the eccentricity
                is derived from inclination. RAAN and true anomaly default to zero degrees.

                Additionally, the following combinations of inputs are supported:
                - AoP (inclination set to critical value, eccentricity derived)
                - AoP and eccentricity (inclination derived)
                - AoP and inclination, but at least one of them must be a critical value (eccentricity derived)
                - Inclination (AoP set to critical value, eccentricity derived)
                - Eccentricity (AoP set to critical value, inclination derived)

                Note that inclination and eccentricity cannot both be provided.

                RAAN and True Anomaly may be provided alongside any of these arguments, and will be passed through
                to the resulting COE as they do not impact the frozen orbit condition.

                Args:
                    semi_major_axis (Length): The semi-major axis.
                    celestial_object (Celestial): The celestial object.
                    eccentricity (float | None, optional): The eccentricity. Defaults to None.
                    inclination (Angle | None, optional): The inclination. Defaults to None.
                    raan (Angle): The right ascension of the ascending node.
                    aop (Angle | None, optional): The argument of periapsis. Defaults to None.
                    true_anomaly (Angle): The true anomaly.

                Returns:
                    COE: The `COE` model.
            )doc",
            arg("semi_major_axis"),
            arg("celestial_object"),
            arg("eccentricity") = none(),
            arg("inclination") = none(),
            arg("raan").sig("Angle.degrees(0.0)") = Angle::Degrees(0.0),
            arg("aop") = none(),
            arg("true_anomaly").sig("Angle.degrees(0.0)") = Angle::Degrees(0.0)
        )

        .def_static(
            "frozen_orbit",
            overload_cast<
                const Length&,
                const Length&,
                double,
                double,
                const std::optional<double>&,
                const std::optional<Angle>&,
                const Angle&,
                const std::optional<Angle>&,
                const Angle&>(&COE::FrozenOrbit),
            R"doc(
                Build a `COE` model of a frozen orbit.

                The critical angles for inclination are 63.4349 degrees and 116.5651 degrees.
                The critical angles for AoP are 90.0 degrees and 270.0 degrees.

                At a minimum, a semi-major axis, equatorial radius, J2, and J3 must be provided. In this case,
                the inclination and AoP are set to critical angles, and the eccentricity is derived from inclination.
                RAAN and true anomaly default to zero degrees.

                Additionally, the following combinations of inputs are supported:
                - AoP (inclination set to critical value, eccentricity derived)
                - AoP and eccentricity (inclination derived)
                - AoP and inclination, but at least one of them must be a critical value (eccentricity derived)
                - Inclination (AoP set to critical value, eccentricity derived)
                - Eccentricity (AoP set to critical value, inclination derived)

                Note that inclination and eccentricity cannot both be provided.

                RAAN and True Anomaly may be provided alongside any of these arguments, and will be passed through
                to the resulting COE as they do not impact the frozen orbit condition.

                Args:
                    semi_major_axis (Length): The semi-major axis.
                    equatorial_radius (Length): The equatorial radius.
                    j2 (float): The second zonal harmonic coefficient.
                    j3 (float): The third zonal harmonic coefficient.
                    eccentricity (float | None, optional): The eccentricity. Defaults to None.
                    inclination (Angle | None, optional): The inclination. Defaults to None.
                    raan (Angle): The right ascension of the ascending node.
                    aop (Angle | None, optional): The argument of periapsis. Defaults to None.
                    true_anomaly (Angle): The true anomaly.

                Returns:
                    COE: The `COE` model.
            )doc",
            arg("semi_major_axis"),
            arg("equatorial_radius"),
            arg("j2"),
            arg("j3"),
            arg("eccentricity") = none(),
            arg("inclination") = none(),
            arg("raan").sig("Angle.degrees(0.0)") = Angle::Degrees(0.0),
            arg("aop") = none(),
            arg("true_anomaly").sig("Angle.degrees(0.0)") = Angle::Degrees(0.0)
        )

        .def_static(
            "eccentric_anomaly_from_true_anomaly",
            &COE::EccentricAnomalyFromTrueAnomaly,
            R"doc(
                Compute the eccentric anomaly from the true anomaly.

                Args:
                    true_anomaly (Angle): The true anomaly.
                    eccentricity (float): The eccentricity.

                Returns:
                    Angle: The eccentric anomaly.
            )doc",
            arg("true_anomaly"),
            arg("eccentricity")
        )

        .def_static(
            "true_anomaly_from_eccentric_anomaly",
            &COE::TrueAnomalyFromEccentricAnomaly,
            R"doc(
                Compute the true anomaly from the eccentric anomaly.

                Args:
                    eccentric_anomaly (Angle): The eccentric anomaly.
                    eccentricity (float): The eccentricity.

                Returns:
                    Angle: The true anomaly.
            )doc",
            arg("eccentric_anomaly"),
            arg("eccentricity")
        )

        .def_static(
            "mean_anomaly_from_eccentric_anomaly",
            &COE::MeanAnomalyFromEccentricAnomaly,
            R"doc(
                Compute the mean anomaly from the eccentric anomaly.

                Args:
                    eccentric_anomaly (Angle): The eccentric anomaly.
                    eccentricity (float): The eccentricity.

                Returns:
                    Angle: The mean anomaly.
            )doc",
            arg("eccentric_anomaly"),
            arg("eccentricity")
        )

        .def_static(
            "eccentric_anomaly_from_mean_anomaly",
            &COE::EccentricAnomalyFromMeanAnomaly,
            R"doc(
                Compute the eccentric anomaly from the mean anomaly.

                Args:
                    mean_anomaly (Angle): The mean anomaly.
                    eccentricity (float): The eccentricity.
                    tolerance (float): The tolerance of the root solver.

                Returns:
                    Angle: The eccentric anomaly.
            )doc",
            arg("mean_anomaly"),
            arg("eccentricity"),
            arg("tolerance")
        )

        .def_static(
            "true_anomaly_from_mean_anomaly",
            &COE::TrueAnomalyFromMeanAnomaly,
            R"doc(
                Compute the true anomaly from the mean anomaly.

                Args:
                    mean_anomaly (Angle): The mean anomaly.
                    eccentricity (float): The eccentricity.
                    tolerance (float): The tolerance of the root solver.

                Returns:
                    Angle: The true anomaly.
            )doc",
            arg("mean_anomaly"),
            arg("eccentricity"),
            arg("tolerance")
        )

        .def_static(
            "compute_semi_latus_rectum",
            &COE::ComputeSemiLatusRectum,
            R"doc(
                Compute the semi-latus rectum from the semi-major axis and the eccentricity.

                Args:
                    semi_major_axis (float): The semi-major axis. In meters.
                    eccentricity (float): The eccentricity.

                Returns:
                    Length: The semi-latus rectum.
            )doc",
            arg("semi_major_axis"),
            arg("eccentricity")
        )

        .def_static(
            "compute_angular_momentum",
            overload_cast<double, double, const Derived&>(&COE::ComputeAngularMomentum),
            R"doc(
                Compute the angular momentum from the semi-major axis and the eccentricity.

                Args:
                    semi_major_axis (float): The semi-major axis. In meters.
                    eccentricity (float): The eccentricity.
                    gravitational_parameter (Derived): The gravitational parameter of the central body.

                Returns:
                    Derived: The angular momentum.
            )doc",
            arg("semi_major_axis"),
            arg("eccentricity"),
            arg("gravitational_parameter")
        )

        .def_static(
            "compute_angular_momentum",
            overload_cast<double, const Derived&>(&COE::ComputeAngularMomentum),
            R"doc(
                Compute the angular momentum from the semi-latus rectum.

                Args:
                    semi_latus_rectum (float): The semi-latus rectum. In meters.
                    gravitational_parameter (Derived): The gravitational parameter of the central body.

                Returns:
                    Derived: The angular momentum.
            )doc",
            arg("semi_latus_rectum"),
            arg("gravitational_parameter")
        )

        .def_static(
            "compute_radial_distance",
            &COE::ComputeRadialDistance,
            R"doc(
                Compute the radial distance from the semi-major axis, the eccentricity and the true anomaly.

                Args:
                    semi_major_axis (float): The semi-major axis. In meters.
                    eccentricity (float): The eccentricity.
                    true_anomaly (float): The true anomaly. In radians.

                Returns:
                    float: The radial distance. In meters.
            )doc",
            arg("semi_major_axis"),
            arg("eccentricity"),
            arg("true_anomaly")
        )

        .def_static(
            "compute_periapsis_radius",
            &COE::ComputePeriapsisRadius,
            R"doc(
                Compute the periapsis radius from the semi-major axis and the eccentricity.

                Args:
                    semi_major_axis (float): The semi-major axis. In meters.
                    eccentricity (float): The eccentricity.

                Returns:
                    float: The periapsis radius. In meters.
            )doc",
            arg("semi_major_axis"),
            arg("eccentricity")
        )

        .def_static(
            "compute_apoapsis_radius",
            &COE::ComputeApoapsisRadius,
            R"doc(
                Compute the apoapsis radius from the semi-major axis and the eccentricity.

                Args:
                    semi_major_axis (float): The semi-major axis. In meters.
                    eccentricity (float): The eccentricity.

                Returns:
                    float: The apoapsis radius. In meters.
            )doc",
            arg("semi_major_axis"),
            arg("eccentricity")
        )

        .def_static(
            "compute_mean_motion",
            &COE::ComputeMeanMotion,
            R"doc(
                Compute the mean motion from the semi-major axis.

                Args:
                    semi_major_axis (float): The semi-major axis. In meters.
                    gravitational_parameter (Derived): The gravitational parameter of the central body.

                Returns:
                    float: The mean motion. In radians per second.
            )doc",
            arg("semi_major_axis"),
            arg("gravitational_parameter")
        )

        .def_static(
            "compute_orbital_period",
            &COE::ComputeOrbitalPeriod,
            R"doc(
                Compute the Keplerian orbital period from the semi-major axis, using two-body dynamics only.

                Does not account for any perturbations (e.g. J2, drag, third bodies).

                Ref: https://en.wikipedia.org/wiki/Orbital_period

                Args:
                    semi_major_axis (float): The semi-major axis. In meters.
                    gravitational_parameter (Derived): The gravitational parameter of the central body.

                Returns:
                    float: The orbital period. In seconds.
            )doc",
            arg("semi_major_axis"),
            arg("gravitational_parameter")
        )

        .def_static(
            "compute_nodal_precession_rate",
            &COE::ComputeNodalPrecessionRate,
            R"doc(
                Compute the nodal precession rate from the orbital elements.

                Args:
                    semi_major_axis (float): The semi-major axis. In meters.
                    eccentricity (float): The eccentricity.
                    inclination (float): The inclination. In radians.
                    gravitational_parameter (Derived): The gravitational parameter of the central body.
                    equatorial_radius (float): The equatorial radius of the central body. In meters.
                    j2 (float): The second zonal harmonic coefficient of the central body.

                Returns:
                    float: The nodal precession rate. In radians per second.
            )doc",
            arg("semi_major_axis"),
            arg("eccentricity"),
            arg("inclination"),
            arg("gravitational_parameter"),
            arg("equatorial_radius"),
            arg("j2")
        )

        .def_static(
            "compute_argument_of_latitude_angular_rate",
            &COE::ComputeArgumentOfLatitudeAngularRate,
            R"doc(
                Compute the along-track angular rate (argument of latitude angular rate) including J2 perturbations.

                Args:
                    semi_major_axis (float): The semi-major axis. In meters.
                    eccentricity (float): The eccentricity.
                    inclination (float): The inclination. In radians.
                    gravitational_parameter (Derived): The gravitational parameter of the central body.
                    equatorial_radius (float): The equatorial radius of the central body. In meters.
                    j2 (float): The second zonal harmonic coefficient of the central body.

                Returns:
                    float: The argument of latitude angular rate. In radians per second.
            )doc",
            arg("semi_major_axis"),
            arg("eccentricity"),
            arg("inclination"),
            arg("gravitational_parameter"),
            arg("equatorial_radius"),
            arg("j2")
        )

        .def_static(
            "compute_nodal_period",
            &COE::ComputeNodalPeriod,
            R"doc(
                Compute the nodal period (time between successive ascending node crossings) including J2 perturbations.

                Accounts for J2 perturbations, including the J2-induced precession of the node.
                Valid for near-circular orbits (eccentricity close to, but not equal to, zero).

                Ref: https://en.wikipedia.org/wiki/Nodal_period

                Args:
                    semi_major_axis (float): The semi-major axis. In meters.
                    eccentricity (float): The eccentricity.
                    inclination (float): The inclination. In radians.
                    argument_of_periapsis (float): The argument of periapsis. In radians.
                    gravitational_parameter (Derived): The gravitational parameter of the central body.
                    equatorial_radius (float): The equatorial radius of the central body. In meters.
                    j2 (float): The second zonal harmonic coefficient of the central body.

                Returns:
                    float: The nodal period. In seconds.
            )doc",
            arg("semi_major_axis"),
            arg("eccentricity"),
            arg("inclination"),
            arg("argument_of_periapsis"),
            arg("gravitational_parameter"),
            arg("equatorial_radius"),
            arg("j2")
        )

        .def_static(
            "compute_mean_ltan",
            &COE::ComputeMeanLTAN,
            R"doc(
                Compute the Mean Local Time of the Ascending Node (MLTAN) from the RAAN and instant.

                Note:
                    It is recommended to use the BrouwerLyddaneMean RAAN instead of the osculating RAAN for this computation to get a more stable result.

                Args:
                    raan (Angle): The Right Ascension of the Ascending Node.
                    instant (Instant): The instant at which to compute MLTAN.
                    sun (Sun, optional): The Sun model. Defaults to Sun.default().
                    frame (Frame, optional): The frame in which the RAAN is measured. Its Z axis is the reference pole; use a frame aligned with the true pole (e.g. CIRF or TEME) for mean elements. Defaults to Frame.GCRF().

                Returns:
                    float: The Mean Local Time of the Ascending Node (MLTAN) in hours.
            )doc",
            arg("raan"),
            arg("instant"),
            arg("sun").sig("Sun.default()") = ostk::physics::environment::object::celestial::Sun::Default(),
            arg("frame").sig("Frame.GCRF()") = Frame::GCRF()
        )

        .def_static(
            "compute_ltan",
            &COE::ComputeLTAN,
            R"doc(
                Compute the Local Time of the Ascending Node (LTAN) from the RAAN and instant.

                Note:
                    It is recommended to use the BrouwerLyddaneMean RAAN instead of the osculating RAAN for this computation to get a more stable result.

                Args:
                    raan (Angle): The Right Ascension of the Ascending Node.
                    instant (Instant): The instant at which to compute LTAN.
                    sun (Sun, optional): The Sun model. Defaults to Sun.default().
                    frame (Frame, optional): The frame in which the RAAN is measured. Its Z axis is the reference pole; use a frame aligned with the true pole (e.g. CIRF or TEME) for mean elements. Defaults to Frame.GCRF().

                Returns:
                    float: The Local Time of the Ascending Node (LTAN) in hours.
            )doc",
            arg("raan"),
            arg("instant"),
            arg("sun").sig("Sun.default()") = ostk::physics::environment::object::celestial::Sun::Default(),
            arg("frame").sig("Frame.GCRF()") = Frame::GCRF()
        )

        .def_static(
            "compute_mean_ltdn",
            &COE::ComputeMeanLTDN,
            R"doc(
                Compute the Mean Local Time of the Descending Node (MLTDN) from the RAAN and instant.

                Note:
                    It is recommended to use the BrouwerLyddaneMean RAAN instead of the osculating RAAN for this computation to get a more stable result.

                Args:
                    raan (Angle): The Right Ascension of the Ascending Node.
                    instant (Instant): The instant at which to compute MLTDN.
                    sun (Sun, optional): The Sun model. Defaults to Sun.default().
                    frame (Frame, optional): The frame in which the RAAN is measured. Its Z axis is the reference pole; use a frame aligned with the true pole (e.g. CIRF or TEME) for mean elements. Defaults to Frame.GCRF().

                Returns:
                    float: The Mean Local Time of the Descending Node (MLTDN) in hours.
            )doc",
            arg("raan"),
            arg("instant"),
            arg("sun").sig("Sun.default()") = ostk::physics::environment::object::celestial::Sun::Default(),
            arg("frame").sig("Frame.GCRF()") = Frame::GCRF()
        )

        .def_static(
            "compute_ltdn",
            &COE::ComputeLTDN,
            R"doc(
                Compute the Local Time of the Descending Node (LTDN) from the RAAN and instant.

                Note:
                    It is recommended to use the BrouwerLyddaneMean RAAN instead of the osculating RAAN for this computation to get a more stable result.

                Args:
                    raan (Angle): The Right Ascension of the Ascending Node.
                    instant (Instant): The instant at which to compute LTDN.
                    sun (Sun, optional): The Sun model. Defaults to Sun.default().
                    frame (Frame, optional): The frame in which the RAAN is measured. Its Z axis is the reference pole; use a frame aligned with the true pole (e.g. CIRF or TEME) for mean elements. Defaults to Frame.GCRF().

                Returns:
                    float: The Local Time of the Descending Node (LTDN) in hours.
            )doc",
            arg("raan"),
            arg("instant"),
            arg("sun").sig("Sun.default()") = ostk::physics::environment::object::celestial::Sun::Default(),
            arg("frame").sig("Frame.GCRF()") = Frame::GCRF()
        )

        .def_static(
            "compute_sun_synchronous_inclination",
            &COE::ComputeSunSynchronousInclination,
            R"doc(
                Compute the Sun-synchronous inclination for a given semi-major axis and eccentricity.

                Args:
                    semi_major_axis (Length): The semi-major axis.
                    eccentricity (float): The eccentricity.
                    celestial_object (Celestial): The celestial object.

                Returns:
                    Angle: The Sun-synchronous inclination.
            )doc",
            arg("semi_major_axis"),
            arg("eccentricity"),
            arg("celestial_object")
        )

        .def_static(
            "compute_raan_from_ltan",
            &COE::ComputeRaanFromLTAN,
            R"doc(
                Compute the Right Ascension of the Ascending Node (RAAN) from Local Time of the Ascending Node (LTAN).

                Args:
                    local_time_at_ascending_node (Time): The local time at ascending node.
                    epoch (Instant): The epoch.
                    celestial_object (Celestial): The celestial object.
                    sun (Sun, optional): The Sun model. Defaults to Sun.default().
                    frame (Frame, optional): The frame in which the RAAN is measured. Its Z axis is the reference pole; use a frame aligned with the true pole (e.g. CIRF or TEME) for mean elements. Defaults to Frame.GCRF().

                Returns:
                    Angle: The Right Ascension of the Ascending Node.
            )doc",
            arg("local_time_at_ascending_node"),
            arg("epoch"),
            arg("celestial_object"),
            arg("sun").sig("Sun.default()") = ostk::physics::environment::object::celestial::Sun::Default(),
            arg("frame").sig("Frame.GCRF()") = Frame::GCRF()
        )

        .def_static(
            "sun_synchronous",
            &COE::SunSynchronous,
            R"doc(
                Construct a Sun-synchronous COE.

                Args:
                    semi_major_axis (Length): The semi-major axis.
                    local_time_at_ascending_node (Time): The local time at ascending node.
                    epoch (Instant): The epoch.
                    celestial_object (Celestial): The celestial object.
                    eccentricity (float, optional): The eccentricity. Defaults to 0.0.
                    argument_of_latitude (Angle, optional): The argument of latitude. Defaults to Angle.zero().
                    frame (Frame, optional): The frame in which the RAAN is measured. Defaults to Frame.GCRF().

                Returns:
                    COE: The Sun-synchronous COE.
            )doc",
            arg("semi_major_axis"),
            arg("local_time_at_ascending_node"),
            arg("epoch"),
            arg("celestial_object"),
            arg("eccentricity").sig("0.0") = 0.0,
            arg("argument_of_latitude").sig("Angle.zero()") = Angle::Zero(),
            arg("frame").sig("Frame.GCRF()") = Frame::GCRF()
        )

        .def_static(
            "geo_synchronous",
            &COE::GeoSynchronous,
            R"doc(
                Construct a Geo-synchronous COE.

                Args:
                    epoch (Instant): The epoch.
                    inclination (Angle): The inclination.
                    longitude (Angle): The longitude above the surface.
                    celestial_object (Celestial): The celestial object.
                    frame (Frame, optional): The frame in which the RAAN is measured. Defaults to Frame.GCRF().

                Returns:
                    COE: The Geo-synchronous COE.
            )doc",
            arg("epoch"),
            arg("inclination"),
            arg("longitude"),
            arg("celestial_object"),
            arg("frame").sig("Frame.GCRF()") = Frame::GCRF()
        )

        .def_static(
            "circular",
            &COE::Circular,
            R"doc(
                Construct a Circular COE.

                Creates a circular orbit (eccentricity = 0) with the specified semi-major axis and inclination.
                RAAN and AoP are set to zero (AoP is indeterminate for circular orbits).

                Args:
                    semi_major_axis (Length): The semi-major axis.
                    inclination (Angle, optional): The inclination. Defaults to Angle.zero().
                    argument_of_latitude (Angle, optional): The argument of latitude. Defaults to Angle.zero().

                Returns:
                    COE: The Circular COE.
            )doc",
            arg("semi_major_axis"),
            arg("inclination").sig("Angle.zero()") = Angle::Zero(),
            arg("argument_of_latitude").sig("Angle.zero()") = Angle::Zero()
        )

        .def_static(
            "equatorial",
            &COE::Equatorial,
            R"doc(
                Construct an Equatorial COE.

                Creates an equatorial orbit (inclination = 0) with the specified semi-major axis and eccentricity.
                RAAN is set to zero (indeterminate for equatorial orbits).

                Args:
                    semi_major_axis (Length): The semi-major axis.
                    eccentricity (float, optional): The eccentricity. Defaults to 0.0.
                    true_anomaly (Angle, optional): The true anomaly. Defaults to Angle.zero().

                Returns:
                    COE: The Equatorial COE.
            )doc",
            arg("semi_major_axis"),
            arg("eccentricity") = 0.0,
            arg("true_anomaly").sig("Angle.zero()") = Angle::Zero()
        )

        .def_static(
            "string_from_element",
            &COE::StringFromElement,
            R"doc(
                Get the string representation of an element.

                Args:
                    element (Element): The element.

                Returns:
                    str: The string representation.
            )doc",
            arg("element")
        )

        ;
}
