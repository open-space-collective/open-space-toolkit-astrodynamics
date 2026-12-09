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

inline void OpenSpaceToolkitAstrodynamicsPy_Trajectory_Orbit_Model_Composite(nanobind::module_& aModule)
{
    using OrbitModel = ostk::astrodynamics::trajectory::orbit::Model;

    class_<Composite, OrbitModel>(
        aModule,
        "Composite",
        R"doc(
            Composite orbit model.

            Orbit model made of a sequence of arcs, each arc being an orbit model paired with the interval over which
            it applies. Any orbit model can be used for an arc. Arcs can be provided in any order, do not need to be
            contiguous and may overlap, but no two arcs can share the same start instant or the same end instant.

            At a given instant, the state is the weighted average of the states calculated by the applicable arc
            models:
                - If the instant falls within one arc, the state of that arc is used.
                - If the instant falls within one or more arcs, these arcs are weighted equally.
                - If the instant falls in a gap between two arcs, the closest arc on each side (left and right
                  neighbors) is used, and each is weighted linearly by its temporal proximity to the instant, the
                  closer arc getting the larger weight.
                - If the instant is before the earliest arc or after the latest arc, the model of the closest arc is
                  used on its own.

            Note:
                Arcs can use heterogeneous orbit models, for instance a Kepler model for one arc and a Propagated
                model for another.

            Note:
                The state at a given instant contains the coordinate subsets common to the states of all the arcs
                used at that instant. For instance, the state in a gap between a Kepler arc (position and velocity)
                and a Propagated arc with mass (position, velocity and mass) only contains position and velocity.

        )doc"
    )

        .def(
            init<
                const Instant&,
                const Array<Pair<Shared<const OrbitModel>, Interval>>&,
                int,
                const Shared<const Frame>&>(),
            R"doc(
                Constructor.

                Args:
                    epoch (Instant): The epoch of the composite orbit model.
                    models_with_intervals (list[tuple[OrbitModel, Interval]]): The orbit models paired with the interval over which they apply. Must not be empty.
                    initial_revolution_number (int, optional): The revolution number at epoch. Defaults to 1.
                    output_frame (Frame, optional): The frame in which states are averaged and expressed. Defaults to Frame.GCRF().

                Raises:
                    RuntimeError: If there are no arcs, if a model is null, or if two arcs share the same start or end instant.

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
            arg("models_with_intervals"),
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
                Get the epoch of the `Composite` model.

                Returns:
                    Instant: The epoch.

            )doc"
        )

        .def(
            "get_revolution_number_at_epoch",
            &Composite::getRevolutionNumberAtEpoch,
            R"doc(
                Get the revolution number at the epoch of the `Composite` model.

                Returns:
                    int: The revolution number.

            )doc"
        )

        .def(
            "calculate_state_at",
            &Composite::calculateStateAt,
            R"doc(
                Calculate the state of the `Composite` model at a given instant.

                Args:
                    instant (Instant): The instant.

                Returns:
                    State: The state, expressed in the output frame.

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
                Calculate the states of the `Composite` model at given instants.

                Args:
                    instants (list[Instant]): The instants.

                Returns:
                    list[State]: The states, expressed in the output frame.

            )doc",
            arg("instants")
        )

        ;
}
