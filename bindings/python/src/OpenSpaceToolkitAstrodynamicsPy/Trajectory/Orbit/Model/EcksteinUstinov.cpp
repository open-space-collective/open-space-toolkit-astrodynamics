/// Apache License 2.0

#include <OpenSpaceToolkit/Astrodynamics/Trajectory/Orbit/Model/EcksteinUstinov/EcksteinUstinov.hpp>
#include <OpenSpaceToolkit/Astrodynamics/Trajectory/Orbit/Model/EcksteinUstinov/EcksteinUstinovKaula.hpp>

inline void OpenSpaceToolkitAstrodynamicsPy_Trajectory_Orbit_Model_EcksteinUstinov(nanobind::module_& aModule)
{
    using namespace nanobind;

    using ostk::core::type::Size;

    using ostk::physics::time::Instant;
    using ostk::physics::unit::Angle;
    using ostk::physics::unit::Length;
    using EarthGravitationalModel = ostk::physics::environment::gravitational::Earth;

    using ostk::astrodynamics::trajectory::orbit::model::eu::EcksteinUstinov;
    using ostk::astrodynamics::trajectory::orbit::model::eu::EcksteinUstinovKaula;

    // Create "eckstein_ustinov" python submodule
    auto ecksteinUstinovModule = aModule.def_submodule("eckstein_ustinov");

    class_<EcksteinUstinov> ecksteinUstinov(
        ecksteinUstinovModule,
        "EcksteinUstinov",
        R"doc(
            Eckstein-Ustinov mean orbital elements.

            Mean elements for near-circular orbits, obtained by removing the first-order (and the main second-order)
            short-periodic J2 perturbations computed with the Eckstein-Ustinov theory.

            The elements are non-singular for near-circular orbits: semi-major axis (a), mean argument of latitude
            (u = argument of periapsis + mean anomaly), eccentricity vector components (ex = e cos(aop),
            ey = e sin(aop)), inclination (i) and right ascension of the ascending node (raan).

            The theory is singular for equatorial orbits, and is intended for near-circular orbits (e << 0.1).

            References:
                M.C. Eckstein, H. Hechler, A reliable derivation of the perturbations due to any zonal and tesseral
                harmonics of the geopotential for nearly-circular satellite orbits, ESOC, ESRO SR-13 (1970).

                https://github.com/decenter2021/osculating2mean

        )doc"
    );

    ecksteinUstinov

        .def(
            init<const Length&, const Angle&, const double&, const double&, const Angle&, const Angle&>(),
            R"doc(
                Constructor.

                Args:
                    semi_major_axis (Length): The mean semi-major axis.
                    argument_of_latitude (Angle): The mean argument of latitude (argument of periapsis + mean anomaly).
                    eccentricity_x (float): The mean x-component of the eccentricity vector (e cos(aop)).
                    eccentricity_y (float): The mean y-component of the eccentricity vector (e sin(aop)).
                    inclination (Angle): The mean inclination.
                    raan (Angle): The mean right ascension of the ascending node.

            )doc",
            arg("semi_major_axis"),
            arg("argument_of_latitude"),
            arg("eccentricity_x"),
            arg("eccentricity_y"),
            arg("inclination"),
            arg("raan")
        )

        .def(
            "__eq__",
            [](const EcksteinUstinov& self, const EcksteinUstinov& other)
            {
                return self == other;
            },
            is_operator()
        )
        .def(
            "__ne__",
            [](const EcksteinUstinov& self, const EcksteinUstinov& other)
            {
                return self != other;
            },
            is_operator()
        )

        .def("__str__", &(shiftToString<EcksteinUstinov>))
        .def("__repr__", &(shiftToString<EcksteinUstinov>))

        .def(
            "get_semi_major_axis",
            &EcksteinUstinov::getSemiMajorAxis,
            R"doc(
                Get the mean semi-major axis.

                Returns:
                    Length: The mean semi-major axis.

            )doc"
        )
        .def(
            "get_argument_of_latitude",
            &EcksteinUstinov::getArgumentOfLatitude,
            R"doc(
                Get the mean argument of latitude (argument of periapsis + mean anomaly).

                Returns:
                    Angle: The mean argument of latitude.

            )doc"
        )
        .def(
            "get_eccentricity_x",
            &EcksteinUstinov::getEccentricityX,
            R"doc(
                Get the mean x-component of the eccentricity vector (e cos(aop)).

                Returns:
                    float: The mean x-component of the eccentricity vector.

            )doc"
        )
        .def(
            "get_eccentricity_y",
            &EcksteinUstinov::getEccentricityY,
            R"doc(
                Get the mean y-component of the eccentricity vector (e sin(aop)).

                Returns:
                    float: The mean y-component of the eccentricity vector.

            )doc"
        )
        .def(
            "get_eccentricity",
            &EcksteinUstinov::getEccentricity,
            R"doc(
                Get the mean eccentricity.

                Returns:
                    float: The mean eccentricity.

            )doc"
        )
        .def(
            "get_inclination",
            &EcksteinUstinov::getInclination,
            R"doc(
                Get the mean inclination.

                Returns:
                    Angle: The mean inclination.

            )doc"
        )
        .def(
            "get_raan",
            &EcksteinUstinov::getRaan,
            R"doc(
                Get the mean right ascension of the ascending node.

                Returns:
                    Angle: The mean right ascension of the ascending node.

            )doc"
        )
        .def(
            "get_aop",
            &EcksteinUstinov::getAop,
            R"doc(
                Get the mean argument of periapsis.

                Returns:
                    Angle: The mean argument of periapsis, in [0, 2pi) (zero for a circular orbit).

            )doc"
        )
        .def(
            "get_mean_anomaly",
            &EcksteinUstinov::getMeanAnomaly,
            R"doc(
                Get the mean mean anomaly.

                Returns:
                    Angle: The mean mean anomaly, in [0, 2pi).

            )doc"
        )
        .def(
            "get_si_vector",
            &EcksteinUstinov::getSIVector,
            R"doc(
                Get the mean elements as a vector in SI units.

                Returns:
                    np.ndarray: The vector [a [m], u [rad], ex [-], ey [-], i [rad], raan [rad]].

            )doc"
        )
        .def(
            "to_coe",
            &EcksteinUstinov::toCOE,
            R"doc(
                Convert to osculating classical orbital elements.

                Returns:
                    COE: The osculating classical orbital elements.

            )doc"
        )
        .def(
            "get_cartesian_state",
            &EcksteinUstinov::getCartesianState,
            R"doc(
                Get the osculating Cartesian state.

                Args:
                    gravitational_parameter (Derived): The gravitational parameter of the central body.
                    frame (Frame): The (quasi-inertial) frame in which the state is expressed.

                Returns:
                    tuple[Position, Velocity]: The osculating Cartesian state.

            )doc",
            arg("gravitational_parameter"),
            arg("frame")
        )

        .def_static(
            "coe",
            &EcksteinUstinov::COE,
            R"doc(
                Create Eckstein-Ustinov mean elements from osculating classical orbital elements.

                Args:
                    coe (COE): The osculating classical orbital elements.

                Returns:
                    EcksteinUstinov: The Eckstein-Ustinov mean elements.

            )doc",
            arg("coe")
        )
        .def_static(
            "cartesian",
            &EcksteinUstinov::Cartesian,
            R"doc(
                Create Eckstein-Ustinov mean elements from an osculating Cartesian state.

                Args:
                    cartesian_state (tuple[Position, Velocity]): The osculating Cartesian state, expressed in a
                        (quasi-inertial) frame.
                    gravitational_parameter (Derived): The gravitational parameter of the central body.

                Returns:
                    EcksteinUstinov: The Eckstein-Ustinov mean elements.

            )doc",
            arg("cartesian_state"),
            arg("gravitational_parameter")
        )
        .def_static(
            "from_si_vector",
            &EcksteinUstinov::FromSIVector,
            R"doc(
                Create Eckstein-Ustinov mean elements from a vector in SI units.

                Args:
                    vector (np.ndarray): The vector [a [m], u [rad], ex [-], ey [-], i [rad], raan [rad]].

                Returns:
                    EcksteinUstinov: The Eckstein-Ustinov mean elements.

            )doc",
            arg("vector")
        )
        .def_static(
            "compute_short_periodic_variations",
            &EcksteinUstinov::ComputeShortPeriodicVariations,
            R"doc(
                Compute the Eckstein-Ustinov short-periodic J2 variations (osculating - mean) of the non-singular
                elements.

                Args:
                    mean_elements (np.ndarray): The mean elements [a [m], u [rad], ex [-], ey [-], i [rad], raan [rad]].

                Returns:
                    np.ndarray: The variations [da [m], du [rad], dex [-], dey [-], di [rad], draan [rad]].

            )doc",
            arg("mean_elements")
        )
        .def_static(
            "non_singular_vector_from_coe",
            &EcksteinUstinov::NonSingularVectorFromCOE,
            R"doc(
                Convert classical orbital elements to non-singular elements.

                Args:
                    coe (COE): The classical orbital elements.

                Returns:
                    np.ndarray: The vector [a [m], u [rad], ex [-], ey [-], i [rad], raan [rad]], u being the mean
                        argument of latitude.

            )doc",
            arg("coe")
        )
        .def_static(
            "coe_from_non_singular_vector",
            &EcksteinUstinov::COEFromNonSingularVector,
            R"doc(
                Convert non-singular elements to classical orbital elements.

                Args:
                    vector (np.ndarray): The vector [a [m], u [rad], ex [-], ey [-], i [rad], raan [rad]], u being the
                        mean argument of latitude.

                Returns:
                    COE: The classical orbital elements.

            )doc",
            arg("vector")
        )

        ;

    class_<EcksteinUstinovKaula, EcksteinUstinov>(
        ecksteinUstinovModule,
        "EcksteinUstinovKaula",
        R"doc(
            Eckstein-Ustinov-Kaula mean orbital elements.

            Mean elements for near-circular orbits, obtained by removing the periodic perturbations of a spherical
            harmonics geopotential model (Spiridonova, Kirschner and Hugentobler, 2014):

            1. the Eckstein-Ustinov mean elements are computed (J2 short-periodic perturbations removed);
            2. the Kaula first-order periodic geopotential perturbations (zonal and tesseral, up to a given degree and
               order) are removed from the semi-major axis, argument of latitude, inclination and raan;
            3. the eccentricity vector is kept from the Eckstein-Ustinov theory (the Kaula eccentricity perturbations
               are singular for near-circular orbits).

            Secular and resonant terms (frequency below 1% of the orbital frequency) are not removed. The tesseral
            terms use the Greenwich mean sidereal time (IAU 1982) at the epoch, and the raan is assumed to be measured
            from the x-axis of the (quasi-inertial) frame of the Cartesian state (e.g. GCRF).

            References:
                https://github.com/decenter2021/osculating2mean

                Kaula, W.M., 2013. Theory of satellite geodesy: applications of satellites to geodesy.

        )doc"
    )

        .def(
            init<
                const Length&,
                const Angle&,
                const double&,
                const double&,
                const Angle&,
                const Angle&,
                const Instant&,
                const Size&,
                const EarthGravitationalModel::Type&>(),
            R"doc(
                Constructor.

                Args:
                    semi_major_axis (Length): The mean semi-major axis.
                    argument_of_latitude (Angle): The mean argument of latitude (argument of periapsis + mean anomaly).
                    eccentricity_x (float): The mean x-component of the eccentricity vector (e cos(aop)).
                    eccentricity_y (float): The mean y-component of the eccentricity vector (e sin(aop)).
                    inclination (Angle): The mean inclination.
                    raan (Angle): The mean right ascension of the ascending node.
                    epoch (Instant): The epoch of the elements.
                    degree (int): The maximum degree (and order) of the geopotential model, in [2, 50].
                    gravitational_model_type (EarthGravitationalModel.Type): The Earth gravitational model type
                        (EGM2008, EGM96, WGS84_EGM96 or EGM84). Defaults to EGM96.

            )doc",
            arg("semi_major_axis"),
            arg("argument_of_latitude"),
            arg("eccentricity_x"),
            arg("eccentricity_y"),
            arg("inclination"),
            arg("raan"),
            arg("epoch"),
            arg("degree"),
            arg("gravitational_model_type").sig("EarthGravitationalModel.Type.EGM96") =
                EarthGravitationalModel::Type::EGM96
        )

        .def(
            "__eq__",
            [](const EcksteinUstinovKaula& self, const EcksteinUstinovKaula& other)
            {
                return self == other;
            },
            is_operator()
        )
        .def(
            "__ne__",
            [](const EcksteinUstinovKaula& self, const EcksteinUstinovKaula& other)
            {
                return self != other;
            },
            is_operator()
        )

        .def("__str__", &(shiftToString<EcksteinUstinovKaula>))
        .def("__repr__", &(shiftToString<EcksteinUstinovKaula>))

        .def(
            "get_epoch",
            &EcksteinUstinovKaula::getEpoch,
            R"doc(
                Get the epoch.

                Returns:
                    Instant: The epoch.

            )doc"
        )
        .def(
            "get_degree",
            &EcksteinUstinovKaula::getDegree,
            R"doc(
                Get the maximum degree (and order) of the geopotential model.

                Returns:
                    int: The degree.

            )doc"
        )
        .def(
            "get_gravitational_model_type",
            &EcksteinUstinovKaula::getGravitationalModelType,
            R"doc(
                Get the Earth gravitational model type.

                Returns:
                    EarthGravitationalModel.Type: The Earth gravitational model type.

            )doc"
        )

        .def_static(
            "coe",
            &EcksteinUstinovKaula::COE,
            R"doc(
                Create Eckstein-Ustinov-Kaula mean elements from osculating classical orbital elements.

                Args:
                    coe (COE): The osculating classical orbital elements.
                    epoch (Instant): The epoch of the elements.
                    degree (int): The maximum degree (and order) of the geopotential model, in [2, 50].
                    gravitational_model_type (EarthGravitationalModel.Type): The Earth gravitational model type.
                        Defaults to EGM96.

                Returns:
                    EcksteinUstinovKaula: The Eckstein-Ustinov-Kaula mean elements.

            )doc",
            arg("coe"),
            arg("epoch"),
            arg("degree"),
            arg("gravitational_model_type").sig("EarthGravitationalModel.Type.EGM96") =
                EarthGravitationalModel::Type::EGM96
        )
        .def_static(
            "cartesian",
            &EcksteinUstinovKaula::Cartesian,
            R"doc(
                Create Eckstein-Ustinov-Kaula mean elements from an osculating Cartesian state.

                Args:
                    cartesian_state (tuple[Position, Velocity]): The osculating Cartesian state, expressed in a
                        (quasi-inertial) frame.
                    gravitational_parameter (Derived): The gravitational parameter of the central body.
                    epoch (Instant): The epoch of the Cartesian state.
                    degree (int): The maximum degree (and order) of the geopotential model, in [2, 50].
                    gravitational_model_type (EarthGravitationalModel.Type): The Earth gravitational model type.
                        Defaults to EGM96.

                Returns:
                    EcksteinUstinovKaula: The Eckstein-Ustinov-Kaula mean elements.

            )doc",
            arg("cartesian_state"),
            arg("gravitational_parameter"),
            arg("epoch"),
            arg("degree"),
            arg("gravitational_model_type").sig("EarthGravitationalModel.Type.EGM96") =
                EarthGravitationalModel::Type::EGM96
        )
        .def_static(
            "compute_kaula_perturbations",
            &EcksteinUstinovKaula::ComputeKaulaPerturbations,
            R"doc(
                Compute the Kaula first-order periodic geopotential perturbations of the non-singular elements.

                The eccentricity vector components are not computed (they are singular for near-circular orbits) and
                are set to zero.

                Args:
                    mean_elements (np.ndarray): The mean elements [a [m], u [rad], ex [-], ey [-], i [rad], raan [rad]].
                    epoch (Instant): The epoch.
                    degree (int): The maximum degree (and order) of the geopotential model, in [2, 50].
                    gravitational_model_type (EarthGravitationalModel.Type): The Earth gravitational model type.
                        Defaults to EGM96.

                Returns:
                    np.ndarray: The perturbations [da [m], du [rad], 0, 0, di [rad], draan [rad]].

            )doc",
            arg("mean_elements"),
            arg("epoch"),
            arg("degree"),
            arg("gravitational_model_type").sig("EarthGravitationalModel.Type.EGM96") =
                EarthGravitationalModel::Type::EGM96
        )
        .def_static(
            "compute_periodic_variations",
            &EcksteinUstinovKaula::ComputePeriodicVariations,
            R"doc(
                Compute the periodic variations (osculating - mean) of the non-singular elements: Kaula perturbations
                for a, u, i and raan, and Eckstein-Ustinov short-periodic J2 variations for ex and ey.

                Args:
                    mean_elements (np.ndarray): The mean elements [a [m], u [rad], ex [-], ey [-], i [rad], raan [rad]].
                    epoch (Instant): The epoch.
                    degree (int): The maximum degree (and order) of the geopotential model, in [2, 50].
                    gravitational_model_type (EarthGravitationalModel.Type): The Earth gravitational model type.
                        Defaults to EGM96.

                Returns:
                    np.ndarray: The variations [da [m], du [rad], dex [-], dey [-], di [rad], draan [rad]].

            )doc",
            arg("mean_elements"),
            arg("epoch"),
            arg("degree"),
            arg("gravitational_model_type").sig("EarthGravitationalModel.Type.EGM96") =
                EarthGravitationalModel::Type::EGM96
        )
        .def_static(
            "compute_greenwich_mean_sidereal_time",
            &EcksteinUstinovKaula::ComputeGreenwichMeanSiderealTime,
            R"doc(
                Compute the Greenwich mean sidereal time (IAU 1982).

                Args:
                    instant (Instant): An instant.

                Returns:
                    Angle: The Greenwich mean sidereal time, in [0, 2pi).

            )doc",
            arg("instant")
        )

        .def_prop_ro_static(
            "maximum_degree",
            [](handle) -> Size
            {
                return EcksteinUstinovKaula::MaximumDegree;
            },
            "The maximum degree of the geopotential model."
        )
        .def_prop_ro_static(
            "default_degree",
            [](handle) -> Size
            {
                return EcksteinUstinovKaula::DefaultDegree;
            },
            "The default degree of the geopotential model (used by QLaw and OrbitalElementCondition)."
        )

        ;
}
