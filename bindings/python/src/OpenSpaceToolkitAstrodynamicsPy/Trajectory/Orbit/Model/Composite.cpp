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
                An epoch and a revolution number at that epoch can be given at construction, in which case they
                supersede the epoch and revolution number at epoch of the arc models. If they are not given and the
                composite has a single arc, they are taken from its model. If they are not given and the composite has
                multiple arcs, the epoch and the revolution number at epoch are undefined: getting them (or calculating
                a revolution number) raises an error.

            Note:
                On each side of the instant, the closest neighbor is the arc whose end (left side) or start (right
                side) is closest to the instant. If two or more arcs are equally close, they share the weight of that
                side equally.

            Note:
                Allowing extrapolation lets an arc model be used at instants outside of its associated interval, but
                it does not extend the range of the underlying model: if that model cannot calculate a state at the
                instant (for instance a Tabulated model outside of its tabulated states), an error is still raised.

            Note:
                The state at a given instant contains the coordinate subsets given at construction (position and
                velocity by default). Every arc model used at that instant should provide these coordinate subsets: for
                instance, a composite with position, velocity and mass should not use a Kepler arc, which only provides
                position and velocity. No covariance is attached to the state, even if the arc model states have one.

        )doc"
    )

        .def(
            init<
                const Array<Pair<Shared<const OrbitModel>, Interval>>&,
                const Array<Shared<const CoordinateSubset>>&,
                bool,
                const Shared<const Frame>&,
                const std::optional<Pair<Instant, int>>&>(),
            R"doc(
                Constructor.

                Args:
                    model_and_interval_array (list[tuple[OrbitModel, Interval]]): The orbit models, each paired with its associated interval. Must not be empty.
                    coordinate_subsets (list[CoordinateSubset], optional): The coordinate subsets of the calculated states. Every arc model used at a given instant should provide them. Defaults to [CartesianPosition.default(), CartesianVelocity.default()].
                    allow_extrapolation (bool, optional): Whether states outside of the associated intervals of the arcs are allowed. This does not lift the limitations of the arc models (for instance a Tabulated model outside of its tabulated states). Defaults to True.
                    output_frame (Frame, optional): The frame in which states are averaged and expressed. Defaults to Frame.GCRF().
                    epoch_and_revolution_number (tuple[Instant, int] | None, optional): The epoch and the revolution number at epoch of the composite orbit model. If given, they supersede the epoch and revolution number at epoch of the arc models. If not given and there is a single arc, they are taken from its model. If not given and there are multiple arcs, they are undefined and getting them raises an error. Defaults to None.

                Raises:
                    RuntimeError: If there are no arcs, or if a model, a coordinate subset or the output frame is null.

                Examples:
                    >>> kepler = Kepler(coe, epoch, earth, Kepler.PerturbationType.No)
                    >>> propagated = Propagated(propagator, state)
                    >>> composite = Composite(
                    ...     [
                    ...         (kepler, first_interval),
                    ...         (propagated, second_interval),
                    ...     ],
                    ...     epoch_and_revolution_number=(epoch, 1),
                    ... )

            )doc",
            arg("model_and_interval_array"),
            arg("coordinate_subsets").sig("[CartesianPosition.default(), CartesianVelocity.default()]") =
                DEFAULT_COMPOSITE_ORBIT_COORDINATE_SUBSETS,
            arg("allow_extrapolation") = DEFAULT_COMPOSITE_ORBIT_ALLOW_EXTRAPOLATION,
            arg("output_frame").sig("Frame.GCRF()") = DEFAULT_COMPOSITE_ORBIT_OUTPUT_FRAME,
            arg("epoch_and_revolution_number") = none()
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

                Note:
                    This does not lift the limitations of the arc models (for instance a Tabulated model outside of its
                    tabulated states).

                Returns:
                    bool: True if states outside of the associated intervals of the arcs are allowed.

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

                The given epoch if any, otherwise the epoch of the model of the single arc.

                Returns:
                    Instant: The epoch.

                Raises:
                    RuntimeError: If no epoch was given and there are multiple arcs.

            )doc"
        )

        .def(
            "get_revolution_number_at_epoch",
            &Composite::getRevolutionNumberAtEpoch,
            R"doc(
                Get the revolution number at the epoch of the composite orbit model.

                The given revolution number at epoch if any, otherwise the revolution number at epoch of the model of
                the single arc.

                Returns:
                    int: The revolution number.

                Raises:
                    RuntimeError: If no revolution number at epoch was given and there are multiple arcs.

            )doc"
        )

        .def(
            "calculate_state_at",
            &Composite::calculateStateAt,
            R"doc(
                Calculate the state of the composite orbit model at a given instant, as the weighted average of the
                applicable arc model states.

                Note:
                    The state only contains the coordinate subsets of the composite and is expressed in the output
                    frame. No covariance is attached to it, even if the arc model states have one.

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
            &Composite::calculateStatesAt,
            R"doc(
                Calculate the states of the composite orbit model at given instants, each as the weighted average of
                the applicable arc model states.

                Each arc model is called once, with all the instants at which it is used (in the order they were
                provided), so that models that benefit from batch calculations (for instance a Propagated model, which
                then propagates once over all of its instants) are not called once per instant.

                Note:
                    The states only contain the coordinate subsets of the composite and are expressed in the output
                    frame. No covariance is attached to them, even if the arc model states have one.

                Args:
                    instants (list[Instant]): The instants.

                Returns:
                    list[State]: The states at the given instants, in the same order, expressed in the output frame.

                Raises:
                    RuntimeError: If extrapolation is not allowed and an instant is not contained in any arc, if an
                        arc model used at an instant does not provide all the coordinate subsets, or if an arc model
                        that requires sorted instants (for instance a Propagated model) is given unsorted instants.

            )doc",
            arg("instants")
        )

        ;
}
