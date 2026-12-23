/// Apache License 2.0

#include <limits>

#include <OpenSpaceToolkit/Core/Container/Array.hpp>
#include <OpenSpaceToolkit/Core/Container/Map.hpp>
#include <OpenSpaceToolkit/Core/Container/Pair.hpp>
#include <OpenSpaceToolkit/Core/Container/Tuple.hpp>
#include <OpenSpaceToolkit/Core/Type/Shared.hpp>
#include <OpenSpaceToolkit/Core/Type/Size.hpp>
#include <OpenSpaceToolkit/Core/Type/String.hpp>

#include <OpenSpaceToolkit/Mathematics/Geometry/3D/Object/Composite.hpp>
#include <OpenSpaceToolkit/Mathematics/Geometry/3D/Object/Cuboid.hpp>
#include <OpenSpaceToolkit/Mathematics/Geometry/3D/Object/Point.hpp>
#include <OpenSpaceToolkit/Mathematics/Object/Vector.hpp>

#include <OpenSpaceToolkit/Physics/Coordinate/Frame.hpp>
#include <OpenSpaceToolkit/Physics/Coordinate/Position.hpp>
#include <OpenSpaceToolkit/Physics/Coordinate/Velocity.hpp>
#include <OpenSpaceToolkit/Physics/Environment.hpp>
#include <OpenSpaceToolkit/Physics/Environment/Atmospheric/Earth.hpp>
#include <OpenSpaceToolkit/Physics/Environment/Gravitational/Earth.hpp>
#include <OpenSpaceToolkit/Physics/Environment/Magnetic/Earth.hpp>
#include <OpenSpaceToolkit/Physics/Environment/Object/Celestial.hpp>
#include <OpenSpaceToolkit/Physics/Environment/Object/Celestial/Earth.hpp>
#include <OpenSpaceToolkit/Physics/Environment/Object/Celestial/Moon.hpp>
#include <OpenSpaceToolkit/Physics/Environment/Object/Celestial/Sun.hpp>
#include <OpenSpaceToolkit/Physics/Time/DateTime.hpp>
#include <OpenSpaceToolkit/Physics/Time/Duration.hpp>
#include <OpenSpaceToolkit/Physics/Time/Instant.hpp>
#include <OpenSpaceToolkit/Physics/Time/Interval.hpp>
#include <OpenSpaceToolkit/Physics/Time/Scale.hpp>
#include <OpenSpaceToolkit/Physics/Unit/Derived/Angle.hpp>
#include <OpenSpaceToolkit/Physics/Unit/Length.hpp>
#include <OpenSpaceToolkit/Physics/Unit/Mass.hpp>

#include <OpenSpaceToolkit/Astrodynamics/Dynamics.hpp>
#include <OpenSpaceToolkit/Astrodynamics/Dynamics/AtmosphericDrag.hpp>
#include <OpenSpaceToolkit/Astrodynamics/Dynamics/CentralBodyGravity.hpp>
#include <OpenSpaceToolkit/Astrodynamics/Dynamics/PositionDerivative.hpp>
#include <OpenSpaceToolkit/Astrodynamics/Dynamics/Tabulated.hpp>
#include <OpenSpaceToolkit/Astrodynamics/Dynamics/Thruster.hpp>
#include <OpenSpaceToolkit/Astrodynamics/EventCondition.hpp>
#include <OpenSpaceToolkit/Astrodynamics/EventCondition/InstantCondition.hpp>
#include <OpenSpaceToolkit/Astrodynamics/EventCondition/LogicalCondition.hpp>
#include <OpenSpaceToolkit/Astrodynamics/EventCondition/OrbitalElementCondition.hpp>
#include <OpenSpaceToolkit/Astrodynamics/EventCondition/RealCondition.hpp>
#include <OpenSpaceToolkit/Astrodynamics/Flight/Maneuver.hpp>
#include <OpenSpaceToolkit/Astrodynamics/Flight/System/PropulsionSystem.hpp>
#include <OpenSpaceToolkit/Astrodynamics/Flight/System/SatelliteSystem.hpp>
#include <OpenSpaceToolkit/Astrodynamics/GuidanceLaw/CompositeGuidanceLaw.hpp>
#include <OpenSpaceToolkit/Astrodynamics/GuidanceLaw/ConstantThrust.hpp>
#include <OpenSpaceToolkit/Astrodynamics/GuidanceLaw/QLaw.hpp>
#include <OpenSpaceToolkit/Astrodynamics/Trajectory/LocalOrbitalFrameDirection.hpp>
#include <OpenSpaceToolkit/Astrodynamics/Trajectory/LocalOrbitalFrameFactory.hpp>
#include <OpenSpaceToolkit/Astrodynamics/Trajectory/Orbit/Model/BrouwerLyddaneMean/BrouwerLyddaneMeanLong.hpp>
#include <OpenSpaceToolkit/Astrodynamics/Trajectory/Orbit/Model/Kepler/COE.hpp>
#include <OpenSpaceToolkit/Astrodynamics/Trajectory/Propagator.hpp>
#include <OpenSpaceToolkit/Astrodynamics/Trajectory/Segment.hpp>
#include <OpenSpaceToolkit/Astrodynamics/Trajectory/Sequence.hpp>
#include <OpenSpaceToolkit/Astrodynamics/Trajectory/State.hpp>
#include <OpenSpaceToolkit/Astrodynamics/Trajectory/State/CoordinateBroker.hpp>
#include <OpenSpaceToolkit/Astrodynamics/Trajectory/State/CoordinateSubset.hpp>
#include <OpenSpaceToolkit/Astrodynamics/Trajectory/State/CoordinateSubset/CartesianPosition.hpp>
#include <OpenSpaceToolkit/Astrodynamics/Trajectory/State/CoordinateSubset/CartesianVelocity.hpp>
#include <OpenSpaceToolkit/Astrodynamics/Trajectory/State/NumericalSolver.hpp>

#include <Global.test.hpp>

using ostk::core::container::Array;
using ostk::core::container::iterator::Zip;
using ostk::core::container::Map;
using ostk::core::container::Pair;
using ostk::core::container::Tuple;
using ostk::core::type::Shared;
using ostk::core::type::Size;
using ostk::core::type::String;

using ostk::mathematics::geometry::d3::object::Composite;
using ostk::mathematics::geometry::d3::object::Cuboid;
using ostk::mathematics::geometry::d3::object::Point;
using ostk::mathematics::object::Matrix3d;
using ostk::mathematics::object::MatrixXd;
using ostk::mathematics::object::VectorXd;

using ostk::physics::coordinate::Frame;
using ostk::physics::coordinate::Position;
using ostk::physics::coordinate::Velocity;
using ostk::physics::Environment;
using EarthGravitationalModel = ostk::physics::environment::gravitational::Earth;
using EarthAtmosphericModel = ostk::physics::environment::atmospheric::Earth;
using ostk::physics::environment::object::Celestial;
using ostk::physics::environment::object::celestial::Earth;
using ostk::physics::environment::object::celestial::Moon;
using ostk::physics::environment::object::celestial::Sun;
using ostk::physics::time::DateTime;
using ostk::physics::time::Duration;
using ostk::physics::time::Instant;
using ostk::physics::time::Interval;
using ostk::physics::time::Scale;
using ostk::physics::unit::Angle;
using ostk::physics::unit::Length;
using ostk::physics::unit::Mass;

using ostk::astrodynamics::Dynamics;
using ostk::astrodynamics::dynamics::AtmosphericDrag;
using ostk::astrodynamics::dynamics::CentralBodyGravity;
using ostk::astrodynamics::dynamics::PositionDerivative;
using TabulatedDynamics = ostk::astrodynamics::dynamics::Tabulated;
using ostk::astrodynamics::dynamics::Thruster;
using ostk::astrodynamics::EventCondition;
using ostk::astrodynamics::eventcondition::InstantCondition;
using ostk::astrodynamics::eventcondition::LogicalCondition;
using ostk::astrodynamics::eventcondition::OrbitalElementCondition;
using ostk::astrodynamics::eventcondition::RealCondition;
using ostk::astrodynamics::flight::Maneuver;
using ostk::astrodynamics::flight::system::PropulsionSystem;
using ostk::astrodynamics::flight::system::SatelliteSystem;
using ostk::astrodynamics::guidancelaw::CompositeGuidanceLaw;
using ostk::astrodynamics::guidancelaw::ConstantThrust;
using ostk::astrodynamics::guidancelaw::QLaw;
using ostk::astrodynamics::RootSolver;
using ostk::astrodynamics::trajectory::LocalOrbitalFrameDirection;
using ostk::astrodynamics::trajectory::LocalOrbitalFrameFactory;
using ostk::astrodynamics::trajectory::orbit::model::blm::BrouwerLyddaneMeanLong;
using ostk::astrodynamics::trajectory::orbit::model::kepler::COE;
using ostk::astrodynamics::trajectory::Propagator;
using ostk::astrodynamics::trajectory::Segment;
using ostk::astrodynamics::trajectory::Sequence;
using ostk::astrodynamics::trajectory::State;
using ostk::astrodynamics::trajectory::state::CoordinateBroker;
using ostk::astrodynamics::trajectory::state::CoordinateSubset;
using ostk::astrodynamics::trajectory::state::coordinatesubset::CartesianPosition;
using ostk::astrodynamics::trajectory::state::coordinatesubset::CartesianVelocity;
using ostk::astrodynamics::trajectory::state::NumericalSolver;

class CustomGuidanceLaw : public ostk::astrodynamics::GuidanceLaw
{
   public:
    CustomGuidanceLaw(const Array<Interval>& anIntervalArray)
        : GuidanceLaw("Custom Guidance Law"),
          intervals_(anIntervalArray)
    {
    }

    ostk::mathematics::object::Vector3d calculateThrustAccelerationAt(
        const Instant& anInstant,
        [[maybe_unused]] const ostk::mathematics::object::Vector3d& aPositionCoordinates,
        [[maybe_unused]] const ostk::mathematics::object::Vector3d& aVelocityCoordinates,
        [[maybe_unused]] double aThrustAcceleration,
        [[maybe_unused]] const Shared<const Frame>& outputFrameSPtr
    ) const override
    {
        // Check if anInstant is contained in any of the intervals
        for (const Interval& interval : intervals_)
        {
            if (interval.contains(anInstant))
            {
                return {1.0 * aThrustAcceleration, 0.0, 0.0};
            }
        }
        return {0.0, 0.0, 0.0};
    }

   private:
    Array<Interval> intervals_;
};

TEST(OpenSpaceToolkit_Astrodynamics_Trajectory_Segment_ManeuverConstraints, Constructor)
{
    {
        const Segment::ManeuverConstraints constraints;

        EXPECT_FALSE(constraints.minimumDuration.has_value());
        EXPECT_FALSE(constraints.maximumManeuverDurationAndStrategy.has_value());
        EXPECT_FALSE(constraints.minimumSeparation.has_value());
        EXPECT_FALSE(constraints.maximumDutyCycle.has_value());
        EXPECT_FALSE(constraints.constantLocalOrbitalFrameEnforcement.has_value());
    }

    {
        const Duration minimumDuration = Duration::Minutes(1.0);
        const Duration maximumDuration = Duration::Minutes(10.0);
        const Duration minimumSeparation = Duration::Minutes(5.0);
        const Segment::MaximumManeuverDurationViolationStrategy strategy =
            Segment::MaximumManeuverDurationViolationStrategy::TruncateEnd;

        const Segment::ManeuverConstraints constraints(
            minimumDuration, {{maximumDuration, strategy}}, minimumSeparation
        );

        EXPECT_EQ(minimumDuration, constraints.minimumDuration);
        EXPECT_EQ(maximumDuration, constraints.maximumManeuverDurationAndStrategy->first);
        EXPECT_EQ(strategy, constraints.maximumManeuverDurationAndStrategy->second);
        EXPECT_EQ(minimumSeparation, constraints.minimumSeparation);
        EXPECT_FALSE(constraints.maximumDutyCycle.has_value());
        EXPECT_FALSE(constraints.constantLocalOrbitalFrameEnforcement.has_value());
    }

    {
        const LocalOrbitalFrameFactory localOrbitalFrameFactory = LocalOrbitalFrameFactory::TNW(Frame::GCRF());
        const Angle maximumAllowedAngularOffset = Angle::Degrees(10.0);

        const Segment::ManeuverConstraints constraints(
            std::nullopt,
            std::nullopt,
            std::nullopt,
            std::nullopt,
            {{localOrbitalFrameFactory, maximumAllowedAngularOffset}}
        );

        ASSERT_TRUE(constraints.constantLocalOrbitalFrameEnforcement.has_value());
        EXPECT_EQ(maximumAllowedAngularOffset, constraints.constantLocalOrbitalFrameEnforcement->second);
    }

    // Failure cases
    {
        // Test that minimumDuration must be greater than zero if defined
        {
            EXPECT_THROW(
                {
                    try
                    {
                        const Segment::ManeuverConstraints constraints(Duration::Zero());
                    }
                    catch (const ostk::core::error::RuntimeError& e)
                    {
                        EXPECT_EQ("Minimum duration must be greater than zero.", e.getMessage());
                        throw;
                    }
                },
                ostk::core::error::RuntimeError
            );
        }

        {
            EXPECT_THROW(
                {
                    try
                    {
                        const Segment::ManeuverConstraints constraints(Duration::Seconds(-1.0));
                    }
                    catch (const ostk::core::error::RuntimeError& e)
                    {
                        EXPECT_EQ("Minimum duration must be greater than zero.", e.getMessage());
                        throw;
                    }
                },
                ostk::core::error::RuntimeError
            );
        }

        // Test that maximumDuration must be greater than zero if defined
        {
            EXPECT_THROW(
                {
                    try
                    {
                        const Segment::ManeuverConstraints constraints(
                            std::nullopt, {{Duration::Zero(), Segment::MaximumManeuverDurationViolationStrategy::Fail}}
                        );
                    }
                    catch (const ostk::core::error::RuntimeError& e)
                    {
                        EXPECT_EQ("Maximum duration must be greater than zero.", e.getMessage());
                        throw;
                    }
                },
                ostk::core::error::RuntimeError
            );
        }

        {
            EXPECT_THROW(
                {
                    try
                    {
                        const Segment::ManeuverConstraints constraints(
                            std::nullopt,
                            {{Duration::Seconds(-1.0), Segment::MaximumManeuverDurationViolationStrategy::Fail}}
                        );
                    }
                    catch (const ostk::core::error::RuntimeError& e)
                    {
                        EXPECT_EQ("Maximum duration must be greater than zero.", e.getMessage());
                        throw;
                    }
                },
                ostk::core::error::RuntimeError
            );
        }

        // Test that minimumSeparation must be greater than zero if defined
        {
            EXPECT_THROW(
                {
                    try
                    {
                        const Segment::ManeuverConstraints constraints(std::nullopt, std::nullopt, Duration::Zero());
                    }
                    catch (const ostk::core::error::RuntimeError& e)
                    {
                        EXPECT_EQ("Minimum separation must be greater than zero.", e.getMessage());
                        throw;
                    }
                },
                ostk::core::error::RuntimeError
            );
        }

        {
            EXPECT_THROW(
                {
                    try
                    {
                        const Segment::ManeuverConstraints constraints(
                            std::nullopt, std::nullopt, Duration::Seconds(-1.0)
                        );
                    }
                    catch (const ostk::core::error::RuntimeError& e)
                    {
                        EXPECT_EQ("Minimum separation must be greater than zero.", e.getMessage());
                        throw;
                    }
                },
                ostk::core::error::RuntimeError
            );
        }

        // Test that minimum separation must be defined if maximum duration is defined
        {
            EXPECT_THROW(
                {
                    try
                    {
                        const Segment::ManeuverConstraints constraints(
                            std::nullopt,
                            {{Duration::Minutes(10.0), Segment::MaximumManeuverDurationViolationStrategy::Fail}}
                        );
                    }
                    catch (const ostk::core::error::RuntimeError& e)
                    {
                        EXPECT_EQ(
                            "Minimum separation of at least 1 second must be defined if maximum duration is defined. "
                            "This "
                            "is to prevent aliasing issues which can cause sequential maneuver intervals to overlap by "
                            "a "
                            "nanosecond.",
                            e.getMessage()
                        );
                        throw;
                    }
                },
                ostk::core::error::RuntimeError
            );
        }

        // Test that maximum duration must be greater than minimum duration if both are defined
        {
            EXPECT_THROW(
                {
                    try
                    {
                        const Segment::ManeuverConstraints constraints(
                            Duration::Minutes(1.0),
                            {{Duration::Minutes(0.5), Segment::MaximumManeuverDurationViolationStrategy::Fail}}
                        );
                    }
                    catch (const ostk::core::error::RuntimeError& e)
                    {
                        EXPECT_EQ("Maximum duration must be greater than minimum duration.", e.getMessage());
                        throw;
                    }
                },
                ostk::core::error::RuntimeError
            );
        }
    }
}

TEST(OpenSpaceToolkit_Astrodynamics_Trajectory_Segment_ManeuverConstraints, Print)
{
    const Segment::ManeuverConstraints constraints(
        Duration::Minutes(1.0),
        {{Duration::Minutes(10.0), Segment::MaximumManeuverDurationViolationStrategy::TruncateEnd}},
        Duration::Minutes(5.0)
    );

    testing::internal::CaptureStdout();
    EXPECT_NO_THROW(constraints.print(std::cout, true));
    EXPECT_NO_THROW(constraints.print(std::cout, false));
    EXPECT_FALSE(testing::internal::GetCapturedStdout().empty());
}

TEST(OpenSpaceToolkit_Astrodynamics_Trajectory_Segment_ManeuverConstraints, IntervalHasValidMinimumDuration)
{
    const Segment::ManeuverConstraints constraints(
        Duration::Minutes(2.0),
        {{Duration::Minutes(10.0), Segment::MaximumManeuverDurationViolationStrategy::TruncateEnd}},
        Duration::Minutes(5.0)
    );
    EXPECT_TRUE(constraints.intervalHasValidMinimumDuration(
        Interval::Closed(Instant::J2000(), Instant::J2000() + Duration::Minutes(10.0))
    ));
    EXPECT_FALSE(constraints.intervalHasValidMinimumDuration(
        Interval::Closed(Instant::J2000(), Instant::J2000() + Duration::Minutes(1.0))
    ));
}

TEST(OpenSpaceToolkit_Astrodynamics_Trajectory_Segment_ManeuverConstraints, IntervalHasValidMaximumDuration)
{
    const Segment::ManeuverConstraints constraints(
        Duration::Minutes(1.0),
        {{Duration::Minutes(10.0), Segment::MaximumManeuverDurationViolationStrategy::TruncateEnd}},
        Duration::Minutes(5.0)
    );
    EXPECT_TRUE(constraints.intervalHasValidMaximumDuration(
        Interval::Closed(Instant::J2000(), Instant::J2000() + Duration::Minutes(9.0))
    ));
    EXPECT_FALSE(constraints.intervalHasValidMaximumDuration(
        Interval::Closed(Instant::J2000(), Instant::J2000() + Duration::Minutes(11.0))
    ));
}

TEST(OpenSpaceToolkit_Astrodynamics_Trajectory_Segment_ManeuverConstraints, ManeuverDutyCycle)
{
    // Only maneuver duty cycle
    {
        const Segment::ManeuverConstraints constraints = Segment::ManeuverConstraints(
            std::nullopt,
            std::nullopt,
            Duration::Minutes(5.0),
            Pair<Duration, Duration>(Duration::Minutes(40.0), Duration::Minutes(98.0))
        );

        // The maximum duration defaults to the maximum duty cycle numerator, with a Fail strategy
        EXPECT_EQ(Duration::Minutes(40.0), constraints.maximumManeuverDurationAndStrategy->first);
        EXPECT_EQ(
            Segment::MaximumManeuverDurationViolationStrategy::Fail,
            constraints.maximumManeuverDurationAndStrategy->second
        );
    }

    // Maximum duration is greater than maximum duty cycle numerator
    {
        EXPECT_THROW(
            {
                try
                {
                    Segment::ManeuverConstraints(
                        std::nullopt,
                        {{Duration::Minutes(41.0), Segment::MaximumManeuverDurationViolationStrategy::Fail}},
                        Duration::Minutes(5.0),
                        Pair<Duration, Duration>(Duration::Minutes(40.0), Duration::Minutes(98.0))
                    );
                }
                catch (const ostk::core::error::RuntimeError& e)
                {
                    EXPECT_EQ(
                        "Maximum duration must be less or equal than maximum duty cycle numerator.", e.getMessage()
                    );
                    throw;
                }
            },
            ostk::core::error::RuntimeError
        );
    }

    // Minimum separation is not defined if maximum duty cycle is defined
    {
        EXPECT_THROW(
            {
                try
                {
                    Segment::ManeuverConstraints(
                        std::nullopt,
                        std::nullopt,
                        std::nullopt,
                        Pair<Duration, Duration>(Duration::Minutes(40.0), Duration::Minutes(98.0))
                    );
                }
                catch (const ostk::core::error::RuntimeError& e)
                {
                    EXPECT_EQ("Minimum separation must be defined if maximum duty cycle is defined.", e.getMessage());
                    throw;
                }
            },
            ostk::core::error::RuntimeError
        );
    }
}

struct IntervalHasValidMaximumDutyCycleParams
{
    String description;
    Array<Pair<Duration, Duration>> previousManeuvers;
    Pair<Duration, Duration> maneuver;
    bool isValid;
};

class
    OpenSpaceToolkit_Astrodynamics_Trajectory_Segment_ManeuverConstraints_IntervalHasValidMaximumDutyCycle_Parameterized
    : public ::testing::TestWithParam<IntervalHasValidMaximumDutyCycleParams>
{
};

INSTANTIATE_TEST_SUITE_P(
    IntervalHasValidMaximumDutyCycle,
    OpenSpaceToolkit_Astrodynamics_Trajectory_Segment_ManeuverConstraints_IntervalHasValidMaximumDutyCycle_Parameterized,
    ::testing::Values(
        IntervalHasValidMaximumDutyCycleParams {
            "NoPreviousManeuvers_CandidateIsWithinLimit",
            Array<Pair<Duration, Duration>>::Empty(),
            Pair<Duration, Duration> {Duration::Zero(), Duration::Minutes(10.0)},
            true,
        },
        IntervalHasValidMaximumDutyCycleParams {
            "NoPreviousManeuvers_CandidateExceedsLimit",
            Array<Pair<Duration, Duration>>::Empty(),
            Pair<Duration, Duration> {Duration::Zero(), Duration::Minutes(50.0)},
            false,
        },
        IntervalHasValidMaximumDutyCycleParams {
            "PreviousManeuversWithNoInfluence_CandidateIsWithinLimit",
            Array<Pair<Duration, Duration>> {
                Pair<Duration, Duration> {Duration::Minutes(0), Duration::Minutes(20.0)},
                Pair<Duration, Duration> {Duration::Minutes(30.0), Duration::Minutes(50.0)}
            },
            Pair<Duration, Duration> {Duration::Minutes(150.0), Duration::Minutes(170.0)},
            true,
        },
        IntervalHasValidMaximumDutyCycleParams {
            "PreviousManeuversWithNoInfluence_CandidateIsWithinLimit_2",
            Array<Pair<Duration, Duration>> {
                Pair<Duration, Duration> {Duration::Minutes(0), Duration::Minutes(10.0)},
                Pair<Duration, Duration> {Duration::Minutes(20.0), Duration::Minutes(35.0)}
            },
            Pair<Duration, Duration> {Duration::Minutes(90.0), Duration::Minutes(110.0)},
            true,
        },
        IntervalHasValidMaximumDutyCycleParams {
            "PreviousManeuversWithNoInfluence_CandidateExceedsLimit",
            Array<Pair<Duration, Duration>> {
                Pair<Duration, Duration> {Duration::Minutes(0), Duration::Minutes(20.0)},
                Pair<Duration, Duration> {Duration::Minutes(30.0), Duration::Minutes(50.0)}
            },
            Pair<Duration, Duration> {Duration::Minutes(150.0), Duration::Minutes(200.0)},
            false,
        },
        IntervalHasValidMaximumDutyCycleParams {
            "PreviousManeuvers_CandidateIsWithinLimit",
            Array<Pair<Duration, Duration>> {
                Pair<Duration, Duration> {Duration::Minutes(0), Duration::Minutes(10.0)},
                Pair<Duration, Duration> {Duration::Minutes(20.0), Duration::Minutes(35.0)}
            },
            Pair<Duration, Duration> {Duration::Minutes(40.0), Duration::Minutes(55.0)},
            true,
        },
        IntervalHasValidMaximumDutyCycleParams {
            "PreviousManeuvers_CandidateRequiresShift",
            Array<Pair<Duration, Duration>> {
                Pair<Duration, Duration> {Duration::Minutes(0), Duration::Minutes(10.0)},
                Pair<Duration, Duration> {Duration::Minutes(20.0), Duration::Minutes(35.0)}
            },
            Pair<Duration, Duration> {Duration::Minutes(40.0), Duration::Minutes(56.0)},
            false,
        },
        IntervalHasValidMaximumDutyCycleParams {
            "PreviousManeuvers_CandidateRequiresShift_2",
            Array<Pair<Duration, Duration>> {
                Pair<Duration, Duration> {Duration::Minutes(0), Duration::Minutes(10.0)},
                Pair<Duration, Duration> {Duration::Minutes(20.0), Duration::Minutes(40.0)}
            },
            Pair<Duration, Duration> {Duration::Minutes(90.0), Duration::Minutes(130.0)},
            false,
        },
        IntervalHasValidMaximumDutyCycleParams {
            "PreviousManeuversSaturatedDutyCycle_NoRoomForCandidateManeuver",
            Array<Pair<Duration, Duration>> {// Previous maneuvers have saturated the duty cycle (40 min total)
                                             Pair<Duration, Duration> {Duration::Minutes(0), Duration::Minutes(10.0)},
                                             Pair<Duration, Duration> {Duration::Minutes(20.0), Duration::Minutes(50.0)}
            },
            Pair<Duration, Duration> {Duration::Minutes(60.0), Duration::Minutes(70.0)},
            false,
        },
        IntervalHasValidMaximumDutyCycleParams {
            "PreviousManeuversSaturatedDutyCycle_NoRoomForCandidateManeuver_2",
            Array<Pair<Duration, Duration>> {
                // Previous maneuvers have saturated the duty cycle (40 min total from 30 to 130)
                Pair<Duration, Duration> {Duration::Minutes(0), Duration::Minutes(50.0)},
                Pair<Duration, Duration> {Duration::Minutes(60.0), Duration::Minutes(80.0)}
            },
            Pair<Duration, Duration> {Duration::Minutes(110.0), Duration::Minutes(130.0)},
            false,
        },
        IntervalHasValidMaximumDutyCycleParams {
            "PreviousManeuversOverSaturatedDutyCycle_NoRoomForCandidateManeuver_1",
            Array<Pair<Duration, Duration>> {// Previous maneuvers have over-saturated the duty cycle (45 min total)
                                             Pair<Duration, Duration> {Duration::Minutes(0), Duration::Minutes(15.0)},
                                             Pair<Duration, Duration> {Duration::Minutes(20.0), Duration::Minutes(50.0)}
            },
            Pair<Duration, Duration> {Duration::Minutes(60.0), Duration::Minutes(70.0)},
            false,
        },
        IntervalHasValidMaximumDutyCycleParams {
            "PreviousManeuversOverSaturatedDutyCycle_NoRoomForCandidateManeuver_2",
            Array<Pair<Duration, Duration>> {
                // Previous maneuvers have over-saturated the duty cycle (45 min total from 30 to 130)
                Pair<Duration, Duration> {Duration::Minutes(0), Duration::Minutes(55.0)},
                Pair<Duration, Duration> {Duration::Minutes(60.0), Duration::Minutes(80.0)}
            },
            Pair<Duration, Duration> {Duration::Minutes(110.0), Duration::Minutes(130.0)},
            false,
        }
    ),
    [](const ::testing::TestParamInfo<IntervalHasValidMaximumDutyCycleParams>& paramInfo)
    {
        return paramInfo.param.description;
    }
);

TEST_P(
    OpenSpaceToolkit_Astrodynamics_Trajectory_Segment_ManeuverConstraints_IntervalHasValidMaximumDutyCycle_Parameterized,
    IntervalHasValidMaximumDutyCycle
)
{
    const auto params = GetParam();
    const Instant reference = Instant::J2000();

    // Build previous maneuver intervals: [reference + start, reference + end]
    Array<Interval> previousManeuverIntervals;
    for (const auto& startAndEnd : params.previousManeuvers)
    {
        previousManeuverIntervals.add(Interval::Closed(reference + startAndEnd.first, reference + startAndEnd.second));
    }

    // Build candidate maneuver interval
    const Interval maneuverInterval =
        Interval::Closed(reference + params.maneuver.first, reference + params.maneuver.second);

    const Segment::ManeuverConstraints constraints(
        std::nullopt,
        std::nullopt,
        Duration::Minutes(5.0),
        Pair<Duration, Duration>(Duration::Minutes(40.0), Duration::Minutes(100.0))
    );

    EXPECT_EQ(constraints.intervalHasValidMaximumDutyCycle(maneuverInterval, previousManeuverIntervals), params.isValid)
        << "isValid mismatch for scenario: " << params.description;
}

TEST(
    OpenSpaceToolkit_Astrodynamics_Trajectory_Segment_ManeuverConstraints,
    IntervalHasValidMaximumDutyCycle_InvalidPreviousManeuverIntervals
)
{
    {
        const Segment::ManeuverConstraints constraints(
            std::nullopt,
            std::nullopt,
            Duration::Minutes(5.0),
            Pair<Duration, Duration>(Duration::Minutes(40.0), Duration::Minutes(100.0))
        );

        EXPECT_THROW(
            {
                try
                {
                    constraints.intervalHasValidMaximumDutyCycle(
                        Interval::Closed(Instant::J2000(), Instant::J2000() + Duration::Minutes(10.0)),
                        {Interval::Closed(
                            Instant::J2000() - Duration::Minutes(1.0), Instant::J2000() + Duration::Minutes(1.0)
                        )}
                    );
                }
                catch (const ostk::core::error::RuntimeError& e)
                {
                    EXPECT_EQ(
                        "Previous maneuver intervals must be before the candidate maneuver interval.", e.getMessage()
                    );
                    throw;
                }
            },
            ostk::core::error::RuntimeError
        );
    }
}

class OpenSpaceToolkit_Astrodynamics_Trajectory_Segment : public ::testing::Test
{
   protected:
    const Shared<const Frame> defaultFrameSPtr_ = Frame::GCRF();
    const State defaultState_ = {
        Instant::DateTime(DateTime(2021, 3, 20, 12, 0, 0), Scale::UTC),
        Position::Meters({7000000.0, 0.0, 0.0}, defaultFrameSPtr_),
        Velocity::MetersPerSecond({0.0, 7546.05329, 0.0}, defaultFrameSPtr_),
    };

    const String defaultName_ = "A Segment";

    const Shared<Celestial> earthSpherical_ = std::make_shared<Celestial>(Earth::Spherical());
    const Array<Shared<Dynamics>> defaultDynamics_ = {
        std::make_shared<PositionDerivative>(),
        std::make_shared<CentralBodyGravity>(earthSpherical_),
    };

    const NumericalSolver defaultNumericalSolver_ = {
        NumericalSolver::LogType::NoLog,
        NumericalSolver::StepperType::RungeKuttaFehlberg78,
        5.0,
        1.0e-12,
        1.0e-12,
        RootSolver::Default(),
    };

    const Shared<InstantCondition> defaultInstantCondition_ = std::make_shared<InstantCondition>(
        InstantCondition::Criterion::AnyCrossing, defaultState_.getInstant() + Duration::Minutes(15.0)
    );

    const Shared<RealCondition> defaultDurationCondition_ = std::make_shared<RealCondition>(
        RealCondition::DurationCondition(RealCondition::Criterion::StrictlyPositive, Duration::Minutes(5.0))
    );

    const LocalOrbitalFrameFactory defaultLocalOrbitalFrameFactory_ = LocalOrbitalFrameFactory::VNC(defaultFrameSPtr_);

    const Shared<const ConstantThrust> constantThrustSPtr_ =
        std::make_shared<ConstantThrust>(LocalOrbitalFrameDirection({1.0, 0.0, 0.0}, defaultLocalOrbitalFrameFactory_));

    const SatelliteSystem defaultSatelliteSystem_ = SatelliteSystem::Default();

    const Shared<Thruster> defaultThrusterDynamicsSPtr_ =
        std::make_shared<Thruster>(defaultSatelliteSystem_, constantThrustSPtr_);

    const Segment defaultCoastSegment_ =
        Segment::Coast(defaultName_, defaultInstantCondition_, defaultDynamics_, defaultNumericalSolver_);

    const Shared<CoordinateBroker> thrustCoordinateBrokerSPtr_ = std::make_shared<CoordinateBroker>(CoordinateBroker({
        CartesianPosition::Default(),
        CartesianVelocity::Default(),
        CoordinateSubset::Mass(),
    }));

    const COE defaultCurrentCOE_ = {
        Length::Meters(6800.0e3),
        0.01,
        Angle::Degrees(80.0),
        Angle::Degrees(0.0),
        Angle::Degrees(0.0),
        Angle::Degrees(90.0),
    };

    const COE defaultTargetCOE_ = {
        defaultCurrentCOE_.getSemiMajorAxis(),
        defaultCurrentCOE_.getEccentricity(),
        defaultCurrentCOE_.getInclination() + Angle::Degrees(0.1),
        defaultCurrentCOE_.getRaan(),
        defaultCurrentCOE_.getAop(),
        defaultCurrentCOE_.getTrueAnomaly(),
    };

    const QLaw::Parameters defaultQLawParameters_ = {
        {
            {
                COE::Element::Inclination,
                {
                    1.0,   // Control element weight
                    1e-4,  // Convergence threshold of 0.0001
                },
            },
        },
        3,                           // M value
        4,                           // N value
        2,                           // R value
        0.01,                        // B value
        100,                         // K value
        1.0,                         // Periapsis weight
        Length::Kilometers(6578.0),  // Minimum periapsis
        std::nullopt,                // Absolute effectivity threshold
        0.5,                         // Relative effectivity threshold
    };

    const QLaw defaultQLaw_ = {
        defaultTargetCOE_,
        EarthGravitationalModel::EGM2008.gravitationalParameter_,
        defaultQLawParameters_,
        QLaw::COEDomain::Osculating,
        QLaw::GradientStrategy::Analytical,
    };

    const Shared<Thruster> defaultQLawThrusterDynamicsSPtr_ =
        std::make_shared<Thruster>(defaultSatelliteSystem_, std::make_shared<QLaw>(defaultQLaw_));

    State initialStateWithMass_ = {
        Instant::J2000(),
        (VectorXd(7) << +7000000.000000,
         +0000000.000000,
         -0000000.000000,
         +00000.00000000,
         -05719.55029824,
         -04922.36372519,
         200.0000000)
            .finished(),
        Frame::GCRF(),
        thrustCoordinateBrokerSPtr_,
    };

    State intermediateStateWithMass_ = {
        Instant::J2000() + Duration::Seconds(30.0),
        (VectorXd(7) << +6996339.698520,
         -0171556.896937,
         -0147645.427045,
         -00243.99897054,
         -05716.57931343,
         -04919.80683398,
         199.999796057)
            .finished(),
        Frame::GCRF(),
        thrustCoordinateBrokerSPtr_,
    };

    State finalStateWithMass_ = {
        Instant::J2000() + Duration::Seconds(60.0),
        (VectorXd(7) << +6985362.605194,
         -0342934.972574,
         -0295136.956767,
         -00487.74360713,
         -05707.62991393,
         -04912.10479499,
         199.999592114)
            .finished(),
        Frame::GCRF(),
        thrustCoordinateBrokerSPtr_,
    };
};

TEST_F(OpenSpaceToolkit_Astrodynamics_Trajectory_Segment, SegmentSolution_Constructor)
{
    {
        EXPECT_NO_THROW(Segment::Solution(defaultName_, defaultDynamics_, {}, true, Segment::Type::Coast));
    }
}

TEST_F(OpenSpaceToolkit_Astrodynamics_Trajectory_Segment, SegmentSolution_Accessors)
{
    {
        const Segment::Solution segmentSolution = Segment::Solution(
            defaultName_, defaultDynamics_, {defaultState_, defaultState_}, true, Segment::Type::Coast
        );

        EXPECT_NO_THROW(segmentSolution.getStartInstant());
        EXPECT_NO_THROW(segmentSolution.getEndInstant());
    }

    {
        const Segment::Solution segmentSolution =
            Segment::Solution(defaultName_, defaultDynamics_, {}, true, Segment::Type::Coast);

        EXPECT_THROW(segmentSolution.getStartInstant(), ostk::core::error::RuntimeError);
        EXPECT_THROW(segmentSolution.getEndInstant(), ostk::core::error::RuntimeError);
    }
}

TEST_F(OpenSpaceToolkit_Astrodynamics_Trajectory_Segment, SegmentSolution_Getters)
{
    {
        const Segment::Solution segmentSolution =
            Segment::Solution(defaultName_, defaultDynamics_, {}, true, Segment::Type::Coast);

        EXPECT_THROW(segmentSolution.getInitialMass(), ostk::core::error::RuntimeError);
        EXPECT_THROW(segmentSolution.getFinalMass(), ostk::core::error::RuntimeError);
        EXPECT_THROW(segmentSolution.getPropagationDuration(), ostk::core::error::RuntimeError);
        EXPECT_THROW(segmentSolution.getInterval(), ostk::core::error::RuntimeError);
    }

    {
        const Segment::Solution segmentSolution = Segment::Solution(
            defaultName_, defaultDynamics_, {initialStateWithMass_, finalStateWithMass_}, true, Segment::Type::Maneuver
        );

        EXPECT_DOUBLE_EQ(200.0, segmentSolution.getInitialMass().inKilograms());
        EXPECT_DOUBLE_EQ(199.999592114, segmentSolution.getFinalMass().inKilograms());
        EXPECT_DOUBLE_EQ(60.0, segmentSolution.getPropagationDuration().inSeconds());
        EXPECT_EQ(
            Interval::Closed(initialStateWithMass_.getInstant(), finalStateWithMass_.getInstant()),
            segmentSolution.getInterval()
        );
    }
}

TEST_F(OpenSpaceToolkit_Astrodynamics_Trajectory_Segment, SegmentSolution_ComputeDeltaV)
{
    {
        const Segment::Solution segmentSolution =
            Segment::Solution(defaultName_, defaultDynamics_, {}, true, Segment::Type::Coast);

        EXPECT_DOUBLE_EQ(0.0, segmentSolution.computeDeltaV(1500.0));
    }

    {
        const Segment::Solution segmentSolution = Segment::Solution(
            defaultName_, defaultDynamics_, {initialStateWithMass_, finalStateWithMass_}, true, Segment::Type::Maneuver
        );

        // 1500 * 9.80665 * ln(200 / 199.999592114) -> Rocket equation
        EXPECT_DOUBLE_EQ(0.029999994906376375, segmentSolution.computeDeltaV(1500.0));
    }
}

TEST_F(OpenSpaceToolkit_Astrodynamics_Trajectory_Segment, SegmentSolution_ComputeDeltaMass)
{
    {
        const Segment::Solution segmentSolution =
            Segment::Solution(defaultName_, defaultDynamics_, {}, true, Segment::Type::Coast);

        EXPECT_DOUBLE_EQ(0.0, segmentSolution.computeDeltaMass().inKilograms());
    }

    {
        const Segment::Solution segmentSolution = Segment::Solution(
            defaultName_, defaultDynamics_, {initialStateWithMass_, finalStateWithMass_}, true, Segment::Type::Maneuver
        );

        EXPECT_DOUBLE_EQ(200.0 - 199.999592114, segmentSolution.computeDeltaMass().inKilograms());
    }
}

TEST_F(OpenSpaceToolkit_Astrodynamics_Trajectory_Segment, SegmentSolution_GetThrusterDynamics)
{
    // Coast segment solution should throw when trying to get thruster dynamics
    {
        const Segment::Solution segmentSolution = Segment::Solution(
            defaultName_, defaultDynamics_, {initialStateWithMass_, finalStateWithMass_}, true, Segment::Type::Coast
        );

        EXPECT_THROW(
            {
                try
                {
                    segmentSolution.getThrusterDynamics();
                }
                catch (const ostk::core::error::RuntimeError& e)
                {
                    EXPECT_EQ("Cannot get thruster dynamics from a Coast segment solution.", e.getMessage());
                    throw;
                }
            },
            ostk::core::error::RuntimeError
        );
    }

    // Maneuver segment solution with no thruster dynamics should throw
    {
        const Segment::Solution segmentSolution = Segment::Solution(
            defaultName_, defaultDynamics_, {initialStateWithMass_, finalStateWithMass_}, true, Segment::Type::Maneuver
        );

        EXPECT_THROW(
            {
                try
                {
                    segmentSolution.getThrusterDynamics();
                }
                catch (const ostk::core::error::RuntimeError& e)
                {
                    EXPECT_EQ("No Thruster dynamics found in Maneuvering segment solution.", e.getMessage());
                    throw;
                }
            },
            ostk::core::error::RuntimeError
        );
    }

    // Maneuver segment solution with multiple thruster dynamics should throw
    {
        const Segment::Solution segmentSolution = Segment::Solution(
            defaultName_,
            defaultDynamics_ + Array<Shared<Dynamics>> {defaultThrusterDynamicsSPtr_, defaultThrusterDynamicsSPtr_},
            {initialStateWithMass_, finalStateWithMass_},
            true,
            Segment::Type::Maneuver
        );

        EXPECT_THROW(
            {
                try
                {
                    segmentSolution.getThrusterDynamics();
                }
                catch (const ostk::core::error::RuntimeError& e)
                {
                    EXPECT_EQ("Multiple Thruster dynamics found in Maneuvering segment solution.", e.getMessage());
                    throw;
                }
            },
            ostk::core::error::RuntimeError
        );
    }

    // Maneuver segment solution should return thruster dynamics
    {
        const Segment::Solution segmentSolution = Segment::Solution(
            defaultName_,
            defaultDynamics_ + Array<Shared<Dynamics>> {defaultThrusterDynamicsSPtr_},
            {initialStateWithMass_, finalStateWithMass_},
            true,
            Segment::Type::Maneuver
        );

        const Shared<Thruster> thrusterDynamics = segmentSolution.getThrusterDynamics();
        EXPECT_EQ(defaultThrusterDynamicsSPtr_, thrusterDynamics);
    }
}

TEST_F(OpenSpaceToolkit_Astrodynamics_Trajectory_Segment, SegmentSolution_ExtractManeuvers)
{
    {
        const Segment::Solution segmentSolution = Segment::Solution(
            defaultName_,
            defaultDynamics_ + Array<Shared<Dynamics>> {defaultThrusterDynamicsSPtr_},
            {initialStateWithMass_, finalStateWithMass_},
            true,
            Segment::Type::Maneuver
        );

        EXPECT_THROW(
            {
                try
                {
                    segmentSolution.extractManeuvers(nullptr);
                }
                catch (const ostk::core::error::runtime::Undefined& e)
                {
                    EXPECT_EQ("{Frame} is undefined.", e.getMessage());
                    throw;
                }
            },
            ostk::core::error::runtime::Undefined
        );
    }

    {
        const Segment::Solution segmentSolution =
            Segment::Solution(defaultName_, defaultDynamics_, {}, true, Segment::Type::Maneuver);

        EXPECT_THROW(
            {
                try
                {
                    segmentSolution.extractManeuvers(defaultFrameSPtr_);
                }
                catch (const ostk::core::error::RuntimeError& e)
                {
                    EXPECT_EQ("No states exist within Segment Solution.", e.getMessage());
                    throw;
                }
            },
            ostk::core::error::RuntimeError
        );
    }

    {
        const Segment::Solution segmentSolution = Segment::Solution(
            defaultName_, defaultDynamics_, {initialStateWithMass_, finalStateWithMass_}, true, Segment::Type::Maneuver
        );

        EXPECT_THROW(
            {
                try
                {
                    segmentSolution.extractManeuvers(defaultFrameSPtr_);
                }
                catch (const ostk::core::error::RuntimeError& e)
                {
                    EXPECT_EQ("No Thruster dynamics found in Maneuvering segment solution.", e.getMessage());
                    throw;
                }
            },
            ostk::core::error::RuntimeError
        );
    }

    {
        const Segment::Solution segmentSolution = Segment::Solution(
            defaultName_,
            defaultDynamics_ + Array<Shared<Dynamics>> {defaultThrusterDynamicsSPtr_, defaultThrusterDynamicsSPtr_},
            {initialStateWithMass_, finalStateWithMass_},
            true,
            Segment::Type::Maneuver
        );

        EXPECT_THROW(
            {
                try
                {
                    segmentSolution.extractManeuvers(defaultFrameSPtr_);
                }
                catch (const ostk::core::error::RuntimeError& e)
                {
                    EXPECT_EQ("Multiple Thruster dynamics found in Maneuvering segment solution.", e.getMessage());
                    throw;
                }
            },
            ostk::core::error::RuntimeError
        );
    }

    {
        const Segment::Solution segmentSolution = Segment::Solution(
            defaultName_, defaultDynamics_, {initialStateWithMass_, finalStateWithMass_}, true, Segment::Type::Coast
        );

        EXPECT_EQ(0, segmentSolution.extractManeuvers(defaultFrameSPtr_).getSize());
    }

    // Check that a maneuver can be extracted when a thruster dynamics is found in a maneuvering segment
    {
        const Shared<RealCondition> durationCondition = std::make_shared<RealCondition>(
            RealCondition::DurationCondition(RealCondition::Criterion::StrictlyPositive, Duration::Minutes(15.0))
        );

        // Create maneuvering segment
        Segment maneuveringSegment = Segment::Maneuver(
            "Maneuvering Segment",
            durationCondition,
            defaultThrusterDynamicsSPtr_,
            defaultDynamics_,
            defaultNumericalSolver_
        );

        const Mass initialWetMass = Mass::Kilograms(200.0);
        VectorXd initialCoordinatesWithWetMass(7);
        initialCoordinatesWithWetMass << +7000000.000000, +0000000.000000, -0000000.000000, +00000.00000000,
            -05719.55029824, -04922.36372519, initialWetMass.inKilograms();

        const State initialStateWithWetMass = {
            Instant::J2000(), initialCoordinatesWithWetMass, Frame::GCRF(), thrustCoordinateBrokerSPtr_
        };

        const Segment::Solution maneuveringSegmentSolution = maneuveringSegment.solve(initialStateWithWetMass);

        ASSERT_STATES_ARE_STRICTLY_MONOTONIC(maneuveringSegmentSolution.states);

        const Array<Maneuver> maneuvers = maneuveringSegmentSolution.extractManeuvers(defaultFrameSPtr_);

        EXPECT_EQ(1, maneuvers.getSize());
        EXPECT_EQ(maneuveringSegmentSolution.states.getSize(), maneuvers[0].getStates().getSize());

        for (Size i = 0; i < maneuvers[0].getStates().getSize(); i++)
        {
            EXPECT_EQ(maneuveringSegmentSolution.states[i].getInstant(), maneuvers[0].getStates()[i].getInstant());
        }

        // Check that metrics from the maneuvering segment solution are the same as the ones from the extracted maneuver
        EXPECT_NEAR(
            maneuveringSegmentSolution.computeDeltaV(defaultSatelliteSystem_.getPropulsionSystem().getSpecificImpulse()
            ),
            maneuvers[0].calculateDeltaV(),
            5e-10 * maneuveringSegmentSolution.computeDeltaV(
                        defaultSatelliteSystem_.getPropulsionSystem().getSpecificImpulse()  // Scale to relative error
                    )
        );
        EXPECT_NEAR(
            maneuveringSegmentSolution.computeDeltaMass().inKilograms(),
            maneuvers[0].calculateDeltaMass().inKilograms(),
            5e-10 * maneuveringSegmentSolution.computeDeltaMass().inKilograms()  // Scale to relative error
        );

        // These are not as close as the dV and dM above likely due to the midpoint trapezoidal rule used to calculate
        // thrusts at each profile interval midpoint
        EXPECT_NEAR(
            defaultSatelliteSystem_.getPropulsionSystem().getThrust(),
            maneuvers[0].calculateAverageThrust(initialWetMass),
            5e-5 * defaultSatelliteSystem_.getPropulsionSystem().getThrust()  // Scale to relative error
        );

        EXPECT_NEAR(
            defaultSatelliteSystem_.getPropulsionSystem().getSpecificImpulse(),
            maneuvers[0].calculateAverageSpecificImpulse(initialWetMass),
            5e-5 * defaultSatelliteSystem_.getPropulsionSystem().getSpecificImpulse()  // Scale to relative error
        );
    }

    // Check that multiple (or no) maneuvers can be extracted when more than one maneuvers are carried out per
    // maneuvering segment
    {
        const Shared<RealCondition> durationCondition = std::make_shared<RealCondition>(
            RealCondition::DurationCondition(RealCondition::Criterion::StrictlyPositive, Duration::Minutes(90.0))
        );

        // Create maneuvering segment
        Segment maneuveringSegment = Segment::Maneuver(
            "Maneuvering Segment",
            durationCondition,
            defaultQLawThrusterDynamicsSPtr_,
            defaultDynamics_,
            defaultNumericalSolver_
        );

        // Check that multiple maneuvers can be extracted when more than one maneuvers are carried out per maneuvering
        // segment
        {
            const COE::CartesianState cartesianStatePair = defaultCurrentCOE_.getCartesianState(
                EarthGravitationalModel::EGM2008.gravitationalParameter_, defaultFrameSPtr_
            );
            VectorXd currentCoordinates(7);
            currentCoordinates << cartesianStatePair.first.getCoordinates(), cartesianStatePair.second.getCoordinates(),
                200.0;
            const State currentState = {
                Instant::J2000(),
                currentCoordinates,
                defaultFrameSPtr_,
                thrustCoordinateBrokerSPtr_,
            };

            const Segment::Solution maneuveringSegmentSolution = maneuveringSegment.solve(currentState);

            ASSERT_STATES_ARE_STRICTLY_MONOTONIC(maneuveringSegmentSolution.states);

            const Array<Maneuver> maneuvers = maneuveringSegmentSolution.extractManeuvers(defaultFrameSPtr_);

            EXPECT_EQ(2, maneuvers.getSize());

            // Find actual starting indices by searching for matching instants
            // (more robust than hardcoded values which break when QLaw or solver parameters change)
            auto findStartingIndex = [&maneuveringSegmentSolution](const Instant& instant) -> Size
            {
                for (Size idx = 0; idx < maneuveringSegmentSolution.states.getSize(); idx++)
                {
                    if (maneuveringSegmentSolution.states[idx].getInstant() == instant)
                    {
                        return idx;
                    }
                }
                return maneuveringSegmentSolution.states.getSize();  // Not found
            };

            // Verify each extracted maneuver's states match the corresponding segment solution states
            for (Size maneuverIdx = 0; maneuverIdx < maneuvers.getSize(); maneuverIdx++)
            {
                const Array<State>& maneuverStates = maneuvers[maneuverIdx].getStates();
                EXPECT_GT(maneuverStates.getSize(), 1);  // At least 2 states for a valid maneuver

                const Size startingIndex = findStartingIndex(maneuverStates[0].getInstant());
                EXPECT_LT(startingIndex, maneuveringSegmentSolution.states.getSize());
                ASSERT_LE(startingIndex + maneuverStates.getSize(), maneuveringSegmentSolution.states.getSize());

                for (Size i = 0; i < maneuverStates.getSize(); i++)
                {
                    EXPECT_EQ(
                        maneuveringSegmentSolution.states[startingIndex + i].getInstant(),
                        maneuverStates[i].getInstant()
                    );
                }
            }
        }

        // Check that when no thrusting is performed in a maneuvering segment that no maneuvers are outputted
        {
            // Pretend that we are already at the target COE, so no thrusting will occur
            const COE::CartesianState cartesianStatePair = defaultTargetCOE_.getCartesianState(
                EarthGravitationalModel::EGM2008.gravitationalParameter_, defaultFrameSPtr_
            );
            VectorXd currentCoordinates(7);
            currentCoordinates << cartesianStatePair.first.getCoordinates(), cartesianStatePair.second.getCoordinates(),
                200.0;
            const State currentState = {
                Instant::J2000(),
                currentCoordinates,
                defaultFrameSPtr_,
                thrustCoordinateBrokerSPtr_,
            };

            const Segment::Solution maneuveringSegmentSolution = maneuveringSegment.solve(currentState);

            ASSERT_STATES_ARE_STRICTLY_MONOTONIC(maneuveringSegmentSolution.states);

            const Array<Maneuver> maneuvers = maneuveringSegmentSolution.extractManeuvers(defaultFrameSPtr_);

            EXPECT_EQ(0, maneuvers.getSize());
        }
    }
}

TEST_F(OpenSpaceToolkit_Astrodynamics_Trajectory_Segment, SegmentSolution_CalculateStatesAt)
{
    // Test that the function throws when the segment has no states
    {
        const Segment::Solution segmentSolution =
            Segment::Solution(defaultName_, defaultDynamics_, {}, true, Segment::Type::Coast);

        EXPECT_THROW(
            segmentSolution.calculateStatesAt({Instant::J2000()}, defaultNumericalSolver_),
            ostk::core::error::RuntimeError
        );
    }

    // Test that the returns an empty state array if an empty instant array is provided
    {
        const Segment::Solution segmentSolution =
            Segment::Solution(defaultName_, defaultDynamics_, {defaultState_}, true, Segment::Type::Coast);

        const Array<State> propagatedStates = segmentSolution.calculateStatesAt({}, defaultNumericalSolver_);

        EXPECT_EQ(0, propagatedStates.getSize());
    }

    // Test that the function throws when the instant array is out of order
    {
        const Segment::Solution segmentSolution =
            Segment::Solution(defaultName_, defaultDynamics_, {defaultState_}, true, Segment::Type::Coast);

        EXPECT_THROW(
            segmentSolution.calculateStatesAt({Instant::Now(), Instant::J2000()}, defaultNumericalSolver_),
            ostk::core::error::runtime::Wrong
        );
    }

    // Test that the function throws when an instant outside the segment is desired
    {
        const Array<Instant> instantArrayOutsideSegment = {
            defaultState_.getInstant(), defaultState_.getInstant() + Duration::Minutes(1.0)
        };
        const Segment::Solution segmentSolution =
            Segment::Solution(defaultName_, defaultDynamics_, {defaultState_}, true, Segment::Type::Coast);

        EXPECT_THROW(
            segmentSolution.calculateStatesAt(instantArrayOutsideSegment, defaultNumericalSolver_),
            ostk::core::error::RuntimeError
        );
    }

    // Test successfull result for propagation to states within segment including bounds
    {
        const Array<Instant> instantArray = {
            defaultState_.getInstant(),
            defaultState_.getInstant() + Duration::Minutes(1.0),
            defaultState_.getInstant() + Duration::Minutes(2.0)
        };

        const State state1 = {
            defaultState_.getInstant() + Duration::Minutes(2.0),
            defaultState_.getPosition(),
            defaultState_.getVelocity(),
        };

        const Segment::Solution segmentSolution =
            Segment::Solution(defaultName_, defaultDynamics_, {defaultState_, state1}, true, Segment::Type::Coast);

        const Array<State> propagatedStates = segmentSolution.calculateStatesAt(instantArray, defaultNumericalSolver_);

        for (Size i = 0; i < instantArray.getSize(); i++)
        {
            EXPECT_EQ(instantArray[i], propagatedStates[i].getInstant());
        }
        EXPECT_EQ(defaultState_, propagatedStates[0]);
    }
}

TEST_F(OpenSpaceToolkit_Astrodynamics_Trajectory_Segment, SegmentSolution_GetDynamicsContribution)
{
    {
        const Segment::Solution segmentSolution =
            Segment::Solution(defaultName_, defaultDynamics_, {defaultState_}, true, Segment::Type::Coast);

        const Shared<const Frame> stateFrame = defaultState_.getFrame();
        for (const Shared<Dynamics>& dynamics : defaultDynamics_)
        {
            EXPECT_NO_THROW(segmentSolution.getDynamicsContribution(dynamics, stateFrame));
        }
    }

    {
        const Segment::Solution segmentSolution =
            Segment::Solution(defaultName_, defaultDynamics_, {defaultState_}, true, Segment::Type::Coast);

        const Shared<const Frame> stateFrame = defaultState_.getFrame();
        for (const Shared<Dynamics>& dynamics : defaultDynamics_)
        {
            const MatrixXd contributionDefault = segmentSolution.getDynamicsContribution(dynamics, stateFrame);
            const Array<Shared<const CoordinateSubset>> dynamicsWriteCoordinateSubsets =
                dynamics->getWriteCoordinateSubsets();
            const MatrixXd contributionExplicit =
                segmentSolution.getDynamicsContribution(dynamics, stateFrame, dynamicsWriteCoordinateSubsets);
            EXPECT_EQ(contributionDefault, contributionExplicit);
        }
    }

    {
        const Segment::Solution segmentSolution =
            Segment::Solution(defaultName_, defaultDynamics_, {defaultState_}, true, Segment::Type::Coast);

        const Shared<const Frame> stateFrame = defaultState_.getFrame();

        for (const Shared<Dynamics>& dynamics : defaultDynamics_)
        {
            const Array<Shared<const CoordinateSubset>> dynamicsWriteCoordinateSubsets =
                dynamics->getWriteCoordinateSubsets();
            const Shared<const CoordinateSubset> dynamicsWriteCoordinateSubset = dynamicsWriteCoordinateSubsets[0];
            const MatrixXd contribution =
                segmentSolution.getDynamicsContribution(dynamics, stateFrame, {dynamicsWriteCoordinateSubset});
            EXPECT_EQ(contribution.cols(), dynamicsWriteCoordinateSubset->getSize());
            EXPECT_EQ(contribution.rows(), segmentSolution.states.getSize());
        }
    }

    {
        const Segment::Solution segmentSolution =
            Segment::Solution(defaultName_, defaultDynamics_, {defaultState_}, true, Segment::Type::Coast);

        const Shared<const Frame> stateFrame = defaultState_.getFrame();

        // Construct a coordinatesSubset not part of the dynamics for which the contribution is requested
        const Shared<Dynamics> dynamics = defaultDynamics_[0];
        const Shared<const CoordinateSubset> coordinatesSubset = CoordinateSubset::DragCoefficient();

        EXPECT_FALSE(dynamics->getWriteCoordinateSubsets().contains(coordinatesSubset));

        const String expectedString =
            "Provided coordinate subset is not part of the dynamics write coordinate subsets.";

        // Test the throw and the message that is thrown
        EXPECT_THROW(
            {
                try
                {
                    MatrixXd contribution =
                        segmentSolution.getDynamicsContribution(dynamics, stateFrame, {coordinatesSubset});
                }
                catch (const ostk::core::error::runtime::Undefined& e)
                {
                    EXPECT_EQ(expectedString, e.getMessage());
                    throw;
                }
            },
            ostk::core::error::RuntimeError
        );
    }

    {
        const Segment::Solution segmentSolution =
            Segment::Solution(defaultName_, defaultDynamics_, {defaultState_}, true, Segment::Type::Coast);

        // Construct a dynamics not part of the segment
        const Earth earth = Earth::FromModels(
            std::make_shared<EarthGravitationalModel>(EarthGravitationalModel::Type::Spherical),
            nullptr,
            std::make_shared<EarthAtmosphericModel>(EarthAtmosphericModel::Type::Exponential)
        );
        const Shared<Celestial> earthSPtr = std::make_shared<Celestial>(earth);
        const Shared<Dynamics> atmosphericDragDynamics = std::make_shared<AtmosphericDrag>(earthSPtr);

        const Shared<const Frame> stateFrame = defaultState_.getFrame();

        const String expectedString = "Non-Thruster provided dynamics is not part of the segment dynamics.";

        // Test the throw and the message that is thrown
        EXPECT_THROW(
            {
                try
                {
                    MatrixXd contribution =
                        segmentSolution.getDynamicsContribution(atmosphericDragDynamics, stateFrame);
                }
                catch (const ostk::core::error::runtime::Undefined& e)
                {
                    EXPECT_EQ(expectedString, e.getMessage());
                    throw;
                }
            },
            ostk::core::error::RuntimeError
        );
    }
}

TEST_F(OpenSpaceToolkit_Astrodynamics_Trajectory_Segment, SegmentSolution_GetDynamicsAccelerationContribution)
{
    {
        const Segment::Solution segmentSolution =
            Segment::Solution(defaultName_, defaultDynamics_, {defaultState_}, true, Segment::Type::Coast);

        const Shared<const Frame> stateFrame = defaultState_.getFrame();

        // Check error for PositionDerivative
        const String expectedString =
            "Provided coordinate subset is not part of the dynamics write coordinate subsets.";

        // Test the throw and the message that is thrown
        EXPECT_THROW(
            {
                try
                {
                    MatrixXd accelerationContribution =
                        segmentSolution.getDynamicsAccelerationContribution(defaultDynamics_[0], stateFrame);
                }
                catch (const ostk::core::error::runtime::Undefined& e)
                {
                    EXPECT_EQ(expectedString, e.getMessage());
                    throw;
                }
            },
            ostk::core::error::RuntimeError
        );

        // Check output for Gravity
        MatrixXd accelerationContribution =
            segmentSolution.getDynamicsAccelerationContribution(defaultDynamics_[1], stateFrame);
        EXPECT_EQ(accelerationContribution.cols(), 3);
        EXPECT_EQ(accelerationContribution.rows(), segmentSolution.states.getSize());
    }
}

TEST_F(OpenSpaceToolkit_Astrodynamics_Trajectory_Segment, SegmentSolution_GetAllDynamicsContributions)
{
    {
        const Segment::Solution segmentSolution =
            Segment::Solution(defaultName_, defaultDynamics_, {defaultState_}, true, Segment::Type::Coast);

        const Shared<const Frame> stateFrame = defaultState_.getFrame();
        Map<Shared<Dynamics>, MatrixXd> contributions = segmentSolution.getAllDynamicsContributions(stateFrame);

        EXPECT_EQ(defaultDynamics_.getSize(), contributions.size());
        for (const Shared<Dynamics>& dynamics : defaultDynamics_)
        {
            EXPECT_EQ(1, contributions.count(dynamics));  // Check all dynamics are present
            EXPECT_EQ(
                segmentSolution.states.getSize(), contributions.at(dynamics).rows()
            );  // Check the number of rows corresponds to the number of states
            EXPECT_GT(
                contributions.at(dynamics).cols(), dynamics->getWriteCoordinateSubsets().getSize()
            );  // Check the number of columns corresponds to the number of coordinate subsets to which the dynamics
                // writes
        }
    }

    {
        const Segment::Solution segmentSolution = Segment::Solution(
            defaultName_, defaultDynamics_, {initialStateWithMass_, finalStateWithMass_}, true, Segment::Type::Maneuver
        );

        const Shared<const Frame> stateFrame = initialStateWithMass_.getFrame();
        Map<Shared<Dynamics>, MatrixXd> contributions = segmentSolution.getAllDynamicsContributions(stateFrame);

        EXPECT_EQ(defaultDynamics_.getSize(), contributions.size());
        for (const Shared<Dynamics>& dynamics : defaultDynamics_)
        {
            EXPECT_EQ(1, contributions.count(dynamics));  // Check all dynamics are present
            EXPECT_EQ(
                segmentSolution.states.getSize(), contributions.at(dynamics).rows()
            );  // Check the number of rows corresponds to the number of states
            EXPECT_GT(
                contributions.at(dynamics).cols(), dynamics->getWriteCoordinateSubsets().getSize()
            );  // Check the number of columns corresponds to the number of coordinate subsets to which the dynamics
                // writes
        }
    }
}

TEST_F(OpenSpaceToolkit_Astrodynamics_Trajectory_Segment, SegmentSolution_Print)
{
    {
        testing::internal::CaptureStdout();

        const Segment::Solution segmentSolution = Segment::Solution(
            defaultName_, defaultDynamics_, {initialStateWithMass_, finalStateWithMass_}, true, Segment::Type::Maneuver
        );

        EXPECT_NO_THROW(segmentSolution.print(std::cout, true));
        EXPECT_NO_THROW(segmentSolution.print(std::cout, false));

        EXPECT_FALSE(testing::internal::GetCapturedStdout().empty());
    }
}

TEST_F(OpenSpaceToolkit_Astrodynamics_Trajectory_Segment, SegmentSolution_StreamOperator)
{
    {
        testing::internal::CaptureStdout();

        const Segment::Solution segmentSolution = Segment::Solution(
            defaultName_, defaultDynamics_, {initialStateWithMass_, finalStateWithMass_}, true, Segment::Type::Maneuver
        );

        EXPECT_NO_THROW(std::cout << segmentSolution << std::endl);

        EXPECT_FALSE(testing::internal::GetCapturedStdout().empty());
    }
}

TEST_F(OpenSpaceToolkit_Astrodynamics_Trajectory_Segment, Coast)
{
    {
        EXPECT_NO_THROW(
            Segment::Coast(defaultName_, defaultInstantCondition_, defaultDynamics_, defaultNumericalSolver_)
        );
    }

    {
        EXPECT_THROW(
            Segment::Coast(defaultName_, nullptr, defaultDynamics_, defaultNumericalSolver_),
            ostk::core::error::runtime::Undefined
        );
    }

    {
        EXPECT_THROW(
            Segment::Coast(defaultName_, defaultInstantCondition_, {}, defaultNumericalSolver_),
            ostk::core::error::runtime::Undefined
        );
    }

    {
        const Array<Shared<Dynamics>> dynamicsWithThruster =
            defaultDynamics_ + Array<Shared<Dynamics>> {defaultThrusterDynamicsSPtr_};

        EXPECT_THROW(
            {
                try
                {
                    Segment::Coast(
                        defaultName_, defaultInstantCondition_, dynamicsWithThruster, defaultNumericalSolver_
                    );
                }
                catch (const ostk::core::error::runtime::Wrong& e)
                {
                    EXPECT_NE(
                        e.getMessage().find("Coast dynamics array cannot contain Thruster dynamics"), std::string::npos
                    );
                    throw;
                }
            },
            ostk::core::error::runtime::Wrong
        );
    }
}

TEST_F(OpenSpaceToolkit_Astrodynamics_Trajectory_Segment, Maneuver)
{
    {
        const Segment segment = Segment::Maneuver(
            defaultName_,
            defaultInstantCondition_,
            defaultThrusterDynamicsSPtr_,
            defaultDynamics_,
            defaultNumericalSolver_
        );
    }

    {
        const Array<Shared<Dynamics>> dynamicsWithThruster =
            defaultDynamics_ + Array<Shared<Dynamics>> {defaultThrusterDynamicsSPtr_};

        EXPECT_THROW(
            {
                try
                {
                    Segment::Maneuver(
                        defaultName_,
                        defaultInstantCondition_,
                        defaultThrusterDynamicsSPtr_,
                        dynamicsWithThruster,
                        defaultNumericalSolver_
                    );
                }
                catch (const ostk::core::error::runtime::Wrong& e)
                {
                    EXPECT_NE(
                        e.getMessage().find("Coast dynamics array cannot contain Thruster dynamics"), std::string::npos
                    );
                    throw;
                }
            },
            ostk::core::error::runtime::Wrong
        );
    }
}

TEST_F(OpenSpaceToolkit_Astrodynamics_Trajectory_Segment, Maneuver_WithConstantLocalOrbitalFrameDirection)
{
    {
        EXPECT_NO_THROW(Segment::Maneuver(
            defaultName_,
            defaultInstantCondition_,
            defaultThrusterDynamicsSPtr_,
            defaultDynamics_,
            defaultNumericalSolver_,
            Segment::ManeuverConstraints(
                std::nullopt,
                std::nullopt,
                std::nullopt,
                std::nullopt,
                {{defaultLocalOrbitalFrameFactory_, std::nullopt}}
            )
        ));
    }
}

TEST_F(OpenSpaceToolkit_Astrodynamics_Trajectory_Segment, GetName)
{
    EXPECT_EQ(defaultName_, defaultCoastSegment_.getName());
}

TEST_F(OpenSpaceToolkit_Astrodynamics_Trajectory_Segment, GetEventCondition)
{
    EXPECT_TRUE(defaultCoastSegment_.getEventCondition() == defaultInstantCondition_);
}

TEST_F(OpenSpaceToolkit_Astrodynamics_Trajectory_Segment, GetDynamics)
{
    EXPECT_EQ(defaultDynamics_, defaultCoastSegment_.getDynamics());
}

TEST_F(OpenSpaceToolkit_Astrodynamics_Trajectory_Segment, getFreeDynamics)
{
    EXPECT_EQ(defaultDynamics_, defaultCoastSegment_.getFreeDynamics());
}

TEST_F(OpenSpaceToolkit_Astrodynamics_Trajectory_Segment, GetNumericalSolver)
{
    EXPECT_EQ(defaultNumericalSolver_, defaultCoastSegment_.getNumericalSolver());
}

TEST_F(OpenSpaceToolkit_Astrodynamics_Trajectory_Segment, GetType)
{
    EXPECT_EQ(Segment::Type::Coast, defaultCoastSegment_.getType());
}

TEST_F(OpenSpaceToolkit_Astrodynamics_Trajectory_Segment, GetThrusterDynamics)
{
    // Coast segment should throw when trying to get thruster dynamics
    {
        EXPECT_THROW(
            {
                try
                {
                    defaultCoastSegment_.getThrusterDynamics();
                }
                catch (const ostk::core::error::RuntimeError& e)
                {
                    EXPECT_EQ("Coast segment does not have thruster dynamics.", e.getMessage());
                    throw;
                }
            },
            ostk::core::error::RuntimeError
        );
    }

    // Maneuver segment should return thruster dynamics
    {
        const Segment maneuverSegment = Segment::Maneuver(
            defaultName_,
            defaultInstantCondition_,
            defaultThrusterDynamicsSPtr_,
            defaultDynamics_,
            defaultNumericalSolver_
        );

        const Shared<Thruster> thrusterDynamics = maneuverSegment.getThrusterDynamics();
        EXPECT_EQ(defaultThrusterDynamicsSPtr_, thrusterDynamics);
    }
}

TEST_F(OpenSpaceToolkit_Astrodynamics_Trajectory_Segment, StreamOperator)
{
    {
        testing::internal::CaptureStdout();

        EXPECT_NO_THROW(std::cout << defaultCoastSegment_ << std::endl);

        EXPECT_FALSE(testing::internal::GetCapturedStdout().empty());
    }
}

TEST_F(OpenSpaceToolkit_Astrodynamics_Trajectory_Segment, Solve)
{
    {
        const Segment::Solution solution = defaultCoastSegment_.solve(defaultState_);

        EXPECT_TRUE(solution.states.getSize() > 0);
        ASSERT_STATES_ARE_STRICTLY_MONOTONIC(solution.states);
        EXPECT_LT((solution.states.getLast().getInstant() - defaultInstantCondition_->getInstant()).inSeconds(), 1e-7);
    }

    {
        const Shared<RealCondition> eventCondition =
            std::make_shared<RealCondition>(OrbitalElementCondition::Eccentricity(
                OrbitalElementCondition::Theory::Osculating,
                RealCondition::Criterion::AnyCrossing,
                defaultFrameSPtr_,
                0.5,
                EarthGravitationalModel::EGM2008.gravitationalParameter_
            ));

        const Segment segment =
            Segment::Coast("SMA condition", eventCondition, defaultDynamics_, defaultNumericalSolver_);

        const Segment::Solution solution = segment.solve(defaultState_, Duration::Minutes(1.0));

        EXPECT_TRUE(solution.states.getSize() > 0);
        ASSERT_STATES_ARE_STRICTLY_MONOTONIC(solution.states);
        EXPECT_FALSE(solution.conditionIsSatisfied);
    }

    // No maneuvers should be produced
    {
        VectorXd initialCoordinates(7);
        initialCoordinates << 7000000.0, 0.0, 0.0, 0.0, 7546.05329, 0.0, 200.0;
        const State initialState = {Instant::J2000(), initialCoordinates, Frame::GCRF(), thrustCoordinateBrokerSPtr_};

        const Shared<InstantCondition> eventCondition = std::make_shared<InstantCondition>(
            InstantCondition::Criterion::AnyCrossing, Instant::J2000() + Duration::Minutes(60.0)
        );

        const Duration tolerance = Duration::Milliseconds(1.0);

        const Shared<Thruster> customThrusterDynamics = std::make_shared<Thruster>(
            defaultSatelliteSystem_, std::make_shared<CustomGuidanceLaw>(Array<Interval>::Empty())
        );

        Segment segment = Segment::Maneuver(
            "Maneuvering Segment with Custom Guidance Law",
            eventCondition,
            customThrusterDynamics,
            defaultDynamics_,
            defaultNumericalSolver_
        );

        {
            const Segment::Solution solution = segment.solve(initialState, Duration::Minutes(80.0));

            ASSERT_FALSE(solution.states.isEmpty());
            ASSERT_STATES_ARE_STRICTLY_MONOTONIC(solution.states);
            EXPECT_TRUE(solution.states.getFirst().getInstant().isNear(initialState.getInstant(), tolerance));
            EXPECT_TRUE(solution.states.getLast().getInstant().isNear(
                initialState.getInstant() + Duration::Minutes(60.0), tolerance
            ));
            EXPECT_TRUE(solution.conditionIsSatisfied);
            EXPECT_TRUE(solution.extractManeuvers(defaultFrameSPtr_).isEmpty());
        }
    }

    // Maneuver interval not in the past
    {
        const Shared<RealCondition> durationCondition = std::make_shared<RealCondition>(
            RealCondition::DurationCondition(RealCondition::Criterion::StrictlyPositive, Duration::Minutes(30.0))
        );

        const Segment maneuverSegment = Segment::Maneuver(
            defaultName_, durationCondition, defaultThrusterDynamicsSPtr_, defaultDynamics_, defaultNumericalSolver_
        );

        const Interval previousManeuverInterval = Interval::Closed(
            defaultState_.getInstant() - Duration::Minutes(10.0), defaultState_.getInstant() + Duration::Minutes(10.0)
        );

        EXPECT_THROW(
            try {
                maneuverSegment.solve(defaultState_, Duration::Minutes(80.0), {previousManeuverInterval});
            } catch (const ostk::core::error::RuntimeError& e) {
                EXPECT_NE(
                    e.getMessage().find("All maneuver intervals must be before the initial state instant"),
                    std::string::npos
                );
                throw;
            },
            ostk::core::error::RuntimeError
        );
    }
}

TEST_F(OpenSpaceToolkit_Astrodynamics_Trajectory_Segment, SolveWithPreviousManeuverIntervals)
{
    {
        const Segment::Solution solution =
            defaultCoastSegment_.solve(defaultState_, Duration::Days(30.0), Array<Interval>::Empty());

        EXPECT_TRUE(solution.states.getSize() > 0);
        ASSERT_STATES_ARE_STRICTLY_MONOTONIC(solution.states);
        EXPECT_LT((solution.states.getLast().getInstant() - defaultInstantCondition_->getInstant()).inSeconds(), 1e-7);
    }

    {
        const Shared<RealCondition> eventCondition =
            std::make_shared<RealCondition>(OrbitalElementCondition::Eccentricity(
                OrbitalElementCondition::Theory::Osculating,
                RealCondition::Criterion::AnyCrossing,
                defaultFrameSPtr_,
                0.5,
                EarthGravitationalModel::EGM2008.gravitationalParameter_
            ));

        const Segment segment =
            Segment::Coast("SMA condition", eventCondition, defaultDynamics_, defaultNumericalSolver_);

        const Segment::Solution solution =
            segment.solve(defaultState_, Duration::Minutes(1.0), Array<Interval>::Empty());

        EXPECT_TRUE(solution.states.getSize() > 0);
        ASSERT_STATES_ARE_STRICTLY_MONOTONIC(solution.states);
        EXPECT_FALSE(solution.conditionIsSatisfied);
    }

    // No maneuvers should be produced
    {
        VectorXd initialCoordinates(7);
        initialCoordinates << 7000000.0, 0.0, 0.0, 0.0, 7546.05329, 0.0, 200.0;
        const State initialState = {Instant::J2000(), initialCoordinates, Frame::GCRF(), thrustCoordinateBrokerSPtr_};

        const Shared<InstantCondition> eventCondition = std::make_shared<InstantCondition>(
            InstantCondition::Criterion::AnyCrossing, Instant::J2000() + Duration::Minutes(60.0)
        );

        const Duration tolerance = Duration::Milliseconds(1.0);

        const Shared<Thruster> customThrusterDynamics = std::make_shared<Thruster>(
            defaultSatelliteSystem_, std::make_shared<CustomGuidanceLaw>(Array<Interval>::Empty())
        );

        Segment segment = Segment::Maneuver(
            "Maneuvering Segment with Custom Guidance Law",
            eventCondition,
            customThrusterDynamics,
            defaultDynamics_,
            defaultNumericalSolver_
        );

        {
            const Segment::Solution solution =
                segment.solve(initialState, Duration::Minutes(80.0), Array<Interval>::Empty());

            ASSERT_FALSE(solution.states.isEmpty());
            ASSERT_STATES_ARE_STRICTLY_MONOTONIC(solution.states);
            EXPECT_TRUE(solution.states.getFirst().getInstant().isNear(initialState.getInstant(), tolerance));
            EXPECT_TRUE(solution.states.getLast().getInstant().isNear(
                initialState.getInstant() + Duration::Minutes(60.0), tolerance
            ));
            EXPECT_TRUE(solution.conditionIsSatisfied);
            EXPECT_TRUE(solution.extractManeuvers(defaultFrameSPtr_).isEmpty());
        }
    }

    // Maneuver interval not in the past
    {
        const Shared<RealCondition> durationCondition = std::make_shared<RealCondition>(
            RealCondition::DurationCondition(RealCondition::Criterion::StrictlyPositive, Duration::Minutes(30.0))
        );

        const Segment maneuverSegment = Segment::Maneuver(
            defaultName_, durationCondition, defaultThrusterDynamicsSPtr_, defaultDynamics_, defaultNumericalSolver_
        );

        const Array<Interval> previousManeuverIntervals = {
            Interval::Closed(
                defaultState_.getInstant() - Duration::Minutes(100.0),
                defaultState_.getInstant() - Duration::Minutes(50.0)
            ),
            Interval::Closed(
                defaultState_.getInstant() - Duration::Minutes(10.0),
                defaultState_.getInstant() + Duration::Minutes(10.0)
            )
        };

        EXPECT_THROW(
            try {
                maneuverSegment.solve(defaultState_, Duration::Minutes(80.0), previousManeuverIntervals);
            } catch (const ostk::core::error::RuntimeError& e) {
                EXPECT_NE(
                    e.getMessage().find("All maneuver intervals must be before the initial state instant"),
                    std::string::npos
                );
                throw;
            },
            ostk::core::error::RuntimeError
        );
    }
}

TEST_F(OpenSpaceToolkit_Astrodynamics_Trajectory_Segment, Solve_MaximumAllowedAngularOffset)
{
    // Single Maneuver
    {
        Segment maneuveringSegment = Segment::Maneuver(
            "Maneuvering Segment",
            std::make_shared<RealCondition>(
                RealCondition::DurationCondition(RealCondition::Criterion::StrictlyPositive, Duration::Minutes(45.0))
            ),
            defaultQLawThrusterDynamicsSPtr_,
            defaultDynamics_,
            defaultNumericalSolver_
        );

        const COE::CartesianState cartesianStatePair = defaultCurrentCOE_.getCartesianState(
            EarthGravitationalModel::EGM2008.gravitationalParameter_, defaultFrameSPtr_
        );
        VectorXd currentCoordinates(7);
        currentCoordinates << cartesianStatePair.first.getCoordinates(), cartesianStatePair.second.getCoordinates(),
            200.0;
        const State currentState = {
            Instant::J2000(),
            currentCoordinates,
            defaultFrameSPtr_,
            thrustCoordinateBrokerSPtr_,
        };

        const Maneuver maneuver = maneuveringSegment.solve(currentState).extractManeuvers(defaultFrameSPtr_)[0];
        const Maneuver::MeanDirectionAndMaximumAngularOffset meanDirectionAndMaximumAngularOffset =
            maneuver.calculateMeanThrustDirectionAndMaximumAngularOffset(defaultLocalOrbitalFrameFactory_);

        // Maximum allowed angular offset is not provided
        {
            Segment constantLofDirectionManeuveringSegment = Segment::Maneuver(
                "Constant Local Orbital Frame Direction Maneuver Segment",
                std::make_shared<RealCondition>(RealCondition::DurationCondition(
                    RealCondition::Criterion::StrictlyPositive, Duration::Minutes(45.0)
                )),
                defaultQLawThrusterDynamicsSPtr_,
                defaultDynamics_,
                defaultNumericalSolver_,
                Segment::ManeuverConstraints(
                    std::nullopt,
                    std::nullopt,
                    std::nullopt,
                    std::nullopt,
                    {{defaultLocalOrbitalFrameFactory_, std::nullopt}}
                )
            );

            const Segment::Solution constantLofDirectionManeuveringSegmentSolution =
                constantLofDirectionManeuveringSegment.solve(currentState);

            ASSERT_STATES_ARE_STRICTLY_MONOTONIC(constantLofDirectionManeuveringSegmentSolution.states);
            EXPECT_TRUE(constantLofDirectionManeuveringSegmentSolution.conditionIsSatisfied);
        }

        // Maximum allowed angular offset is provided but not violated
        {
            Segment constantLofDirectionManeuveringSegment = Segment::Maneuver(
                "Constant Local Orbital Frame Direction Maneuver Segment",
                std::make_shared<RealCondition>(RealCondition::DurationCondition(
                    RealCondition::Criterion::StrictlyPositive, Duration::Minutes(45.0)
                )),
                defaultQLawThrusterDynamicsSPtr_,
                defaultDynamics_,
                defaultNumericalSolver_,
                Segment::ManeuverConstraints(
                    std::nullopt,
                    std::nullopt,
                    std::nullopt,
                    std::nullopt,
                    {{defaultLocalOrbitalFrameFactory_,
                      Angle::Degrees(1.1 * meanDirectionAndMaximumAngularOffset.second.inDegrees(0.0, 360.0))}}
                )
            );

            const Segment::Solution constantLofDirectionManeuveringSegmentSolution =
                constantLofDirectionManeuveringSegment.solve(currentState);

            ASSERT_STATES_ARE_STRICTLY_MONOTONIC(constantLofDirectionManeuveringSegmentSolution.states);
            EXPECT_TRUE(constantLofDirectionManeuveringSegmentSolution.conditionIsSatisfied);
        }

        // Maximum allowed angular offset is provided and violated
        {
            Segment constantLofDirectionManeuveringSegment = Segment::Maneuver(
                "Constant Local Orbital Frame Direction Maneuver Segment",
                std::make_shared<RealCondition>(RealCondition::DurationCondition(
                    RealCondition::Criterion::StrictlyPositive, Duration::Minutes(45.0)
                )),
                defaultQLawThrusterDynamicsSPtr_,
                defaultDynamics_,
                defaultNumericalSolver_,
                Segment::ManeuverConstraints(
                    std::nullopt,
                    std::nullopt,
                    std::nullopt,
                    std::nullopt,
                    {{defaultLocalOrbitalFrameFactory_,
                      Angle::Degrees(0.9 * meanDirectionAndMaximumAngularOffset.second.inDegrees(0.0, 360.0))}}
                )
            );

            EXPECT_THROW(
                try {
                    constantLofDirectionManeuveringSegment.solve(currentState);
                } catch (const ostk::core::error::RuntimeError& e) {
                    EXPECT_NE(e.getMessage().find("Maximum angular offset"), std::string::npos);
                    EXPECT_NE(e.getMessage().find(" is greater than the maximum allowed ("), std::string::npos);
                    throw;
                },
                ostk::core::error::RuntimeError
            );
        }
    }

    // Multiple maneuvers
    {
        Segment maneuveringSegment = Segment::Maneuver(
            "Maneuvering Segment",
            std::make_shared<RealCondition>(
                RealCondition::DurationCondition(RealCondition::Criterion::StrictlyPositive, Duration::Minutes(90.0))
            ),
            defaultQLawThrusterDynamicsSPtr_,
            defaultDynamics_,
            defaultNumericalSolver_
        );

        Segment constantLofDirectionManeuveringSegment = Segment::Maneuver(
            "Constant Local Orbital Frame Direction Maneuver Segment",
            std::make_shared<RealCondition>(
                RealCondition::DurationCondition(RealCondition::Criterion::StrictlyPositive, Duration::Minutes(90.0))
            ),
            defaultQLawThrusterDynamicsSPtr_,
            defaultDynamics_,
            defaultNumericalSolver_,
            Segment::ManeuverConstraints(
                std::nullopt,
                std::nullopt,
                std::nullopt,
                std::nullopt,
                {{defaultLocalOrbitalFrameFactory_, std::nullopt}}
            )
        );

        const COE::CartesianState cartesianStatePair = defaultCurrentCOE_.getCartesianState(
            EarthGravitationalModel::EGM2008.gravitationalParameter_, defaultFrameSPtr_
        );
        VectorXd currentCoordinates(7);
        currentCoordinates << cartesianStatePair.first.getCoordinates(), cartesianStatePair.second.getCoordinates(),
            200.0;
        const State currentState = {
            Instant::J2000(),
            currentCoordinates,
            defaultFrameSPtr_,
            thrustCoordinateBrokerSPtr_,
        };

        const Segment::Solution maneuveringSegmentSolution = maneuveringSegment.solve(currentState);
        ASSERT_STATES_ARE_STRICTLY_MONOTONIC(maneuveringSegmentSolution.states);
        const Segment::Solution constantLofDirectionManeuveringSegmentSolution =
            constantLofDirectionManeuveringSegment.solve(currentState);
        ASSERT_STATES_ARE_STRICTLY_MONOTONIC(constantLofDirectionManeuveringSegmentSolution.states);

        const Array<Maneuver> maneuvers = maneuveringSegmentSolution.extractManeuvers(defaultFrameSPtr_);
        const Array<Maneuver> constantLofDirectionManeuvers =
            constantLofDirectionManeuveringSegmentSolution.extractManeuvers(defaultFrameSPtr_);

        EXPECT_INSTANTS_ALMOST_EQUAL(
            maneuveringSegmentSolution.getStartInstant(),
            constantLofDirectionManeuveringSegmentSolution.getStartInstant(),
            Duration::Nanoseconds(10.0)
        );
        EXPECT_INSTANTS_ALMOST_EQUAL(
            maneuveringSegmentSolution.getEndInstant(),
            constantLofDirectionManeuveringSegmentSolution.getEndInstant(),
            Duration::Nanoseconds(10.0)
        );
        EXPECT_TRUE(constantLofDirectionManeuveringSegmentSolution.conditionIsSatisfied);
        EXPECT_TRUE(maneuveringSegmentSolution.conditionIsSatisfied);
        EXPECT_EQ(2, maneuvers.getSize());
        EXPECT_EQ(2, constantLofDirectionManeuvers.getSize());

        for (Size i = 0; i < maneuvers.getSize(); i++)
        {
            EXPECT_INTERVALS_ALMOST_EQUAL(
                maneuvers[i].getInterval(), constantLofDirectionManeuvers[i].getInterval(), Duration::Seconds(10.0)
            );
        }

        const Shared<CompositeGuidanceLaw> compositeGuidanceLaw =
            std::make_shared<CompositeGuidanceLaw>(CompositeGuidanceLaw());
        for (Size i = 0; i < maneuvers.getSize(); i++)
        {
            compositeGuidanceLaw->addGuidanceLaw(
                std::make_shared<ConstantThrust>(
                    ConstantThrust::FromManeuver(maneuvers[i], defaultLocalOrbitalFrameFactory_)
                ),
                maneuvers[i].getInterval()
            );
        }

        Segment expectedEquivalentSegment = Segment::Maneuver(
            "Expected Equivalent Maneuvering Segment",
            std::make_shared<RealCondition>(
                RealCondition::DurationCondition(RealCondition::Criterion::StrictlyPositive, Duration::Minutes(90.0))
            ),
            std::make_shared<Thruster>(
                defaultQLawThrusterDynamicsSPtr_->getSatelliteSystem(),
                compositeGuidanceLaw,
                defaultQLawThrusterDynamicsSPtr_->getName() + " (With Composite Guidance Law)"
            ),
            defaultDynamics_,
            defaultNumericalSolver_
        );

        const Segment::Solution expectedEquivalentSegmentSolution = expectedEquivalentSegment.solve(currentState);
        ASSERT_STATES_ARE_STRICTLY_MONOTONIC(expectedEquivalentSegmentSolution.states);
        const Array<Maneuver> expectedEquivalentManeuvers =
            expectedEquivalentSegmentSolution.extractManeuvers(defaultFrameSPtr_);
        EXPECT_INTERVALS_ALMOST_EQUAL(
            maneuveringSegmentSolution.getInterval(),
            expectedEquivalentSegmentSolution.getInterval(),
            Duration::Nanoseconds(10.0)
        );
        EXPECT_TRUE(expectedEquivalentSegmentSolution.conditionIsSatisfied);

        EXPECT_EQ(2, expectedEquivalentManeuvers.getSize());
        for (Size i = 0; i < expectedEquivalentManeuvers.getSize(); i++)
        {
            EXPECT_INTERVALS_ALMOST_EQUAL(
                expectedEquivalentManeuvers[i].getInterval(), maneuvers[i].getInterval(), Duration::Seconds(5.0)
            );
        }

        const State finalState = constantLofDirectionManeuveringSegmentSolution.states.getLast();
        const State expectedFinalState = expectedEquivalentSegmentSolution.states.getLast();
        EXPECT_INSTANTS_ALMOST_EQUAL(
            finalState.getInstant(), expectedFinalState.getInstant(), Duration::Nanoseconds(5.0)
        );
    }

    // Multiple maneuvers with constraints
    {
        const Duration minimumDuration = Duration::Minutes(1.0);
        const Duration maximumDuration = Duration::Minutes(10.0);
        const Duration minimumSeparation = Duration::Minutes(5.0);
        const Segment::MaximumManeuverDurationViolationStrategy strategy =
            Segment::MaximumManeuverDurationViolationStrategy::Center;

        const Segment::ManeuverConstraints constraints(
            minimumDuration, {{maximumDuration, strategy}}, minimumSeparation
        );

        Segment maneuveringSegment = Segment::Maneuver(
            "Maneuvering Segment",
            std::make_shared<RealCondition>(
                RealCondition::DurationCondition(RealCondition::Criterion::StrictlyPositive, Duration::Minutes(90.0))
            ),
            defaultQLawThrusterDynamicsSPtr_,
            defaultDynamics_,
            defaultNumericalSolver_,
            constraints
        );

        Segment constantLofDirectionManeuveringSegment = Segment::Maneuver(
            "Constant Local Orbital Frame Direction Maneuver Segment",
            std::make_shared<RealCondition>(
                RealCondition::DurationCondition(RealCondition::Criterion::StrictlyPositive, Duration::Minutes(90.0))
            ),
            defaultQLawThrusterDynamicsSPtr_,
            defaultDynamics_,
            defaultNumericalSolver_,
            Segment::ManeuverConstraints(
                minimumDuration,
                {{maximumDuration, strategy}},
                minimumSeparation,
                std::nullopt,
                {{defaultLocalOrbitalFrameFactory_, std::nullopt}}
            )
        );

        const COE::CartesianState cartesianStatePair = defaultCurrentCOE_.getCartesianState(
            EarthGravitationalModel::EGM2008.gravitationalParameter_, defaultFrameSPtr_
        );
        VectorXd currentCoordinates(7);
        currentCoordinates << cartesianStatePair.first.getCoordinates(), cartesianStatePair.second.getCoordinates(),
            200.0;
        const State currentState = {
            Instant::J2000(),
            currentCoordinates,
            defaultFrameSPtr_,
            thrustCoordinateBrokerSPtr_,
        };

        const Segment::Solution maneuveringSegmentSolution = maneuveringSegment.solve(currentState);
        ASSERT_STATES_ARE_STRICTLY_MONOTONIC(maneuveringSegmentSolution.states);
        const Segment::Solution constantLofDirectionManeuveringSegmentSolution =
            constantLofDirectionManeuveringSegment.solve(currentState);
        ASSERT_STATES_ARE_STRICTLY_MONOTONIC(constantLofDirectionManeuveringSegmentSolution.states);

        const Array<Maneuver> maneuvers = maneuveringSegmentSolution.extractManeuvers(defaultFrameSPtr_);
        const Array<Maneuver> constantLofDirectionManeuvers =
            constantLofDirectionManeuveringSegmentSolution.extractManeuvers(defaultFrameSPtr_);

        EXPECT_INTERVALS_ALMOST_EQUAL(
            maneuveringSegmentSolution.getInterval(),
            constantLofDirectionManeuveringSegmentSolution.getInterval(),
            Duration::Milliseconds(1.0)
        );

        EXPECT_TRUE(constantLofDirectionManeuveringSegmentSolution.conditionIsSatisfied);
        EXPECT_TRUE(maneuveringSegmentSolution.conditionIsSatisfied);
        EXPECT_TRUE(maneuvers.getSize() > 1);
        EXPECT_EQ(maneuvers.getSize(), constantLofDirectionManeuvers.getSize());

        for (Size i = 0; i < maneuvers.getSize(); i++)
        {
            EXPECT_LE(maneuvers[i].getInterval().getDuration(), maximumDuration);
            EXPECT_GE(maneuvers[i].getInterval().getDuration(), minimumDuration);
            EXPECT_INTERVALS_ALMOST_EQUAL(
                maneuvers[i].getInterval(), constantLofDirectionManeuvers[i].getInterval(), Duration::Milliseconds(25.0)
            );
        }
    }
}

TEST_F(
    OpenSpaceToolkit_Astrodynamics_Trajectory_Segment, Solve_MultipleManeuvers_WithManeuverConstraintsThatHaveNoImpact
)
{
    // This tests reproduces an issue where a maneuver-constrained segment (even though the constraints have no impact
    // since the minimum values are too little and the maximum value is too large), was taking a long time to converge.
    //
    // It gets compared against the very same unconstrained segment. The only difference is the constrained one will
    // take a different logic path to solve.
    {
        const Duration minimumDuration = Duration::Milliseconds(1.0);
        const Duration maximumDuration = Duration::Days(10.0);
        const Duration minimumSeparation = Duration::Milliseconds(1.0);
        const Segment::MaximumManeuverDurationViolationStrategy strategy =
            Segment::MaximumManeuverDurationViolationStrategy::Center;

        const Segment::ManeuverConstraints constraints(
            minimumDuration, {{maximumDuration, strategy}}, minimumSeparation
        );

        const Shared<RealCondition> durationCondition = std::make_shared<RealCondition>(
            RealCondition::DurationCondition(RealCondition::Criterion::StrictlyPositive, Duration::Minutes(90.0))
        );

        Segment maneuveringSegment = Segment::Maneuver(
            "Maneuvering Segment",
            durationCondition,
            defaultQLawThrusterDynamicsSPtr_,
            defaultDynamics_,
            defaultNumericalSolver_
        );

        Segment constraintedManeuveringSegment = Segment::Maneuver(
            "Constrainted Maneuvering Segment",
            durationCondition,
            defaultQLawThrusterDynamicsSPtr_,
            defaultDynamics_,
            defaultNumericalSolver_,
            constraints
        );

        const COE::CartesianState cartesianStatePair = defaultCurrentCOE_.getCartesianState(
            EarthGravitationalModel::EGM2008.gravitationalParameter_, defaultFrameSPtr_
        );
        VectorXd currentCoordinates(7);
        currentCoordinates << cartesianStatePair.first.getCoordinates(), cartesianStatePair.second.getCoordinates(),
            200.0;
        const State currentState = {
            Instant::J2000(),
            currentCoordinates,
            defaultFrameSPtr_,
            thrustCoordinateBrokerSPtr_,
        };

        const Segment::Solution maneuveringSegmentSolution = maneuveringSegment.solve(currentState);
        ASSERT_STATES_ARE_STRICTLY_MONOTONIC(maneuveringSegmentSolution.states);
        const Array<Maneuver> maneuvers = maneuveringSegmentSolution.extractManeuvers(defaultFrameSPtr_);

        const Segment::Solution constraintedManeuveringSegmentSolution =
            constraintedManeuveringSegment.solve(currentState);
        ASSERT_STATES_ARE_STRICTLY_MONOTONIC(constraintedManeuveringSegmentSolution.states);
        const Array<Maneuver> constraintedManeuvers =
            constraintedManeuveringSegmentSolution.extractManeuvers(defaultFrameSPtr_);

        EXPECT_INTERVALS_ALMOST_EQUAL(
            maneuveringSegmentSolution.getInterval(),
            constraintedManeuveringSegmentSolution.getInterval(),
            Duration::Nanoseconds(10.0)
        );
        EXPECT_TRUE(constraintedManeuveringSegmentSolution.conditionIsSatisfied);
        EXPECT_TRUE(maneuveringSegmentSolution.conditionIsSatisfied);
        EXPECT_TRUE(maneuvers.getSize() == 2);
        EXPECT_EQ(maneuvers.getSize(), constraintedManeuvers.getSize());

        // The first maneuver interval is expected to be identical
        EXPECT_INTERVALS_ALMOST_EQUAL(
            maneuvers[0].getInterval(), constraintedManeuvers[0].getInterval(), Duration::Nanoseconds(10.0)
        );

        // The second maneuver interval is expected to be similar but not very close as the trajectory (after the first
        // maneuver) has changed
        EXPECT_INTERVALS_ALMOST_EQUAL(
            maneuvers[1].getInterval(), constraintedManeuvers[1].getInterval(), Duration::Seconds(1.5)
        );
    }
}

TEST_F(
    OpenSpaceToolkit_Astrodynamics_Trajectory_Segment,
    Regression_Solve_MultipleManeuvers_ManeuverConstraints_And_ConstantLocalOrbitalFrameDirectionManeuver
)
{
    // This tests reproduces a bug where, when considering maneuver constraints, as well as enforcing constant local
    // orbital frame direction maneuvers are not solved correctly, returning just the first maneuver, despite the
    // non-constant local orbital frame version of it returning multiple ones.
    //
    // It tests the fix: https://github.com/open-space-collective/open-space-toolkit-astrodynamics/pull/624
    {
        const Duration minimumDuration = Duration::Minutes(1.0);
        const Duration maximumDuration = Duration::Minutes(10.0);
        const Duration minimumSeparation = Duration::Minutes(5.0);
        const Segment::MaximumManeuverDurationViolationStrategy strategy =
            Segment::MaximumManeuverDurationViolationStrategy::Chunk;

        const Segment::ManeuverConstraints constraints(
            minimumDuration, {{maximumDuration, strategy}}, minimumSeparation
        );

        Segment maneuveringSegment = Segment::Maneuver(
            "Maneuvering Segment",
            std::make_shared<RealCondition>(
                RealCondition::DurationCondition(RealCondition::Criterion::StrictlyPositive, Duration::Minutes(90.0))
            ),
            defaultQLawThrusterDynamicsSPtr_,
            defaultDynamics_,
            defaultNumericalSolver_,
            constraints
        );

        Segment constantLofDirectionManeuveringSegment = Segment::Maneuver(
            "Constant Local Orbital Frame Direction Maneuver Segment",
            std::make_shared<RealCondition>(
                RealCondition::DurationCondition(RealCondition::Criterion::StrictlyPositive, Duration::Minutes(90.0))
            ),
            defaultQLawThrusterDynamicsSPtr_,
            defaultDynamics_,
            defaultNumericalSolver_,
            Segment::ManeuverConstraints(
                minimumDuration,
                {{maximumDuration, strategy}},
                minimumSeparation,
                std::nullopt,
                {{defaultLocalOrbitalFrameFactory_, std::nullopt}}
            )
        );

        const COE::CartesianState cartesianStatePair = defaultCurrentCOE_.getCartesianState(
            EarthGravitationalModel::EGM2008.gravitationalParameter_, defaultFrameSPtr_
        );
        VectorXd currentCoordinates(7);
        currentCoordinates << cartesianStatePair.first.getCoordinates(), cartesianStatePair.second.getCoordinates(),
            200.0;
        const State currentState = {
            Instant::J2000(),
            currentCoordinates,
            defaultFrameSPtr_,
            thrustCoordinateBrokerSPtr_,
        };

        const Segment::Solution maneuveringSegmentSolution = maneuveringSegment.solve(currentState);
        ASSERT_STATES_ARE_STRICTLY_MONOTONIC(maneuveringSegmentSolution.states);

        const Segment::Solution constantLofDirectionManeuveringSegmentSolution =
            constantLofDirectionManeuveringSegment.solve(currentState);
        ASSERT_STATES_ARE_STRICTLY_MONOTONIC(constantLofDirectionManeuveringSegmentSolution.states);

        const Array<Maneuver> maneuvers = maneuveringSegmentSolution.extractManeuvers(defaultFrameSPtr_);
        const Array<Maneuver> constantLofDirectionManeuvers =
            constantLofDirectionManeuveringSegmentSolution.extractManeuvers(defaultFrameSPtr_);

        EXPECT_TRUE(maneuveringSegmentSolution.getStartInstant().isNear(
            constantLofDirectionManeuveringSegmentSolution.getStartInstant(), Duration::Milliseconds(1.0)
        ));
        EXPECT_TRUE(maneuveringSegmentSolution.getEndInstant().isNear(
            constantLofDirectionManeuveringSegmentSolution.getEndInstant(), Duration::Milliseconds(1.0)
        ));
        EXPECT_TRUE(constantLofDirectionManeuveringSegmentSolution.conditionIsSatisfied);
        EXPECT_TRUE(maneuveringSegmentSolution.conditionIsSatisfied);
        EXPECT_TRUE(maneuvers.getSize() > 2);
        EXPECT_EQ(maneuvers.getSize(), constantLofDirectionManeuvers.getSize());

        for (Size i = 0; i < maneuvers.getSize(); i++)
        {
            // We use a looser tolerance as the constant local orbital frame maneuvers will produce
            // a slightly different trajectory.
            EXPECT_INTERVALS_ALMOST_EQUAL(
                maneuvers[i].getInterval(), constantLofDirectionManeuvers[i].getInterval(), Duration::Seconds(3.0)
            );
        }
    }
}

// Define parameter structure for parametrized tests
struct SolveTestParams
{
    String description;
    Array<Tuple<Duration, Duration>> maneuverIntervals;
    Duration expectedFinalDuration;
    Array<Tuple<Duration, Duration>> expectedManeuverIntervals;
};

class OpenSpaceToolkit_Astrodynamics_Trajectory_Segment_Solve_Parameterized
    : public ::testing::TestWithParam<SolveTestParams>
{
   protected:
    const Shared<const Frame> defaultFrameSPtr_ = Frame::GCRF();
    const Shared<Celestial> earthSpherical_ = std::make_shared<Celestial>(Earth::Spherical());
    const Array<Shared<Dynamics>> defaultDynamics_ = {
        std::make_shared<PositionDerivative>(),
        std::make_shared<CentralBodyGravity>(earthSpherical_),
    };
    const SatelliteSystem defaultSatelliteSystem_ = SatelliteSystem::Default();
    const Shared<CoordinateBroker> thrustCoordinateBrokerSPtr_ = std::make_shared<CoordinateBroker>(CoordinateBroker({
        CartesianPosition::Default(),
        CartesianVelocity::Default(),
        CoordinateSubset::Mass(),
    }));
};

INSTANTIATE_TEST_SUITE_P(
    SolveParameterizedTests,
    OpenSpaceToolkit_Astrodynamics_Trajectory_Segment_Solve_Parameterized,
    ::testing::Values(
        // Leading edge maneuver
        SolveTestParams {
            "LeadingEdge",
            Array<Tuple<Duration, Duration>> {
                Tuple<Duration, Duration> {Duration::Minutes(-1.0), Duration::Minutes(1.0)}
            },
            Duration::Minutes(6.0),
            Array<Tuple<Duration, Duration>> {Tuple<Duration, Duration> {Duration::Minutes(0.0), Duration::Minutes(1.0)}
            }
        },
        // Middle maneuver
        SolveTestParams {
            "Middle",
            Array<Tuple<Duration, Duration>> {Tuple<Duration, Duration> {Duration::Minutes(1.0), Duration::Minutes(2.0)}
            },
            Duration::Minutes(6.0),
            Array<Tuple<Duration, Duration>> {Tuple<Duration, Duration> {Duration::Minutes(1.0), Duration::Minutes(2.0)}
            }
        },
        // Trailing edge maneuver
        SolveTestParams {
            "TrailingEdge",
            Array<Tuple<Duration, Duration>> {Tuple<Duration, Duration> {Duration::Minutes(5.0), Duration::Minutes(7.0)}
            },
            Duration::Minutes(6.0),
            Array<Tuple<Duration, Duration>> {Tuple<Duration, Duration> {Duration::Minutes(5.0), Duration::Minutes(6.0)}
            }
        },
        // Maneuver spans entire interval
        SolveTestParams {
            "SpansEntireInterval",
            Array<Tuple<Duration, Duration>> {
                Tuple<Duration, Duration> {Duration::Minutes(-1.0), Duration::Minutes(7.0)}
            },
            Duration::Minutes(6.0),
            Array<Tuple<Duration, Duration>> {Tuple<Duration, Duration> {Duration::Minutes(0.0), Duration::Minutes(6.0)}
            }
        },
        // Maneuver ends at condition time
        SolveTestParams {
            "EndsAtCondition",
            Array<Tuple<Duration, Duration>> {Tuple<Duration, Duration> {Duration::Minutes(3.0), Duration::Minutes(6.0)}
            },
            Duration::Minutes(6.0),
            Array<Tuple<Duration, Duration>> {Tuple<Duration, Duration> {Duration::Minutes(3.0), Duration::Minutes(6.0)}
            }
        },
        // Leading edge + middle maneuvers
        SolveTestParams {
            "LeadingAndMiddle",
            Array<Tuple<Duration, Duration>> {
                Tuple<Duration, Duration> {Duration::Minutes(-1.0), Duration::Minutes(1.0)},
                Tuple<Duration, Duration> {Duration::Minutes(3.0), Duration::Minutes(5.0)}
            },
            Duration::Minutes(6.0),
            Array<Tuple<Duration, Duration>> {
                Tuple<Duration, Duration> {Duration::Minutes(0.0), Duration::Minutes(1.0)},
                Tuple<Duration, Duration> {Duration::Minutes(3.0), Duration::Minutes(5.0)}
            }
        },
        // Two middle maneuvers
        SolveTestParams {
            "TwoMiddle",
            Array<Tuple<Duration, Duration>> {
                Tuple<Duration, Duration> {Duration::Minutes(1.0), Duration::Minutes(2.0)},
                Tuple<Duration, Duration> {Duration::Minutes(3.0), Duration::Minutes(5.0)}
            },
            Duration::Minutes(6.0),
            Array<Tuple<Duration, Duration>> {
                Tuple<Duration, Duration> {Duration::Minutes(1.0), Duration::Minutes(2.0)},
                Tuple<Duration, Duration> {Duration::Minutes(3.0), Duration::Minutes(5.0)}
            }
        },
        // Trailing maneuver with one beyond condition
        SolveTestParams {
            "TrailingWithBeyond",
            Array<Tuple<Duration, Duration>> {
                Tuple<Duration, Duration> {Duration::Minutes(5.0), Duration::Minutes(7.0)},
                Tuple<Duration, Duration> {Duration::Minutes(8.0), Duration::Minutes(9.0)}
            },
            Duration::Minutes(6.0),
            Array<Tuple<Duration, Duration>> {Tuple<Duration, Duration> {Duration::Minutes(5.0), Duration::Minutes(6.0)}
            }
        }
    ),
    [](const ::testing::TestParamInfo<SolveTestParams>& paramInfo)
    {
        return paramInfo.param.description;
    }
);

TEST_P(OpenSpaceToolkit_Astrodynamics_Trajectory_Segment_Solve_Parameterized, ManeuverScenarios)
{
    const auto params = GetParam();

    const NumericalSolver numericalSolver = {
        NumericalSolver::LogType::NoLog,
        NumericalSolver::StepperType::RungeKuttaFehlberg78,
        1.0,
        1.0e-12,
        1.0e-12,
    };

    VectorXd initialCoordinates(7);
    initialCoordinates << 7000000.0, 0.0, 0.0, 0.0, 7546.05329, 0.0, 200.0;
    const Instant referenceInstant = Instant::J2000();
    const State initialState = {referenceInstant, initialCoordinates, Frame::GCRF(), thrustCoordinateBrokerSPtr_};

    const Shared<InstantCondition> eventCondition = std::make_shared<InstantCondition>(
        InstantCondition::Criterion::AnyCrossing, referenceInstant + Duration::Minutes(6.0)
    );

    const Duration tolerance = Duration::Milliseconds(1.0);

    Array<Interval> guidanceLawIntervals = Array<Interval>::Empty();
    for (const auto& durationTuple : params.maneuverIntervals)
    {
        guidanceLawIntervals.add(Interval::Closed(
            referenceInstant + std::get<0>(durationTuple), referenceInstant + std::get<1>(durationTuple)
        ));
    }

    const Shared<Thruster> customThrusterDynamics =
        std::make_shared<Thruster>(defaultSatelliteSystem_, std::make_shared<CustomGuidanceLaw>(guidanceLawIntervals));

    Segment segment = Segment::Maneuver(
        "Maneuvering Segment with Custom Guidance Law",
        eventCondition,
        customThrusterDynamics,
        defaultDynamics_,
        numericalSolver
    );

    const Segment::Solution solution = segment.solve(initialState, Duration::Minutes(8.0));
    ASSERT_STATES_ARE_STRICTLY_MONOTONIC(solution.states);

    Array<Interval> expectedManeuverIntervals = Array<Interval>::Empty();
    for (const auto& durationTuple : params.expectedManeuverIntervals)
    {
        expectedManeuverIntervals.add(Interval::Closed(
            referenceInstant + std::get<0>(durationTuple), referenceInstant + std::get<1>(durationTuple)
        ));
    }

    ASSERT_FALSE(solution.states.isEmpty());
    EXPECT_TRUE(solution.states.getFirst().getInstant().isNear(initialState.getInstant(), tolerance));
    EXPECT_TRUE(solution.states.getLast().getInstant().isNear(
        initialState.getInstant() + params.expectedFinalDuration, tolerance
    ));
    EXPECT_TRUE(solution.conditionIsSatisfied);

    const Array<Maneuver> maneuvers = solution.extractManeuvers(defaultFrameSPtr_);
    EXPECT_EQ(maneuvers.getSize(), expectedManeuverIntervals.getSize());

    for (Size idx = 0; idx < expectedManeuverIntervals.getSize(); ++idx)
    {
        EXPECT_TRUE(expectedManeuverIntervals[idx].getStart().isNear(maneuvers[idx].getInterval().getStart(), tolerance)
        );
        EXPECT_TRUE(expectedManeuverIntervals[idx].getEnd().isNear(maneuvers[idx].getInterval().getEnd(), tolerance));
    }
}

TEST_F(OpenSpaceToolkit_Astrodynamics_Trajectory_Segment, GetManeuverConstraints)
{
    {
        const Segment::ManeuverConstraints constraints(
            Duration::Minutes(1.0),
            {{Duration::Minutes(10.0), Segment::MaximumManeuverDurationViolationStrategy::TruncateEnd}},
            Duration::Minutes(5.0)
        );

        const Segment maneuverSegment = Segment::Maneuver(
            defaultName_,
            defaultInstantCondition_,
            defaultThrusterDynamicsSPtr_,
            defaultDynamics_,
            defaultNumericalSolver_,
            constraints
        );

        const std::optional<Segment::ManeuverConstraints> retrievedConstraints =
            maneuverSegment.getManeuverConstraints();

        ASSERT_TRUE(retrievedConstraints.has_value());
        EXPECT_EQ(constraints.minimumDuration, retrievedConstraints->minimumDuration);
        EXPECT_EQ(
            constraints.maximumManeuverDurationAndStrategy, retrievedConstraints->maximumManeuverDurationAndStrategy
        );
        EXPECT_EQ(constraints.minimumSeparation, retrievedConstraints->minimumSeparation);
    }

    {
        const Segment maneuverSegment = Segment::Maneuver(
            defaultName_,
            defaultInstantCondition_,
            defaultThrusterDynamicsSPtr_,
            defaultDynamics_,
            defaultNumericalSolver_
        );

        EXPECT_FALSE(maneuverSegment.getManeuverConstraints().has_value());
    }
}

TEST_F(OpenSpaceToolkit_Astrodynamics_Trajectory_Segment, Solve_2)
{
    // Create a state with mass for maneuver testing
    VectorXd coordinatesWithMass(7);
    coordinatesWithMass << 7000000.0, 0.0, 0.0, 0.0, 7546.05329, 0.0, 200.0;
    const State stateWithMass = {
        Instant::DateTime(DateTime(2021, 3, 20, 12, 0, 0), Scale::UTC),
        coordinatesWithMass,
        Frame::GCRF(),
        thrustCoordinateBrokerSPtr_
    };

    // Use a shorter duration to avoid running out of fuel
    const Shared<RealCondition> eventCondition = std::make_shared<RealCondition>(
        RealCondition::DurationCondition(RealCondition::Criterion::StrictlyPositive, Duration::Seconds(30.0))
    );

    // Test basic solve with no last maneuver interval
    {
        const Segment::ManeuverConstraints constraints;  // Empty constraints

        const Segment maneuverSegment = Segment::Maneuver(
            defaultName_,
            eventCondition,
            defaultThrusterDynamicsSPtr_,
            defaultDynamics_,
            defaultNumericalSolver_,
            constraints
        );

        const Segment::Solution solution = maneuverSegment.solve(stateWithMass);

        ASSERT_STATES_ARE_STRICTLY_MONOTONIC(solution.states);
        EXPECT_TRUE(solution.states.getSize() > 0);
    }

    // Test solve with specified maximum propagation duration
    {
        const Segment::ManeuverConstraints constraints;

        const Segment maneuverSegment = Segment::Maneuver(
            defaultName_,
            eventCondition,
            defaultThrusterDynamicsSPtr_,
            defaultDynamics_,
            defaultNumericalSolver_,
            constraints
        );

        const Segment::Solution solution = maneuverSegment.solve(stateWithMass, Duration::Minutes(5.0));

        ASSERT_STATES_ARE_STRICTLY_MONOTONIC(solution.states);
        EXPECT_TRUE(solution.states.getSize() > 0);
    }

    // Test solve with last maneuver interval
    {
        const Segment::ManeuverConstraints constraints;  // Empty constraints

        const Segment maneuverSegment = Segment::Maneuver(
            defaultName_,
            eventCondition,
            defaultThrusterDynamicsSPtr_,
            defaultDynamics_,
            defaultNumericalSolver_,
            constraints
        );

        const Interval previousManeuverInterval =
            Interval::Closed(stateWithMass.getInstant() - Duration::Minutes(10.0), stateWithMass.getInstant());

        const Segment::Solution solution =
            maneuverSegment.solve(stateWithMass, Duration::Days(1.0), {previousManeuverInterval});

        ASSERT_STATES_ARE_STRICTLY_MONOTONIC(solution.states);
        EXPECT_TRUE(solution.states.getSize() > 0);
    }
}

TEST_F(OpenSpaceToolkit_Astrodynamics_Trajectory_Segment, Print)
{
    testing::internal::CaptureStdout();

    EXPECT_NO_THROW(defaultCoastSegment_.print(std::cout, true));
    EXPECT_NO_THROW(defaultCoastSegment_.print(std::cout, false));
    EXPECT_FALSE(testing::internal::GetCapturedStdout().empty());
}

TEST_F(OpenSpaceToolkit_Astrodynamics_Trajectory_Segment, Solve_ManeuverSegment_WithoutConstraints)
{
    const Segment maneuverSegment = Segment::Maneuver(
        defaultName_, defaultDurationCondition_, defaultThrusterDynamicsSPtr_, defaultDynamics_, defaultNumericalSolver_
    );

    const Segment::Solution solution = maneuverSegment.solve(initialStateWithMass_, Duration::Minutes(5.0));

    ASSERT_STATES_ARE_STRICTLY_MONOTONIC(solution.states);
    EXPECT_TRUE(solution.conditionIsSatisfied);
    EXPECT_TRUE(solution.states.getSize() > 0);
    EXPECT_TRUE(solution.extractManeuvers(defaultFrameSPtr_).getSize() > 0);
}

TEST_F(OpenSpaceToolkit_Astrodynamics_Trajectory_Segment, Solve_MaximumInstantReachedBeforeLoop)
{
    const Segment::ManeuverConstraints constraints(
        Duration::Minutes(1.0),
        {{Duration::Minutes(10.0), Segment::MaximumManeuverDurationViolationStrategy::Fail}},
        Duration::Minutes(5.0)
    );

    const Segment maneuverSegment = Segment::Maneuver(
        defaultName_,
        defaultDurationCondition_,
        defaultThrusterDynamicsSPtr_,
        defaultDynamics_,
        defaultNumericalSolver_,
        constraints
    );

    // Maximum propagation duration is zero, so loop should never execute
    const Segment::Solution solution = maneuverSegment.solve(initialStateWithMass_, Duration::Zero());

    ASSERT_STATES_ARE_STRICTLY_MONOTONIC(solution.states);
    EXPECT_FALSE(solution.conditionIsSatisfied);
    EXPECT_EQ(1, solution.states.getSize());
    EXPECT_EQ(initialStateWithMass_, solution.states.getFirst());
}

TEST_F(OpenSpaceToolkit_Astrodynamics_Trajectory_Segment, Solve_ConditionSatisfiedBeforeLoop)
{
    const Segment::ManeuverConstraints constraints(
        Duration::Minutes(1.0),
        {{Duration::Minutes(10.0), Segment::MaximumManeuverDurationViolationStrategy::Fail}},
        Duration::Minutes(5.0)
    );

    // Create event condition that is already satisfied at initial state
    const Shared<RealCondition> satisfiedCondition = std::make_shared<RealCondition>(
        RealCondition::DurationCondition(RealCondition::Criterion::StrictlyPositive, Duration::Seconds(-1.0))
    );

    const Segment maneuverSegment = Segment::Maneuver(
        defaultName_,
        satisfiedCondition,
        defaultThrusterDynamicsSPtr_,
        defaultDynamics_,
        defaultNumericalSolver_,
        constraints
    );

    const Segment::Solution solution = maneuverSegment.solve(initialStateWithMass_, Duration::Minutes(5.0));

    ASSERT_STATES_ARE_STRICTLY_MONOTONIC(solution.states);
    EXPECT_TRUE(solution.conditionIsSatisfied);
    EXPECT_EQ(1, solution.states.getSize());
    EXPECT_EQ(initialStateWithMass_, solution.states.getFirst());
}

TEST_F(OpenSpaceToolkit_Astrodynamics_Trajectory_Segment, Solve_PreviousManeuverIntervalNotDefined)
{
    const Segment::ManeuverConstraints constraints(
        std::nullopt,
        std::nullopt,
        // Minimum separation defined
        Duration::Minutes(5.0)
    );

    const Segment maneuverSegment = Segment::Maneuver(
        defaultName_,
        defaultDurationCondition_,
        defaultThrusterDynamicsSPtr_,
        defaultDynamics_,
        defaultNumericalSolver_,
        constraints
    );

    // Last maneuver interval is undefined (first maneuver)
    const Segment::Solution solution = maneuverSegment.solve(initialStateWithMass_, Duration::Minutes(30.0));

    ASSERT_STATES_ARE_STRICTLY_MONOTONIC(solution.states);
    EXPECT_TRUE(solution.states.getSize() > 0);
    EXPECT_TRUE(solution.extractManeuvers(defaultFrameSPtr_).getSize() > 0);
}

TEST_F(OpenSpaceToolkit_Astrodynamics_Trajectory_Segment, Solve_MinimumSeparationRequired_CoastAdded)
{
    const Segment::ManeuverConstraints constraints(
        std::nullopt,
        std::nullopt,
        // Minimum separation defined
        Duration::Minutes(1.0)
    );

    const Segment maneuverSegment = Segment::Maneuver(
        defaultName_,
        defaultDurationCondition_,
        defaultThrusterDynamicsSPtr_,
        defaultDynamics_,
        defaultNumericalSolver_,
        constraints
    );

    // Last maneuver ended just before current time, so we need to coast
    const Interval previousManeuverInterval = Interval::Closed(
        initialStateWithMass_.getInstant() - Duration::Minutes(10.0),
        initialStateWithMass_.getInstant() - Duration::Seconds(1.0)
    );

    const Segment::Solution solution =
        maneuverSegment.solve(initialStateWithMass_, Duration::Minutes(30.0), {previousManeuverInterval});

    // Should have coasted to meet minimum separation
    ASSERT_STATES_ARE_STRICTLY_MONOTONIC(solution.states);
    EXPECT_TRUE(solution.states.getSize() > 1);
    EXPECT_EQ(initialStateWithMass_, solution.states.getFirst());  // First state should be unchanged
    const Instant expectedSeparationInstant = previousManeuverInterval.getEnd() + constraints.minimumSeparation.value();
    const Array<Maneuver> maneuvers = solution.extractManeuvers(defaultFrameSPtr_);
    EXPECT_GT(maneuvers.getSize(), 0);
    EXPECT_TRUE(maneuvers[0].getInterval().getStart().isNear(expectedSeparationInstant, 1e-3));
}

TEST_F(OpenSpaceToolkit_Astrodynamics_Trajectory_Segment, Solve_MinimumSeparationRequired_ConditionSatisfiedDuringCoast)
{
    const Segment::ManeuverConstraints constraints(std::nullopt, std::nullopt, Duration::Minutes(5.0));

    // Event condition that will be satisfied during coast
    const Shared<RealCondition> eventCondition = std::make_shared<RealCondition>(
        RealCondition::DurationCondition(RealCondition::Criterion::StrictlyPositive, Duration::Minutes(2.0))
    );

    const Segment maneuverSegment = Segment::Maneuver(
        defaultName_,
        eventCondition,
        defaultThrusterDynamicsSPtr_,
        defaultDynamics_,
        defaultNumericalSolver_,
        constraints
    );

    const Interval previousManeuverInterval = Interval::Closed(
        initialStateWithMass_.getInstant() - Duration::Minutes(10.0),
        initialStateWithMass_.getInstant() - Duration::Seconds(1.0)
    );

    const Segment::Solution solution =
        maneuverSegment.solve(initialStateWithMass_, Duration::Minutes(30.0), {previousManeuverInterval});

    ASSERT_STATES_ARE_STRICTLY_MONOTONIC(solution.states);
    EXPECT_TRUE(solution.conditionIsSatisfied);
    EXPECT_EQ(solution.extractManeuvers(defaultFrameSPtr_).getSize(), 0);
}

TEST_F(OpenSpaceToolkit_Astrodynamics_Trajectory_Segment, Solve_MinimumSeparationRequired_PastMinimumSeparationTarget)
{
    const Segment::ManeuverConstraints constraints(std::nullopt, std::nullopt, Duration::Minutes(5.0));

    const Shared<RealCondition> durationCondition = std::make_shared<RealCondition>(
        RealCondition::DurationCondition(RealCondition::Criterion::StrictlyPositive, Duration::Minutes(30.0))
    );

    const Segment maneuverSegment = Segment::Maneuver(
        defaultName_,
        durationCondition,
        defaultThrusterDynamicsSPtr_,
        defaultDynamics_,
        defaultNumericalSolver_,
        constraints
    );

    // Last maneuver ended far enough in the past that we're already past minimum separation
    const Interval previousManeuverInterval = Interval::Closed(
        initialStateWithMass_.getInstant() - Duration::Minutes(20.0),
        initialStateWithMass_.getInstant() - Duration::Minutes(10.0)
    );

    const Segment::Solution solution =
        maneuverSegment.solve(initialStateWithMass_, Duration::Minutes(30.0), {previousManeuverInterval});

    // Should proceed directly to maneuver solving without coast
    ASSERT_STATES_ARE_STRICTLY_MONOTONIC(solution.states);
    EXPECT_TRUE(solution.states.getSize() > 0);
    const Array<Maneuver> maneuvers = solution.extractManeuvers(defaultFrameSPtr_);
    EXPECT_GT(maneuvers.getSize(), 0);
    EXPECT_TRUE(initialStateWithMass_.getInstant().isNear(maneuvers[0].getInterval().getStart(), 1e-3));
}

TEST_F(OpenSpaceToolkit_Astrodynamics_Trajectory_Segment, Solve_NoManeuversFound)
{
    const Segment::ManeuverConstraints constraints;

    const Shared<RealCondition> durationCondition = std::make_shared<RealCondition>(
        RealCondition::DurationCondition(RealCondition::Criterion::StrictlyPositive, Duration::Minutes(60.0))
    );

    // Use guidance law that produces no maneuvers (empty intervals)
    const Shared<Thruster> customThrusterDynamics = std::make_shared<Thruster>(
        defaultSatelliteSystem_, std::make_shared<CustomGuidanceLaw>(Array<Interval>::Empty())
    );

    const Segment maneuverSegment = Segment::Maneuver(
        defaultName_, durationCondition, customThrusterDynamics, defaultDynamics_, defaultNumericalSolver_, constraints
    );

    const Segment::Solution solution = maneuverSegment.solve(initialStateWithMass_, Duration::Minutes(5.0));

    const Array<Maneuver> maneuvers = solution.extractManeuvers(defaultFrameSPtr_);

    ASSERT_STATES_ARE_STRICTLY_MONOTONIC(solution.states);
    EXPECT_EQ(0, maneuvers.getSize());
    EXPECT_TRUE(solution.states.getSize() > 0);
}

TEST_F(OpenSpaceToolkit_Astrodynamics_Trajectory_Segment, Solve_ManeuverDurationMeetsMinimum)
{
    const Segment::ManeuverConstraints constraints(
        // Minimum duration defined
        Duration::Minutes(1.0)
    );

    const Shared<RealCondition> durationCondition = std::make_shared<RealCondition>(
        RealCondition::DurationCondition(RealCondition::Criterion::StrictlyPositive, Duration::Minutes(2.0))
    );

    const Segment maneuverSegment = Segment::Maneuver(
        defaultName_,
        durationCondition,
        defaultThrusterDynamicsSPtr_,
        defaultDynamics_,
        defaultNumericalSolver_,
        constraints
    );

    const Segment::Solution solution = maneuverSegment.solve(initialStateWithMass_, Duration::Minutes(5.0));

    const Array<Maneuver> maneuvers = solution.extractManeuvers(defaultFrameSPtr_);

    ASSERT_STATES_ARE_STRICTLY_MONOTONIC(solution.states);
    EXPECT_GT(maneuvers.getSize(), 0);
    EXPECT_TRUE(initialStateWithMass_.getInstant().isNear(maneuvers[0].getInterval().getStart(), 1e-3));
}

TEST_F(
    OpenSpaceToolkit_Astrodynamics_Trajectory_Segment, Solve_ManeuverDurationBelowMinimum_ConditionSatisfiedDuringCoast
)
{
    const Segment::ManeuverConstraints constraints(
        // Minimum duration (large, so short maneuvers will be rejected)
        Duration::Minutes(10.0)
    );

    // Event condition that will be satisfied during coast
    const Shared<RealCondition> eventCondition = std::make_shared<RealCondition>(
        RealCondition::DurationCondition(RealCondition::Criterion::StrictlyPositive, Duration::Minutes(5.0))
    );

    const Segment maneuverSegment = Segment::Maneuver(
        defaultName_,
        eventCondition,
        defaultThrusterDynamicsSPtr_,
        defaultDynamics_,
        defaultNumericalSolver_,
        constraints
    );

    const Segment::Solution solution = maneuverSegment.solve(initialStateWithMass_, Duration::Minutes(15.0));

    ASSERT_STATES_ARE_STRICTLY_MONOTONIC(solution.states);
    EXPECT_TRUE(solution.conditionIsSatisfied);
    EXPECT_EQ(solution.extractManeuvers(defaultFrameSPtr_).getSize(), 0);
}

TEST_F(
    OpenSpaceToolkit_Astrodynamics_Trajectory_Segment, Solve_ManeuverDurationBelowMinimum_ConditionSatisfiedWithManeuver
)
{
    const Segment::ManeuverConstraints constraints(
        // Minimum duration (large, so short maneuvers will be rejected)
        Duration::Minutes(10.0)
    );

    const Shared<RealCondition> durationCondition = std::make_shared<RealCondition>(
        RealCondition::DurationCondition(RealCondition::Criterion::StrictlyPositive, Duration::Minutes(30.0))
    );

    const Array<Interval> guidanceLawIntervals = {
        Interval::Closed(
            initialStateWithMass_.getInstant() + Duration::Minutes(5.0),
            initialStateWithMass_.getInstant() + Duration::Minutes(10.0)
        ),
        Interval::Closed(
            initialStateWithMass_.getInstant() + Duration::Minutes(15.0),
            initialStateWithMass_.getInstant() + Duration::Minutes(30.0)
        ),
    };

    const Shared<Thruster> customThrusterDynamics =
        std::make_shared<Thruster>(defaultSatelliteSystem_, std::make_shared<CustomGuidanceLaw>(guidanceLawIntervals));

    const Segment maneuverSegment = Segment::Maneuver(
        defaultName_, durationCondition, customThrusterDynamics, defaultDynamics_, defaultNumericalSolver_, constraints
    );

    const Segment::Solution solution = maneuverSegment.solve(initialStateWithMass_, Duration::Minutes(35.0));
    ASSERT_STATES_ARE_STRICTLY_MONOTONIC(solution.states);

    // first maneuver will be skipped due to minimum duration constraint
    const Array<Maneuver> maneuvers = solution.extractManeuvers(defaultFrameSPtr_);
    EXPECT_EQ(maneuvers.getSize(), 1);
    EXPECT_DURATIONS_ALMOST_EQUAL(
        maneuvers.getFirst().getInterval().getDuration(), Duration::Minutes(15.0), Duration::Seconds(1e-1)
    );
}

TEST_F(OpenSpaceToolkit_Astrodynamics_Trajectory_Segment, Solve_ManeuverDurationBelowMaximum)
{
    const Segment::ManeuverConstraints constraints(
        std::nullopt,
        {{Duration::Minutes(20.0), Segment::MaximumManeuverDurationViolationStrategy::Center}},
        Duration::Seconds(10.0)
    );

    const Shared<RealCondition> durationCondition = std::make_shared<RealCondition>(
        RealCondition::DurationCondition(RealCondition::Criterion::StrictlyPositive, Duration::Minutes(30.0))
    );

    const Segment maneuverSegment = Segment::Maneuver(
        defaultName_,
        durationCondition,
        defaultThrusterDynamicsSPtr_,
        defaultDynamics_,
        defaultNumericalSolver_,
        constraints
    );

    const Segment::Solution solution = maneuverSegment.solve(initialStateWithMass_, Duration::Minutes(30.0));

    ASSERT_STATES_ARE_STRICTLY_MONOTONIC(solution.states);

    const Array<Maneuver> maneuvers = solution.extractManeuvers(defaultFrameSPtr_);
    EXPECT_GT(maneuvers.getSize(), 0);
    for (const Maneuver& maneuver : maneuvers)
    {
        EXPECT_LE(maneuver.getInterval().getDuration(), constraints.maximumManeuverDurationAndStrategy->first);
    }
}

TEST_F(OpenSpaceToolkit_Astrodynamics_Trajectory_Segment, Solve_ManeuverDurationExceedsMaximum_FailStrategy)
{
    const Segment::ManeuverConstraints constraints(
        std::nullopt,
        // Very small maximum duration
        {{Duration::Seconds(1.0), Segment::MaximumManeuverDurationViolationStrategy::Fail}},
        Duration::Seconds(1.0)
    );

    const Shared<RealCondition> durationCondition = std::make_shared<RealCondition>(
        RealCondition::DurationCondition(RealCondition::Criterion::StrictlyPositive, Duration::Minutes(30.0))
    );

    const Segment maneuverSegment = Segment::Maneuver(
        defaultName_,
        durationCondition,
        defaultThrusterDynamicsSPtr_,
        defaultDynamics_,
        defaultNumericalSolver_,
        constraints
    );

    EXPECT_THROW(
        {
            try
            {
                const Segment::Solution solution =
                    maneuverSegment.solve(initialStateWithMass_, Duration::Minutes(30.0));
            }
            catch (const ostk::core::error::RuntimeError& e)
            {
                EXPECT_NE(e.getMessage().find("exceeds maximum maneuver duration"), std::string::npos);
                throw;
            }
        },
        ostk::core::error::RuntimeError
    );
}

TEST_F(
    OpenSpaceToolkit_Astrodynamics_Trajectory_Segment,
    Solve_ManeuverDurationExceedsMaximum_SkipStrategy_ConditionSatisfied
)
{
    const Segment::ManeuverConstraints constraints(
        std::nullopt,
        // Very small maximum duration
        {{Duration::Seconds(1.0), Segment::MaximumManeuverDurationViolationStrategy::Skip}},
        Duration::Seconds(1.0)
    );

    // Event condition that will be satisfied during coast
    const Shared<RealCondition> eventCondition = std::make_shared<RealCondition>(
        RealCondition::DurationCondition(RealCondition::Criterion::StrictlyPositive, Duration::Minutes(5.0))
    );

    const Segment maneuverSegment = Segment::Maneuver(
        defaultName_,
        eventCondition,
        defaultThrusterDynamicsSPtr_,
        defaultDynamics_,
        defaultNumericalSolver_,
        constraints
    );

    const Segment::Solution solution = maneuverSegment.solve(initialStateWithMass_, Duration::Minutes(30.0));

    EXPECT_TRUE(solution.conditionIsSatisfied);
    ASSERT_STATES_ARE_STRICTLY_MONOTONIC(solution.states);
    EXPECT_EQ(solution.extractManeuvers(defaultFrameSPtr_).getSize(), 0);
}

TEST_F(
    OpenSpaceToolkit_Astrodynamics_Trajectory_Segment,
    Solve_ManeuverDurationExceedsMaximum_TruncateEndStrategy_ConditionSatisfied
)
{
    const Segment::ManeuverConstraints constraints(
        std::nullopt,
        // Maximum duration
        {{Duration::Minutes(5.0), Segment::MaximumManeuverDurationViolationStrategy::TruncateEnd}},
        Duration::Seconds(1.0)
    );

    // Event condition that will be satisfied during sliced maneuver
    const Shared<RealCondition> eventCondition = std::make_shared<RealCondition>(
        RealCondition::DurationCondition(RealCondition::Criterion::StrictlyPositive, Duration::Minutes(3.0))
    );

    const Segment maneuverSegment = Segment::Maneuver(
        defaultName_,
        eventCondition,
        defaultThrusterDynamicsSPtr_,
        defaultDynamics_,
        defaultNumericalSolver_,
        constraints
    );

    const Segment::Solution solution = maneuverSegment.solve(initialStateWithMass_, Duration::Minutes(30.0));

    EXPECT_TRUE(solution.conditionIsSatisfied);
    ASSERT_STATES_ARE_STRICTLY_MONOTONIC(solution.states);

    const Array<Maneuver> maneuvers = solution.extractManeuvers(defaultFrameSPtr_);

    EXPECT_EQ(maneuvers.getSize(), 1);
    EXPECT_INTERVALS_ALMOST_EQUAL(
        maneuvers[0].getInterval(),
        Interval::Closed(
            initialStateWithMass_.getInstant(), initialStateWithMass_.getInstant() + Duration::Minutes(3.0)
        ),
        Duration::Nanoseconds(10.0)
    );
}

TEST_F(
    OpenSpaceToolkit_Astrodynamics_Trajectory_Segment,
    Solve_ManeuverDurationExceedsMaximum_TruncateEndStrategy_Behaviour
)
{
    const Segment::ManeuverConstraints constraints(
        std::nullopt,
        // Maximum duration
        {{Duration::Minutes(5.0), Segment::MaximumManeuverDurationViolationStrategy::TruncateEnd}},
        Duration::Seconds(10.0)
    );

    const Duration maximumDuration = Duration::Minutes(30.0);

    const Shared<RealCondition> durationCondition = std::make_shared<RealCondition>(
        RealCondition::DurationCondition(RealCondition::Criterion::StrictlyPositive, maximumDuration)
    );

    const Segment maneuverSegment = Segment::Maneuver(
        defaultName_,
        durationCondition,
        defaultThrusterDynamicsSPtr_,
        defaultDynamics_,
        defaultNumericalSolver_,
        constraints
    );

    const Segment::Solution solution = maneuverSegment.solve(initialStateWithMass_, Duration::Minutes(35.0));

    EXPECT_TRUE(solution.conditionIsSatisfied);
    ASSERT_STATES_ARE_STRICTLY_MONOTONIC(solution.states);

    const Array<Maneuver> maneuvers = solution.extractManeuvers(defaultFrameSPtr_);

    EXPECT_EQ(maneuvers.getSize(), 1);

    // Candidate:   0--------------15-----------------30
    // Maneuver 1   0----5

    const Array<Interval> expectedManeuverIntervals = Array<Interval> {Interval::Closed(
        initialStateWithMass_.getInstant(), initialStateWithMass_.getInstant() + Duration::Minutes(5.0)
    )};

    for (const auto& [maneuver, expectedManeuverInterval] : Zip(maneuvers, expectedManeuverIntervals))
    {
        EXPECT_INTERVALS_ALMOST_EQUAL(maneuver.getInterval(), expectedManeuverInterval, Duration::Nanoseconds(10.0));
    }
}

TEST_F(
    OpenSpaceToolkit_Astrodynamics_Trajectory_Segment,
    Solve_ManeuverDurationExceedsMaximum_TruncateStartStrategy_ConditionSatisfied
)
{
    const Segment::ManeuverConstraints constraints(
        std::nullopt,
        // Maximum duration
        {{Duration::Minutes(5.0), Segment::MaximumManeuverDurationViolationStrategy::TruncateStart}},
        Duration::Seconds(1.0)
    );

    // Event condition that will be satisfied during sliced maneuver
    const Shared<RealCondition> eventCondition = std::make_shared<RealCondition>(
        RealCondition::DurationCondition(RealCondition::Criterion::StrictlyPositive, Duration::Minutes(3.0))
    );

    const Segment maneuverSegment = Segment::Maneuver(
        defaultName_,
        eventCondition,
        defaultThrusterDynamicsSPtr_,
        defaultDynamics_,
        defaultNumericalSolver_,
        constraints
    );

    const Segment::Solution solution = maneuverSegment.solve(initialStateWithMass_, Duration::Minutes(30.0));

    EXPECT_TRUE(solution.conditionIsSatisfied);
    ASSERT_STATES_ARE_STRICTLY_MONOTONIC(solution.states);

    const Array<Maneuver> maneuvers = solution.extractManeuvers(defaultFrameSPtr_);

    EXPECT_EQ(maneuvers.getSize(), 1);
    EXPECT_INTERVALS_ALMOST_EQUAL(
        maneuvers[0].getInterval(),
        Interval::Closed(
            initialStateWithMass_.getInstant(), initialStateWithMass_.getInstant() + Duration::Minutes(3.0)
        ),
        Duration::Nanoseconds(10.0)
    );
}

TEST_F(
    OpenSpaceToolkit_Astrodynamics_Trajectory_Segment,
    Solve_ManeuverDurationExceedsMaximum_TruncateStartStrategy_Behaviour
)
{
    const Segment::ManeuverConstraints constraints(
        std::nullopt,
        // Maximum duration
        {{Duration::Minutes(5.0), Segment::MaximumManeuverDurationViolationStrategy::TruncateStart}},
        Duration::Seconds(10.0)
    );

    const Shared<RealCondition> durationCondition = std::make_shared<RealCondition>(
        RealCondition::DurationCondition(RealCondition::Criterion::StrictlyPositive, Duration::Minutes(30.0))
    );

    const Segment maneuverSegment = Segment::Maneuver(
        defaultName_,
        durationCondition,
        defaultThrusterDynamicsSPtr_,
        defaultDynamics_,
        defaultNumericalSolver_,
        constraints
    );

    const Segment::Solution solution = maneuverSegment.solve(initialStateWithMass_, Duration::Minutes(35.0));

    EXPECT_TRUE(solution.conditionIsSatisfied);
    ASSERT_STATES_ARE_STRICTLY_MONOTONIC(solution.states);

    const Array<Maneuver> maneuvers = solution.extractManeuvers(defaultFrameSPtr_);

    EXPECT_EQ(maneuvers.getSize(), 1);

    // Candidate:   0--------------15-----------------30
    // Maneuver 1                               25----30

    const Array<Interval> expectedManeuverIntervals = Array<Interval> {Interval::Closed(
        initialStateWithMass_.getInstant() + Duration::Minutes(25.0),
        initialStateWithMass_.getInstant() + Duration::Minutes(30.0)
    )};

    for (const auto& [maneuver, expectedManeuverInterval] : Zip(maneuvers, expectedManeuverIntervals))
    {
        EXPECT_INTERVALS_ALMOST_EQUAL(maneuver.getInterval(), expectedManeuverInterval, Duration::Nanoseconds(10.0));
    }
}

TEST_F(
    OpenSpaceToolkit_Astrodynamics_Trajectory_Segment,
    Solve_ManeuverDurationExceedsMaximum_CenterStrategy_ConditionSatisfied
)
{
    const Segment::ManeuverConstraints constraints(
        std::nullopt,
        // Maximum duration
        {{Duration::Minutes(5.0), Segment::MaximumManeuverDurationViolationStrategy::Center}},
        Duration::Seconds(10.0)
    );

    // Event condition that will be satisfied during centered maneuver
    const Shared<RealCondition> eventCondition = std::make_shared<RealCondition>(
        RealCondition::DurationCondition(RealCondition::Criterion::StrictlyPositive, Duration::Minutes(3.0))
    );

    const Segment maneuverSegment = Segment::Maneuver(
        defaultName_,
        eventCondition,
        defaultThrusterDynamicsSPtr_,
        defaultDynamics_,
        defaultNumericalSolver_,
        constraints
    );

    const Segment::Solution solution = maneuverSegment.solve(initialStateWithMass_, Duration::Minutes(30.0));

    EXPECT_TRUE(solution.conditionIsSatisfied);
    ASSERT_STATES_ARE_STRICTLY_MONOTONIC(solution.states);

    const Array<Maneuver> maneuvers = solution.extractManeuvers(defaultFrameSPtr_);

    EXPECT_EQ(maneuvers.getSize(), 1);
    EXPECT_INTERVALS_ALMOST_EQUAL(
        maneuvers[0].getInterval(),
        Interval::Closed(
            initialStateWithMass_.getInstant(), initialStateWithMass_.getInstant() + Duration::Minutes(3.0)
        ),
        Duration::Nanoseconds(10.0)
    );
}

TEST_F(OpenSpaceToolkit_Astrodynamics_Trajectory_Segment, Solve_ManeuverDurationExceedsMaximum_CenterStrategy_Behaviour)
{
    const Segment::ManeuverConstraints constraints(
        std::nullopt,
        // Maximum duration
        {{Duration::Minutes(5.0), Segment::MaximumManeuverDurationViolationStrategy::Center}},
        Duration::Seconds(10.0)
    );

    const Shared<RealCondition> durationCondition = std::make_shared<RealCondition>(
        RealCondition::DurationCondition(RealCondition::Criterion::StrictlyPositive, Duration::Minutes(30.0))
    );

    const Segment maneuverSegment = Segment::Maneuver(
        defaultName_,
        durationCondition,
        defaultThrusterDynamicsSPtr_,
        defaultDynamics_,
        defaultNumericalSolver_,
        constraints
    );

    const Segment::Solution solution = maneuverSegment.solve(initialStateWithMass_, Duration::Minutes(30.0));

    EXPECT_TRUE(solution.conditionIsSatisfied);
    ASSERT_STATES_ARE_STRICTLY_MONOTONIC(solution.states);

    const Array<Maneuver> maneuvers = solution.extractManeuvers(defaultFrameSPtr_);

    EXPECT_EQ(maneuvers.getSize(), 1);

    // Candidate:   0--------------15-----------------30
    // Maneuver 1            12.5------17.5

    const Array<Interval> expectedManeuverIntervals = Array<Interval> {Interval::Closed(
        initialStateWithMass_.getInstant() + Duration::Minutes(12.5),
        initialStateWithMass_.getInstant() + Duration::Minutes(17.5)
    )};

    for (const auto& [maneuver, expectedManeuverInterval] : Zip(maneuvers, expectedManeuverIntervals))
    {
        EXPECT_INTERVALS_ALMOST_EQUAL(maneuver.getInterval(), expectedManeuverInterval, Duration::Nanoseconds(10));
    }
}

TEST_F(
    OpenSpaceToolkit_Astrodynamics_Trajectory_Segment,
    Solve_ManeuverDurationExceedsMaximum_ChunkStrategy_ConditionSatisfied
)
{
    const Segment::ManeuverConstraints constraints(
        std::nullopt,
        // Maximum duration
        {{Duration::Minutes(5.0), Segment::MaximumManeuverDurationViolationStrategy::Chunk}},
        Duration::Seconds(1.0)
    );

    // Event condition that will be satisfied during sliced maneuver
    const Shared<RealCondition> eventCondition = std::make_shared<RealCondition>(
        RealCondition::DurationCondition(RealCondition::Criterion::StrictlyPositive, Duration::Minutes(3.0))
    );

    const Segment maneuverSegment = Segment::Maneuver(
        defaultName_,
        eventCondition,
        defaultThrusterDynamicsSPtr_,
        defaultDynamics_,
        defaultNumericalSolver_,
        constraints
    );

    const Segment::Solution solution = maneuverSegment.solve(initialStateWithMass_, Duration::Minutes(30.0));

    EXPECT_TRUE(solution.conditionIsSatisfied);
    ASSERT_STATES_ARE_STRICTLY_MONOTONIC(solution.states);

    const Array<Maneuver> maneuvers = solution.extractManeuvers(defaultFrameSPtr_);

    EXPECT_EQ(maneuvers.getSize(), 1);
    EXPECT_INTERVALS_ALMOST_EQUAL(
        maneuvers[0].getInterval(),
        Interval::Closed(
            initialStateWithMass_.getInstant(), initialStateWithMass_.getInstant() + Duration::Minutes(3.0)
        ),
        Duration::Nanoseconds(10.0)
    );
}

TEST_F(OpenSpaceToolkit_Astrodynamics_Trajectory_Segment, Solve_ManeuverDurationExceedsMaximum_ChunkStrategy_Behaviour)
{
    const Segment::ManeuverConstraints constraints(
        std::nullopt,
        // Maximum duration
        {{Duration::Minutes(5.0), Segment::MaximumManeuverDurationViolationStrategy::Chunk}},
        Duration::Seconds(10.0)
    );

    const Duration maximumDuration = Duration::Minutes(30.0);

    const Shared<RealCondition> durationCondition = std::make_shared<RealCondition>(
        RealCondition::DurationCondition(RealCondition::Criterion::StrictlyPositive, maximumDuration)
    );

    const Segment maneuverSegment = Segment::Maneuver(
        defaultName_,
        durationCondition,
        defaultThrusterDynamicsSPtr_,
        defaultDynamics_,
        defaultNumericalSolver_,
        constraints
    );

    const Segment::Solution solution = maneuverSegment.solve(initialStateWithMass_, Duration::Minutes(35.0));

    EXPECT_TRUE(solution.conditionIsSatisfied);
    ASSERT_STATES_ARE_STRICTLY_MONOTONIC(solution.states);

    const Array<Maneuver> maneuvers = solution.extractManeuvers(defaultFrameSPtr_);

    EXPECT_EQ(maneuvers.getSize(), 6);

    // Candidate:   0-------------------------15----------------------------30
    // Maneuver 1   0----5
    // Maneuver 2          5.1--10.1
    // Maneuver 3                    10.2--15.2
    // Maneuver 4                               15.3--20.3
    // Maneuver 5                                          20.4--25.4
    // Maneuver 6                                                     25.5--30.0

    const Array<Interval> expectedManeuverIntervals = {
        Interval::Closed(
            initialStateWithMass_.getInstant(), initialStateWithMass_.getInstant() + Duration::Minutes(5.0)
        ),
        Interval::Closed(
            initialStateWithMass_.getInstant() + Duration::Minutes(5.0) + Duration::Seconds(10.0),
            initialStateWithMass_.getInstant() + Duration::Minutes(10.0) + Duration::Seconds(10.0)
        ),
        Interval::Closed(
            initialStateWithMass_.getInstant() + Duration::Minutes(10.0) + Duration::Seconds(20.0),
            initialStateWithMass_.getInstant() + Duration::Minutes(15.0) + Duration::Seconds(20.0)
        ),
        Interval::Closed(
            initialStateWithMass_.getInstant() + Duration::Minutes(15.0) + Duration::Seconds(30.0),
            initialStateWithMass_.getInstant() + Duration::Minutes(20.0) + Duration::Seconds(30.0)
        ),
        Interval::Closed(
            initialStateWithMass_.getInstant() + Duration::Minutes(20.0) + Duration::Seconds(40.0),
            initialStateWithMass_.getInstant() + Duration::Minutes(25.0) + Duration::Seconds(40.0)
        ),
        Interval::Closed(
            initialStateWithMass_.getInstant() + Duration::Minutes(25.0) + Duration::Seconds(50.0),
            initialStateWithMass_.getInstant() + Duration::Minutes(30.0)
        ),
    };

    for (const auto& [maneuver, expectedManeuverInterval] : Zip(maneuvers, expectedManeuverIntervals))
    {
        EXPECT_INTERVALS_ALMOST_EQUAL(maneuver.getInterval(), expectedManeuverInterval, Duration::Nanoseconds(10.0));
    }
}

struct SolveMaximumManeuverDutyCycleParams
{
    String title;
    std::optional<Duration> maximumManeuverDuration;
    Segment::MaximumManeuverDurationViolationStrategy maximumManeuverDurationViolationStrategy;
    Pair<Duration, Duration> maximumManeuverDutyCycle;
    Array<Pair<Duration, Duration>> previousManeuverIntervals;
    Array<Pair<Duration, Duration>> expectedManeuverIntervals;
};

class OpenSpaceToolkit_Astrodynamics_Trajectory_Segment_Solve_MaximumManeuverDutyCycle_Parameterized
    : public OpenSpaceToolkit_Astrodynamics_Trajectory_Segment,
      public ::testing::WithParamInterface<SolveMaximumManeuverDutyCycleParams>
{
};

INSTANTIATE_TEST_SUITE_P(
    SolveMaximumManeuverDutyCycle,
    OpenSpaceToolkit_Astrodynamics_Trajectory_Segment_Solve_MaximumManeuverDutyCycle_Parameterized,
    ::testing::Values(
        // Fail Strategy
        SolveMaximumManeuverDutyCycleParams {
            "NoPreviousManeuvers_FailStrategy_WithinDutyCyle",
            std::nullopt,
            Segment::MaximumManeuverDurationViolationStrategy::Fail,
            Pair<Duration, Duration>(Duration::Minutes(40.0), Duration::Minutes(100.0)),
            Array<Pair<Duration, Duration>> {},
            Array<Pair<Duration, Duration>> {
                Pair<Duration, Duration>(Duration::Zero(), Duration::Minutes(30.0)),
            },
        },
        SolveMaximumManeuverDutyCycleParams {
            "WithSinglePreviousManeuver_FailStrategy_WithinDutyCyle",
            std::nullopt,
            Segment::MaximumManeuverDurationViolationStrategy::Fail,
            Pair<Duration, Duration>(Duration::Minutes(40.0), Duration::Minutes(100.0)),
            Array<Pair<Duration, Duration>> {
                Pair<Duration, Duration>(Duration::Minutes(-100.0), Duration::Minutes(-60.0)),
            },
            Array<Pair<Duration, Duration>> {
                Pair<Duration, Duration>(Duration::Zero(), Duration::Minutes(30.0)),
            },
        },
        SolveMaximumManeuverDutyCycleParams {
            "WithMultiplePreviousManeuver_FailStrategy_WithinDutyCyle",
            std::nullopt,
            Segment::MaximumManeuverDurationViolationStrategy::Fail,
            Pair<Duration, Duration>(Duration::Minutes(40.0), Duration::Minutes(100.0)),
            Array<Pair<Duration, Duration>> {
                Pair<Duration, Duration>(Duration::Minutes(-100.0), Duration::Minutes(-70.0)),
                Pair<Duration, Duration>(Duration::Minutes(-59.0), Duration::Minutes(-50.0)),
            },
            Array<Pair<Duration, Duration>> {
                Pair<Duration, Duration>(Duration::Zero(), Duration::Minutes(30.0)),
            },
        },
        // Skip Strategy
        SolveMaximumManeuverDutyCycleParams {
            "NoPreviousManeuvers_SkipStrategy_WithinDutyCyle",
            std::nullopt,
            Segment::MaximumManeuverDurationViolationStrategy::Skip,
            Pair<Duration, Duration>(Duration::Minutes(40.0), Duration::Minutes(100.0)),
            Array<Pair<Duration, Duration>> {},
            Array<Pair<Duration, Duration>> {
                Pair<Duration, Duration>(Duration::Zero(), Duration::Minutes(30.0)),
            },
        },
        SolveMaximumManeuverDutyCycleParams {
            "WithSinglePreviousManeuver_SkipStrategy_WithinDutyCyle",
            std::nullopt,
            Segment::MaximumManeuverDurationViolationStrategy::Skip,
            Pair<Duration, Duration>(Duration::Minutes(40.0), Duration::Minutes(100.0)),
            Array<Pair<Duration, Duration>> {
                Pair<Duration, Duration>(Duration::Minutes(-100.0), Duration::Minutes(-60.0)),
            },
            Array<Pair<Duration, Duration>> {
                Pair<Duration, Duration>(Duration::Zero(), Duration::Minutes(30.0)),
            },
        },
        SolveMaximumManeuverDutyCycleParams {
            "WithMultiplePreviousManeuver_SkipStrategy_WithinDutyCyle",
            std::nullopt,
            Segment::MaximumManeuverDurationViolationStrategy::Skip,
            Pair<Duration, Duration>(Duration::Minutes(40.0), Duration::Minutes(100.0)),
            Array<Pair<Duration, Duration>> {
                Pair<Duration, Duration>(Duration::Minutes(-100.0), Duration::Minutes(-70.0)),
                Pair<Duration, Duration>(Duration::Minutes(-59.0), Duration::Minutes(-50.0)),
            },
            Array<Pair<Duration, Duration>> {
                Pair<Duration, Duration>(Duration::Zero(), Duration::Minutes(30.0)),
            },
        },
        SolveMaximumManeuverDutyCycleParams {
            "NoPreviousManeuvers_SkipStrategy_ExceedsDutyCyle",
            std::nullopt,
            Segment::MaximumManeuverDurationViolationStrategy::Skip,
            Pair<Duration, Duration>(Duration::Minutes(10.0), Duration::Minutes(30.0)),
            Array<Pair<Duration, Duration>> {},
            Array<Pair<Duration, Duration>> {},
        },
        SolveMaximumManeuverDutyCycleParams {
            "WithSinglePreviousManeuver_SkipStrategy_ExceedsDutyCyle",
            std::nullopt,
            Segment::MaximumManeuverDurationViolationStrategy::Skip,
            Pair<Duration, Duration>(Duration::Minutes(40.0), Duration::Minutes(100.0)),
            Array<Pair<Duration, Duration>> {
                Pair<Duration, Duration>(Duration::Minutes(-50.0), Duration::Minutes(-20.0)),
            },
            Array<Pair<Duration, Duration>> {},
        },
        SolveMaximumManeuverDutyCycleParams {
            "WithMultiplePreviousManeuver_SkipStrategy_ExceedsDutyCyle",
            std::nullopt,
            Segment::MaximumManeuverDurationViolationStrategy::Skip,
            Pair<Duration, Duration>(Duration::Minutes(40.0), Duration::Minutes(100.0)),
            Array<Pair<Duration, Duration>> {
                Pair<Duration, Duration>(Duration::Minutes(-50.0), Duration::Minutes(-30.0)),
                Pair<Duration, Duration>(Duration::Minutes(-20.0), Duration::Minutes(-10.0)),
            },
            Array<Pair<Duration, Duration>> {},
        },
        SolveMaximumManeuverDutyCycleParams {
            "WithUnsortedMultiplePreviousManeuver_SkipStrategy_ExceedsDutyCyle",
            std::nullopt,
            Segment::MaximumManeuverDurationViolationStrategy::Skip,
            Pair<Duration, Duration>(Duration::Minutes(40.0), Duration::Minutes(100.0)),
            Array<Pair<Duration, Duration>> {
                Pair<Duration, Duration>(Duration::Minutes(-20.0), Duration::Minutes(-10.0)),
                Pair<Duration, Duration>(Duration::Minutes(-50.0), Duration::Minutes(-30.0)),
            },
            Array<Pair<Duration, Duration>> {},
        },
        // TruncateEnd Strategy
        SolveMaximumManeuverDutyCycleParams {
            "NoPreviousManeuvers_TruncateEndStrategy_WithinDutyCyle",
            std::nullopt,
            Segment::MaximumManeuverDurationViolationStrategy::TruncateEnd,
            Pair<Duration, Duration>(Duration::Minutes(40.0), Duration::Minutes(100.0)),
            Array<Pair<Duration, Duration>> {},
            Array<Pair<Duration, Duration>> {
                Pair<Duration, Duration>(Duration::Zero(), Duration::Minutes(30.0)),
            },
        },
        SolveMaximumManeuverDutyCycleParams {
            "WithSinglePreviousManeuver_TruncateEndStrategy_WithinDutyCyle",
            std::nullopt,
            Segment::MaximumManeuverDurationViolationStrategy::TruncateEnd,
            Pair<Duration, Duration>(Duration::Minutes(40.0), Duration::Minutes(100.0)),
            Array<Pair<Duration, Duration>> {
                Pair<Duration, Duration>(Duration::Minutes(-100.0), Duration::Minutes(-60.0)),
            },
            Array<Pair<Duration, Duration>> {
                Pair<Duration, Duration>(Duration::Zero(), Duration::Minutes(30.0)),
            },
        },
        SolveMaximumManeuverDutyCycleParams {
            "WithMultiplePreviousManeuver_TruncateEndStrategy_WithinDutyCyle",
            std::nullopt,
            Segment::MaximumManeuverDurationViolationStrategy::TruncateEnd,
            Pair<Duration, Duration>(Duration::Minutes(40.0), Duration::Minutes(100.0)),
            Array<Pair<Duration, Duration>> {
                Pair<Duration, Duration>(Duration::Minutes(-100.0), Duration::Minutes(-70.0)),
                Pair<Duration, Duration>(Duration::Minutes(-59.0), Duration::Minutes(-50.0)),
            },
            Array<Pair<Duration, Duration>> {
                Pair<Duration, Duration>(Duration::Zero(), Duration::Minutes(30.0)),
            },
        },
        SolveMaximumManeuverDutyCycleParams {
            "NoPreviousManeuvers_TruncateEndStrategy_ExceedsDutyCyle",
            std::nullopt,
            Segment::MaximumManeuverDurationViolationStrategy::TruncateEnd,
            Pair<Duration, Duration>(Duration::Minutes(10.0), Duration::Minutes(30.0)),
            Array<Pair<Duration, Duration>> {},
            Array<Pair<Duration, Duration>> {
                Pair<Duration, Duration>(Duration::Zero(), Duration::Minutes(10.0)),
            },
        },
        SolveMaximumManeuverDutyCycleParams {
            "WithSinglePreviousManeuver_TruncateEndStrategy_ExceedsDutyCyle",
            std::nullopt,
            Segment::MaximumManeuverDurationViolationStrategy::TruncateEnd,
            Pair<Duration, Duration>(Duration::Minutes(40.0), Duration::Minutes(100.0)),
            Array<Pair<Duration, Duration>> {
                Pair<Duration, Duration>(Duration::Minutes(-50.0), Duration::Minutes(-25.0)),
            },
            Array<Pair<Duration, Duration>> {
                Pair<Duration, Duration>(Duration::Zero(), Duration::Minutes(15.0)),
            },
        },
        SolveMaximumManeuverDutyCycleParams {
            "WithMultiplePreviousManeuver_TruncateEndStrategy_ExceedsDutyCyle",
            std::nullopt,
            Segment::MaximumManeuverDurationViolationStrategy::TruncateEnd,
            Pair<Duration, Duration>(Duration::Minutes(40.0), Duration::Minutes(100.0)),
            Array<Pair<Duration, Duration>> {
                Pair<Duration, Duration>(Duration::Minutes(-50.0), Duration::Minutes(-35.0)),
                Pair<Duration, Duration>(Duration::Minutes(-25.0), Duration::Minutes(-15.0)),
            },
            Array<Pair<Duration, Duration>> {
                Pair<Duration, Duration>(Duration::Zero(), Duration::Minutes(15.0)),
            },
        },
        SolveMaximumManeuverDutyCycleParams {
            "WithUnsortedMultiplePreviousManeuver_TruncateEndStrategy_ExceedsDutyCyle",
            std::nullopt,
            Segment::MaximumManeuverDurationViolationStrategy::TruncateEnd,
            Pair<Duration, Duration>(Duration::Minutes(40.0), Duration::Minutes(100.0)),
            Array<Pair<Duration, Duration>> {
                Pair<Duration, Duration>(Duration::Minutes(-25.0), Duration::Minutes(-15.0)),
                Pair<Duration, Duration>(Duration::Minutes(-50.0), Duration::Minutes(-35.0)),
            },
            Array<Pair<Duration, Duration>> {
                Pair<Duration, Duration>(Duration::Zero(), Duration::Minutes(15.0)),
            },
        },
        SolveMaximumManeuverDutyCycleParams {
            "NoPreviousManeuvers_TruncateEndStrategy_ExceedsDutyCyleAndMaximumDuration",
            Duration::Minutes(5.0),
            Segment::MaximumManeuverDurationViolationStrategy::TruncateEnd,
            Pair<Duration, Duration>(Duration::Minutes(10.0), Duration::Minutes(30.0)),
            Array<Pair<Duration, Duration>> {},
            Array<Pair<Duration, Duration>> {
                Pair<Duration, Duration>(Duration::Zero(), Duration::Minutes(5.0)),
            },
        },
        SolveMaximumManeuverDutyCycleParams {
            "WithSinglePreviousManeuver_TruncateEndStrategy_ExceedsDutyCyleAndMaximumDuration",
            Duration::Minutes(5.0),
            Segment::MaximumManeuverDurationViolationStrategy::TruncateEnd,
            Pair<Duration, Duration>(Duration::Minutes(40.0), Duration::Minutes(100.0)),
            Array<Pair<Duration, Duration>> {
                Pair<Duration, Duration>(Duration::Minutes(-50.0), Duration::Minutes(-25.0)),
            },
            Array<Pair<Duration, Duration>> {
                Pair<Duration, Duration>(Duration::Zero(), Duration::Minutes(5.0)),
            },
        },
        SolveMaximumManeuverDutyCycleParams {
            "WithMultiplePreviousManeuver_TruncateEndStrategy_ExceedsDutyCyleAndMaximumDuration",
            Duration::Minutes(5.0),
            Segment::MaximumManeuverDurationViolationStrategy::TruncateEnd,
            Pair<Duration, Duration>(Duration::Minutes(40.0), Duration::Minutes(100.0)),
            Array<Pair<Duration, Duration>> {
                Pair<Duration, Duration>(Duration::Minutes(-50.0), Duration::Minutes(-35.0)),
                Pair<Duration, Duration>(Duration::Minutes(-25.0), Duration::Minutes(-15.0)),
            },
            Array<Pair<Duration, Duration>> {
                Pair<Duration, Duration>(Duration::Zero(), Duration::Minutes(5.0)),
            },
        },
        // TruncateStart Strategy
        SolveMaximumManeuverDutyCycleParams {
            "NoPreviousManeuvers_TruncateStartStrategy_WithinDutyCyle",
            std::nullopt,
            Segment::MaximumManeuverDurationViolationStrategy::TruncateStart,
            Pair<Duration, Duration>(Duration::Minutes(40.0), Duration::Minutes(100.0)),
            Array<Pair<Duration, Duration>> {},
            Array<Pair<Duration, Duration>> {
                Pair<Duration, Duration>(Duration::Zero(), Duration::Minutes(30.0)),
            },
        },
        SolveMaximumManeuverDutyCycleParams {
            "WithSinglePreviousManeuver_TruncateStartStrategy_WithinDutyCyle",
            std::nullopt,
            Segment::MaximumManeuverDurationViolationStrategy::TruncateStart,
            Pair<Duration, Duration>(Duration::Minutes(40.0), Duration::Minutes(100.0)),
            Array<Pair<Duration, Duration>> {
                Pair<Duration, Duration>(Duration::Minutes(-100.0), Duration::Minutes(-60.0)),
            },
            Array<Pair<Duration, Duration>> {
                Pair<Duration, Duration>(Duration::Zero(), Duration::Minutes(30.0)),
            },
        },
        SolveMaximumManeuverDutyCycleParams {
            "WithMultiplePreviousManeuver_TruncateStartStrategy_WithinDutyCyle",
            std::nullopt,
            Segment::MaximumManeuverDurationViolationStrategy::TruncateStart,
            Pair<Duration, Duration>(Duration::Minutes(40.0), Duration::Minutes(100.0)),
            Array<Pair<Duration, Duration>> {
                Pair<Duration, Duration>(Duration::Minutes(-100.0), Duration::Minutes(-70.0)),
                Pair<Duration, Duration>(Duration::Minutes(-59.0), Duration::Minutes(-50.0)),
            },
            Array<Pair<Duration, Duration>> {
                Pair<Duration, Duration>(Duration::Zero(), Duration::Minutes(30.0)),
            },
        },
        SolveMaximumManeuverDutyCycleParams {
            "NoPreviousManeuvers_TruncateStartStrategy_ExceedsDutyCyle",
            std::nullopt,
            Segment::MaximumManeuverDurationViolationStrategy::TruncateStart,
            Pair<Duration, Duration>(Duration::Minutes(10.0), Duration::Minutes(30.0)),
            Array<Pair<Duration, Duration>> {},
            Array<Pair<Duration, Duration>> {
                Pair<Duration, Duration>(Duration::Minutes(20.0), Duration::Minutes(30.0)),
            },
        },
        SolveMaximumManeuverDutyCycleParams {
            "WithSinglePreviousManeuver_TruncateStartStrategy_ExceedsDutyCyle",
            std::nullopt,
            Segment::MaximumManeuverDurationViolationStrategy::TruncateStart,
            Pair<Duration, Duration>(Duration::Minutes(40.0), Duration::Minutes(100.0)),
            Array<Pair<Duration, Duration>> {
                Pair<Duration, Duration>(Duration::Minutes(-50.0), Duration::Minutes(-25.0)),
            },
            Array<Pair<Duration, Duration>> {
                Pair<Duration, Duration>(Duration::Minutes(15.0), Duration::Minutes(30.0)),
            },
        },
        SolveMaximumManeuverDutyCycleParams {
            "WithMultiplePreviousManeuver_TruncateStartStrategy_ExceedsDutyCyle",
            std::nullopt,
            Segment::MaximumManeuverDurationViolationStrategy::TruncateStart,
            Pair<Duration, Duration>(Duration::Minutes(40.0), Duration::Minutes(100.0)),
            Array<Pair<Duration, Duration>> {
                Pair<Duration, Duration>(Duration::Minutes(-50.0), Duration::Minutes(-35.0)),
                Pair<Duration, Duration>(Duration::Minutes(-25.0), Duration::Minutes(-15.0)),
            },
            Array<Pair<Duration, Duration>> {
                Pair<Duration, Duration>(Duration::Minutes(15.0), Duration::Minutes(30.0)),
            },
        },
        SolveMaximumManeuverDutyCycleParams {
            "WithUnsortedMultiplePreviousManeuver_TruncateStartStrategy_ExceedsDutyCyle",
            std::nullopt,
            Segment::MaximumManeuverDurationViolationStrategy::TruncateStart,
            Pair<Duration, Duration>(Duration::Minutes(40.0), Duration::Minutes(100.0)),
            Array<Pair<Duration, Duration>> {
                Pair<Duration, Duration>(Duration::Minutes(-25.0), Duration::Minutes(-15.0)),
                Pair<Duration, Duration>(Duration::Minutes(-50.0), Duration::Minutes(-35.0)),
            },
            Array<Pair<Duration, Duration>> {
                Pair<Duration, Duration>(Duration::Minutes(15.0), Duration::Minutes(30.0)),
            },
        },
        SolveMaximumManeuverDutyCycleParams {
            "NoPreviousManeuvers_TruncateStartStrategy_ExceedsDutyCyleAndMaximumDuration",
            Duration::Minutes(5.0),
            Segment::MaximumManeuverDurationViolationStrategy::TruncateStart,
            Pair<Duration, Duration>(Duration::Minutes(10.0), Duration::Minutes(30.0)),
            Array<Pair<Duration, Duration>> {},
            Array<Pair<Duration, Duration>> {
                Pair<Duration, Duration>(Duration::Minutes(25.0), Duration::Minutes(30.0)),
            },
        },
        SolveMaximumManeuverDutyCycleParams {
            "WithSinglePreviousManeuver_TruncateStartStrategy_ExceedsDutyCyleAndMaximumDuration",
            Duration::Minutes(5.0),
            Segment::MaximumManeuverDurationViolationStrategy::TruncateStart,
            Pair<Duration, Duration>(Duration::Minutes(40.0), Duration::Minutes(100.0)),
            Array<Pair<Duration, Duration>> {
                Pair<Duration, Duration>(Duration::Minutes(-50.0), Duration::Minutes(-25.0)),
            },
            Array<Pair<Duration, Duration>> {
                Pair<Duration, Duration>(Duration::Minutes(25.0), Duration::Minutes(30.0)),
            },
        },
        SolveMaximumManeuverDutyCycleParams {
            "WithMultiplePreviousManeuver_TruncateStartStrategy_ExceedsDutyCyleAndMaximumDuration",
            Duration::Minutes(5.0),
            Segment::MaximumManeuverDurationViolationStrategy::TruncateStart,
            Pair<Duration, Duration>(Duration::Minutes(40.0), Duration::Minutes(100.0)),
            Array<Pair<Duration, Duration>> {
                Pair<Duration, Duration>(Duration::Minutes(-50.0), Duration::Minutes(-35.0)),
                Pair<Duration, Duration>(Duration::Minutes(-25.0), Duration::Minutes(-15.0)),
            },
            Array<Pair<Duration, Duration>> {
                Pair<Duration, Duration>(Duration::Minutes(25.0), Duration::Minutes(30.0)),
            },
        },
        // Center Strategy
        SolveMaximumManeuverDutyCycleParams {
            "NoPreviousManeuvers_CenterStrategy_WithinDutyCyle",
            std::nullopt,
            Segment::MaximumManeuverDurationViolationStrategy::Center,
            Pair<Duration, Duration>(Duration::Minutes(40.0), Duration::Minutes(100.0)),
            Array<Pair<Duration, Duration>> {},
            Array<Pair<Duration, Duration>> {
                Pair<Duration, Duration>(Duration::Zero(), Duration::Minutes(30.0)),
            },
        },
        SolveMaximumManeuverDutyCycleParams {
            "WithSinglePreviousManeuver_CenterStrategy_WithinDutyCyle",
            std::nullopt,
            Segment::MaximumManeuverDurationViolationStrategy::Center,
            Pair<Duration, Duration>(Duration::Minutes(40.0), Duration::Minutes(100.0)),
            Array<Pair<Duration, Duration>> {
                Pair<Duration, Duration>(Duration::Minutes(-100.0), Duration::Minutes(-60.0)),
            },
            Array<Pair<Duration, Duration>> {
                Pair<Duration, Duration>(Duration::Zero(), Duration::Minutes(30.0)),
            },
        },
        SolveMaximumManeuverDutyCycleParams {
            "WithMultiplePreviousManeuver_CenterStrategy_WithinDutyCyle",
            std::nullopt,
            Segment::MaximumManeuverDurationViolationStrategy::Center,
            Pair<Duration, Duration>(Duration::Minutes(40.0), Duration::Minutes(100.0)),
            Array<Pair<Duration, Duration>> {
                Pair<Duration, Duration>(Duration::Minutes(-100.0), Duration::Minutes(-70.0)),
                Pair<Duration, Duration>(Duration::Minutes(-59.0), Duration::Minutes(-50.0)),
            },
            Array<Pair<Duration, Duration>> {
                Pair<Duration, Duration>(Duration::Zero(), Duration::Minutes(30.0)),
            },
        },
        SolveMaximumManeuverDutyCycleParams {
            "NoPreviousManeuvers_CenterStrategy_ExceedsDutyCyle",
            std::nullopt,
            Segment::MaximumManeuverDurationViolationStrategy::Center,
            Pair<Duration, Duration>(Duration::Minutes(10.0), Duration::Minutes(30.0)),
            Array<Pair<Duration, Duration>> {},
            Array<Pair<Duration, Duration>> {
                Pair<Duration, Duration>(Duration::Minutes(10.0), Duration::Minutes(20.0)),
            },
        },
        SolveMaximumManeuverDutyCycleParams {
            "WithSinglePreviousManeuver_CenterStrategy_ExceedsDutyCyle",
            std::nullopt,
            Segment::MaximumManeuverDurationViolationStrategy::Center,
            Pair<Duration, Duration>(Duration::Minutes(40.0), Duration::Minutes(100.0)),
            Array<Pair<Duration, Duration>> {
                Pair<Duration, Duration>(Duration::Minutes(-50.0), Duration::Minutes(-25.0)),
            },
            Array<Pair<Duration, Duration>> {
                Pair<Duration, Duration>(Duration::Minutes(7.5), Duration::Minutes(22.5)),
            },
        },
        SolveMaximumManeuverDutyCycleParams {
            "WithMultiplePreviousManeuver_CenterStrategy_ExceedsDutyCyle",
            std::nullopt,
            Segment::MaximumManeuverDurationViolationStrategy::Center,
            Pair<Duration, Duration>(Duration::Minutes(40.0), Duration::Minutes(100.0)),
            Array<Pair<Duration, Duration>> {
                Pair<Duration, Duration>(Duration::Minutes(-50.0), Duration::Minutes(-35.0)),
                Pair<Duration, Duration>(Duration::Minutes(-25.0), Duration::Minutes(-15.0)),
            },
            Array<Pair<Duration, Duration>> {
                Pair<Duration, Duration>(Duration::Minutes(7.5), Duration::Minutes(22.5)),
            },
        },
        SolveMaximumManeuverDutyCycleParams {
            "WithUnsortedMultiplePreviousManeuver_CenterStrategy_ExceedsDutyCyle",
            std::nullopt,
            Segment::MaximumManeuverDurationViolationStrategy::Center,
            Pair<Duration, Duration>(Duration::Minutes(40.0), Duration::Minutes(100.0)),
            Array<Pair<Duration, Duration>> {
                Pair<Duration, Duration>(Duration::Minutes(-25.0), Duration::Minutes(-15.0)),
                Pair<Duration, Duration>(Duration::Minutes(-50.0), Duration::Minutes(-35.0)),
            },
            Array<Pair<Duration, Duration>> {
                Pair<Duration, Duration>(Duration::Minutes(7.5), Duration::Minutes(22.5)),
            },
        },
        SolveMaximumManeuverDutyCycleParams {
            "NoPreviousManeuvers_CenterStrategy_ExceedsDutyCyleAndMaximumDuration",
            Duration::Minutes(5.0),
            Segment::MaximumManeuverDurationViolationStrategy::Center,
            Pair<Duration, Duration>(Duration::Minutes(10.0), Duration::Minutes(30.0)),
            Array<Pair<Duration, Duration>> {},
            Array<Pair<Duration, Duration>> {
                Pair<Duration, Duration>(Duration::Minutes(12.5), Duration::Minutes(17.5)),
            },
        },
        SolveMaximumManeuverDutyCycleParams {
            "WithSinglePreviousManeuver_CenterStrategy_ExceedsDutyCyleAndMaximumDuration",
            Duration::Minutes(5.0),
            Segment::MaximumManeuverDurationViolationStrategy::Center,
            Pair<Duration, Duration>(Duration::Minutes(40.0), Duration::Minutes(100.0)),
            Array<Pair<Duration, Duration>> {
                Pair<Duration, Duration>(Duration::Minutes(-50.0), Duration::Minutes(-25.0)),
            },
            Array<Pair<Duration, Duration>> {
                Pair<Duration, Duration>(Duration::Minutes(12.5), Duration::Minutes(17.5)),
            },
        },
        SolveMaximumManeuverDutyCycleParams {
            "WithMultiplePreviousManeuver_CenterStrategy_ExceedsDutyCyleAndMaximumDuration",
            Duration::Minutes(5.0),
            Segment::MaximumManeuverDurationViolationStrategy::Center,
            Pair<Duration, Duration>(Duration::Minutes(40.0), Duration::Minutes(100.0)),
            Array<Pair<Duration, Duration>> {
                Pair<Duration, Duration>(Duration::Minutes(-50.0), Duration::Minutes(-35.0)),
                Pair<Duration, Duration>(Duration::Minutes(-25.0), Duration::Minutes(-15.0)),
            },
            Array<Pair<Duration, Duration>> {
                Pair<Duration, Duration>(Duration::Minutes(12.5), Duration::Minutes(17.5)),
            },
        },
        // Chunk Strategy
        SolveMaximumManeuverDutyCycleParams {
            "NoPreviousManeuvers_ChunkStrategy_WithinDutyCyle",
            std::nullopt,
            Segment::MaximumManeuverDurationViolationStrategy::Chunk,
            Pair<Duration, Duration>(Duration::Minutes(40.0), Duration::Minutes(100.0)),
            Array<Pair<Duration, Duration>> {},
            Array<Pair<Duration, Duration>> {
                Pair<Duration, Duration>(Duration::Zero(), Duration::Minutes(30.0)),
            },
        },
        SolveMaximumManeuverDutyCycleParams {
            "WithSinglePreviousManeuver_ChunkStrategy_WithinDutyCyle",
            std::nullopt,
            Segment::MaximumManeuverDurationViolationStrategy::Chunk,
            Pair<Duration, Duration>(Duration::Minutes(40.0), Duration::Minutes(100.0)),
            Array<Pair<Duration, Duration>> {
                Pair<Duration, Duration>(Duration::Minutes(-100.0), Duration::Minutes(-60.0)),
            },
            Array<Pair<Duration, Duration>> {
                Pair<Duration, Duration>(Duration::Zero(), Duration::Minutes(30.0)),
            },
        },
        SolveMaximumManeuverDutyCycleParams {
            "WithMultiplePreviousManeuver_ChunkStrategy_WithinDutyCyle",
            std::nullopt,
            Segment::MaximumManeuverDurationViolationStrategy::Chunk,
            Pair<Duration, Duration>(Duration::Minutes(40.0), Duration::Minutes(100.0)),
            Array<Pair<Duration, Duration>> {
                Pair<Duration, Duration>(Duration::Minutes(-100.0), Duration::Minutes(-70.0)),
                Pair<Duration, Duration>(Duration::Minutes(-59.0), Duration::Minutes(-50.0)),
            },
            Array<Pair<Duration, Duration>> {
                Pair<Duration, Duration>(Duration::Zero(), Duration::Minutes(30.0)),
            },
        },
        SolveMaximumManeuverDutyCycleParams {
            "NoPreviousManeuvers_ChunkStrategy_ExceedsDutyCyle",
            std::nullopt,
            Segment::MaximumManeuverDurationViolationStrategy::Chunk,
            Pair<Duration, Duration>(Duration::Minutes(3.0), Duration::Minutes(10.0)),
            Array<Pair<Duration, Duration>> {},
            Array<Pair<Duration, Duration>> {
                Pair<Duration, Duration>(Duration::Zero(), Duration::Minutes(3.0)),
                Pair<Duration, Duration>(Duration::Minutes(10.0), Duration::Minutes(13.0)),
                Pair<Duration, Duration>(Duration::Minutes(20.0), Duration::Minutes(23.0)),
            },
        },
        SolveMaximumManeuverDutyCycleParams {
            "WithSinglePreviousManeuver_ChunkStrategy_ExceedsDutyCyle",
            std::nullopt,
            Segment::MaximumManeuverDurationViolationStrategy::Chunk,
            Pair<Duration, Duration>(Duration::Minutes(40.0), Duration::Minutes(100.0)),
            Array<Pair<Duration, Duration>> {
                Pair<Duration, Duration>(Duration::Minutes(-80.0), Duration::Minutes(-55.0)),
            },
            Array<Pair<Duration, Duration>> {
                Pair<Duration, Duration>(Duration::Zero(), Duration::Minutes(15.0)),
                Pair<Duration, Duration>(Duration::Minutes(20.0), Duration::Minutes(30.0)),
            },
        },
        SolveMaximumManeuverDutyCycleParams {
            "WithMultiplePreviousManeuver_ChunkStrategy_ExceedsDutyCyle",
            std::nullopt,
            Segment::MaximumManeuverDurationViolationStrategy::Chunk,
            Pair<Duration, Duration>(Duration::Minutes(40.0), Duration::Minutes(100.0)),
            Array<Pair<Duration, Duration>> {
                Pair<Duration, Duration>(Duration::Minutes(-80.0), Duration::Minutes(-65.0)),
                Pair<Duration, Duration>(Duration::Minutes(-65.0), Duration::Minutes(-55.0)),
            },
            Array<Pair<Duration, Duration>> {
                Pair<Duration, Duration>(Duration::Zero(), Duration::Minutes(15.0)),
                Pair<Duration, Duration>(Duration::Minutes(20.0), Duration::Minutes(30.0)),
            },
        },
        SolveMaximumManeuverDutyCycleParams {
            "WithUnsortedMultiplePreviousManeuver_ChunkStrategy_ExceedsDutyCyle",
            std::nullopt,
            Segment::MaximumManeuverDurationViolationStrategy::Chunk,
            Pair<Duration, Duration>(Duration::Minutes(40.0), Duration::Minutes(100.0)),
            Array<Pair<Duration, Duration>> {
                Pair<Duration, Duration>(Duration::Minutes(-65.0), Duration::Minutes(-55.0)),
                Pair<Duration, Duration>(Duration::Minutes(-80.0), Duration::Minutes(-65.0)),
            },
            Array<Pair<Duration, Duration>> {
                Pair<Duration, Duration>(Duration::Zero(), Duration::Minutes(15.0)),
                Pair<Duration, Duration>(Duration::Minutes(20.0), Duration::Minutes(30.0)),
            },
        },
        SolveMaximumManeuverDutyCycleParams {
            "NoPreviousManeuvers_ChunkStrategy_ExceedsDutyCyleAndMaximumDuration",
            Duration::Minutes(2.0),
            Segment::MaximumManeuverDurationViolationStrategy::Chunk,
            Pair<Duration, Duration>(Duration::Minutes(3.0), Duration::Minutes(10.0)),
            Array<Pair<Duration, Duration>> {},
            Array<Pair<Duration, Duration>> {
                Pair<Duration, Duration>(Duration::Zero(), Duration::Minutes(2.0)),
                Pair<Duration, Duration>(Duration::Minutes(3.0), Duration::Minutes(4.0)),
                Pair<Duration, Duration>(Duration::Minutes(10.0), Duration::Minutes(12.0)),
                Pair<Duration, Duration>(Duration::Minutes(13.0), Duration::Minutes(14.0)),
                Pair<Duration, Duration>(Duration::Minutes(20.0), Duration::Minutes(22.0)),
                Pair<Duration, Duration>(Duration::Minutes(23.0), Duration::Minutes(24.0)),
            },
        },
        SolveMaximumManeuverDutyCycleParams {
            "WithSinglePreviousManeuver_ChunkStrategy_ExceedsDutyCyleAndMaximumDuration",
            Duration::Minutes(8.0),
            Segment::MaximumManeuverDurationViolationStrategy::Chunk,
            Pair<Duration, Duration>(Duration::Minutes(40.0), Duration::Minutes(100.0)),
            Array<Pair<Duration, Duration>> {
                Pair<Duration, Duration>(Duration::Minutes(-80.0), Duration::Minutes(-55.0)),
            },
            Array<Pair<Duration, Duration>> {
                Pair<Duration, Duration>(Duration::Zero(), Duration::Minutes(8.0)),
                Pair<Duration, Duration>(Duration::Minutes(9.0), Duration::Minutes(16.0)),
                Pair<Duration, Duration>(Duration::Minutes(20.0), Duration::Minutes(28.0)),
                Pair<Duration, Duration>(Duration::Minutes(29.0), Duration::Minutes(30.0)),
            },
        },
        SolveMaximumManeuverDutyCycleParams {
            "WithMultiplePreviousManeuver_ChunkStrategy_ExceedsDutyCyleAndMaximumDuration",
            Duration::Minutes(8.0),
            Segment::MaximumManeuverDurationViolationStrategy::Chunk,
            Pair<Duration, Duration>(Duration::Minutes(40.0), Duration::Minutes(100.0)),
            Array<Pair<Duration, Duration>> {
                Pair<Duration, Duration>(Duration::Minutes(-80.0), Duration::Minutes(-65.0)),
                Pair<Duration, Duration>(Duration::Minutes(-65.0), Duration::Minutes(-55.0)),
            },
            Array<Pair<Duration, Duration>> {
                Pair<Duration, Duration>(Duration::Zero(), Duration::Minutes(8.0)),
                Pair<Duration, Duration>(Duration::Minutes(9.0), Duration::Minutes(16.0)),
                Pair<Duration, Duration>(Duration::Minutes(20.0), Duration::Minutes(28.0)),
                Pair<Duration, Duration>(Duration::Minutes(29.0), Duration::Minutes(30.0)),
            },
        }
    ),
    [](const ::testing::TestParamInfo<SolveMaximumManeuverDutyCycleParams>& paramInfo)
    {
        return paramInfo.param.title;
    }
);

TEST_P(
    OpenSpaceToolkit_Astrodynamics_Trajectory_Segment_Solve_MaximumManeuverDutyCycle_Parameterized,
    Solve_MaximumManeuverDutyCycle
)
{
    const auto params = GetParam();

    const Segment::ManeuverConstraints constraints(
        Duration::Seconds(30.0),
        {{params.maximumManeuverDuration.value_or(params.maximumManeuverDutyCycle.first),
          params.maximumManeuverDurationViolationStrategy}},
        Duration::Minutes(1.0),
        params.maximumManeuverDutyCycle
    );

    const Shared<RealCondition> durationCondition = std::make_shared<RealCondition>(
        RealCondition::DurationCondition(RealCondition::Criterion::StrictlyPositive, Duration::Minutes(30.0))
    );

    const Segment maneuverSegment = Segment::Maneuver(
        defaultName_,
        durationCondition,
        defaultThrusterDynamicsSPtr_,
        defaultDynamics_,
        defaultNumericalSolver_,
        constraints
    );

    const Instant segmentStart = initialStateWithMass_.getInstant();

    Array<Interval> previousManeuverIntervals;
    for (const auto& startAndEnd : params.previousManeuverIntervals)
    {
        previousManeuverIntervals.add(
            Interval::Closed(segmentStart + startAndEnd.first, segmentStart + startAndEnd.second)
        );
    }

    Segment::Solution solution =
        maneuverSegment.solve(initialStateWithMass_, Duration::Minutes(30.0), previousManeuverIntervals);

    EXPECT_TRUE(solution.conditionIsSatisfied);
    ASSERT_STATES_ARE_STRICTLY_MONOTONIC(solution.states);

    const Array<Maneuver> maneuvers = solution.extractManeuvers(defaultFrameSPtr_);

    EXPECT_EQ(maneuvers.getSize(), params.expectedManeuverIntervals.getSize());

    Array<Interval> expectedIntervals;
    for (const auto& startAndEnd : params.expectedManeuverIntervals)
    {
        expectedIntervals.add(Interval::Closed(segmentStart + startAndEnd.first, segmentStart + startAndEnd.second));
    }

    for (const auto& [maneuver, expectedManeuverInterval] : Zip(maneuvers, expectedIntervals))
    {
        // Using a larger tolerance to cope with the discretization of the search space
        EXPECT_INTERVALS_ALMOST_EQUAL(maneuver.getInterval(), expectedManeuverInterval, Duration::Seconds(10.0));
    }
}

struct SolveMaximumManeuverDutyCycleFailureParams
{
    String title;
    Segment::MaximumManeuverDurationViolationStrategy maximumManeuverDurationViolationStrategy;
    Pair<Duration, Duration> maximumManeuverDutyCycle;
    std::optional<Pair<Duration, Duration>> previousManeuverInterval;
    String expectedErrorMessage;
};

class OpenSpaceToolkit_Astrodynamics_Trajectory_Segment_Solve_MaximumManeuverDutyCycleFailure_Parameterized
    : public OpenSpaceToolkit_Astrodynamics_Trajectory_Segment,
      public ::testing::WithParamInterface<SolveMaximumManeuverDutyCycleFailureParams>
{
};

INSTANTIATE_TEST_SUITE_P(
    SolveMaximumManeuverDutyCycleFailure,
    OpenSpaceToolkit_Astrodynamics_Trajectory_Segment_Solve_MaximumManeuverDutyCycleFailure_Parameterized,
    ::testing::Values(
        SolveMaximumManeuverDutyCycleFailureParams {
            "NoPreviousManeuvers_FailStrategy_ExceedsDutyCyle",
            Segment::MaximumManeuverDurationViolationStrategy::Fail,
            Pair<Duration, Duration>(Duration::Minutes(10.0), Duration::Minutes(30.0)),
            std::nullopt,
            "Maneuver duty cycle exceeds maximum maneuver duty cycle constraint, change the maximum maneuver duration "
            "strategy to prevent the Sequence from failing.",
        },
        SolveMaximumManeuverDutyCycleFailureParams {
            "WithSinglePreviousManeuver_FailStrategy_ExceedsDutyCyle",
            Segment::MaximumManeuverDurationViolationStrategy::Fail,
            Pair<Duration, Duration>(Duration::Minutes(40.0), Duration::Minutes(100.0)),
            Pair<Duration, Duration>(Duration::Minutes(-50.0), Duration::Minutes(-20.0)),
            "Maneuver duty cycle exceeds maximum maneuver duty cycle constraint, change the maximum maneuver duration "
            "strategy to prevent the Sequence from failing.",
        }
    ),
    [](const ::testing::TestParamInfo<SolveMaximumManeuverDutyCycleFailureParams>& paramInfo)
    {
        return paramInfo.param.title;
    }
);

TEST_P(
    OpenSpaceToolkit_Astrodynamics_Trajectory_Segment_Solve_MaximumManeuverDutyCycleFailure_Parameterized,
    SolveMaximumManeuverDutyCycleFailure
)
{
    const auto params = GetParam();

    const Segment::ManeuverConstraints constraints(
        Duration::Seconds(30.0),
        {{params.maximumManeuverDutyCycle.first, params.maximumManeuverDurationViolationStrategy}},
        Duration::Minutes(1.0),
        params.maximumManeuverDutyCycle
    );

    const Shared<RealCondition> durationCondition = std::make_shared<RealCondition>(
        RealCondition::DurationCondition(RealCondition::Criterion::StrictlyPositive, Duration::Minutes(30.0))
    );

    const Segment maneuverSegment = Segment::Maneuver(
        defaultName_,
        durationCondition,
        defaultThrusterDynamicsSPtr_,
        defaultDynamics_,
        defaultNumericalSolver_,
        constraints
    );

    const Instant segmentStart = initialStateWithMass_.getInstant();

    Array<Interval> previousManeuverIntervals = Array<Interval>::Empty();
    if (params.previousManeuverInterval.has_value())
    {
        previousManeuverIntervals.add(Interval::Closed(
            segmentStart + params.previousManeuverInterval->first,
            segmentStart + params.previousManeuverInterval->second
        ));
    }

    EXPECT_THROW(
        {
            try
            {
                maneuverSegment.solve(initialStateWithMass_, Duration::Minutes(30.0), previousManeuverIntervals);
            }
            catch (const ostk::core::error::RuntimeError& e)
            {
                EXPECT_EQ(params.expectedErrorMessage, e.getMessage());
                throw;
            }
        },
        ostk::core::error::RuntimeError
    );
}

TEST_F(OpenSpaceToolkit_Astrodynamics_Trajectory_Segment, Solve_LoopExitsDueToMaximumInstant)
{
    const Segment::ManeuverConstraints constraints;

    const Shared<RealCondition> durationCondition = std::make_shared<RealCondition>(
        RealCondition::DurationCondition(RealCondition::Criterion::StrictlyPositive, Duration::Minutes(30.0))
    );

    const Segment maneuverSegment = Segment::Maneuver(
        defaultName_,
        durationCondition,
        defaultThrusterDynamicsSPtr_,
        defaultDynamics_,
        defaultNumericalSolver_,
        constraints
    );

    const Duration maximumPropagationDuration = Duration::Minutes(5.0);
    const Segment::Solution solution = maneuverSegment.solve(initialStateWithMass_, maximumPropagationDuration);

    // Final state should be at or before maximum instant
    const Instant maximumInstant = initialStateWithMass_.getInstant() + maximumPropagationDuration;

    EXPECT_FALSE(solution.conditionIsSatisfied);
    ASSERT_STATES_ARE_STRICTLY_MONOTONIC(solution.states);
    EXPECT_TRUE(solution.states.getLast().getInstant().isNear(maximumInstant, Duration::Seconds(1e-3)));
}

TEST_F(OpenSpaceToolkit_Astrodynamics_Trajectory_Segment, Solve_AllConstraintsDefinedAndApplied)
{
    const Segment::ManeuverConstraints constraints(
        // Minimum duration
        Duration::Minutes(1.0),
        // Maximum duration
        {{Duration::Minutes(20.0), Segment::MaximumManeuverDurationViolationStrategy::TruncateEnd}},
        // Minimum separation
        Duration::Minutes(5.0),
        // Maximum duty cycle
        Pair<Duration, Duration>(Duration::Minutes(30.0), Duration::Minutes(50.0))
    );

    const Shared<RealCondition> durationCondition = std::make_shared<RealCondition>(
        RealCondition::DurationCondition(RealCondition::Criterion::StrictlyPositive, Duration::Minutes(90.0))
    );

    const Segment maneuverSegment = Segment::Maneuver(
        defaultName_,
        durationCondition,
        defaultQLawThrusterDynamicsSPtr_,
        defaultDynamics_,
        defaultNumericalSolver_,
        constraints
    );

    const Segment::Solution solution = maneuverSegment.solve(initialStateWithMass_, Duration::Minutes(100.0));

    ASSERT_STATES_ARE_STRICTLY_MONOTONIC(solution.states);

    const Array<Maneuver> maneuvers = solution.extractManeuvers(defaultFrameSPtr_);
    EXPECT_GT(maneuvers.getSize(), 1);

    // Check minimum separation between maneuvers
    for (Size i = 1; i < maneuvers.getSize(); i++)
    {
        const Duration separation = maneuvers[i].getInterval().getStart() - maneuvers[i - 1].getInterval().getEnd();
        EXPECT_GE(separation, Duration::Minutes(5.0));
    }

    // Check duration constraints
    for (const Maneuver& maneuver : maneuvers)
    {
        EXPECT_GE(maneuver.getInterval().getDuration(), Duration::Minutes(1.0));
        EXPECT_LE(maneuver.getInterval().getDuration(), Duration::Minutes(20.0));
    }

    // For each maneuver, check maximumDutyCycle constraint is valid with all prior maneuvers
    for (Size i = 0; i < maneuvers.getSize(); i++)
    {
        Array<Interval> previousManeuvers = Array<Interval>::Empty();
        for (Size j = 0; j < i; j++)
        {
            previousManeuvers.add(maneuvers[j].getInterval());
        }
        EXPECT_TRUE(constraints.intervalHasValidMaximumDutyCycle(maneuvers[i].getInterval(), previousManeuvers));
    }
}

TEST_F(OpenSpaceToolkit_Astrodynamics_Trajectory_Segment, Regression_Solve_SinglePointManeuversAtSegmentEndConvergence)
{
    // This tests reproduces one of many possible scenarios where the minimum maneuver duration
    // constraint is violated until it converges to a single point maneuver, causing a Maneuver
    // construction runtime error since at least two states are required.
    //
    // It tests the fix: https://github.com/open-space-collective/open-space-toolkit-astrodynamics/pull/619
    const Shared<Celestial> earthSPtr = std::make_shared<Celestial>(Earth::FromModels(
        std::make_shared<EarthGravitationalModel>(EarthGravitationalModel::Type::EGM96, std::nullopt, 24, 24),
        nullptr,
        std::make_shared<EarthAtmosphericModel>(EarthAtmosphericModel::Type::NRLMSISE00)
    ));

    const Composite satelliteGeometry(Cuboid(
        {0.0, 0.0, 0.0},
        {ostk::mathematics::object::Vector3d {1.0, 0.0, 0.0},
         ostk::mathematics::object::Vector3d {0.0, 1.0, 0.0},
         ostk::mathematics::object::Vector3d {0.0, 0.0, 1.0}},
        {1.0, 0.0, 0.0}
    ));
    const SatelliteSystem satelliteSystem = {
        Mass::Kilograms(187.7),
        satelliteGeometry,
        Matrix3d::Identity(),
        2.2325,
        2.5466188571658566,
        PropulsionSystem(0.0161, 1140.26),
    };

    const Instant initialInstant = Instant::DateTime(DateTime(2025, 11, 1, 0, 0, 0), Scale::UTC);
    const Shared<const CoordinateBroker> coordinateBrokerSPtr = std::make_shared<CoordinateBroker>(CoordinateBroker({
        CartesianPosition::Default(),
        CartesianVelocity::Default(),
        CoordinateSubset::Mass(),
        CoordinateSubset::SurfaceArea(),
        CoordinateSubset::DragCoefficient(),
    }));
    VectorXd initialCoordinates(9);
    initialCoordinates << 2037015.8044458658, 1644782.243280915, 6395626.657254986, 6798.04917071391,
        2051.3760038787586, -2687.5332917519927, 193.3655889361863, 2.2325, 2.5466188571658566;
    const State initialState = {
        initialInstant,
        initialCoordinates,
        Frame::GCRF(),
        coordinateBrokerSPtr,
    };

    const Environment environment = {initialInstant, {earthSPtr}};
    const Array<Shared<Dynamics>> dynamics = Dynamics::FromEnvironment(environment);

    const BrouwerLyddaneMeanLong blm = BrouwerLyddaneMeanLong::Cartesian(
        {initialState.getPosition(), initialState.getVelocity()},
        EarthGravitationalModel::EGM2008.gravitationalParameter_
    );
    const COE blmAsCOE = blm.toCOE();

    const COE targetCOE = {
        blm.getSemiMajorAxis() + Length::Meters(600.0),
        0.0,
        blm.getInclination() + Angle::Degrees(0.03),
        blm.getRaan(),
        blm.getAop(),
        blmAsCOE.getTrueAnomaly(),
    };

    const QLaw::Parameters qlawParams = {
        {
            {COE::Element::SemiMajorAxis, {1.0, 150.0}},
            {COE::Element::Eccentricity, {1.0, 1.0e-4}},
            {COE::Element::Inclination, {0.0, 0.005}},
            {COE::Element::Raan, {0.0, 0.001}},
            {COE::Element::Aop, {0.0, 0.001}},
        },
        3,
        4,
        2,
        0.01,
        100,
        0.0,
        Length::Kilometers(6578.0),
        0.8,
        0.8
    };

    const Shared<QLaw> qlawSPtr = std::make_shared<QLaw>(QLaw(
        targetCOE,
        EarthGravitationalModel::EGM2008.gravitationalParameter_,
        qlawParams,
        QLaw::COEDomain::BrouwerLyddaneMeanLong
    ));

    const Shared<Thruster> thrusterSPtr = std::make_shared<Thruster>(satelliteSystem, qlawSPtr);

    const Duration simulationDuration = Duration::Hours(2.0);
    const Shared<InstantCondition> endConditionSPtr = std::make_shared<InstantCondition>(
        InstantCondition::Criterion::StrictlyPositive, initialInstant + simulationDuration
    );
    const LocalOrbitalFrameFactory lofFactory = LocalOrbitalFrameFactory::VNC(Frame::GCRF());
    const Segment::ManeuverConstraints constraints(
        // minimum maneuver duration
        Duration::Minutes(10.0),
        // maximum maneuver duration
        {{Duration::Minutes(25.0), Segment::MaximumManeuverDurationViolationStrategy::Center}},
        // minimum separation
        Duration::Hours(23.5),
        std::nullopt,
        {{lofFactory, std::nullopt}}
    );

    const Segment maneuverSegment = Segment::Maneuver(
        "Constant LOF Maneuver Segment", endConditionSPtr, thrusterSPtr, dynamics, defaultNumericalSolver_, constraints
    );

    EXPECT_NO_THROW(maneuverSegment.solve(initialState, simulationDuration));
}

TEST_F(
    OpenSpaceToolkit_Astrodynamics_Trajectory_Segment,
    Regression_Solve_WithEnforceConstantLocalOrbitalFrameDirectionManeuvers
)
{
    // This test reproduces a scenario where the constant LOF maneuver enforcement was not working correctly.
    // As of 17.2.0, the scenario produced a first maneuver with a maximum angular offset of more than
    // 7 degrees, despite the enforcement.
    //
    // As of 17.3.0 the scenario is working as expected, likely thanks to the fixes in PRs:
    // https://github.com/open-space-collective/open-space-toolkit-astrodynamics/pull/633
    // https://github.com/open-space-collective/open-space-toolkit-astrodynamics/pull/637
    const Shared<Celestial> earthSPtr = std::make_shared<Celestial>(Earth::FromModels(
        std::make_shared<EarthGravitationalModel>(EarthGravitationalModel::Type::EGM96, std::nullopt, 70, 70),
        nullptr,
        std::make_shared<EarthAtmosphericModel>(EarthAtmosphericModel::Type::NRLMSISE00)
    ));

    const Instant initialInstant = Instant::DateTime(DateTime(2026, 1, 23, 8, 0, 11, 67, 434), Scale::UTC);
    const Shared<const CoordinateBroker> coordinateBrokerSPtr = std::make_shared<CoordinateBroker>(CoordinateBroker({
        CartesianPosition::Default(),
        CartesianVelocity::Default(),
        CoordinateSubset::Mass(),
        CoordinateSubset::SurfaceArea(),
        CoordinateSubset::DragCoefficient(),
    }));

    const double crossSectionalArea = 1.9075;
    const double dragCoefficient = 3.136627094727547;

    VectorXd initialCoordinates(9);
    initialCoordinates << -1388312.4222396174, 5854128.404467535, -3374153.642313565,  // position (m)
        271.2397672190935, 3835.2843591910514, 6553.295986465305,                      // velocity (m/s)
        198.2,                                                                         // mass (kg)
        crossSectionalArea, dragCoefficient;

    const State initialState(initialInstant, initialCoordinates, Frame::GCRF(), coordinateBrokerSPtr);

    const Composite satelliteGeometry = Composite(Cuboid(
        {0.0, 0.0, 0.0},
        {ostk::mathematics::object::Vector3d {1.0, 0.0, 0.0},
         ostk::mathematics::object::Vector3d {0.0, 1.0, 0.0},
         ostk::mathematics::object::Vector3d {0.0, 0.0, 1.0}},
        {1.0, 0.0, 0.0}
    ));

    const SatelliteSystem satelliteSystem(
        Mass::Kilograms(187.7),  // dry mass
        satelliteGeometry,
        Matrix3d::Identity(),
        crossSectionalArea,
        dragCoefficient,
        PropulsionSystem(0.0161, 1140.26)  // thrust (N), specific impulse (s)
    );

    const BrouwerLyddaneMeanLong initialBLM = BrouwerLyddaneMeanLong::Cartesian(
        {initialState.getPosition(), initialState.getVelocity()},
        EarthGravitationalModel::EGM2008.gravitationalParameter_
    );

    const Environment environment(initialInstant, {earthSPtr});
    const Array<Shared<Dynamics>> dynamics = Dynamics::FromEnvironment(environment);
    const NumericalSolver numericalSolver = NumericalSolver::Default();

    const COE initialBLMAsCOE = initialBLM.toCOE();
    const COE targetCOE = {
        Length::Meters(6901136.2999999998),  // target semi-major axis
        0.0010715,                           // target eccentricity
        initialBLM.getInclination(),         // keep initial inclination
        initialBLM.getRaan(),                // keep initial RAAN
        Angle::Degrees(90.0),                // target AoP
        initialBLMAsCOE.getTrueAnomaly(),    // true anomaly (not targeted, for constructor consistency)
    };

    Map<COE::Element, Tuple<double, double>> elementWeightsMap;
    elementWeightsMap[COE::Element::SemiMajorAxis] = {1.0, 0.0};
    elementWeightsMap[COE::Element::Eccentricity] = {1.0, 0.0};
    elementWeightsMap[COE::Element::Aop] = {1.0, 0.0};

    const QLaw::Parameters qlawParams = {
        elementWeightsMap,
        3,                           // m
        4,                           // n
        2,                           // r
        0.01,                        // b
        100,                         // k
        0.0,                         // periapsisWeight
        Length::Kilometers(6578.0),  // minimumPeriapsisRadius
        0.6,
        0.6,
    };

    const Shared<QLaw> qlawSPtr = std::make_shared<QLaw>(
        targetCOE,
        EarthGravitationalModel::EGM2008.gravitationalParameter_,
        qlawParams,
        QLaw::COEDomain::BrouwerLyddaneMeanLong,
        QLaw::GradientStrategy::FiniteDifference
    );

    const Shared<Thruster> thrusterSPtr = std::make_shared<Thruster>(satelliteSystem, qlawSPtr);

    const Duration maximumSimulationDuration = Duration::Hours(2.0);

    const Shared<InstantCondition> endConditionSPtr = std::make_shared<InstantCondition>(
        InstantCondition::Criterion::PositiveCrossing, initialInstant + maximumSimulationDuration
    );

    const LocalOrbitalFrameFactory tnwFactory = LocalOrbitalFrameFactory::TNW(Frame::GCRF());

    const Segment maneuverSegment = Segment::Maneuver(
        "QLaw Maneuver Segment",
        endConditionSPtr,
        thrusterSPtr,
        dynamics,
        numericalSolver,
        Segment::ManeuverConstraints(
            Duration::Minutes(20.0),
            {{Duration::Minutes(40.0), Segment::MaximumManeuverDurationViolationStrategy::Center}},
            Duration::Minutes(55.0),
            std::nullopt,
            {{tnwFactory, std::nullopt}}
        )
    );

    const Segment::Solution solution = maneuverSegment.solve(initialState, maximumSimulationDuration);

    EXPECT_FALSE(solution.states.isEmpty());
    EXPECT_TRUE(solution.conditionIsSatisfied);
    ASSERT_STATES_ARE_STRICTLY_MONOTONIC(solution.states);

    // Extract maneuvers and verify that the maximum angular offset is close to 0 degrees for each
    const Array<Maneuver> maneuvers = solution.extractManeuvers(Frame::GCRF());
    EXPECT_FALSE(maneuvers.isEmpty());

    for (const auto& maneuver : maneuvers)
    {
        const Maneuver::MeanDirectionAndMaximumAngularOffset result =
            maneuver.calculateMeanThrustDirectionAndMaximumAngularOffset(tnwFactory);

        const Angle maximumAngularOffset = result.second;
        EXPECT_NEAR(maximumAngularOffset.inDegrees(), 0.0, 1e-6);
    }
}

TEST_F(OpenSpaceToolkit_Astrodynamics_Trajectory_Segment, Regression_Solve_DuplicatedOrUnsortedStates)
{
    // This test reproduces an issue where segment solving was returning duplicated or unsorted states.
    //
    // The reason was that when solving a burn segment, it was using a maximum propagation duration,
    // which was never updated as the segment was being solved. Using always the initial value of the
    // maximum propagation duration.
    //
    // Solved in https://github.com/open-space-collective/open-space-toolkit-astrodynamics/issues/643 after
    // the logic was switched to use absolute instants instead of relative durations.
    const Shared<Celestial> earthSPtr = std::make_shared<Celestial>(Earth::FromModels(
        std::make_shared<EarthGravitationalModel>(EarthGravitationalModel::Type::EGM96, std::nullopt, 12, 12),
        nullptr,
        std::make_shared<EarthAtmosphericModel>(EarthAtmosphericModel::Type::Exponential)
    ));

    const Instant initialInstant = Instant::DateTime(DateTime(2026, 1, 1, 0, 0, 0, 0, 0), Scale::UTC);
    const Shared<const CoordinateBroker> coordinateBrokerSPtr = std::make_shared<CoordinateBroker>(CoordinateBroker({
        CartesianPosition::Default(),
        CartesianVelocity::Default(),
        CoordinateSubset::Mass(),
        CoordinateSubset::SurfaceArea(),
        CoordinateSubset::DragCoefficient(),
    }));

    const double crossSectionalArea = 2.2325;
    const double dragCoefficient = 1.8033367005025;

    VectorXd initialCoordinates(9);
    initialCoordinates << 1364745.6311035044, 6081608.288764103, -3009739.0476152804,  // position (m)
        368.80982226000657, -3421.284241386021, -6759.820581456799,                    // velocity (m/s)
        193.3655889361863,                                                             // mass (kg)
        crossSectionalArea, dragCoefficient;

    const State initialState(initialInstant, initialCoordinates, Frame::GCRF(), coordinateBrokerSPtr);

    const Composite satelliteGeometry = Composite(Cuboid(
        {0.0, 0.0, 0.0},
        {ostk::mathematics::object::Vector3d {1.0, 0.0, 0.0},
         ostk::mathematics::object::Vector3d {0.0, 1.0, 0.0},
         ostk::mathematics::object::Vector3d {0.0, 0.0, 1.0}},
        {1.0, 0.0, 0.0}
    ));

    const SatelliteSystem satelliteSystem(
        Mass::Kilograms(187.7),  // dry mass
        satelliteGeometry,
        Matrix3d::Identity(),
        crossSectionalArea,
        dragCoefficient,
        PropulsionSystem(0.0161, 1140.26)  // thrust (N), specific impulse (s)
    );

    const BrouwerLyddaneMeanLong initialBLM = BrouwerLyddaneMeanLong::Cartesian(
        {initialState.getPosition(), initialState.getVelocity()},
        EarthGravitationalModel::EGM2008.gravitationalParameter_
    );

    const Environment environment(initialInstant, {earthSPtr});
    const Array<Shared<Dynamics>> dynamics = Dynamics::FromEnvironment(environment);

    const BrouwerLyddaneMeanLong blm = BrouwerLyddaneMeanLong::Cartesian(
        {initialState.getPosition(), initialState.getVelocity()},
        EarthGravitationalModel::EGM2008.gravitationalParameter_
    );
    const COE blmAsCOE = blm.toCOE();

    const double targetSMA = 6918136.0;
    const COE targetCOE = {
        Length::Meters(targetSMA),
        0.0010689,
        blmAsCOE.getInclination(),
        blmAsCOE.getRaan(),
        Angle::Degrees(90.0),
        blmAsCOE.getTrueAnomaly(),
    };

    const QLaw::Parameters qlawParams = {
        {
            {COE::Element::SemiMajorAxis, {1.0, 200.0}},
            {COE::Element::Eccentricity, {1.0, 0.0010689 * 0.05}},
            {COE::Element::Aop, {1.0, Angle::Degrees(0.5).inRadians()}},
        },
        3,                           // m
        4,                           // n
        2,                           // r
        0.01,                        // b
        100,                         // k
        0.0,                         // periapsisWeight
        Length::Kilometers(6578.0),  // minimumPeriapsisRadius
        0.8,
        0.8,
    };

    const Shared<QLaw> qlawSPtr = std::make_shared<QLaw>(
        targetCOE,
        EarthGravitationalModel::EGM2008.gravitationalParameter_,
        qlawParams,
        QLaw::COEDomain::BrouwerLyddaneMeanLong,
        QLaw::GradientStrategy::FiniteDifference
    );

    const Shared<Thruster> thrusterSPtr = std::make_shared<Thruster>(satelliteSystem, qlawSPtr);

    const Duration maximumSimulationDuration = Duration::Hours(2.0);

    const Shared<RealCondition> smaLowerBoundConditionSPtr =
        std::make_shared<RealCondition>(OrbitalElementCondition::SemiMajorAxis(
            OrbitalElementCondition::Theory::BrouwerLyddaneMeanLong,
            RealCondition::Criterion::StrictlyPositive,
            Frame::GCRF(),
            targetSMA,
            EarthGravitationalModel::EGM2008.gravitationalParameter_
        ));
    const Shared<RealCondition> smaUpperBoundConditionSPtr =
        std::make_shared<RealCondition>(OrbitalElementCondition::SemiMajorAxis(
            OrbitalElementCondition::Theory::BrouwerLyddaneMeanLong,
            RealCondition::Criterion::StrictlyNegative,
            Frame::GCRF(),
            2.0 * targetSMA,
            EarthGravitationalModel::EGM2008.gravitationalParameter_
        ));
    const Shared<LogicalCondition> endConditionSPtr = std::make_shared<LogicalCondition>(
        "SMA Target Range",
        LogicalCondition::Type::And,
        Array<Shared<EventCondition>> {smaLowerBoundConditionSPtr, smaUpperBoundConditionSPtr}
    );

    const LocalOrbitalFrameFactory tnwFactory = LocalOrbitalFrameFactory::TNW(Frame::GCRF());

    const Segment maneuverSegment = Segment::Maneuver(
        "QLaw Maneuver Segment",
        endConditionSPtr,
        thrusterSPtr,
        dynamics,
        defaultNumericalSolver_,
        Segment::ManeuverConstraints(
            Duration::Minutes(16.0),
            {{Duration::Minutes(16.0), Segment::MaximumManeuverDurationViolationStrategy::Center}},
            Duration::Minutes(26.0)
        )
    );

    const Segment::Solution solution = maneuverSegment.solve(initialState, maximumSimulationDuration);

    EXPECT_FALSE(solution.states.isEmpty());

    // The states should be strictly monotonic and the maneuvers should be extracted without errors
    ASSERT_STATES_ARE_STRICTLY_MONOTONIC(solution.states);
    EXPECT_NO_THROW(solution.extractManeuvers(Frame::GCRF()));
}

TEST_F(OpenSpaceToolkit_Astrodynamics_Trajectory_Segment, Regression_Solve_ManeuverWithALeadingZeroMassFlowRateState)
{
    // This test reproduces an issue where a maneuver with a leading zero mass flow rate state was produced.
    //
    // It was fixed in https://github.com/open-space-collective/open-space-toolkit-astrodynamics/pull/646
    const Shared<Celestial> earthSPtr = std::make_shared<Celestial>(Earth::FromModels(
        std::make_shared<EarthGravitationalModel>(EarthGravitationalModel::Type::EGM96, std::nullopt, 0, 0),
        nullptr,
        nullptr
    ));

    const Instant initialInstant = Instant::DateTime(DateTime(2025, 1, 1, 0, 0, 0, 0, 0), Scale::UTC);
    const Shared<const CoordinateBroker> coordinateBrokerSPtr = std::make_shared<CoordinateBroker>(CoordinateBroker({
        CartesianPosition::Default(),
        CartesianVelocity::Default(),
        CoordinateSubset::Mass(),
        CoordinateSubset::SurfaceArea(),
        CoordinateSubset::DragCoefficient(),
    }));

    const double crossSectionalArea = 2.5;
    const double dragCoefficient = 2.2;

    VectorXd initialCoordinates(9);
    initialCoordinates << 6878137.0, 0.0, 0.0,  // position (m)
        0.0, 0.0, 7612.608173223869,            // velocity (m/s)
        200.0,                                  // mass (kg)
        crossSectionalArea, dragCoefficient;

    const State initialState(initialInstant, initialCoordinates, Frame::GCRF(), coordinateBrokerSPtr);

    const Composite satelliteGeometry = Composite(Cuboid(
        {0.0, 0.0, 0.0},
        {ostk::mathematics::object::Vector3d {1.0, 0.0, 0.0},
         ostk::mathematics::object::Vector3d {0.0, 1.0, 0.0},
         ostk::mathematics::object::Vector3d {0.0, 0.0, 1.0}},
        {1.0, 0.0, 0.0}
    ));

    const SatelliteSystem satelliteSystem(
        Mass::Kilograms(180.0),  // dry mass
        satelliteGeometry,
        Matrix3d::Identity(),
        0.0,                             // crossSectionalArea (not used in Python's propulsion system)
        0.0,                             // dragCoefficient (not used in Python's propulsion system)
        PropulsionSystem(0.017, 1244.0)  // thrust (N), specific impulse (s)
    );

    const Environment environment(earthSPtr, {std::make_shared<Sun>(Sun::Default())}, initialInstant);
    const Array<Shared<Dynamics>> dynamics = Dynamics::FromEnvironment(environment);

    const COE targetCOE = {
        Length::Meters(10.0e10),
        0.0,                    // eccentricity
        Angle::Degrees(70.5),   // inclination (middle of 70-71 deg range)
        Angle::Degrees(170.5),  // RAAN (middle of 170-171 deg range)
        Angle::Degrees(0.0),    // AoP
        Angle::Degrees(0.0),    // true anomaly
    };

    const QLaw::Parameters qlawParams = {
        {
            {COE::Element::SemiMajorAxis, {1.0, 500.0}},
            {COE::Element::Inclination, {1.0, Angle::Degrees(1.0).inRadians()}},
            {COE::Element::Raan, {1.0, Angle::Degrees(1.0).inRadians()}},
        },
        3,                           // m
        4,                           // n
        2,                           // r
        0.01,                        // b
        100,                         // k
        0.0,                         // periapsisWeight
        Length::Kilometers(6578.0),  // minimumPeriapsisRadius
        0.8,                         // relativeEffectivityThreshold
        0.8,                         // absoluteEffectivityThreshold
    };

    const Shared<QLaw> qlawSPtr = std::make_shared<QLaw>(
        targetCOE,
        earthSPtr->getGravitationalParameter(),
        qlawParams,
        QLaw::COEDomain::BrouwerLyddaneMeanLong,
        QLaw::GradientStrategy::FiniteDifference
    );

    const Shared<Thruster> thrusterSPtr = std::make_shared<Thruster>(satelliteSystem, qlawSPtr);

    const Duration maximumSimulationDuration = Duration::Hours(2.0);

    const Shared<InstantCondition> endConditionSPtr = std::make_shared<InstantCondition>(
        InstantCondition::Criterion::PositiveCrossing, initialInstant + maximumSimulationDuration
    );

    const LocalOrbitalFrameFactory tnwFactory = LocalOrbitalFrameFactory::TNW(Frame::GCRF());

    const Segment maneuverSegment = Segment::Maneuver(
        "QLaw Maneuver Segment",
        endConditionSPtr,
        thrusterSPtr,
        dynamics,
        defaultNumericalSolver_,
        Segment::ManeuverConstraints(
            Duration::Minutes(10.0),
            {{Duration::Minutes(60.0), Segment::MaximumManeuverDurationViolationStrategy::Center}},
            Duration::Minutes(15.0),
            std::nullopt,
            {{tnwFactory, std::nullopt}}
        )
    );

    EXPECT_NO_THROW(maneuverSegment.solve(initialState, maximumSimulationDuration));
}

TEST_F(OpenSpaceToolkit_Astrodynamics_Trajectory_Segment, Regression_Solve_NegativeMassFlowRateAfterZeroMassFlowRate)
{
    // This test reproduces an issue where segment the guidance law was not producing intermittent thrusting
    // when extracting the maneuvers over the valid intervals. Leading to a negative mass flow rate after a zero mass
    // flow rate error.
    //
    // Solved in https://github.com/open-space-collective/open-space-toolkit-astrodynamics/issues/679 after
    // the logic was switched to use an ungated thruster instance instead of the original guidance law.
    const Shared<Celestial> earthSPtr = std::make_shared<Celestial>(Earth::FromModels(
        std::make_shared<EarthGravitationalModel>(EarthGravitationalModel::Type::EGM96, std::nullopt, 70, 70),
        nullptr,
        std::make_shared<EarthAtmosphericModel>(EarthAtmosphericModel::Type::NRLMSISE00)
    ));

    const Instant initialInstant = Instant::DateTime(DateTime(2023, 1, 1, 18, 0, 0, 0, 0, 1), Scale::UTC);
    const Shared<const CoordinateBroker> coordinateBrokerSPtr = std::make_shared<CoordinateBroker>(CoordinateBroker({
        CartesianPosition::Default(),
        CartesianVelocity::Default(),
        CoordinateSubset::Mass(),
        CoordinateSubset::SurfaceArea(),
        CoordinateSubset::DragCoefficient(),
    }));

    const double crossSectionalArea = 2.0;
    const double dragCoefficient = 2.2;

    VectorXd initialCoordinates(9);
    initialCoordinates << 4141052.135164462, -638420.8286888569, 5579826.913978569,  // position (m)
        -6087.65700892022, -615.1066986905043, 4437.17365569159,                     // velocity (m/s)
        219.9896334604908,                                                           // mass (kg)
        crossSectionalArea, dragCoefficient;

    const State initialState(initialInstant, initialCoordinates, Frame::GCRF(), coordinateBrokerSPtr);

    const Composite satelliteGeometry = Composite(Cuboid(
        {0.0, 0.0, 0.0},
        {ostk::mathematics::object::Vector3d {1.0, 0.0, 0.0},
         ostk::mathematics::object::Vector3d {0.0, 1.0, 0.0},
         ostk::mathematics::object::Vector3d {0.0, 0.0, 1.0}},
        {1.0, 0.0, 0.0}
    ));

    const SatelliteSystem satelliteSystem(
        Mass::Kilograms(180.0),  // dry mass
        satelliteGeometry,
        Matrix3d::Identity(),
        crossSectionalArea,
        dragCoefficient,
        PropulsionSystem(16.1e-3, 1140.26)  // thrust (N), specific impulse (s)
    );

    const Environment environment(
        initialInstant, {earthSPtr, std::make_shared<Sun>(Sun::Default()), std::make_shared<Moon>(Moon::Default())}
    );
    const Array<Shared<Dynamics>> dynamics = Dynamics::FromEnvironment(environment);

    // Q-Law targeting only SMA, lowering it from ~6_981_000 m to 6_979_500 m.
    // Weight 1.0 / tolerance 0.0 mirrors the FDTk Strategy convention.
    const COE targetCOE = {
        Length::Meters(6979500.0),
        0.0,
        Angle::Degrees(0.0),
        Angle::Degrees(0.0),
        Angle::Degrees(0.0),
        Angle::Degrees(0.0),
    };

    const QLaw::Parameters qlawParams = {
        {
            {COE::Element::SemiMajorAxis, {1.0, 0.0}},
        },
        3,                           // m
        4,                           // n
        2,                           // r
        0.01,                        // b
        100,                         // k
        0.0,                         // periapsisWeight
        Length::Kilometers(6578.0),  // minimumPeriapsisRadius
        0.30,                        // absoluteEffectivityThreshold
        0.30,                        // relativeEffectivityThreshold
    };

    const Shared<QLaw> qlawSPtr = std::make_shared<QLaw>(
        targetCOE,
        earthSPtr->getGravitationalParameter(),
        qlawParams,
        QLaw::COEDomain::BrouwerLyddaneMeanLong,
        QLaw::GradientStrategy::Analytical
    );

    const Shared<Thruster> thrusterSPtr = std::make_shared<Thruster>(satelliteSystem, qlawSPtr);

    const NumericalSolver numericalSolver = {
        NumericalSolver::LogType::NoLog,
        NumericalSolver::StepperType::RungeKuttaFehlberg78,
        5.0,
        1.0e-12,
        1.0e-12,
        RootSolver::Default(),
    };

    const Shared<InstantCondition> segmentEndCondition = std::make_shared<InstantCondition>(
        InstantCondition::Criterion::PositiveCrossing, initialInstant + Duration::Hours(4.0)
    );

    const Segment maneuverSegment = Segment::Maneuver(
        "Maneuver (Enforced Fixed LOF Attitude)",
        segmentEndCondition,
        thrusterSPtr,
        dynamics,
        numericalSolver,
        Segment::ManeuverConstraints(
            // minimum maneuver duration
            Duration::Minutes(5.0),
            // maximum maneuver duration
            {{Duration::Minutes(40.0), Segment::MaximumManeuverDurationViolationStrategy::Center}},
            // minimum separation
            Duration::Minutes(27.0),
            std::nullopt,
            {{LocalOrbitalFrameFactory::VNC(Frame::GCRF()), std::nullopt}}
        )
    );

    const Array<Interval> previousManeuverIntervals = {
        Interval::Closed(
            Instant::DateTime(DateTime(2023, 1, 1, 0, 0, 5, 41, 353, 465), Scale::UTC),
            Instant::DateTime(DateTime(2023, 1, 1, 0, 40, 5, 41, 353, 465), Scale::UTC)
        ),
        Interval::Closed(
            Instant::DateTime(DateTime(2023, 1, 1, 1, 29, 3, 414, 462, 5), Scale::UTC),
            Instant::DateTime(DateTime(2023, 1, 1, 2, 9, 3, 414, 462, 5), Scale::UTC)
        ),
        Interval::Closed(
            Instant::DateTime(DateTime(2023, 1, 1, 2, 57, 59, 0, 864, 446), Scale::UTC),
            Instant::DateTime(DateTime(2023, 1, 1, 3, 37, 59, 0, 864, 446), Scale::UTC)
        ),
    };

    EXPECT_NO_THROW(maneuverSegment.solve(initialState, Duration::Days(30.0), previousManeuverIntervals));
}

TEST_F(
    OpenSpaceToolkit_Astrodynamics_Trajectory_Segment,
    Regression_Solve_NegativeMassFlowRateAfterZeroMassFlowRate_UngatedQLawAroundLeastEffectiveTrueAnomaly
)
{
    // This test reproduces an issue where the ungated Q-Law, used to extract the maneuvers, stopped thrusting around
    // the least effective true anomaly. Leading to a negative mass flow rate after a zero mass flow rate error.
    //
    // The ungated Q-Law used to set the effectivity thresholds to 0.0 rather than disabling them. As the effectivities
    // are evaluated against a discretized true anomaly grid, the relative effectivity is (slightly) negative when the
    // current true anomaly is less effective than every sampled one, which happens in between the two grid points
    // surrounding the least effective true anomaly.
    //
    // Here, the semi-major axis is raised on an eccentric orbit, and the maneuver (centered by the maximum maneuver
    // duration constraint) goes through the apoapsis, which is the least effective true anomaly.
    //
    // It was fixed in https://github.com/open-space-collective/open-space-toolkit-astrodynamics/pull/782
    const Shared<Celestial> earthSPtr = std::make_shared<Celestial>(Earth::FromModels(
        std::make_shared<EarthGravitationalModel>(EarthGravitationalModel::Type::EGM96, std::nullopt, 0, 0),
        nullptr,
        nullptr
    ));

    const Instant initialInstant = Instant::DateTime(DateTime(2025, 1, 1, 0, 0, 0), Scale::UTC);

    // Apoapsis is reached ~15 minutes after the initial instant
    const COE initialCOE = {
        Length::Meters(7000.0e3),
        0.01,
        Angle::Degrees(98.0),
        Angle::Degrees(0.0),
        Angle::Degrees(0.0),
        Angle::Degrees(125.35),
    };

    const COE::CartesianState cartesianState =
        initialCOE.getCartesianState(earthSPtr->getGravitationalParameter(), Frame::GCRF());

    const Shared<const CoordinateBroker> coordinateBrokerSPtr = std::make_shared<CoordinateBroker>(CoordinateBroker({
        CartesianPosition::Default(),
        CartesianVelocity::Default(),
        CoordinateSubset::Mass(),
    }));

    VectorXd initialCoordinates(7);
    initialCoordinates << cartesianState.first.getCoordinates(), cartesianState.second.getCoordinates(), 200.0;

    const State initialState(initialInstant, initialCoordinates, Frame::GCRF(), coordinateBrokerSPtr);

    const Composite satelliteGeometry = Composite(Cuboid(
        {0.0, 0.0, 0.0},
        {ostk::mathematics::object::Vector3d {1.0, 0.0, 0.0},
         ostk::mathematics::object::Vector3d {0.0, 1.0, 0.0},
         ostk::mathematics::object::Vector3d {0.0, 0.0, 1.0}},
        {1.0, 0.0, 0.0}
    ));

    const SatelliteSystem satelliteSystem(
        Mass::Kilograms(180.0),  // dry mass
        satelliteGeometry,
        Matrix3d::Identity(),
        0.0,
        0.0,
        PropulsionSystem(0.1, 1500.0)  // thrust (N), specific impulse (s)
    );

    const Environment environment(initialInstant, {earthSPtr});
    const Array<Shared<Dynamics>> dynamics = Dynamics::FromEnvironment(environment);

    // Q-Law targeting only SMA, without effectivity thresholds: the (gated) Q-Law thrusts continuously
    const COE targetCOE = {
        Length::Meters(7010.0e3),
        0.0,
        Angle::Degrees(0.0),
        Angle::Degrees(0.0),
        Angle::Degrees(0.0),
        Angle::Degrees(0.0),
    };

    const QLaw::Parameters qlawParams = {
        {
            {COE::Element::SemiMajorAxis, {1.0, 0.0}},
        },
    };

    const Shared<QLaw> qlawSPtr = std::make_shared<QLaw>(
        targetCOE,
        earthSPtr->getGravitationalParameter(),
        qlawParams,
        QLaw::COEDomain::Osculating,
        QLaw::GradientStrategy::Analytical
    );

    const Shared<Thruster> thrusterSPtr = std::make_shared<Thruster>(satelliteSystem, qlawSPtr);

    const Shared<InstantCondition> segmentEndCondition = std::make_shared<InstantCondition>(
        InstantCondition::Criterion::PositiveCrossing, initialInstant + Duration::Minutes(30.0)
    );

    const Segment maneuverSegment = Segment::Maneuver(
        "QLaw Maneuver Segment",
        segmentEndCondition,
        thrusterSPtr,
        dynamics,
        defaultNumericalSolver_,
        Segment::ManeuverConstraints(
            std::nullopt,
            {{Duration::Minutes(10.0), Segment::MaximumManeuverDurationViolationStrategy::Center}},
            Duration::Minutes(30.0)
        )
    );

    const Segment::Solution solution = maneuverSegment.solve(initialState, Duration::Hours(1.0));

    const Array<Maneuver> maneuvers = solution.extractManeuvers(Frame::GCRF());

    // The 30 minute candidate maneuver is centered down to 10 minutes, and thrusts throughout
    ASSERT_EQ(maneuvers.getSize(), 1);
    EXPECT_TRUE(maneuvers[0].getInterval().getStart().isNear(
        initialInstant + Duration::Minutes(10.0), Duration::Microseconds(1.0)
    ));
    EXPECT_TRUE(maneuvers[0].getInterval().getEnd().isNear(
        initialInstant + Duration::Minutes(20.0), Duration::Microseconds(1.0)
    ));
}

TEST_F(
    OpenSpaceToolkit_Astrodynamics_Trajectory_Segment, Regression_Solve_ThrustArcsBelowMinimumDurationAreNotPropagated
)
{
    // This test reproduces an issue where the (gated) Q-Law thrust arcs that were shorter than an integration step,
    // and thus too short to be extracted as a maneuver, were kept (thrusting) in the segment solution states. The
    // segment solution was thus consuming propellant outside of any of its (constraint compliant) maneuvers, e.g. in
    // thrust arcs shorter than the minimum maneuver duration.
    //
    // All the thrust in the segment solution must belong to an accepted maneuver.
    //
    // It tests the fix: https://github.com/open-space-collective/open-space-toolkit-astrodynamics/pull/783
    const Shared<Celestial> earthSPtr = std::make_shared<Celestial>(Earth::FromModels(
        std::make_shared<EarthGravitationalModel>(EarthGravitationalModel::Type::EGM96, std::nullopt, 10, 10),
        nullptr,
        nullptr
    ));

    const Instant initialInstant = Instant::DateTime(DateTime(2025, 6, 1, 0, 0, 0), Scale::UTC);

    const Shared<const CoordinateBroker> coordinateBrokerSPtr = std::make_shared<CoordinateBroker>(CoordinateBroker({
        CartesianPosition::Default(),
        CartesianVelocity::Default(),
        CoordinateSubset::Mass(),
    }));

    VectorXd initialCoordinates(7);
    initialCoordinates << 4537950.954720103, 5300527.859047664, -27918.641444676985,  // position (m)
        802.0014841065088, -659.0524967221168, 7488.341696993497,                     // velocity (m/s)
        221.1;                                                                        // mass (kg)

    const State initialState(initialInstant, initialCoordinates, Frame::GCRF(), coordinateBrokerSPtr);

    const Composite satelliteGeometry = Composite(Cuboid(
        {0.0, 0.0, 0.0},
        {ostk::mathematics::object::Vector3d {1.0, 0.0, 0.0},
         ostk::mathematics::object::Vector3d {0.0, 1.0, 0.0},
         ostk::mathematics::object::Vector3d {0.0, 0.0, 1.0}},
        {1.0, 0.0, 0.0}
    ));

    const SatelliteSystem satelliteSystem(
        Mass::Kilograms(210.4),  // dry mass
        satelliteGeometry,
        Matrix3d::Identity(),
        0.0,
        0.0,
        PropulsionSystem(0.01552, 1140.26)  // thrust (N), specific impulse (s)
    );

    const Environment environment(initialInstant, {earthSPtr});
    const Array<Shared<Dynamics>> dynamics = Dynamics::FromEnvironment(environment);

    // Station keeping Q-Law, whose effectivity thresholds and tolerances switch the thrust on and off frequently
    const COE targetCOE = {
        Length::Meters(6971958.720926859),
        0.0012137624258997826,
        Angle::Degrees(97.7879967275102),
        Angle::Degrees(0.0),
        Angle::Degrees(89.99664968504604),
        Angle::Degrees(0.0),
    };

    const QLaw::Parameters qlawParams = {
        {
            {COE::Element::SemiMajorAxis, {3.0, 3.0 * 2.0}},
            {COE::Element::Eccentricity, {1.0, 2.0e-6}},
            {COE::Element::Aop, {1.0, Angle::Degrees(0.1).inRadians()}},
            {COE::Element::Inclination, {0.1, 0.1 * Angle::Degrees(1.0e-3).inRadians()}},
        },
        3,                           // m
        4,                           // n
        2,                           // r
        0.01,                        // b
        100,                         // k
        0.0,                         // periapsisWeight
        Length::Kilometers(6578.0),  // minimumPeriapsisRadius
        0.5,                         // absoluteEffectivityThreshold
        0.5,                         // relativeEffectivityThreshold
    };

    const Shared<QLaw> qlawSPtr = std::make_shared<QLaw>(
        targetCOE,
        earthSPtr->getGravitationalParameter(),
        qlawParams,
        QLaw::COEDomain::BrouwerLyddaneMeanShort,
        QLaw::GradientStrategy::Analytical,
        Frame::CIRF()
    );

    const Shared<Thruster> thrusterSPtr = std::make_shared<Thruster>(satelliteSystem, qlawSPtr);

    const NumericalSolver numericalSolver = {
        NumericalSolver::LogType::NoLog,
        NumericalSolver::StepperType::RungeKuttaFehlberg78,
        30.0,
        1.0e-12,
        1.0e-12,
        RootSolver::Default(),
    };

    const Shared<InstantCondition> segmentEndCondition = std::make_shared<InstantCondition>(
        InstantCondition::Criterion::StrictlyPositive, initialInstant + Duration::Seconds(6000.0)
    );

    const Duration minimumManeuverDuration = Duration::Seconds(60.0);

    const Segment maneuverSegment = Segment::Maneuver(
        "QLaw Maneuver Segment",
        segmentEndCondition,
        thrusterSPtr,
        dynamics,
        numericalSolver,
        Segment::ManeuverConstraints(minimumManeuverDuration)
    );

    const Segment::Solution solution = maneuverSegment.solve(initialState, Duration::Seconds(7000.0));

    ASSERT_STATES_ARE_STRICTLY_MONOTONIC(solution.states);

    const Array<Maneuver> maneuvers = solution.extractManeuvers(Frame::GCRF());

    ASSERT_FALSE(maneuvers.isEmpty());

    // Every maneuver complies with the minimum maneuver duration constraint
    for (const Maneuver& maneuver : maneuvers)
    {
        EXPECT_GE(maneuver.getInterval().getDuration(), minimumManeuverDuration);
    }

    // The propellant consumed by the segment solution is the one consumed by its maneuvers
    double maneuversDeltaMass = 0.0;

    for (const Maneuver& maneuver : maneuvers)
    {
        maneuversDeltaMass += maneuver.calculateDeltaMass().inKilograms();
    }

    EXPECT_NEAR(solution.computeDeltaMass().inKilograms(), maneuversDeltaMass, 1.0e-3 * maneuversDeltaMass);

    // Every thrust arc of the segment solution (i.e. consecutive states over which mass is consumed) belongs to a
    // maneuver, and complies with the minimum maneuver duration constraint
    Array<Interval> thrustArcs = Array<Interval>::Empty();

    for (Size i = 0; i < solution.states.getSize() - 1; ++i)
    {
        const State& state = solution.states[i];
        const State& nextState = solution.states[i + 1];

        if (nextState.extractCoordinate(CoordinateSubset::Mass())[0] >=
            state.extractCoordinate(CoordinateSubset::Mass())[0])
        {
            continue;
        }

        if (!thrustArcs.isEmpty() && thrustArcs.accessLast().getEnd() == state.getInstant())
        {
            thrustArcs.accessLast() = Interval::Closed(thrustArcs.accessLast().getStart(), nextState.getInstant());
        }
        else
        {
            thrustArcs.add(Interval::Closed(state.getInstant(), nextState.getInstant()));
        }
    }

    ASSERT_EQ(thrustArcs.getSize(), maneuvers.getSize());

    for (Size i = 0; i < thrustArcs.getSize(); ++i)
    {
        EXPECT_GE(thrustArcs[i].getDuration(), minimumManeuverDuration) << thrustArcs[i];
        EXPECT_EQ(thrustArcs[i], maneuvers[i].getInterval());
    }
}

TEST_F(OpenSpaceToolkit_Astrodynamics_Trajectory_Segment, StringFromMaximumManeuverDurationViolationStrategy)
{
    {
        EXPECT_EQ(
            "Fail",
            Segment::StringFromMaximumManeuverDurationViolationStrategy(
                Segment::MaximumManeuverDurationViolationStrategy::Fail
            )
        );
        EXPECT_EQ(
            "Skip",
            Segment::StringFromMaximumManeuverDurationViolationStrategy(
                Segment::MaximumManeuverDurationViolationStrategy::Skip
            )
        );
        EXPECT_EQ(
            "TruncateEnd",
            Segment::StringFromMaximumManeuverDurationViolationStrategy(
                Segment::MaximumManeuverDurationViolationStrategy::TruncateEnd
            )
        );
        EXPECT_EQ(
            "TruncateStart",
            Segment::StringFromMaximumManeuverDurationViolationStrategy(
                Segment::MaximumManeuverDurationViolationStrategy::TruncateStart
            )
        );
        EXPECT_EQ(
            "Center",
            Segment::StringFromMaximumManeuverDurationViolationStrategy(
                Segment::MaximumManeuverDurationViolationStrategy::Center
            )
        );
        EXPECT_EQ(
            "Chunk",
            Segment::StringFromMaximumManeuverDurationViolationStrategy(
                Segment::MaximumManeuverDurationViolationStrategy::Chunk
            )
        );
    }
}
