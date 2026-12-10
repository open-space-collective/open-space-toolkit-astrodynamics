/// Apache License 2.0

#include <OpenSpaceToolkit/Astrodynamics/Trajectory/Orbit/Model/Composite.hpp>

using namespace nanobind;

using ostk::core::container::Array;
using ostk::core::container::Pair;
using ostk::core::type::Shared;

using ostk::physics::coordinate::Frame;
using ostk::physics::time::Instant;
using ostk::physics::time::Interval;

using ostk::astrodynamics::trajectory::orbit::model::Composite;
using ostk::astrodynamics::trajectory::State;
using ostk::astrodynamics::trajectory::state::CoordinateSubset;
using ostk::astrodynamics::trajectory::state::coordinatesubset::CartesianPosition;
using ostk::astrodynamics::trajectory::state::coordinatesubset::CartesianVelocity;

inline void OpenSpaceToolkitAstrodynamicsPy_Trajectory_Orbit_Model_Composite(nanobind::module_& aModule)
{
    using OrbitModel = ostk::astrodynamics::trajectory::orbit::Model;

    class_<Composite, OrbitModel>(
        aModule,
        "Composite",
        R"doc(
            Composite orbit model.

            Orbit model made of a sequence of arcs, each arc being an orbit model paired with its associated
            interval. Any orbit model can be used for an arc. Arcs can be provided in any order, do not need to be
            contiguous and may overlap. Extrapolation can be disabled by setting the extrapolation flag to False.

            At a given instant, the state is the weighted average of the states calculated by the applicable arc
            models:
                - If the instant falls within one arc, the state of that arc is used.
                - If the instant falls within two or more arcs, these arcs are weighted equally.
                - If extrapolation is allowed and the instant falls in a gap between arcs, the closest neighbor(s) on
                  each side (left and right) are used. Each side is weighted linearly by its temporal proximity to the
                  instant, the closer side getting the larger weight.
                - If extrapolation is allowed and the instant is before the earliest arc(s) or after the latest
                  arc(s), the closest neighbor(s) are used.
                - If extrapolation is not allowed and the instant does not fall within any arc, an error is raised.

            Note:
                Arcs can use heterogeneous orbit models, for instance a Kepler model for one arc and a Propagated
                model for another.

            Note:
                On each side of the instant, the closest neighbor is the arc whose end (left side) or start (right
                side) is closest to the instant. If two or more arcs are equally close, they share the weight of that
                side equally.

            Note:
                The state at a given instant contains the coordinate subsets given at construction (position and
                velocity by default). Every arc model used at that instant should provide these coordinate subsets: for
                instance, a composite with position, velocity and mass should not use a Kepler arc, which only provides
                position and velocity.

        )doc"
    )

        .def(
            init<
                const Instant&,
                const Array<Pair<Shared<const OrbitModel>, Interval>>&,
                const Array<Shared<const CoordinateSubset>>&,
                bool,
                int,
                const Shared<const Frame>&>(),
            R"doc(
                Constructor.

                Args:
                    epoch (Instant): The epoch of the composite orbit model.
                    model_and_interval_array (list[tuple[OrbitModel, Interval]]): The orbit models, each paired with its associated interval. Must not be empty.
                    coordinate_subsets (list[CoordinateSubset], optional): The coordinate subsets of the calculated states. Every arc model used at a given instant should provide them. Defaults to [CartesianPosition.default(), CartesianVelocity.default()].
                    allow_extrapolation (bool, optional): If True, states can be calculated at instants not contained in any arc (in a gap between arcs, before the earliest arc or after the latest arc). If False, calculating a state at such an instant raises an error. Defaults to True.
                    initial_revolution_number (int, optional): The revolution number at epoch. Defaults to 1.
                    output_frame (Frame, optional): The frame in which states are averaged and expressed. Defaults to Frame.GCRF().

                Raises:
                    RuntimeError: If there are no arcs, if a model is null, or if the output frame is null.

                Examples:
                    >>> kepler = Kepler(coe, epoch, earth, Kepler.PerturbationType.No)
                    >>> propagated = Propagated(propagator, state)
                    >>> composite = Composite(
                    ...     epoch,
                    ...     [
                    ...         (kepler, first_interval),
                    ...         (propagated, second_interval),
                    ...     ],
                    ... )

            )doc",
            arg("epoch"),
            arg("model_and_interval_array"),
            arg("coordinate_subsets").sig("[CartesianPosition.default(), CartesianVelocity.default()]") =
                DEFAULT_COMPOSITE_ORBIT_COORDINATE_SUBSETS,
            arg("allow_extrapolation") = DEFAULT_COMPOSITE_ORBIT_ALLOW_EXTRAPOLATION,
            arg("initial_revolution_number").sig("1") = DEFAULT_COMPOSITE_ORBIT_INITIAL_REVOLUTION_NUMBER,
            arg("output_frame").sig("Frame.GCRF()") = DEFAULT_COMPOSITE_ORBIT_OUTPUT_FRAME
        )

        .def(
            "__eq__",
            [](const Composite& self, const Composite& other)
            {
                return self == other;
            },
            is_operator()
        )

        .def(
            "__ne__",
            [](const Composite& self, const Composite& other)
            {
                return self != other;
            },
            is_operator()
        )

        .def("__str__", &(shiftToString<Composite>))

        .def("__repr__", &(shiftToString<Composite>))

        .def(
            "get_models_with_intervals",
            &Composite::getModelsWithIntervals,
            R"doc(
                Get the orbit models with their corresponding intervals.

                Returns:
                    list[tuple[OrbitModel, Interval]]: The orbit models paired with their intervals.

            )doc"
        )

        .def(
            "get_coordinate_subsets",
            &Composite::getCoordinateSubsets,
            R"doc(
                Get the coordinate subsets of the calculated states.

                Returns:
                    list[CoordinateSubset]: The coordinate subsets.

            )doc"
        )

        .def(
            "get_allow_extrapolation",
            &Composite::getAllowExtrapolation,
            R"doc(
                Get whether extrapolation is allowed.

                Returns:
                    bool: True if states can be calculated at instants not contained in any arc.

            )doc"
        )

        .def(
            "get_output_frame",
            &Composite::getOutputFrame,
            R"doc(
                Get the frame in which states are averaged and expressed.

                Returns:
                    Frame: The output frame.

            )doc"
        )

        .def(
            "get_epoch",
            &Composite::getEpoch,
            R"doc(
                Get the epoch of the composite orbit model.

                Returns:
                    Instant: The epoch.

            )doc"
        )

        .def(
            "get_revolution_number_at_epoch",
            &Composite::getRevolutionNumberAtEpoch,
            R"doc(
                Get the revolution number at the epoch of the composite orbit model.

                Returns:
                    int: The revolution number.

            )doc"
        )

        .def(
            "calculate_state_at",
            &Composite::calculateStateAt,
            R"doc(
                Calculate the state of the composite orbit model at a given instant, as the weighted average of the
                applicable arc model states.

                Args:
                    instant (Instant): The instant.

                Returns:
                    State: The state, expressed in the output frame.

                Raises:
                    RuntimeError: If extrapolation is not allowed and the instant is not contained in any arc, or if
                        an arc model used at the instant does not provide all the coordinate subsets.

            )doc",
            arg("instant")
        )

        .def(
            "calculate_states_at",
            +[](const Composite& aComposite, const Array<Instant>& anInstantArray) -> Array<State>
            {
                return aComposite.calculateStatesAt(anInstantArray);
            },
            R"doc(
                Calculate the states of the composite orbit model at given instants, each as the weighted average of
                the applicable arc model states.

                Args:
                    instants (list[Instant]): The instants.

                Returns:
                    list[State]: The states, expressed in the output frame.

                Raises:
                    RuntimeError: If extrapolation is not allowed and an instant is not contained in any arc, or if
                        an arc model used at an instant does not provide all the coordinate subsets.

            )doc",
            arg("instants")
        )

        ;
}
