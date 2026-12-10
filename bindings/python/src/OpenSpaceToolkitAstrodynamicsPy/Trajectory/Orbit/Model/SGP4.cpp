/// Apache License 2.0

#include <OpenSpaceToolkit/Core/Container/Array.hpp>
#include <OpenSpaceToolkit/Core/Container/Pair.hpp>

#include <OpenSpaceToolkit/Physics/Time/Interval.hpp>

#include <OpenSpaceToolkit/Astrodynamics/Trajectory/Orbit/Model/SGP4.hpp>

#include <OpenSpaceToolkitAstrodynamicsPy/Trajectory/Orbit/Model/SGP4/SGP4FullPrecision.cpp>
#include <OpenSpaceToolkitAstrodynamicsPy/Trajectory/Orbit/Model/SGP4/TLE.cpp>

inline void OpenSpaceToolkitAstrodynamicsPy_Trajectory_Orbit_Model_SGP4(nanobind::module_& aModule)
{
    using namespace nanobind;

    using ostk::core::container::Array;
    using ostk::core::container::Pair;
    using ostk::core::type::Shared;

    using ostk::physics::coordinate::Frame;
    using ostk::physics::time::Instant;
    using ostk::physics::time::Interval;

    using ostk::astrodynamics::trajectory::orbit::model::SGP4;
    using ostk::astrodynamics::trajectory::orbit::model::sgp4::TLE;
    using ostk::astrodynamics::trajectory::State;

    {
        class_<SGP4, ostk::astrodynamics::trajectory::orbit::Model>(
            aModule,
            "SGP4",
            R"doc(
                Simplified General Perturbations 4 (SGP4) Orbit Model, propagating a Two-Line Element set.

                Takes one TLE, several TLEs, or several TLEs with validity intervals.

                To use SGP4 with orbital elements at a higher numerical precision than what can be encoded in a TLE, use `SGP4FullPrecision` instead.

                Note:
                    When the model is constructed from TLE-Interval pairs, calculating a state at an instant not
                    contained in any TLE interval raises an error.
            )doc"
        )

            .def(
                init<const TLE&, const Shared<const Frame>&>(),
                R"doc(
                    Construct an SGP4 model from a TLE and an output frame.
                    If TEME, the runtime is faster as no frame transformations are needed.

                    Args:
                        tle (TLE): The TLE.
                        output_frame (Frame, optional): The output frame for state calculations. Defaults to Frame.TEME().

                )doc",
                arg("tle"),
                arg("output_frame").sig("Frame.TEME()") = DEFAULT_SGP4_OUTPUT_FRAME
            )

            .def(
                init<const Array<TLE>&, const Shared<const Frame>&>(),
                R"doc(
                    Construct an SGP4 model from an array of TLEs and an output frame.
                    When multiple TLEs are provided, validity intervals are automatically generated
                    using the midpoints between consecutive TLE epochs as boundaries. The first TLE's interval
                    extends to the far past and the last TLE's interval extends to the far future.
                    If TEME, the runtime is faster as no frame transformations are needed

                    Args:
                        tles (list[TLE]): The list of TLEs.
                        output_frame (Frame, optional): The output frame for state calculations. Defaults to Frame.TEME().
                )doc",
                arg("tles"),
                arg("output_frame").sig("Frame.TEME()") = DEFAULT_SGP4_OUTPUT_FRAME
            )

            .def(
                init<const Array<Pair<TLE, Interval>>&, const Shared<const Frame>&>(),
                R"doc(
                    Construct an SGP4 model from an array of TLE-Interval pairs and an output frame.
                    Each pair specifies a TLE and the time interval over which it is valid.
                    When calculating states, the first TLE whose interval contains the requested instant is used.
                    If TEME, the runtime is faster as no frame transformations are needed

                    Note:
                        No extrapolation is performed outside of the TLE intervals: calculating a state at an instant
                        not contained in any TLE interval raises an error.

                    Args:
                        tles_with_intervals (list[tuple[TLE, Interval]]): The array of TLE-Interval pairs.
                        output_frame (Frame, optional): The output frame for state calculations. Defaults to Frame.TEME().
                )doc",
                arg("tles_with_intervals"),
                arg("output_frame").sig("Frame.TEME()") = DEFAULT_SGP4_OUTPUT_FRAME
            )

            .def(
                "get_tle",
                &SGP4::getTle,
                R"doc(
                    Get the TLE of the `SGP4` model.


                    Returns:
                        TLE: The TLE.

                    Raises:
                        RuntimeError: If the model contains multiple TLEs. Use `get_tles()` instead.
                )doc"
            )

            .def(
                "get_tles",
                &SGP4::getTles,
                R"doc(
                    Get the list of TLEs of the `SGP4` model.

                    Returns:
                        list[TLE]: The list of TLEs.

                )doc"
            )

            .def(
                "get_validity_intervals",
                &SGP4::getValidityIntervals,
                R"doc(
                    Get the validity intervals of the `SGP4` model.

                    Returns:
                        list[Interval]: The validity intervals.

                )doc"
            )

            .def(
                "get_output_frame",
                &SGP4::getOutputFrame,
                R"doc(
                    Get the output frame of the `SGP4` model.

                    Returns:
                        Frame: The output frame.

                )doc"
            )

            .def(
                "get_epoch",
                &SGP4::getEpoch,
                R"doc(
                    Get the epoch of the `SGP4` model.

                    Returns:
                        Instant: The epoch.

                )doc"
            )

            .def(
                "get_revolution_number_at_epoch",
                &SGP4::getRevolutionNumberAtEpoch,
                R"doc(
                    Get the revolution number at the epoch of the `SGP4` model.

                    Returns:
                        int: The revolution number.

                )doc"
            )

            .def(
                "calculate_state_at",
                &SGP4::calculateStateAt,
                arg("instant"),
                R"doc(
                    Calculate the state of the `SGP4` model at a given instant.

                    When multiple TLEs are provided, uses the TLE whose validity interval contains the instant.
                    For array-only construction, intervals are generated from midpoints between consecutive TLE epochs.

                    Args:
                        instant (Instant): The instant.

                    Returns:
                        State: The state.

                    Raises:
                        RuntimeError: If the model is constructed from TLE-Interval pairs and the instant is not
                            contained in any TLE interval.

                )doc"
            )

            .def(
                "calculate_states_at",
                &SGP4::calculateStatesAt,
                arg("instants"),
                R"doc(
                    Calculate the states of the `SGP4` model at given instants.

                    When multiple TLEs are provided, uses the TLE whose validity interval contains the instant.
                    For array-only construction, intervals are generated from midpoints between consecutive TLE epochs.

                    Args:
                        instants (list[Instant]): The instants.

                    Returns:
                        list[State]: The states.

                    Raises:
                        RuntimeError: If the model is constructed from TLE-Interval pairs and an instant is not
                            contained in any TLE interval.

                )doc"
            )

            ;
    }

    // Create "sgp4" python submodule
    auto sgp4 = aModule.def_submodule("sgp4");

    // Add objects to "sgp4" python submodule
    OpenSpaceToolkitAstrodynamicsPy_Trajectory_Orbit_Model_SGP4_TLE(sgp4);
    OpenSpaceToolkitAstrodynamicsPy_Trajectory_Orbit_Model_SGP4_SGP4FullPrecision(sgp4);
}
