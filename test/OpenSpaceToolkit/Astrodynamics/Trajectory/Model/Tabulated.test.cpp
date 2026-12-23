/// Apache License 2.0

#include <algorithm>

#include <OpenSpaceToolkit/Core/Container/Array.hpp>
#include <OpenSpaceToolkit/Core/Container/Map.hpp>
#include <OpenSpaceToolkit/Core/Type/Shared.hpp>
#include <OpenSpaceToolkit/Core/Type/Unique.hpp>

#include <OpenSpaceToolkit/Mathematics/CurveFitting/Interpolator.hpp>
#include <OpenSpaceToolkit/Mathematics/Object/Vector.hpp>

#include <OpenSpaceToolkit/Physics/Coordinate/Frame.hpp>
#include <OpenSpaceToolkit/Physics/Coordinate/Position.hpp>
#include <OpenSpaceToolkit/Physics/Coordinate/Velocity.hpp>
#include <OpenSpaceToolkit/Physics/Time/DateTime.hpp>
#include <OpenSpaceToolkit/Physics/Time/Duration.hpp>
#include <OpenSpaceToolkit/Physics/Time/Instant.hpp>
#include <OpenSpaceToolkit/Physics/Time/Scale.hpp>

#include <OpenSpaceToolkit/Astrodynamics/Trajectory/Model/Tabulated.hpp>
#include <OpenSpaceToolkit/Astrodynamics/Trajectory/State.hpp>
#include <OpenSpaceToolkit/Astrodynamics/Trajectory/State/CoordinateSubset.hpp>
#include <OpenSpaceToolkit/Astrodynamics/Trajectory/State/CoordinateSubset/AngularVelocity.hpp>
#include <OpenSpaceToolkit/Astrodynamics/Trajectory/State/CoordinateSubset/CartesianAcceleration.hpp>
#include <OpenSpaceToolkit/Astrodynamics/Trajectory/State/CoordinateSubset/CartesianPosition.hpp>
#include <OpenSpaceToolkit/Astrodynamics/Trajectory/State/CoordinateSubset/CartesianVelocity.hpp>

#include <Global.test.hpp>

using ostk::core::container::Array;
using ostk::core::container::Map;
using ostk::core::type::Shared;
using ostk::core::type::Size;
using ostk::core::type::Unique;

using ostk::mathematics::curvefitting::Interpolator;
using ostk::mathematics::object::VectorXd;

using ostk::physics::coordinate::Frame;
using ostk::physics::coordinate::Position;
using ostk::physics::coordinate::Velocity;
using ostk::physics::time::DateTime;
using ostk::physics::time::Duration;
using ostk::physics::time::Instant;
using ostk::physics::time::Interval;
using ostk::physics::time::Scale;

using ostk::astrodynamics::trajectory::Model;
using ostk::astrodynamics::trajectory::model::Tabulated;
using ostk::astrodynamics::trajectory::State;
using ostk::astrodynamics::trajectory::state::CoordinateSubset;
using ostk::astrodynamics::trajectory::state::coordinatesubset::AngularVelocity;
using ostk::astrodynamics::trajectory::state::coordinatesubset::CartesianAcceleration;
using ostk::astrodynamics::trajectory::state::coordinatesubset::CartesianPosition;
using ostk::astrodynamics::trajectory::state::coordinatesubset::CartesianVelocity;

class OpenSpaceToolkit_Astrodynamics_Trajectory_Model_Tabulated : public ::testing::Test
{
   protected:
    void SetUp() override
    {
        const Instant startInstant = Instant::DateTime(DateTime::Parse("2018-01-01 00:00:00.000"), Scale::UTC);

        for (Size i = 0; i < 10; ++i)
        {
            states_.add(State(
                startInstant + Duration::Minutes(static_cast<double>(i)),
                Position::Meters({1.0 + i, 2.0 + 2.0 * i, 3.0 + 3.0 * i}, Frame::GCRF()),
                Velocity::MetersPerSecond({4.0 + i, 5.0 + i, 6.0 + i}, Frame::GCRF())
            ));
        }
    }

    Array<State> states_ = Array<State>::Empty();
};

TEST_F(OpenSpaceToolkit_Astrodynamics_Trajectory_Model_Tabulated, Constructor)
{
    {
        const Map<Shared<const CoordinateSubset>, Interpolator::Type> interpolationTypes = {
            {CartesianPosition::Default(), Interpolator::Type::CubicSpline},
            {CartesianVelocity::Default(), Interpolator::Type::Linear},
        };

        const Tabulated tabulated(states_, interpolationTypes);

        EXPECT_EQ(tabulated.getInterval().getStart(), states_.getFirst().getInstant());
        EXPECT_EQ(tabulated.getInterval().getEnd(), states_.getLast().getInstant());
    }

    // Coordinate subsets in the map that are not present in the states are ignored (no error).
    {
        const Map<Shared<const CoordinateSubset>, Interpolator::Type> interpolationTypes = {
            {CartesianPosition::Default(), Interpolator::Type::CubicSpline},
            {CartesianVelocity::Default(), Interpolator::Type::Linear},
            {CoordinateSubset::Mass(), Interpolator::Type::BarycentricRational},
            {CoordinateSubset::DragCoefficient(), Interpolator::Type::ZeroOrder},
        };

        EXPECT_NO_THROW(Tabulated(states_, interpolationTypes));
    }

    // A per-subset map assigning the same type to every subset must behave identically to the single-type
    // constructor.
    {
        const Map<Shared<const CoordinateSubset>, Interpolator::Type> interpolationTypes = {
            {CartesianPosition::Default(), Interpolator::Type::CubicSpline},
            {CartesianVelocity::Default(), Interpolator::Type::CubicSpline},
        };

        const Tabulated tabulatedFromMap(states_, interpolationTypes);
        const Tabulated tabulatedFromType(states_, Interpolator::Type::CubicSpline);

        EXPECT_TRUE(tabulatedFromMap == tabulatedFromType);

        for (Size i = 0; i < states_.getSize() - 1; ++i)
        {
            const Instant instant = states_[i].getInstant() + Duration::Seconds(13.0);

            const VectorXd fromMapCoordinates = tabulatedFromMap.calculateStateAt(instant).getCoordinates();
            const VectorXd fromTypeCoordinates = tabulatedFromType.calculateStateAt(instant).getCoordinates();

            EXPECT_TRUE(fromMapCoordinates.isApprox(fromTypeCoordinates, 1e-12));
        }
    }

    // The states contain CartesianVelocity but no interpolation type is provided for it.
    {
        const Map<Shared<const CoordinateSubset>, Interpolator::Type> interpolationTypes = {
            {CartesianPosition::Default(), Interpolator::Type::CubicSpline},
        };

        EXPECT_THROW({ const Tabulated tabulated(states_, interpolationTypes); }, ostk::core::error::RuntimeError);
    }

    // Distinct per-subset types must produce a model distinct from any single-type model.
    {
        const Map<Shared<const CoordinateSubset>, Interpolator::Type> interpolationTypes = {
            {CartesianPosition::Default(), Interpolator::Type::CubicSpline},
            {CartesianVelocity::Default(), Interpolator::Type::Linear},
        };

        const Tabulated tabulatedFromMap(states_, interpolationTypes);

        EXPECT_TRUE(tabulatedFromMap != Tabulated(states_, Interpolator::Type::CubicSpline));
        EXPECT_TRUE(tabulatedFromMap != Tabulated(states_, Interpolator::Type::Linear));

        const State state =
            tabulatedFromMap.calculateStateAt(states_.getFirst().getInstant() + Duration::Seconds(30.0));

        EXPECT_TRUE(state.getCoordinates().allFinite());
    }

    // The output frame is set by the constructor.
    {
        const Tabulated tabulated(states_, Interpolator::Type::Linear, Frame::ITRF());

        EXPECT_EQ(tabulated.getFrame(), Frame::ITRF());
    }

    // At least two states are required.
    {
        const Map<Shared<const CoordinateSubset>, Interpolator::Type> interpolationTypes = {
            {CartesianPosition::Default(), Interpolator::Type::Linear},
            {CartesianVelocity::Default(), Interpolator::Type::Linear},
        };

        const Array<State> oneState = {states_.getFirst()};

        EXPECT_THROW(Tabulated(Array<State>::Empty(), Interpolator::Type::Linear), ostk::core::error::runtime::Wrong);
        EXPECT_THROW(Tabulated(oneState, Interpolator::Type::Linear), ostk::core::error::runtime::Wrong);
        EXPECT_THROW(Tabulated(oneState, interpolationTypes), ostk::core::error::runtime::Wrong);
    }
}

TEST_F(OpenSpaceToolkit_Astrodynamics_Trajectory_Model_Tabulated, Default)
{
    {
        const Tabulated tabulated = Tabulated::Default(states_);

        // Position is interpolated using barycentric rational by default.
        EXPECT_EQ(tabulated.getInterpolationType(), Interpolator::Type::BarycentricRational);
    }

    // The output frame is set by the default constructor.
    {
        const Tabulated tabulated = Tabulated::Default(states_, Frame::ITRF());

        EXPECT_EQ(tabulated.getFrame(), Frame::ITRF());
    }
}

TEST_F(OpenSpaceToolkit_Astrodynamics_Trajectory_Model_Tabulated, OutputFrame)
{
    const Instant queryInstant = states_.getFirst().getInstant() + Duration::Seconds(30.0);

    // The default output frame is GCRF (backward-compatible behavior).
    {
        const Tabulated tabulated(states_, Interpolator::Type::Linear);

        EXPECT_EQ(tabulated.getFrame(), Frame::GCRF());
        EXPECT_EQ(tabulated.calculateStateAt(queryInstant).getFrame(), Frame::GCRF());
    }

    // An explicitly requested output frame is honored by calculateStateAt.
    {
        const Tabulated tabulatedGCRF(states_, Interpolator::Type::Linear, Frame::GCRF());
        const Tabulated tabulatedITRF(states_, Interpolator::Type::Linear, Frame::ITRF());

        EXPECT_EQ(tabulatedITRF.getFrame(), Frame::ITRF());

        const State stateGCRF = tabulatedGCRF.calculateStateAt(queryInstant);
        const State stateITRF = tabulatedITRF.calculateStateAt(queryInstant);

        EXPECT_EQ(stateITRF.getFrame(), Frame::ITRF());

        // Interpolation now happens directly in the output frame: at a tabulated node the ITRF result matches the
        // input state expressed in ITRF (linear interpolation reproduces the nodes exactly).
        const State nodeState = states_[3];
        EXPECT_TRUE(tabulatedITRF.calculateStateAt(nodeState.getInstant())
                        .getCoordinates()
                        .isApprox(nodeState.inFrame(Frame::ITRF()).getCoordinates(), 1e-8));

        // Away from the nodes, interpolating in ITRF and converting back to GCRF no longer recovers the GCRF
        // interpolation, because interpolation is performed in the output frame rather than the native frame.
        EXPECT_FALSE(stateITRF.inFrame(Frame::GCRF()).getCoordinates().isApprox(stateGCRF.getCoordinates(), 1e-8));
    }

    // The per-coordinate-subset constructor also honors the output frame.
    {
        const Map<Shared<const CoordinateSubset>, Interpolator::Type> interpolationTypes = {
            {CartesianPosition::Default(), Interpolator::Type::Linear},
            {CartesianVelocity::Default(), Interpolator::Type::Linear},
        };

        const Tabulated tabulated(states_, interpolationTypes, Frame::ITRF());

        EXPECT_EQ(tabulated.getFrame(), Frame::ITRF());
        EXPECT_EQ(tabulated.calculateStateAt(queryInstant).getFrame(), Frame::ITRF());
    }

    // Default() honors the output frame.
    {
        EXPECT_EQ(Tabulated::Default(states_).getFrame(), Frame::GCRF());
        EXPECT_EQ(Tabulated::Default(states_, Frame::ITRF()).getFrame(), Frame::ITRF());
    }

    // Models that differ only by their output frame are not equal.
    {
        const Tabulated tabulatedGCRF(states_, Interpolator::Type::Linear, Frame::GCRF());
        const Tabulated tabulatedITRF(states_, Interpolator::Type::Linear, Frame::ITRF());

        EXPECT_TRUE(tabulatedGCRF != tabulatedITRF);
        EXPECT_FALSE(tabulatedGCRF == tabulatedITRF);
    }

    // A null output frame is rejected by both explicit-frame constructors.
    {
        const Shared<const Frame> nullFrameSPtr = nullptr;

        EXPECT_THROW(
            { const Tabulated tabulated(states_, Interpolator::Type::Linear, nullFrameSPtr); },
            ostk::core::error::runtime::Undefined
        );

        const Map<Shared<const CoordinateSubset>, Interpolator::Type> interpolationTypes = {
            {CartesianPosition::Default(), Interpolator::Type::Linear},
            {CartesianVelocity::Default(), Interpolator::Type::Linear},
        };

        EXPECT_THROW(
            { const Tabulated tabulated(states_, interpolationTypes, nullFrameSPtr); },
            ostk::core::error::runtime::Undefined
        );
    }
}

TEST_F(OpenSpaceToolkit_Astrodynamics_Trajectory_Model_Tabulated, GetContinuousIntervalAt)
{
    const Interval expectedInterval = Interval::Closed(states_.getFirst().getInstant(), states_.getLast().getInstant());
    const Instant instant = expectedInterval.getCenter();

    {
        const Tabulated tabulated(states_, Interpolator::Type::Linear);

        EXPECT_EQ(tabulated.getContinuousIntervalAt(instant), expectedInterval);

        // The interval does not depend on the instant, and does not contain those at which the model is not defined
        EXPECT_EQ(tabulated.getContinuousIntervalAt(expectedInterval.getStart()), expectedInterval);
        EXPECT_EQ(tabulated.getContinuousIntervalAt(expectedInterval.getEnd()), expectedInterval);
        EXPECT_EQ(
            tabulated.getContinuousIntervalAt(expectedInterval.getEnd() + Duration::Seconds(1.0)), expectedInterval
        );
        EXPECT_EQ(tabulated.getContinuousIntervalAt(instant), tabulated.getInterval());

        // Accessible from the base model
        const Model& model = tabulated;

        EXPECT_EQ(model.getContinuousIntervalAt(instant), expectedInterval);
    }

    // Set by every constructor, regardless of the order of the provided states
    {
        Array<State> reversedStates = states_;
        std::reverse(reversedStates.begin(), reversedStates.end());

        EXPECT_EQ(
            Tabulated(reversedStates, Interpolator::Type::Linear).getContinuousIntervalAt(instant), expectedInterval
        );
        EXPECT_EQ(
            Tabulated(reversedStates, Interpolator::Type::Linear, Frame::ITRF()).getContinuousIntervalAt(instant),
            expectedInterval
        );
        EXPECT_EQ(Tabulated::Default(reversedStates).getContinuousIntervalAt(instant), expectedInterval);
        EXPECT_EQ(Tabulated::Default(reversedStates, Frame::ITRF()).getContinuousIntervalAt(instant), expectedInterval);
    }

    // Preserved by copies
    {
        const Tabulated tabulated(states_, Interpolator::Type::Linear);

        const Tabulated copiedTabulated = tabulated;
        const Unique<Tabulated> clonedTabulatedUPtr(tabulated.clone());

        EXPECT_EQ(copiedTabulated.getContinuousIntervalAt(instant), expectedInterval);
        EXPECT_EQ(clonedTabulatedUPtr->getContinuousIntervalAt(instant), expectedInterval);
    }
}

TEST_F(OpenSpaceToolkit_Astrodynamics_Trajectory_Model_Tabulated, DefaultInterpolationTypes)
{
    const Map<Shared<const CoordinateSubset>, Interpolator::Type> defaultTypes = Tabulated::DefaultInterpolationTypes();

    EXPECT_EQ(defaultTypes.size(), Size(9));

    EXPECT_EQ(defaultTypes.at(CartesianPosition::Default()), Interpolator::Type::BarycentricRational);
    EXPECT_EQ(defaultTypes.at(CartesianVelocity::Default()), Interpolator::Type::BarycentricRational);
    EXPECT_EQ(defaultTypes.at(CartesianAcceleration::Default()), Interpolator::Type::BarycentricRational);
    EXPECT_EQ(defaultTypes.at(AngularVelocity::Default()), Interpolator::Type::BarycentricRational);
    EXPECT_EQ(defaultTypes.at(CoordinateSubset::Mass()), Interpolator::Type::ZeroOrder);
    EXPECT_EQ(defaultTypes.at(CoordinateSubset::DragCoefficient()), Interpolator::Type::ZeroOrder);
    EXPECT_EQ(defaultTypes.at(CoordinateSubset::SurfaceArea()), Interpolator::Type::ZeroOrder);
    EXPECT_EQ(defaultTypes.at(CoordinateSubset::MassFlowRate()), Interpolator::Type::ZeroOrder);
    EXPECT_EQ(defaultTypes.at(CoordinateSubset::BallisticCoefficient()), Interpolator::Type::ZeroOrder);
}
