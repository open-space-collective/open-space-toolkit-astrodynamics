/// Apache License 2.0

#include <OpenSpaceToolkit/Astrodynamics/Trajectory/Model.hpp>

#include <OpenSpaceToolkitAstrodynamicsPy/Trajectory/Model/Nadir.cpp>
#include <OpenSpaceToolkitAstrodynamicsPy/Trajectory/Model/Static.cpp>
#include <OpenSpaceToolkitAstrodynamicsPy/Trajectory/Model/Tabulated.cpp>
#include <OpenSpaceToolkitAstrodynamicsPy/Trajectory/Model/TargetScan.cpp>

inline void OpenSpaceToolkitAstrodynamicsPy_Trajectory_Model(nanobind::module_ &aModule)
{
    using namespace nanobind;

    using BaseModel = ostk::astrodynamics::trajectory::Model;

    class_<BaseModel>(
        aModule,
        "Model",
        R"doc(
            Trajectory model.

        )doc"
    )
        .def(
            "__eq__",
            [](const BaseModel &self, const BaseModel &other)
            {
                return self == other;
            }
        )
        .def(
            "__ne__",
            [](const BaseModel &self, const BaseModel &other)
            {
                return self != other;
            }
        )

        .def("__str__", &(shiftToString<BaseModel>))
        .def("__repr__", &(shiftToString<BaseModel>))

        .def(
            "get_continuous_interval_at",
            &BaseModel::getContinuousIntervalAt,
            R"doc(
                Get the continuous interval around a given instant.

                This is the time interval around the instant over which the state varies continuously with time: it stops at the bounds of the model (e.g. for tabulated models), and at the seams between the arcs it is made of, if any. It is meant to place the samples of a finite difference, which should not reach beyond it.

                The model is not defined at the instant if the returned interval does not contain it: calculating the state then raises.

                Args:
                    instant (Instant): The instant.

                Returns:
                    Interval | None: The continuous interval around the instant, or None if no bound applies.
            )doc",
            arg("instant")
        )

        .def(
            "calculate_state_at",
            &BaseModel::calculateStateAt,
            arg("instant"),
            R"doc(
                Calculate the state at a given instant.

                Args:
                    instant (Instant): The instant.

                Returns:
                    State: The state at the given instant.

            )doc"
        )
        .def(
            "calculate_states_at",
            &BaseModel::calculateStatesAt,
            arg("instants"),
            R"doc(
                Calculate the states at given instants. It can be more performant than looping `calculate_state_at` for multiple instants.

                @param instants The instants.

                Returns:
                    Array<State>: The states at the given instants.

            )doc"
        )

        ;

    // Create "model" python submodule
    auto model = aModule.def_submodule("model");

    // Add objects to python submodule
    OpenSpaceToolkitAstrodynamicsPy_Trajectory_Model_Nadir(model);
    OpenSpaceToolkitAstrodynamicsPy_Trajectory_Model_Static(model);
    OpenSpaceToolkitAstrodynamicsPy_Trajectory_Model_Tabulated(model);
    OpenSpaceToolkitAstrodynamicsPy_Trajectory_Model_TargetScan(model);
}
