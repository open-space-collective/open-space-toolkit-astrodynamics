/// Apache License 2.0

#include <OpenSpaceToolkit/Astrodynamics/Flight/Profile.hpp>

#include <OpenSpaceToolkitAstrodynamicsPy/Flight/Profile/Model.cpp>

inline void OpenSpaceToolkitAstrodynamicsPy_Flight_Profile(nanobind::module_& aModule)
{
    using namespace nanobind;

    using ostk::core::container::Array;
    using ostk::core::container::Pair;
    using ostk::core::type::Shared;

    using ostk::mathematics::curvefitting::Interpolator;
    using ostk::mathematics::geometry::d3::transformation::rotation::Quaternion;

    using ostk::physics::coordinate::Frame;
    using ostk::physics::environment::object::Celestial;
    using ostk::physics::time::Duration;

    using ostk::astrodynamics::flight::Profile;
    using ostk::astrodynamics::flight::profile::Model;
    using ostk::astrodynamics::Trajectory;
    using ostk::astrodynamics::trajectory::Orbit;
    using ostk::astrodynamics::trajectory::State;

    class_<Profile> profileClass(
        aModule,
        "Profile",
        R"doc(
            Spacecraft flight Profile (6 DOF).

        )doc"
    );

    class_<Profile::PointingTarget> pointingTargetClass(
        profileClass,
        "PointingTarget",
        R"doc(
            Represents a pointing constraint of one axis of the spacecraft towards a target.

        )doc"
    );

    enum_<Profile::PointingTarget::Type>(
        pointingTargetClass,
        "Type",
        R"doc(
            The type of target to point towards.
        )doc"
    )

        .value(
            "GeocentricNadir",
            Profile::PointingTarget::Type::GeocentricNadir,
            "Negative of the position vector of the satellite in the ECI frame"
        )
        .value(
            "GeodeticNadir",
            Profile::PointingTarget::Type::GeodeticNadir,
            "Negative of the geodetic normal of the satellite in the ECI frame"
        )
        .value(
            "VelocityECI",
            Profile::PointingTarget::Type::VelocityECI,
            "The velocity vector of the satellite in the ECI frame"
        )
        .value(
            "VelocityECEF",
            Profile::PointingTarget::Type::VelocityECEF,
            "The velocity vector of the satellite in the ECEF frame"
        )
        .value(
            "OrbitalMomentum",
            Profile::PointingTarget::Type::OrbitalMomentum,
            "The orbital momentum vector of the satellite in the ECI frame"
        )
        .value("Sun", Profile::PointingTarget::Type::Sun, "The position of the Sun")
        .value("Moon", Profile::PointingTarget::Type::Moon, "The position of the Moon")
        .value(
            "TrajectoryPosition",
            Profile::PointingTarget::Type::TrajectoryPosition,
            "Points towards the provided trajectory's position"
        )
        .value(
            "TrajectoryVelocity",
            Profile::PointingTarget::Type::TrajectoryVelocity,
            "Points along the provided trajectory's velocity vector"
        )
        .value(
            "TrajectorySlidingGroundVelocity",
            Profile::PointingTarget::Type::TrajectorySlidingGroundVelocity,
            "Points along the provided trajectory's ground velocity vector (aka the scan direction of the point "
            "sliding across the ground)"
        )
        .value(
            "Tabulated",
            Profile::PointingTarget::Type::Tabulated,
            "Pointing pre-defined via a profile of vectors in the ECI frame that can be interpolated"
        )
        .value(
            "Generator",
            Profile::PointingTarget::Type::Generator,
            "Pointing generated at each timestep by a function that returns a vector in the ECI frame"
        )

        ;

    pointingTargetClass

        .def(
            init<const Profile::PointingTarget::Type&, const Vector3d&>(),
            R"doc(
                Constructor.

                Args:
                    type (Profile.PointingTarget.Type): The type of the target.
                    direction_in_body_frame (Vector3d): The (unit) vector in the spacecraft's body frame to point relative to the target - can be a basis vector (i.e. [1, 0, 0] for the X axis), or a custom vector (i.e. [0.70, -0.15, 0.69] for an arbitrary axis).
            )doc",
            arg("type"),
            arg("direction_in_body_frame")
        )

        .def_ro("type", &Profile::PointingTarget::type, "The type of the target.")
        .def_ro(
            "direction_in_body_frame",
            &Profile::PointingTarget::directionInBodyFrame,
            "The direction (unit vector) in the spacecraft's body frame of the target."
        )

        ;

    class_<Profile::TrajectoryPointingTarget, Profile::PointingTarget>(
        profileClass,
        "TrajectoryPointingTarget",
        R"doc(
            Represents a pointing constraint of one axis of the spacecraft towards a target moving along a trajectory.

        )doc"
    )

        .def_static(
            "target_position",
            &Profile::TrajectoryPointingTarget::TargetPosition,
            R"doc(
                Create a trajectory pointing target, pointing towards the provided trajectory's position.

                Args:
                    trajectory (Trajectory): The trajectory to point towards.
                    direction_in_body_frame (Vector3d): The (unit) vector in the spacecraft's body frame to point relative to the target - can be a basis vector (i.e. [1, 0, 0] for the X axis), or a custom vector (i.e. [0.70, -0.15, 0.69] for an arbitrary axis).

                Returns:
                    Profile.TrajectoryPointingTarget: The trajectory pointing target.
            )doc",
            arg("trajectory"),
            arg("direction_in_body_frame")
        )

        .def_static(
            "target_velocity",
            &Profile::TrajectoryPointingTarget::TargetVelocity,
            R"doc(
                Create a trajectory pointing target, pointing towards the provided trajectory's velocity vector.
                When choosing this as a clocking target, the resulting profile will not compensate for the rotation of the referenced celestial body (yaw compensation).

                Args:
                    trajectory (Trajectory): The trajectory to point towards.
                    direction_in_body_frame (Vector3d): The (unit) vector in the spacecraft's body frame to point relative to the target - can be a basis vector (i.e. [1, 0, 0] for the X axis), or a custom vector (i.e. [0.70, -0.15, 0.69] for an arbitrary axis).

                Returns:
                    Profile.TrajectoryPointingTarget: The trajectory pointing target.
            )doc",
            arg("trajectory"),
            arg("direction_in_body_frame")
        )

        .def_static(
            "target_sliding_ground_velocity",
            &Profile::TrajectoryPointingTarget::TargetSlidingGroundVelocity,
            R"doc(
                Create a trajectory pointing target, pointing towards the provided trajectory's ground velocity vector (aka the scan direction of the point sliding across the ground).
                When choosing this as a clocking target, the resulting profile will compensate for the rotation of the referenced celestial body (yaw compensation).

                Args:
                    trajectory (Trajectory): The trajectory to point towards.
                    direction_in_body_frame (Vector3d): The (unit) vector in the spacecraft's body frame to point relative to the target - can be a basis vector (i.e. [1, 0, 0] for the X axis), or a custom vector (i.e. [0.70, -0.15, 0.69] for an arbitrary axis).

                Returns:
                    Profile.TrajectoryPointingTarget: The trajectory pointing target.
            )doc",
            arg("trajectory"),
            arg("direction_in_body_frame")
        )

        .def_ro("trajectory", &Profile::TrajectoryPointingTarget::trajectory, "The trajectory to point towards.")

        ;

    class_<Profile::TabulatedPointingTarget, Profile::PointingTarget>(
        profileClass,
        "TabulatedPointingTarget",
        R"doc(
            Represents a pointing constraint of one axis of the spacecraft along a user defined, tabulated pointing profile in the ECI frame.
            Unlike the pre-defined target types, the target is fully user defined: the profile is provided up front (must be known beforehand) and interpolated at each instant.

        )doc"
    )

        .def(
            init<const Array<Pair<Instant, Vector3d>>&, const Vector3d&, const Interpolator::Type&>(),
            R"doc(
                Constructor.

                Args:
                    pointing_profile_in_eci (list[Tuple[Instant, Vector3d]]): The profile of pointing vectors in the ECI frame.
                    direction_in_body_frame (Vector3d): The (unit) vector in the spacecraft's body frame to point relative to the target - can be a basis vector (i.e. [1, 0, 0] for the X axis), or a custom vector (i.e. [0.70, -0.15, 0.69] for an arbitrary axis).
                    interpolation_type (Interpolator.Type, optional): The type of interpolation to use. Defaults to Interpolator.Type.BarycentricRational.
            )doc",
            arg("pointing_profile_in_eci"),
            arg("direction_in_body_frame"),
            arg("interpolation_type").sig("Interpolator.Type.BarycentricRational") =
                DEFAULT_TABULATED_POINTING_TARGET_INTERPOLATION_TYPE
        )

        .def_ro(
            "pointing_profile_in_eci",
            &Profile::TabulatedPointingTarget::pointingProfileInECI,
            "The profile of pointing vectors in the ECI frame."
        )

        ;

    class_<Profile::PointingTargetGenerator, Profile::PointingTarget>(
        profileClass,
        "PointingTargetGenerator",
        R"doc(
            Represents a pointing constraint of one axis of the spacecraft towards a user defined pointing vector generator.
            Unlike the pre-defined target types, the target is fully user defined: the pointing vector is generated at each timestep by a function that returns a vector in the ECI frame (does not need to be known beforehand).

        )doc"
    )

        .def(
            init<const std::function<Vector3d(const State&)>&, const Vector3d&>(),
            R"doc(
                Constructor.

                Args:
                    pointing_profile_generator_in_eci (Callable[[State], np.ndarray]): The function that generates the pointing vector in the ECI frame from the state at a given instant.
                    direction_in_body_frame (Vector3d): The (unit) vector in the spacecraft's body frame to point relative to the target - can be a basis vector (i.e. [1, 0, 0] for the X axis), or a custom vector (i.e. [0.70, -0.15, 0.69] for an arbitrary axis).
            )doc",
            arg("pointing_profile_generator_in_eci"),
            arg("direction_in_body_frame")
        )

        .def_ro(
            "pointing_profile_generator_in_eci",
            &Profile::PointingTargetGenerator::pointingProfileGeneratorInECI,
            "The function that generates the pointing vector in the ECI frame."
        )

        ;

    profileClass

        .def(
            init<const Model&>(),
            R"doc(
                Constructor.

                Args:
                    model (Model): The profile model.
            )doc",
            arg("model")
        )

        .def("__str__", &(shiftToString<Profile>))
        .def("__repr__", &(shiftToString<Profile>))

        .def(
            "get_model",
            &Profile::getModel,
            rv_policy::reference_internal,
            R"doc(
                Get the profile model.

                Returns:
                    Model: The profile model.
            )doc"
        )

        .def(
            "get_state_at",
            &Profile::getStateAt,
            R"doc(
                Get the spacecraft state at a given instant.

                Args:
                    instant (Instant): The instant.

                Returns:
                    State: The state of the profile at the given instant.
            )doc",
            arg("instant")
        )

        .def(
            "get_states_at",
            &Profile::getStatesAt,
            R"doc(
                Get the spacecraft states at given instants.

                Args:
                    instants (list): The instants.

                Returns:
                    list: The states of the profile at the given instants.
            )doc",
            arg("instants")
        )

        .def(
            "get_axes_at",
            &Profile::getAxesAt,
            R"doc(
                Get the spacecraft axes at a given instant.

                Args:
                    instant (Instant): The instant.

                Returns:
                    Frame: The axes of the profile at the given instant.
            )doc",
            arg("instant")
        )

        .def(
            "get_angular_acceleration_at",
            &Profile::getAngularAccelerationAt,
            R"doc(
                Get the spacecraft angular acceleration at a given instant.

                This is the derivative of the angular velocity of the states of the profile, with respect to and expressed in the same frames (from the attitude frame of the states to the body frame, in the body frame). It is computed by finite difference with a step of 0.1 seconds: central difference, or one-sided difference where the samples would otherwise reach beyond the continuous interval of the profile model (see `get_continuous_interval_at`).

                Args:
                    instant (Instant): The instant.

                Returns:
                    numpy.ndarray: The angular acceleration [rad/s^2].

                Raises:
                    RuntimeError: If the continuous interval of the profile model is reduced to the instant, away from any other.
            )doc",
            arg("instant")
        )

        .def(
            "construct_body_frame",
            &Profile::constructBodyFrame,
            R"doc(
                Construct the body frame of the profile.

                Args:
                    frame_name (str): The name of the frame.
                    overwrite (bool): If True, destruct existing frame with same name. Defaults to False.

                Returns:
                    Frame: The body frame of the profile.
            )doc",
            arg("frame_name"),
            arg("overwrite") = false
        )

        .def_static(
            "constant_inertial_pointing",
            &Profile::ConstantInertialPointing,
            R"doc(
                Create a profile with constant inertial pointing.

                Args:
                    trajectory (Trajectory): The trajectory.
                    quaternion (Quaternion): The pointing in GCRF.

                Returns:
                    Profile: The constant inertial pointing profile.
            )doc",
            arg("trajectory"),
            arg("quaternion")
        )

        .def_static(
            "constant_local_orbital_frame_pointing",
            &Profile::ConstantLocalOrbitalFramePointing,
            R"doc(
                Create a profile with a constant local orbital frame pointing.

                Args:
                    orbit (Orbit): The orbit.
                    orbital_frame_type (OrbitalFrameType): The type of the orbital frame.

                Returns:
                    Profile: The profile aligned with the local orbital frame.
            )doc",
            arg("orbit"),
            arg("orbital_frame_type")
        )

        .def_static(
            "aligned_and_constrained_pointing",
            &Profile::AlignedAndConstrainedPointing,
            R"doc(
                Create a profile with constrained pointing.

                This solves the "align and constrain" (two-vector) attitude problem at each instant of the orbit. Fully defining the spacecraft attitude requires fixing 3 rotational degrees of freedom, which is done using two constraints of decreasing priority:

                - Alignment (primary constraint): the body frame direction of the alignment pointing constraint is pointed exactly towards its target (e.g. the payload boresight towards geodetic nadir). This fixes 2 degrees of freedom, leaving the spacecraft free to rotate about its alignment direction.
                - Clocking (secondary constraint): the remaining degree of freedom (the rotation about the alignment direction) is fixed by rotating the body frame direction of the clocking pointing constraint as close as possible to its target (e.g. a body axis along the ground velocity, for yaw steering).

                The celestial object of the orbit is used for the target types that depend on the rotation or shape of the central body (geodetic nadir, ECEF velocity and sliding ground velocity). See `align_and_constrain_generator` for details on how the orientation is computed.

                The angular velocity of the body frame is computed by finite difference of the generated orientation, whose error grows as the square of the step size: central difference, or one-sided difference where the samples would otherwise reach beyond the continuous interval of the orbit or of the targets (see `get_continuous_interval_at` of their models), e.g. at the bounds of a tabulated orbit, target trajectory or pointing profile, or at the seams of a composite orbit. The step is shortened if that interval is too short. If it is reduced to a single instant, away from any other, the angular velocity is not defined and set to zero.

                Args:
                    orbit (Orbit): The orbit.
                    alignment_pointing_target (Profile.PointingTarget): The alignment pointing constraint (primary constraint, met exactly).
                    clocking_pointing_target (Profile.PointingTarget): The clocking pointing constraint (secondary constraint, met as closely as possible).
                    angular_clocking_offset (Angle): The angular offset applied to the clocking target, as a right-handed rotation about the alignment target. Defaults to `Angle.Zero()`.
                    step_size (Duration): The step size of the finite difference used to compute the angular velocity. Defaults to 0.1 seconds.

                Returns:
                    Profile: The flight profile.

            )doc",
            arg("orbit"),
            arg("alignment_pointing_target"),
            arg("clocking_pointing_target"),
            arg("angular_clocking_offset").sig("Angle.Zero()") = Angle::Zero(),
            arg("step_size").sig("Duration.seconds(0.1)") = DEFAULT_PROFILE_ANGULAR_RATE_STEP_SIZE
        )

        .def_static(
            "custom_pointing",
            &Profile::CustomPointing,
            R"doc(
                Create a profile with fully custom pointing.

                The angular velocity of the body frame is computed by finite difference of the generated orientation, whose error grows as the square of the step size: central difference, or one-sided difference where the samples would otherwise reach beyond the continuous interval of the orbit (see `get_continuous_interval_at` of its model), e.g. at the bounds of a tabulated orbit or at the seams of a composite one. The step is shortened if that interval is too short. If it is reduced to a single instant, away from any other, the angular velocity is not defined and set to zero.

                The bounds of the orientation generator, if any, are not known: if it raises outside of them, so does the profile at the instants that are less than one step away from them (three steps away, where the difference is one-sided). Use `aligned_and_constrained_pointing` for the bounds of the targets to be taken into account.

                Args:
                    orbit (Orbit): The orbit.
                    orientation_generator (callable[Quaternion, State]): The orientation generator. Typically used in conjunction with `align_and_constrain_generator`.
                    step_size (Duration): The step size of the finite difference used to compute the angular velocity. Defaults to 0.1 seconds.

                Returns:
                    Profile: The custom pointing profile.

            )doc",
            arg("orbit"),
            arg("orientation_generator"),
            arg("step_size").sig("Duration.seconds(0.1)") = DEFAULT_PROFILE_ANGULAR_RATE_STEP_SIZE
        )

        .def_static(
            "align_and_constrain_generator",
            &Profile::AlignAndConstrainGenerator,
            R"doc(
                Generate a function that returns a quaternion constrained by alignment and clocking vectors for each given state.

                The generated function solves the "align and constrain" (two-vector) attitude problem: the spacecraft alignment body frame direction is pointed exactly towards the alignment target (primary constraint), and the spacecraft is then rotated about this direction so that its clocking body frame direction gets as close as possible to the clocking target (secondary constraint).

                For each state, with all target directions expressed in GCRF:

                1. The alignment target direction is computed from the alignment pointing constraint.
                2. The clocking target direction is computed from the clocking pointing constraint, then projected onto the plane perpendicular to the alignment target direction, and rotated about the alignment target direction by the angular clocking offset.
                3. The clocking body frame direction is projected onto the plane perpendicular to the alignment body frame direction.
                4. The returned quaternion is the rotation from GCRF to the spacecraft body frame that maps the alignment target direction onto the alignment body frame direction, and the projected clocking target direction onto the projected clocking body frame direction.

                The resulting attitude is undefined if the alignment and clocking target directions are colinear at a given state, as there is no unique rotation about the alignment target direction in that case.

                This function is typically used in conjunction with `custom_pointing`, or directly through `aligned_and_constrained_pointing`.

                Args:
                    celestial (Celestial): The celestial object. Its body frame will be used for geodetic nadir, ECEF velocity and sliding ground velocity calculations.
                    alignment_pointing_target (Profile.PointingTarget | Profile.TrajectoryPointingTarget | Profile.TabulatedPointingTarget | Profile.PointingTargetGenerator): The alignment pointing constraint (primary constraint, met exactly).
                    clocking_pointing_target (Profile.PointingTarget | Profile.TrajectoryPointingTarget | Profile.TabulatedPointingTarget | Profile.PointingTargetGenerator): The clocking pointing constraint (secondary constraint, met as closely as possible).
                    angular_clocking_offset (Angle): The angular offset applied to the clocking target, as a right-handed rotation about the alignment target. Defaults to `Angle.Zero()`.

                Returns:
                    callable[Quaternion, State]: The orientation (rotation from GCRF to the spacecraft body frame) for a given state.

                Raises:
                    RuntimeError: If the alignment and clocking pointing constraints have the same target type (except for trajectory position and trajectory velocity targets, which can point to different trajectories).
                    RuntimeError: If the alignment and clocking body frame directions are colinear.
                    RuntimeError: If the alignment and clocking targets are geocentric nadir and geodetic nadir.

            )doc",
            arg("celestial"),
            arg("alignment_pointing_target"),
            arg("clocking_pointing_target"),
            arg("angular_clocking_offset").sig("Angle.Zero()") = Angle::Zero()
        )

        ;

    // Create "profile" python submodule
    auto profile = aModule.def_submodule("profile");

    // Add objects to "profile" submodule
    OpenSpaceToolkitAstrodynamicsPy_Flight_Profile_Model(profile);
}
