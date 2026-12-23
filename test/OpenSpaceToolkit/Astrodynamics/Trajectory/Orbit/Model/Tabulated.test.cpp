/// Apache License 2.0

#include <OpenSpaceToolkit/Core/Container/Array.hpp>
#include <OpenSpaceToolkit/Core/Container/Map.hpp>
#include <OpenSpaceToolkit/Core/Container/Table.hpp>
#include <OpenSpaceToolkit/Core/Type/Shared.hpp>
#include <OpenSpaceToolkit/Core/Type/Unique.hpp>

#include <OpenSpaceToolkit/Mathematics/CurveFitting/Interpolator.hpp>
#include <OpenSpaceToolkit/Mathematics/Object/Vector.hpp>

#include <OpenSpaceToolkit/Physics/Coordinate/Frame.hpp>
#include <OpenSpaceToolkit/Physics/Environment.hpp>
#include <OpenSpaceToolkit/Physics/Environment/Object/Celestial/Earth.hpp>

#include <OpenSpaceToolkit/Astrodynamics/Trajectory/Orbit.hpp>
#include <OpenSpaceToolkit/Astrodynamics/Trajectory/Orbit/Model/Tabulated.hpp>
#include <OpenSpaceToolkit/Astrodynamics/Trajectory/State/CoordinateSubset.hpp>
#include <OpenSpaceToolkit/Astrodynamics/Trajectory/State/CoordinateSubset/CartesianPosition.hpp>
#include <OpenSpaceToolkit/Astrodynamics/Trajectory/State/CoordinateSubset/CartesianVelocity.hpp>

#include <Global.test.hpp>

using ostk::core::container::Array;
using ostk::core::container::Map;
using ostk::core::container::Table;
using ostk::core::container::Tuple;
using ostk::core::filesystem::File;
using ostk::core::filesystem::Path;
using ostk::core::type::Index;
using ostk::core::type::Shared;
using ostk::core::type::Size;
using ostk::core::type::String;
using ostk::core::type::Unique;

using ostk::mathematics::curvefitting::Interpolator;
using ostk::mathematics::object::VectorXd;

using ostk::physics::coordinate::Frame;
using ostk::physics::coordinate::Position;
using ostk::physics::coordinate::Velocity;
using ostk::physics::Environment;
using ostk::physics::environment::object::celestial::Earth;
using ostk::physics::time::DateTime;
using ostk::physics::time::Duration;
using ostk::physics::time::Instant;
using ostk::physics::time::Scale;

using ostk::astrodynamics::trajectory::Orbit;
using ostk::astrodynamics::trajectory::orbit::Model;
using ostk::astrodynamics::trajectory::orbit::model::Tabulated;
using ostk::astrodynamics::trajectory::State;
using ostk::astrodynamics::trajectory::state::CoordinateSubset;
using ostk::astrodynamics::trajectory::state::coordinatesubset::CartesianPosition;
using ostk::astrodynamics::trajectory::state::coordinatesubset::CartesianVelocity;

class OpenSpaceToolkit_Astrodynamics_Trajectory_Orbit_Model_Tabulated : public ::testing::Test
{
   protected:
    void SetUp() override
    {
        for (Size i = 0; i < 10; ++i)
        {
            states_.add(State(
                Instant::DateTime(DateTime::Parse("2018-01-01 00:00:00.000"), Scale::UTC) + Duration::Minutes(i),
                Position::Meters({1.0, 2.0, 3.0}, Frame::GCRF()),
                Velocity::MetersPerSecond({4.0, 5.0, 6.0}, Frame::GCRF())
            ));
        }
    }

    void loadData()
    {
        states_.clear();
        referenceStates_.clear();

        const Table referenceData = Table::Load(
            File::Path(Path::Parse(
                "/app/test/OpenSpaceToolkit/Astrodynamics/Trajectory/Orbit/Model/Tabulated/Satellite Orbit.csv"
            )),
            Table::Format::CSV,
            true
        );

        referenceStates_.reserve(referenceData.getRowCount());
        states_.reserve(referenceData.getRowCount() / testStatesCount_);

        Size t = 0;
        for (const auto& row : referenceData)
        {
            const Instant instant = Instant::DateTime(DateTime::Parse(row[0].getString()), Scale::UTC);

            const Position position =
                Position::Meters({row[1].getReal(), row[2].getReal(), row[3].getReal()}, Frame::GCRF());

            const Velocity velocity =
                Velocity::MetersPerSecond({row[4].getReal(), row[5].getReal(), row[6].getReal()}, Frame::GCRF());

            const State state = State(instant, position, velocity);

            referenceStates_.add(state);

            if ((t % testStatesCount_) == 0)
            {
                states_.add(state);
            }

            ++t;
        }
    }

    const Size testStatesCount_ = 20;
    Array<State> states_ = Array<State>::Empty();
    Array<State> referenceStates_ = Array<State>::Empty();
};

TEST_F(OpenSpaceToolkit_Astrodynamics_Trajectory_Orbit_Model_Tabulated, Constructor)
{
    {
        EXPECT_NO_THROW(Tabulated(states_, Interpolator::Type::Linear));
    }

    {
        const Map<Shared<const CoordinateSubset>, Interpolator::Type> interpolationTypes = {
            {CartesianPosition::Default(), Interpolator::Type::CubicSpline},
            {CartesianVelocity::Default(), Interpolator::Type::Linear},
        };

        const Tabulated tabulated(states_, interpolationTypes);

        EXPECT_TRUE(tabulated.getRevolutionNumberAtEpoch() == 0);
    }

    // Coordinate subsets in the map that are not present in the states are ignored (no error).
    {
        const Map<Shared<const CoordinateSubset>, Interpolator::Type> unknownSubsetInStates = {
            {CartesianPosition::Default(), Interpolator::Type::CubicSpline},
            {CartesianVelocity::Default(), Interpolator::Type::Linear},
            {CoordinateSubset::Mass(), Interpolator::Type::Linear},
        };

        EXPECT_NO_THROW({ const Tabulated tabulated(states_, unknownSubsetInStates); });
    }

    // Omitting the interpolation type for a coordinate subset present in the states must raise.
    {
        const Map<Shared<const CoordinateSubset>, Interpolator::Type> missingTypeForSubset = {
            {CartesianPosition::Default(), Interpolator::Type::CubicSpline},
        };

        EXPECT_THROW({ const Tabulated tabulated(states_, missingTypeForSubset); }, ostk::core::error::RuntimeError);
    }

    // The output frame is set by the constructor.
    {
        const Tabulated tabulated(states_, Interpolator::Type::Linear, Frame::ITRF());

        EXPECT_EQ(tabulated.getFrame(), Frame::ITRF());
        EXPECT_TRUE(tabulated.getRevolutionNumberAtEpoch() == 0);
    }
}

TEST_F(OpenSpaceToolkit_Astrodynamics_Trajectory_Orbit_Model_Tabulated, Default)
{
    const Tabulated tabulated = Tabulated::Default(states_, Frame::GCRF(), 2);

    EXPECT_TRUE(tabulated.getRevolutionNumberAtEpoch() == 2);
    EXPECT_EQ(tabulated.getInterpolationType(), Interpolator::Type::BarycentricRational);

    // The initial revolution number defaults to 0, for both the static constructor and the constructors.
    EXPECT_TRUE(Tabulated::Default(states_).getRevolutionNumberAtEpoch() == 0);
    EXPECT_TRUE(Tabulated(states_).getRevolutionNumberAtEpoch() == 0);
    EXPECT_TRUE(Tabulated(states_, Tabulated::DefaultInterpolationTypes()).getRevolutionNumberAtEpoch() == 0);

    // The output frame is set by the default constructor.
    {
        const Tabulated tabulatedITRF = Tabulated::Default(states_, Frame::ITRF());

        EXPECT_EQ(tabulatedITRF.getFrame(), Frame::ITRF());
        EXPECT_TRUE(tabulatedITRF.getRevolutionNumberAtEpoch() == 0);
        EXPECT_EQ(tabulatedITRF.getInterpolationType(), Interpolator::Type::BarycentricRational);
    }
}

TEST_F(OpenSpaceToolkit_Astrodynamics_Trajectory_Orbit_Model_Tabulated, OutputFrame)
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
        EXPECT_EQ(tabulatedGCRF.getFrame(), Frame::GCRF());

        const State stateGCRF = tabulatedGCRF.calculateStateAt(queryInstant);
        const State stateITRF = tabulatedITRF.calculateStateAt(queryInstant);

        EXPECT_EQ(stateITRF.getFrame(), Frame::ITRF());

        // Interpolation happens directly in the output frame: at a tabulated node the ITRF result matches the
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

TEST_F(OpenSpaceToolkit_Astrodynamics_Trajectory_Orbit_Model_Tabulated, GetInterval)
{
    using ostk::physics::time::Interval;

    const Tabulated tabulated(states_, Interpolator::Type::Linear);

    EXPECT_TRUE(
        tabulated.getInterval() == Interval::Closed(states_.getFirst().getInstant(), states_.getLast().getInstant())
    );
}

TEST_F(OpenSpaceToolkit_Astrodynamics_Trajectory_Orbit_Model_Tabulated, GetContinuousIntervalAt)
{
    using ostk::physics::time::Interval;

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

        // Accessible from the base models, and from the orbit
        const Model& orbitModel = tabulated;
        const ostk::astrodynamics::trajectory::Model& trajectoryModel = tabulated;

        EXPECT_EQ(orbitModel.getContinuousIntervalAt(instant), expectedInterval);
        EXPECT_EQ(trajectoryModel.getContinuousIntervalAt(instant), expectedInterval);

        const Orbit orbit = {tabulated, std::make_shared<Earth>(Earth::Spherical())};

        EXPECT_EQ(orbit.getModel().getContinuousIntervalAt(instant), expectedInterval);
    }

    {
        EXPECT_EQ(
            Tabulated(states_, Interpolator::Type::Linear, Frame::ITRF()).getContinuousIntervalAt(instant),
            expectedInterval
        );
        EXPECT_EQ(Tabulated::Default(states_).getContinuousIntervalAt(instant), expectedInterval);
        EXPECT_EQ(Tabulated::Default(states_, Frame::ITRF()).getContinuousIntervalAt(instant), expectedInterval);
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

TEST_F(OpenSpaceToolkit_Astrodynamics_Trajectory_Orbit_Model_Tabulated, EqualToOperator)
{
    const Tabulated tabulated(states_, Interpolator::Type::Linear);
    const Tabulated anotherTabulated(states_, Interpolator::Type::Linear);

    EXPECT_TRUE(tabulated == anotherTabulated);
}

TEST_F(OpenSpaceToolkit_Astrodynamics_Trajectory_Orbit_Model_Tabulated, NotEqualToOperator)
{
    const Tabulated tabulated(states_, Interpolator::Type::CubicSpline);
    const Tabulated anotherTabulated(states_, Interpolator::Type::Linear);

    EXPECT_TRUE(tabulated != anotherTabulated);
}

TEST_F(OpenSpaceToolkit_Astrodynamics_Trajectory_Orbit_Model_Tabulated, CalculateStateAt)
{
    loadData();

    const Array<Tuple<Interpolator::Type, double>> testCases = {
        {Interpolator::Type::Linear, 420.0},
        {Interpolator::Type::BarycentricRational, 5e-2},
        {Interpolator::Type::CubicSpline, 5e-3},
    };

    for (const auto& testCase : testCases)
    {
        Interpolator::Type interpolationType = std::get<0>(testCase);
        double tolerance = std::get<1>(testCase);

        const Tabulated tabulated(states_, interpolationType);

        for (Size i = 0; i < referenceStates_.getSize() - testStatesCount_; ++i)
        {
            const Instant referenceInstant = referenceStates_[i].getInstant();

            if (i == 0 || referenceInstant >= states_.getLast().getInstant())
            {
                continue;
            }

            State state = tabulated.calculateStateAt(referenceInstant);

            VectorXd residuals = (state.getCoordinates() - referenceStates_[i].getCoordinates()).array().abs();

            EXPECT_TRUE((residuals.array() < tolerance).all()) << String::Format("Residual: {}", residuals.maxCoeff());
        }
    }
}

TEST_F(OpenSpaceToolkit_Astrodynamics_Trajectory_Orbit_Model_Tabulated, CalculateStatesAt)
{
    loadData();

    const Array<Tuple<Interpolator::Type, double>> testCases = {
        {Interpolator::Type::Linear, 420.0},
        {Interpolator::Type::BarycentricRational, 5e-2},
        {Interpolator::Type::CubicSpline, 5e-3},
        {Interpolator::Type::ZeroOrder, 1.5e5},
        {Interpolator::Type::QuadraticSpline, 5.0},
        {Interpolator::Type::QuinticSpline, 6e-6},
    };

    for (const auto& testCase : testCases)
    {
        Interpolator::Type interpolationType = std::get<0>(testCase);
        double tolerance = std::get<1>(testCase);

        const Tabulated tabulated(states_, interpolationType);

        Array<Instant> referenceInstants = Array<Instant>::Empty();
        Array<State> referenceStates = Array<State>::Empty();

        for (Index i = 0; i < referenceStates_.getSize() - testStatesCount_; ++i)
        {
            const Instant referenceInstant = referenceStates_[i].getInstant();

            if (i == 0 || referenceInstant >= states_.getLast().getInstant())
            {
                continue;
            }

            referenceInstants.add(referenceInstant);
            referenceStates.add(referenceStates_[i]);
        }

        const Array<State> states = tabulated.calculateStatesAt(referenceInstants);

        for (Index i = 0; i < states.getSize(); ++i)
        {
            VectorXd residuals = (states[i].getCoordinates() - referenceStates[i].getCoordinates()).array().abs();

            EXPECT_TRUE((residuals.array() < tolerance).all()) << String::Format("Residual: {}", residuals.maxCoeff());

            EXPECT_TRUE(states[i].getFrame() == Frame::GCRF());
        }
    }
}
