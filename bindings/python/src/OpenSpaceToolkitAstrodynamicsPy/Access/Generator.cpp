/// Apache License 2.0

#include <nanobind/stl/function.h>

#include <OpenSpaceToolkit/Astrodynamics/Access/Generator.hpp>

inline void OpenSpaceToolkitAstrodynamicsPy_Access_Generator(nanobind::module_& aModule)
{
    using namespace nanobind;

    using ostk::core::container::Array;
    using ostk::core::container::Map;
    using ostk::core::type::Shared;

    using ostk::physics::coordinate::spherical::AER;
    using ostk::physics::Environment;
    using ostk::physics::environment::object::Celestial;
    using ostk::physics::time::Duration;
    using ostk::physics::time::Interval;

    using ostk::astrodynamics::Access;
    using ostk::astrodynamics::access::AccessTarget;
    using ostk::astrodynamics::access::Generator;
    using ostk::astrodynamics::Trajectory;
    using ostk::astrodynamics::trajectory::State;

    class_<AccessTarget> accessTargetClass(
        aModule,
        "AccessTarget",
        R"doc(
            Represents the configuration for an Access target, including azimuth, elevation, and range intervals, as well
            as position and LLA (Latitude, Longitude, Altitude).

            Provides methods to retrieve the trajectory, position, LLA, and intervals for azimuth, elevation, and range,
            and to compute the SEZ (South-East-Zenith) rotation matrix.
        )doc"
    );

    enum_<AccessTarget::Type>(accessTargetClass, "Type", R"doc(
        Enumeration of Access Target types.
    )doc")
        .value("Fixed", AccessTarget::Type::Fixed)
        .value("Trajectory", AccessTarget::Type::Trajectory)
        .export_values();

    accessTargetClass
        .def(
            "get_type",
            &AccessTarget::getType,
            R"doc(
                Get the type of the access target.

                Returns:
                    AccessTarget.Type: The type of the access target.
            )doc"
        )
        .def(
            "get_visibility_criterion",
            &AccessTarget::getVisibilityCriterion,
            R"doc(
                Get the visibility criterion associated with the access target.

                Returns:
                    VisibilityCriterion: The visibility criterion.
            )doc"
        )
        .def(
            "get_trajectory",
            &AccessTarget::getTrajectory,
            R"doc(
                Get the trajectory associated with the access target.

                Returns:
                    Trajectory: The trajectory.
            )doc"
        )
        .def(
            "get_position",
            &AccessTarget::getPosition,
            R"doc(
                Get the fixed position associated with the access target.

                Args:
                    celestial (Celestial): The celestial body whose body frame the position is expressed in.

                Returns:
                    Position: The position, in the celestial body frame.
            )doc"
        )
        .def(
            "get_lla",
            &AccessTarget::getLLA,
            arg("celestial"),
            R"doc(
                Get the latitude, longitude, and altitude (LLA) of the access target.

                Args:
                    celestial (Celestial): The celestial body for the LLA computation.

                Returns:
                    LLA: The latitude, longitude, and altitude.
            )doc"
        )
        .def(
            "compute_r_sez_ecef",
            &AccessTarget::computeR_SEZ_ECEF,
            arg("celestial"),
            R"doc(
                Compute the rotation matrix from the ECEF (Earth-Centered-Earth-Fixed) frame to the SEZ
                (South-East-Zenith) frame.

                Args:
                    celestial (Celestial): The celestial body for the rotation computation.

                Returns:
                    numpy.ndarray: The rotation matrix (3x3).
            )doc"
        )
        .def_static(
            "from_lla",
            &AccessTarget::FromLLA,
            arg("visibility_criterion"),
            arg("lla"),
            arg("celestial"),
            R"doc(
                Create an AccessTarget from latitude, longitude, and altitude (LLA).

                Args:
                    visibility_criterion (VisibilityCriterion): The visibility criterion.
                    lla (LLA): The latitude, longitude, and altitude.
                    celestial (Celestial): The celestial body.

                Returns:
                    AccessTarget: The created AccessTarget instance.
            )doc"
        )
        .def_static(
            "from_position",
            &AccessTarget::FromPosition,
            arg("visibility_criterion"),
            arg("position"),
            R"doc(
                Create an AccessTarget from a fixed position.

                Args:
                    visibility_criterion (VisibilityCriterion): The visibility criterion.
                    position (Position): The fixed position.

                Returns:
                    AccessTarget: The created AccessTarget instance.
            )doc"
        )
        .def_static(
            "from_trajectory",
            &AccessTarget::FromTrajectory,
            arg("visibility_criterion"),
            arg("trajectory"),
            R"doc(
                Create an AccessTarget from a trajectory.

                Args:
                    visibility_criterion (VisibilityCriterion): The visibility criterion.
                    trajectory (Trajectory): The trajectory.

                Returns:
                    AccessTarget: The created AccessTarget instance.
            )doc"
        );

    class_<Generator>(
        aModule,
        "Generator",
        R"doc(
            Computes access intervals between a trajectory and one or more access targets.

            The Generator evaluates visibility between a "from" trajectory (e.g. a satellite) and one or more
            AccessTarget objects over a given time interval. It steps through the interval at a configurable cadence,
            detects crossings of the visibility condition, and then refines each crossing to within a configurable
            tolerance. Optional access-level and state-level filter functions allow further pruning of the resulting
            Access objects.
        )doc"
    )

        .def(
            init<
                const Environment&,
                const Duration&,
                const Duration&,
                std::function<bool(const Access&)>&,
                std::function<bool(const State&, const State&)>&>(),
            R"doc(
                Constructor.

                Args:
                    environment (Environment): The space environment used for frame transformations and celestial
                        body access.
                    step (Duration): The time step used when sampling the interval to detect visibility crossings.
                        Defaults to Duration.minutes(1.0).
                    tolerance (Duration): The temporal tolerance used when refining the precise time of an access
                        crossing. Defaults to Duration.microseconds(1.0).
                    access_filter (function): An optional predicate applied to each candidate Access; only accesses
                        for which it returns True are retained. Defaults to None.
                    state_filter (function): An optional predicate applied to the pair of from/to States at each
                        sample; samples for which it returns False are treated as non-visible. Defaults to None.

            )doc",
            arg("environment"),
            arg("step").sig("Duration.minutes(1.0)") = DEFAULT_STEP,
            arg("tolerance").sig("Duration.microseconds(1.0)") = DEFAULT_TOLERANCE,
            arg("access_filter") = none(),
            arg("state_filter") = none()
        )

        .def(
            "get_step",
            &Generator::getStep,
            R"doc(
                Get the time step used when sampling the interval.

                Returns:
                    Duration: The sampling time step.

            )doc"
        )
        .def(
            "get_tolerance",
            &Generator::getTolerance,
            R"doc(
                Get the temporal tolerance used for crossing refinement.

                Returns:
                    Duration: The crossing refinement tolerance.

            )doc"
        )
        .def(
            "get_access_filter",
            &Generator::getAccessFilter,
            R"doc(
                Get the access filter predicate.

                Returns:
                    function: The access filter function, or None if none was set.

            )doc"
        )
        .def(
            "get_state_filter",
            &Generator::getStateFilter,
            R"doc(
                Get the state filter predicate.

                Returns:
                    function: The state filter function, or None if none was set.

            )doc"
        )

        .def(
            "get_condition_function",
            &Generator::getConditionFunction,
            R"doc(
                Get a boolean condition function that evaluates visibility at a given instant.

                Returns a callable that, when invoked with an Instant, evaluates whether the given access target is
                visible from the "to" trajectory at that moment. This is primarily used internally to drive the
                crossing-detection logic, but is exposed for advanced use cases such as custom solvers.

                Args:
                    access_target (AccessTarget): The access target to evaluate visibility against.
                    to_trajectory (Trajectory): The trajectory of the observer (e.g. satellite).

                Returns:
                    function: A function that returns True when the target is visible at a given instant.

            )doc",
            arg("access_target"),
            arg("to_trajectory")
        )
        .def(
            "compute_accesses",
            overload_cast<const Interval&, const AccessTarget&, const Trajectory&, const bool&>(
                &Generator::computeAccesses, const_
            ),
            R"doc(
                Compute accesses between a single access target and a trajectory over a time interval.

                Steps through the given interval at the configured step size, detects transitions in the visibility
                condition, and refines each transition to within the configured tolerance. The optional access filter
                and state filter are applied during this process.

                Args:
                    interval (Interval): The time interval over which to compute accesses.
                    access_target (AccessTarget): The access target to evaluate visibility against.
                    to_trajectory (Trajectory): The trajectory of the observer (e.g. satellite).
                    coarse (bool): If True, skips precise crossing refinement and returns coarse intervals only.
                        Only available for fixed targets. Defaults to False.

                Returns:
                    list[Access]: The accesses, one per visibility window.

            )doc",
            arg("interval"),
            arg("access_target"),
            arg("to_trajectory"),
            arg("coarse") = false
        )
        .def(
            "compute_accesses",
            overload_cast<const Interval&, const Array<AccessTarget>&, const Trajectory&, const bool&>(
                &Generator::computeAccesses, const_
            ),
            R"doc(
                Compute accesses between multiple access targets and a trajectory over a time interval.

                Equivalent to calling the single-target overload for each access target, but uses a more efficient
                batched implementation for fixed targets. Returns one list of accesses per target, in the same order
                as access_targets.

                Args:
                    interval (Interval): The time interval over which to compute accesses.
                    access_targets (list[AccessTarget]): The access targets to evaluate visibility against.
                    to_trajectory (Trajectory): The trajectory of the observer (e.g. satellite).
                    coarse (bool): If True, skips precise crossing refinement and returns coarse intervals only.
                        Only available for fixed targets. Defaults to False.

                Returns:
                    list[list[Access]]: The accesses, one list per access target, in the same order as
                        access_targets.

            )doc",
            arg("interval"),
            arg("access_targets"),
            arg("to_trajectory"),
            arg("coarse") = false
        )
        .def(
            "set_step",
            &Generator::setStep,
            R"doc(
            Set the time step used when sampling the interval.

            Args:
                step (Duration): The new sampling time step.

        )doc",
            arg("step")
        )
        .def(
            "set_tolerance",
            &Generator::setTolerance,
            R"doc(
            Set the temporal tolerance used for crossing refinement.

            Args:
                tolerance (Duration): The new crossing refinement tolerance.

        )doc",
            arg("tolerance")
        )
        .def(
            "set_access_filter",
            &Generator::setAccessFilter,
            R"doc(
            Set the access filter predicate.

            The filter is applied to each candidate Access after all crossings have been refined. Only accesses for
            which the predicate returns True are included in the result.

            Args:
                access_filter (function): The new access filter function.

        )doc",
            arg("access_filter")
        )
        .def(
            "set_state_filter",
            &Generator::setStateFilter,
            R"doc(
            Set the state filter predicate.

            The filter is evaluated at each sample instant. If the predicate returns False for a given pair of
            from/to States, that sample is treated as non-visible regardless of the geometric visibility criterion.

            Args:
                state_filter (function): The new state filter function.

        )doc",
            arg("state_filter")
        )

        ;
}
