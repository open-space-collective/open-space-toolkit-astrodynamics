/// Apache License 2.0

#include <optional>

#include <OpenSpaceToolkit/Core/Container/Array.hpp>
#include <OpenSpaceToolkit/Core/Container/Pair.hpp>
#include <OpenSpaceToolkit/Core/Error.hpp>
#include <OpenSpaceToolkit/Core/Type/Index.hpp>
#include <OpenSpaceToolkit/Core/Type/Shared.hpp>
#include <OpenSpaceToolkit/Core/Type/Size.hpp>
#include <OpenSpaceToolkit/Core/Type/String.hpp>

#include <OpenSpaceToolkit/Mathematics/Object/Vector.hpp>

#include <OpenSpaceToolkit/Physics/Coordinate/Frame.hpp>
#include <OpenSpaceToolkit/Physics/Environment/Atmospheric/Earth.hpp>
#include <OpenSpaceToolkit/Physics/Environment/Gravitational/Earth.hpp>
#include <OpenSpaceToolkit/Physics/Environment/Object/Celestial/Earth.hpp>
#include <OpenSpaceToolkit/Physics/Time/Duration.hpp>
#include <OpenSpaceToolkit/Physics/Time/Instant.hpp>
#include <OpenSpaceToolkit/Physics/Time/Interval.hpp>
#include <OpenSpaceToolkit/Physics/Unit/Derived/Angle.hpp>
#include <OpenSpaceToolkit/Physics/Unit/Length.hpp>

#include <OpenSpaceToolkit/Astrodynamics/Dynamics.hpp>
#include <OpenSpaceToolkit/Astrodynamics/Dynamics/AtmosphericDrag.hpp>
#include <OpenSpaceToolkit/Astrodynamics/Dynamics/CentralBodyGravity.hpp>
#include <OpenSpaceToolkit/Astrodynamics/Dynamics/PositionDerivative.hpp>
#include <OpenSpaceToolkit/Astrodynamics/Trajectory/Orbit/Model.hpp>
#include <OpenSpaceToolkit/Astrodynamics/Trajectory/Orbit/Model/Composite.hpp>
#include <OpenSpaceToolkit/Astrodynamics/Trajectory/Orbit/Model/Kepler.hpp>
#include <OpenSpaceToolkit/Astrodynamics/Trajectory/Orbit/Model/Kepler/COE.hpp>
#include <OpenSpaceToolkit/Astrodynamics/Trajectory/Orbit/Model/Propagated.hpp>
#include <OpenSpaceToolkit/Astrodynamics/Trajectory/Propagator.hpp>
#include <OpenSpaceToolkit/Astrodynamics/Trajectory/State.hpp>
#include <OpenSpaceToolkit/Astrodynamics/Trajectory/State/CoordinateSubset.hpp>
#include <OpenSpaceToolkit/Astrodynamics/Trajectory/State/CoordinateSubset/CartesianPosition.hpp>
#include <OpenSpaceToolkit/Astrodynamics/Trajectory/State/CoordinateSubset/CartesianVelocity.hpp>
#include <OpenSpaceToolkit/Astrodynamics/Trajectory/State/NumericalSolver.hpp>

#include <Global.test.hpp>

using ostk::core::container::Array;
using ostk::core::container::Pair;
using ostk::core::type::Index;
using ostk::core::type::Shared;
using ostk::core::type::Size;
using ostk::core::type::String;

using ostk::mathematics::object::VectorXd;

using ostk::physics::coordinate::Frame;
using EarthAtmosphericModel = ostk::physics::environment::atmospheric::Earth;
using EarthGravitationalModel = ostk::physics::environment::gravitational::Earth;
using ostk::physics::environment::object::Celestial;
using ostk::physics::environment::object::celestial::Earth;
using ostk::physics::time::Duration;
using ostk::physics::time::Instant;
using ostk::physics::time::Interval;
using ostk::physics::unit::Angle;
using ostk::physics::unit::Length;

using ostk::astrodynamics::Dynamics;
using ostk::astrodynamics::dynamics::AtmosphericDrag;
using ostk::astrodynamics::dynamics::CentralBodyGravity;
using ostk::astrodynamics::dynamics::PositionDerivative;
using ostk::astrodynamics::trajectory::orbit::Model;
using ostk::astrodynamics::trajectory::orbit::model::Composite;
using ostk::astrodynamics::trajectory::orbit::model::Kepler;
using ostk::astrodynamics::trajectory::orbit::model::kepler::COE;
using ostk::astrodynamics::trajectory::orbit::model::Propagated;
using ostk::astrodynamics::trajectory::Propagator;
using ostk::astrodynamics::trajectory::State;
using ostk::astrodynamics::trajectory::state::CoordinateSubset;
using ostk::astrodynamics::trajectory::state::coordinatesubset::CartesianPosition;
using ostk::astrodynamics::trajectory::state::coordinatesubset::CartesianVelocity;
using ostk::astrodynamics::trajectory::state::NumericalSolver;

class OpenSpaceToolkit_Astrodynamics_Trajectory_Orbit_Model_Composite : public ::testing::Test
{
   protected:
    static COE CreateCOE(const Length& aSemiMajorAxis)
    {
        return {
            aSemiMajorAxis,
            0.0,
            Angle::Degrees(45.0),
            Angle::Degrees(0.0),
            Angle::Degrees(0.0),
            Angle::Degrees(0.0),
        };
    }

    static Shared<const Model> CreateKeplerModel(const Length& aSemiMajorAxis, const Instant& anEpoch)
    {
        return std::make_shared<Kepler>(
            CreateCOE(aSemiMajorAxis),
            anEpoch,
            EarthGravitationalModel::EGM2008.gravitationalParameter_,
            EarthGravitationalModel::EGM2008.equatorialRadius_,
            EarthGravitationalModel::EGM2008.J2_,
            EarthGravitationalModel::EGM2008.J4_,
            Kepler::PerturbationType::None
        );
    }

    /// @brief Create a propagated model with Earth gravity, and atmospheric drag if a surface area and a drag
    /// coefficient are provided.
    static Shared<const Model> CreatePropagatedModel(
        const Length& aSemiMajorAxis,
        const Instant& anEpoch,
        double aMass,
        const std::optional<double>& aSurfaceArea = std::nullopt,
        const std::optional<double>& aDragCoefficient = std::nullopt
    )
    {
        const bool hasDrag = aSurfaceArea.has_value() && aDragCoefficient.has_value();

        const Shared<EarthGravitationalModel> gravitationalModelSPtr =
            std::make_shared<EarthGravitationalModel>(EarthGravitationalModel::Type::Spherical);

        const Shared<const Celestial> earthSPtr = std::make_shared<Earth>(
            hasDrag ? Earth::FromModels(
                          gravitationalModelSPtr,
                          nullptr,
                          std::make_shared<EarthAtmosphericModel>(EarthAtmosphericModel::Type::Exponential)
                      )
                    : Earth::GravitationalOnly(gravitationalModelSPtr)
        );

        Array<Shared<Dynamics>> dynamics = {
            std::make_shared<PositionDerivative>(),
            std::make_shared<CentralBodyGravity>(earthSPtr),
        };

        // Same initial position and velocity as the Kepler model with the same semi-major axis
        const COE coe = CreateCOE(aSemiMajorAxis);
        const COE::CartesianState cartesianState =
            coe.getCartesianState(EarthGravitationalModel::EGM2008.gravitationalParameter_, Frame::GCRF());

        VectorXd coordinates(hasDrag ? 9 : 7);
        Array<Shared<const CoordinateSubset>> coordinateSubsets = {
            CartesianPosition::Default(),
            CartesianVelocity::Default(),
            CoordinateSubset::Mass(),
        };

        if (hasDrag)
        {
            dynamics.add(std::make_shared<AtmosphericDrag>(earthSPtr));

            coordinates << cartesianState.first.getCoordinates(), cartesianState.second.getCoordinates(), aMass,
                aSurfaceArea.value(), aDragCoefficient.value();

            coordinateSubsets.add(CoordinateSubset::SurfaceArea());
            coordinateSubsets.add(CoordinateSubset::DragCoefficient());
        }
        else
        {
            coordinates << cartesianState.first.getCoordinates(), cartesianState.second.getCoordinates(), aMass;
        }

        const State state = {anEpoch, coordinates, Frame::GCRF(), coordinateSubsets};

        return std::make_shared<Propagated>(Propagator(NumericalSolver::Default(), dynamics), state);
    }

    const Instant referenceInstant_ = Instant::J2000();

    const Shared<const Model> model1_ = CreateKeplerModel(Length::Kilometers(7000.0), referenceInstant_);
    const Shared<const Model> model2_ = CreateKeplerModel(Length::Kilometers(7001.0), referenceInstant_);
    const Shared<const Model> model3_ = CreatePropagatedModel(Length::Kilometers(7002.0), referenceInstant_, 190.0);
    const Shared<const Model> model4_ =
        CreatePropagatedModel(Length::Kilometers(7003.0), referenceInstant_, 200.0, 4.0, 2.2);

    const Interval interval1_ = Interval::Closed(referenceInstant_, referenceInstant_ + Duration::Hours(1.0));
    const Interval interval2_ =
        Interval::Closed(referenceInstant_ + Duration::Minutes(20.0), referenceInstant_ + Duration::Minutes(80.0));
    const Interval interval3_ =
        Interval::Closed(referenceInstant_ + Duration::Minutes(40.0), referenceInstant_ + Duration::Minutes(100.0));
    const Interval interval4_ =
        Interval::Closed(referenceInstant_ + Duration::Hours(2.0), referenceInstant_ + Duration::Hours(3.0));

    const Array<Pair<Shared<const Model>, Interval>> modelsWithIntervals_ = {
        {model1_, interval1_},
        {model2_, interval2_},
        {model3_, interval3_},
        {model4_, interval4_},
    };

    const Composite composite_ = {referenceInstant_, modelsWithIntervals_, 1, Frame::ITRF()};
};

TEST_F(OpenSpaceToolkit_Astrodynamics_Trajectory_Orbit_Model_Composite, Constructor)
{
    {
        EXPECT_NO_THROW(Composite(referenceInstant_, modelsWithIntervals_));
    }

    // No models
    {
        EXPECT_THROW(
            try {
                Composite(referenceInstant_, Array<Pair<Shared<const Model>, Interval>>::Empty());
            } catch (const ostk::core::error::RuntimeError& e) {
                EXPECT_NE(e.getMessage().find("at least one arc"), std::string::npos);
                throw;
            },
            ostk::core::error::RuntimeError
        );
    }

    // Two arcs with the same start instant
    {
        const Array<Pair<Shared<const Model>, Interval>> modelsWithIntervals = {
            {model1_, interval1_},
            {model2_, Interval::Closed(interval1_.getStart(), interval1_.getEnd() + Duration::Minutes(10.0))},
        };

        EXPECT_THROW(
            try {
                Composite(referenceInstant_, modelsWithIntervals);
            } catch (const ostk::core::error::RuntimeError& e) {
                EXPECT_NE(e.getMessage().find("same start instant"), std::string::npos);
                throw;
            },
            ostk::core::error::RuntimeError
        );
    }

    // Two arcs with the same end instant
    {
        const Array<Pair<Shared<const Model>, Interval>> modelsWithIntervals = {
            {model1_, interval1_},
            {model2_, Interval::Closed(interval1_.getStart() + Duration::Minutes(10.0), interval1_.getEnd())},
        };

        EXPECT_THROW(
            try {
                Composite(referenceInstant_, modelsWithIntervals);
            } catch (const ostk::core::error::RuntimeError& e) {
                EXPECT_NE(e.getMessage().find("same end instant"), std::string::npos);
                throw;
            },
            ostk::core::error::RuntimeError
        );
    }

    // Null model
    {
        const Array<Pair<Shared<const Model>, Interval>> modelsWithIntervals = {
            {model1_, interval1_},
            {nullptr, interval2_},
        };

        EXPECT_THROW(
            try {
                Composite(referenceInstant_, modelsWithIntervals);
            } catch (const ostk::core::error::RuntimeError& e) {
                EXPECT_NE(e.getMessage().find("cannot be null"), std::string::npos);
                throw;
            },
            ostk::core::error::RuntimeError
        );
    }

    // Null output frame
    {
        EXPECT_THROW(
            try {
                Composite(referenceInstant_, modelsWithIntervals_, 1, nullptr);
            } catch (const ostk::core::error::runtime::Undefined& e) {
                EXPECT_NE(e.getMessage().find("Output frame"), std::string::npos);
                throw;
            },
            ostk::core::error::runtime::Undefined
        );
    }
}

TEST_F(OpenSpaceToolkit_Astrodynamics_Trajectory_Orbit_Model_Composite, EqualityOperators)
{
    {
        EXPECT_TRUE(composite_ == composite_);
        EXPECT_FALSE(composite_ != composite_);
    }

    // Same arguments as the fixture, with the default output frame (GCRF)
    const Composite gcrfComposite = {referenceInstant_, modelsWithIntervals_};

    // Same arguments
    {
        const Composite composite = {referenceInstant_, modelsWithIntervals_};

        EXPECT_TRUE(gcrfComposite == composite);
        EXPECT_FALSE(gcrfComposite != composite);
    }

    // Distinct but equal model instances
    {
        const Array<Pair<Shared<const Model>, Interval>> modelsWithIntervals = {
            {CreateKeplerModel(Length::Kilometers(7000.0), referenceInstant_), interval1_},
            {CreateKeplerModel(Length::Kilometers(7001.0), referenceInstant_), interval2_},
            {CreatePropagatedModel(Length::Kilometers(7002.0), referenceInstant_, 190.0), interval3_},
            {CreatePropagatedModel(Length::Kilometers(7003.0), referenceInstant_, 200.0, 4.0, 2.2), interval4_},
        };

        const Composite composite = {referenceInstant_, modelsWithIntervals};

        EXPECT_TRUE(gcrfComposite == composite);
        EXPECT_FALSE(gcrfComposite != composite);
    }

    // Different epoch
    {
        const Composite composite = {referenceInstant_ + Duration::Minutes(1.0), modelsWithIntervals_};

        EXPECT_FALSE(gcrfComposite == composite);
        EXPECT_TRUE(gcrfComposite != composite);
    }

    // Different revolution number at epoch
    {
        const Composite composite = {referenceInstant_, modelsWithIntervals_, 2};

        EXPECT_FALSE(gcrfComposite == composite);
        EXPECT_TRUE(gcrfComposite != composite);
    }

    // Different output frame
    {
        EXPECT_FALSE(gcrfComposite == composite_);
        EXPECT_TRUE(gcrfComposite != composite_);
    }

    // Different number of arcs
    {
        const Array<Pair<Shared<const Model>, Interval>> modelsWithIntervals = {
            {model1_, interval1_},
            {model2_, interval2_},
            {model3_, interval3_},
        };

        const Composite composite = {referenceInstant_, modelsWithIntervals};

        EXPECT_FALSE(gcrfComposite == composite);
        EXPECT_TRUE(gcrfComposite != composite);
    }

    // Different model for an arc
    {
        const Array<Pair<Shared<const Model>, Interval>> modelsWithIntervals = {
            {model1_, interval1_},
            {model2_, interval2_},
            {model3_, interval3_},
            {model1_, interval4_},
        };

        const Composite composite = {referenceInstant_, modelsWithIntervals};

        EXPECT_FALSE(gcrfComposite == composite);
        EXPECT_TRUE(gcrfComposite != composite);
    }

    // Different interval for an arc
    {
        const Array<Pair<Shared<const Model>, Interval>> modelsWithIntervals = {
            {model1_, interval1_},
            {model2_, interval2_},
            {model3_, interval3_},
            {model4_, Interval::Closed(interval4_.getStart(), interval4_.getEnd() + Duration::Minutes(10.0))},
        };

        const Composite composite = {referenceInstant_, modelsWithIntervals};

        EXPECT_FALSE(gcrfComposite == composite);
        EXPECT_TRUE(gcrfComposite != composite);
    }
}

TEST_F(OpenSpaceToolkit_Astrodynamics_Trajectory_Orbit_Model_Composite, Clone)
{
    {
        const Composite* compositeClonePtr = composite_.clone();

        EXPECT_EQ(composite_, *compositeClonePtr);

        delete compositeClonePtr;
    }
}

TEST_F(OpenSpaceToolkit_Astrodynamics_Trajectory_Orbit_Model_Composite, StreamOperator)
{
    {
        testing::internal::CaptureStdout();

        EXPECT_NO_THROW(std::cout << composite_ << std::endl);

        EXPECT_FALSE(testing::internal::GetCapturedStdout().empty());
    }
}

TEST_F(OpenSpaceToolkit_Astrodynamics_Trajectory_Orbit_Model_Composite, Print)
{
    {
        testing::internal::CaptureStdout();

        EXPECT_NO_THROW(composite_.print(std::cout, true));
        EXPECT_NO_THROW(composite_.print(std::cout, false));

        EXPECT_FALSE(testing::internal::GetCapturedStdout().empty());
    }
}

TEST_F(OpenSpaceToolkit_Astrodynamics_Trajectory_Orbit_Model_Composite, Getters)
{
    {
        EXPECT_EQ(composite_.getEpoch(), referenceInstant_);
    }

    {
        EXPECT_EQ(composite_.getRevolutionNumberAtEpoch(), 1);
    }

    {
        EXPECT_EQ(*composite_.getOutputFrame(), *Frame::ITRF());
    }

    {
        const Array<Pair<Shared<const Model>, Interval>> modelsWithIntervals = composite_.getModelsWithIntervals();

        ASSERT_EQ(modelsWithIntervals.getSize(), modelsWithIntervals_.getSize());

        for (Size i = 0; i < modelsWithIntervals.getSize(); ++i)
        {
            EXPECT_EQ(modelsWithIntervals[i].first, modelsWithIntervals_[i].first);
            EXPECT_EQ(modelsWithIntervals[i].second, modelsWithIntervals_[i].second);
        }
    }
}

struct CalculateStateAtTestParams
{
    String description;
    Duration durationFromReferenceInstant;
    Array<Pair<Index, double>> expectedArcWeights;  // Index of the arc in the fixture, and its weight
    Array<Shared<const CoordinateSubset>> expectedCoordinateSubsets;
};

class OpenSpaceToolkit_Astrodynamics_Trajectory_Orbit_Model_Composite_CalculateStateAt_Parameterized
    : public OpenSpaceToolkit_Astrodynamics_Trajectory_Orbit_Model_Composite,
      public ::testing::WithParamInterface<CalculateStateAtTestParams>
{
};

INSTANTIATE_TEST_SUITE_P(
    CalculateStateAt,
    OpenSpaceToolkit_Astrodynamics_Trajectory_Orbit_Model_Composite_CalculateStateAt_Parameterized,
    ::testing::Values(
        // State before the first arc
        CalculateStateAtTestParams {
            "BeforeFirstArc",
            Duration::Minutes(-10.0),
            {{0, 1.0}},
            {CartesianPosition::Default(), CartesianVelocity::Default()},
        },
        // State belonging to a single arc
        CalculateStateAtTestParams {
            "WithinSingleArc",
            Duration::Minutes(10.0),
            {{0, 1.0}},
            {CartesianPosition::Default(), CartesianVelocity::Default()},
        },
        // State belonging to multiple arcs
        CalculateStateAtTestParams {
            "WithinMultipleArcs",
            Duration::Minutes(45.0),
            {{0, 1.0 / 3.0}, {1, 1.0 / 3.0}, {2, 1.0 / 3.0}},
            {CartesianPosition::Default(), CartesianVelocity::Default()},
        },
        // State in-between arcs: 5 min after the end of arc 3, 15 min before the start of arc 4
        CalculateStateAtTestParams {
            "BetweenArcs",
            Duration::Minutes(105.0),
            {{2, 0.75}, {3, 0.25}},
            {CartesianPosition::Default(), CartesianVelocity::Default(), CoordinateSubset::Mass()},
        },
        // State after the last arc
        CalculateStateAtTestParams {
            "AfterLastArc",
            Duration::Hours(3.5),
            {{3, 1.0}},
            {
                CartesianPosition::Default(),
                CartesianVelocity::Default(),
                CoordinateSubset::Mass(),
                CoordinateSubset::SurfaceArea(),
                CoordinateSubset::DragCoefficient(),
            },
        }
    ),
    [](const ::testing::TestParamInfo<CalculateStateAtTestParams>& paramInfo)
    {
        return paramInfo.param.description;
    }
);

TEST_P(OpenSpaceToolkit_Astrodynamics_Trajectory_Orbit_Model_Composite_CalculateStateAt_Parameterized, CalculateStateAt)
{
    const auto params = GetParam();

    // Arcs are deliberately provided out of order: the composite must not depend on the order of its arcs
    const Composite composite = {
        referenceInstant_,
        {
            modelsWithIntervals_[2],
            modelsWithIntervals_[0],
            modelsWithIntervals_[3],
            modelsWithIntervals_[1],
        },
        composite_.getRevolutionNumberAtEpoch(),
        composite_.getOutputFrame(),
    };

    const Instant instant = referenceInstant_ + params.durationFromReferenceInstant;

    const State state = composite.calculateStateAt(instant);

    EXPECT_EQ(state.getInstant(), instant);
    EXPECT_EQ(*state.getFrame(), *composite.getOutputFrame());

    ASSERT_EQ(state.getCoordinateSubsets().getSize(), params.expectedCoordinateSubsets.getSize());

    for (const Shared<const CoordinateSubset>& coordinateSubset : params.expectedCoordinateSubsets)
    {
        ASSERT_TRUE(state.hasSubset(coordinateSubset));

        // Weighted average of the arc model states, expressed in the output frame
        VectorXd expectedCoordinates = VectorXd::Zero(coordinateSubset->getSize());

        for (const auto& [arcIndex, weight] : params.expectedArcWeights)
        {
            expectedCoordinates += weight * modelsWithIntervals_[arcIndex]
                                                .first->calculateStateAt(instant)
                                                .inFrame(composite.getOutputFrame())
                                                .extractCoordinate(coordinateSubset);
        }

        EXPECT_TRUE(state.extractCoordinate(coordinateSubset).isApprox(expectedCoordinates, 1e-9));
    }
}
