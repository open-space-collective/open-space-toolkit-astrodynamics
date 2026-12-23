/// Apache License 2.0

#include <OpenSpaceToolkit/Astrodynamics/Flight/Profile/Model/Transform.hpp>

inline void OpenSpaceToolkitAstrodynamicsPy_Flight_Profile_Model_Transform(nanobind::module_& aModule)
{
    using namespace nanobind;

    using ostk::core::container::Array;
    using ostk::core::type::Shared;

    using ostk::physics::coordinate::Frame;
    using ostk::physics::time::Instant;
    using ostk::physics::time::Interval;
    using DynamicProvider = ostk::physics::coordinate::frame::provider::Dynamic;

    using ostk::astrodynamics::flight::profile::Model;
    using ostk::astrodynamics::flight::profile::model::Transform;
    using ostk::astrodynamics::trajectory::State;

    class_<Transform, Model>(
        aModule,
        "Transform",
        R"doc(
            A flight profile model defined by a transform.

        )doc"
    )

        .def(
            init<
                const DynamicProvider&,
                const Shared<const Frame>&,
                const std::function<std::optional<Interval>(const Instant&)>&>(),
            R"doc(
                Constructor.

                Args:
                    dynamic_provider (DynamicProvider): The dynamic provider of the transform.
                    frame (Frame): The frame of the transform.
                    continuous_interval_provider (Callable[[Instant], Interval | None] | None): The function returning the continuous interval of the dynamic provider around an instant (see `get_continuous_interval_at`). Defaults to None, in which case no bound applies.

             )doc",
            arg("dynamic_provider"),
            arg("frame"),
            arg("continuous_interval_provider") = none()
        )

        .def("__str__", &(shiftToString<Transform>))
        .def("__repr__", &(shiftToString<Transform>))

        .def(
            "calculate_state_at",
            &Transform::calculateStateAt,
            R"doc(
                Calculate the state of the model at a specific instant.

                Args:
                    instant (Instant): The instant at which to calculate the state.

                Returns:
                    State: The state of the model at the specified instant.
             )doc",
            arg("instant")
        )

        .def(
            "get_axes_at",
            &Transform::getAxesAt,
            R"doc(
                Get the axes of the model at a specific instant.

                Args:
                    instant (Instant): The instant at which to get the axes.

                Returns:
                    numpy.ndarray: The axes of the model at the specified instant.
             )doc",
            arg("instant")
        )

        .def(
            "construct_body_frame",
            &Transform::constructBodyFrame,
            R"doc(
                Construct the body frame of the model with the specified name.

                Args:
                    frame_name (str): The name of the body frame.

                Returns:
                    Frame: The body frame of the model with the specified name.
             )doc",
            arg("frame_name")
        )

        .def_static(
            "inertial_pointing",
            &Transform::InertialPointing,
            R"doc(
                Create a transform for inertial pointing.

                The continuous intervals of the model are those of the trajectory model.

                Args:
                    trajectory (Trajectory): The trajectory of the satellite.
                    quaternion (Quaternion): The quaternion to rotate the axes by.

                Returns:
                    Transform: The transform for inertial pointing.
             )doc",
            arg("trajectory"),
            arg("quaternion")
        )

        .def_static(
            "local_orbital_frame_pointing",
            &Transform::LocalOrbitalFramePointing,
            R"doc(
                Create a profile aligned with the provided local orbital frame type.

                The continuous intervals of the model are those of the orbit model.

                Args:
                    orbit (Orbit): The orbit of the satellite.
                    orbital_frame_type (OrbitalFrameType): The type of the orbital frame.

                Returns:
                    Transform: The transform for the local orbital frame pointing.
             )doc",
            arg("orbit"),
            arg("orbital_frame_type")
        )

        ;
}
