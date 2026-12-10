/// Apache License 2.0

#include <OpenSpaceToolkit/Astrodynamics/Trajectory/Orbit/Model/Tabulated.hpp>

using namespace nanobind;

using ostk::core::container::Array;
using ostk::core::container::Map;
using ostk::core::type::Shared;

using ostk::mathematics::curvefitting::Interpolator;

using ostk::physics::coordinate::Frame;

using ostk::astrodynamics::trajectory::orbit::model::Tabulated;
using ostk::astrodynamics::trajectory::State;
using ostk::astrodynamics::trajectory::state::CoordinateSubset;

inline void OpenSpaceToolkitAstrodynamicsPy_Trajectory_Orbit_Model_Tabulated(nanobind::module_& aModule)
{
    class_<Tabulated, ostk::astrodynamics::trajectory::orbit::Model>(
        aModule,
        "Tabulated",
        R"doc(
            Tabulated orbit model.

            Orbit model based on tabulated states with interpolation, extending the trajectory tabulated model with
            revolution number tracking.

            Note:
                No extrapolation is performed: calculating a state at an instant outside of the range of the tabulated
                states (before the first state or after the last state) raises an error.

        )doc"
    )

        .def(
            init<const Array<State>&, const Interpolator::Type&, const Shared<const Frame>&, int>(),
            R"doc(
                Constructor.

                Args:
                    states (list[State]): The states.
                    interpolation_type (Interpolator.Type, optional): The interpolation type. Defaults to Interpolator.Type.BarycentricRational, which requires at least 4 states.
                    output_frame (Frame, optional): The reference frame in which the computed states are expressed. The provided states are converted to this frame and interpolation is performed in this frame. Defaults to Frame.GCRF().
                    initial_revolution_number (int, optional): The initial revolution number. Defaults to 0.

            )doc",
            arg("states"),
            arg("interpolation_type").sig("Interpolator.Type.BarycentricRational") =
                DEFAULT_TABULATED_TRAJECTORY_INTERPOLATION_TYPE,
            arg("output_frame").sig("Frame.GCRF()") = DEFAULT_TABULATED_TRAJECTORY_OUTPUT_FRAME,
            arg("initial_revolution_number").sig("0") = DEFAULT_TABULATED_ORBIT_INITIAL_REVOLUTION_NUMBER
        )

        .def(
            init<
                const Array<State>&,
                const Map<Shared<const CoordinateSubset>, Interpolator::Type>&,
                const Shared<const Frame>&,
                int>(),
            R"doc(
                Constructor with per-coordinate-subset interpolation types.

                Each coordinate is interpolated using the interpolation type associated with the coordinate subset
                it belongs to.

                Args:
                    states (list[State]): The states.
                    interpolation_types (dict[CoordinateSubset, Interpolator.Type]): A mapping from coordinate subset to the interpolation type to use for that subset's coordinates. Every coordinate subset present in the states must have an entry, and every coordinate subset in the map must be present in the states.
                    output_frame (Frame, optional): The reference frame in which the computed states are expressed. The provided states are converted to this frame and interpolation is performed in this frame. Defaults to Frame.GCRF().
                    initial_revolution_number (int, optional): The initial revolution number. Defaults to 0.

            )doc",
            arg("states"),
            arg("interpolation_types"),
            arg("output_frame").sig("Frame.GCRF()") = DEFAULT_TABULATED_TRAJECTORY_OUTPUT_FRAME,
            arg("initial_revolution_number").sig("0") = DEFAULT_TABULATED_ORBIT_INITIAL_REVOLUTION_NUMBER
        )

        .def(
            "__eq__",
            [](const Tabulated& self, const Tabulated& other)
            {
                return self == other;
            },
            is_operator()
        )

        .def(
            "__ne__",
            [](const Tabulated& self, const Tabulated& other)
            {
                return self != other;
            },
            is_operator()
        )

        .def("__str__", &(shiftToString<Tabulated>))

        .def("__repr__", &(shiftToString<Tabulated>))

        .def(
            "get_epoch",
            &Tabulated::getEpoch,
            R"doc(
                Get the epoch of the `Tabulated` model.

                Returns:
                    Instant: The epoch.

            )doc"
        )

        .def(
            "get_revolution_number_at_epoch",
            &Tabulated::getRevolutionNumberAtEpoch,
            R"doc(
                Get the revolution number at the epoch of the `Tabulated` model.

                Returns:
                    int: The revolution number.

            )doc"
        )

        .def(
            "get_frame",
            &Tabulated::getFrame,
            R"doc(
                Get the reference frame in which the computed states are expressed.

                Returns:
                    Frame: The output reference frame.

            )doc"
        )

        .def(
            "get_interval",
            &Tabulated::getInterval,
            R"doc(
                Get the interval of the `Tabulated` model.

                Returns:
                    Interval: The interval.

            )doc"
        )

        .def(
            "get_interpolation_type",
            &Tabulated::getInterpolationType,
            R"doc(
                Get the interpolation type of the `Tabulated` model.

                Returns:
                    Interpolator.Type: The interpolation type.

            )doc"
        )

        .def(
            "calculate_state_at",
            &Tabulated::calculateStateAt,
            R"doc(
                Calculate the state of the `Tabulated` model at a given instant.

                Args:
                    instant (Instant): The instant.

                Returns:
                    State: The state.

                Raises:
                    RuntimeError: If the instant is outside of the range of the tabulated states (before the first
                        state or after the last state).

            )doc",
            arg("instant")
        )

        .def(
            "calculate_states_at",
            &Tabulated::calculateStatesAt,
            R"doc(
                Calculate the states of the `Tabulated` model at given instants.

                Args:
                    instants (list[Instant]): The instants.

                Returns:
                    list[State]: The states.

            )doc",
            arg("instants")
        )

        .def_static(
            "default",
            &Tabulated::Default,
            R"doc(
                Construct a tabulated orbit model using the default per-coordinate-subset interpolation types.

                Each coordinate subset present in the states is interpolated using its default interpolation type
                (barycentric rational for position, velocity, acceleration, attitude, angular velocity and mass;
                zero-order for drag coefficient, surface area, mass flow rate and ballistic coefficient).

                Args:
                    states (list[State]): The states.
                    output_frame (Frame, optional): The reference frame in which the computed states are expressed. The provided states are converted to this frame and interpolation is performed in this frame. Defaults to Frame.GCRF().
                    initial_revolution_number (int, optional): The initial revolution number. Defaults to 0.

                Returns:
                    Tabulated: A tabulated orbit model using the default interpolation types.

            )doc",
            arg("states"),
            arg("output_frame").sig("Frame.GCRF()") = DEFAULT_TABULATED_TRAJECTORY_OUTPUT_FRAME,
            arg("initial_revolution_number").sig("0") = DEFAULT_TABULATED_ORBIT_INITIAL_REVOLUTION_NUMBER
        )

        ;
}
