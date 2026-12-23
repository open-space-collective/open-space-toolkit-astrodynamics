/// Apache License 2.0

#include <optional>

#include <OpenSpaceToolkit/Core/Container/Array.hpp>
#include <OpenSpaceToolkit/Core/Container/Pair.hpp>
#include <OpenSpaceToolkit/Core/Error.hpp>
#include <OpenSpaceToolkit/Core/Type/Index.hpp>
#include <OpenSpaceToolkit/Core/Type/Shared.hpp>
#include <OpenSpaceToolkit/Core/Type/Size.hpp>
#include <OpenSpaceToolkit/Core/Type/String.hpp>

#include <OpenSpaceToolkit/Mathematics/Object/Matrix.hpp>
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
#include <OpenSpaceToolkit/Astrodynamics/Uncertainty/Covariance.hpp>

#include <Global.test.hpp>

using ostk::core::container::Array;
using ostk::core::container::Pair;
using ostk::core::type::Index;
using ostk::core::type::Shared;
using ostk::core::type::Size;
using ostk::core::type::String;

using ostk::mathematics::object::MatrixXd;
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
using ostk::astrodynamics::uncertainty::Covariance;

// Test-only orbit model that wraps another orbit model and attaches a covariance (identity, on position and velocity)
// to each of its states, as no orbit model currently returns states with a covariance
class CovarianceOrbitModel : public Model
{
   public:
    CovarianceOrbitModel(const Shared<const Model>& aModelSPtr)
        : Model(),
          modelSPtr_(aModelSPtr)
    {
    }

    CovarianceOrbitModel* clone() const override
    {
        return new CovarianceOrbitModel(*this);
    }

    Instant getEpoch() const override
    {
        return modelSPtr_->getEpoch();
    }

    int getRevolutionNumberAtEpoch() const override
    {
        return modelSPtr_->getRevolutionNumberAtEpoch();
    }

    State calculateStateAt(const Instant& anInstant) const override
    {
        const State state = modelSPtr_->calculateStateAt(anInstant);

        return state.withCovariance(Covariance(
            anInstant,
            MatrixXd::Identity(6, 6),
            state.getFrame(),
            {CartesianPosition::Default(), CartesianVelocity::Default()}
        ));
    }

    void print(std::ostream& anOutputStream, [[maybe_unused]] bool displayDecorator = true) const override
    {
        anOutputStream << "CovarianceOrbitModel" << std::endl;
    }

   protected:
    bool operator==(const ostk::astrodynamics::trajectory::Model& aModel) const override
    {
        const CovarianceOrbitModel* covarianceOrbitModelPtr = dynamic_cast<const CovarianceOrbitModel*>(&aModel);

        return (covarianceOrbitModelPtr != nullptr) && (*modelSPtr_ == *covarianceOrbitModelPtr->modelSPtr_);
    }

    bool operator!=(const ostk::astrodynamics::trajectory::Model& aModel) const override
    {
        return !((*this) == aModel);
    }

   private:
    Shared<const Model> modelSPtr_;
};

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

    const Shared<const Model> model0_ = CreateKeplerModel(Length::Kilometers(7000.0), referenceInstant_);
    const Shared<const Model> model1_ = CreateKeplerModel(Length::Kilometers(7001.0), referenceInstant_);
    const Shared<const Model> model2_ = CreatePropagatedModel(Length::Kilometers(7002.0), referenceInstant_, 190.0);
    const Shared<const Model> model3_ =
        CreatePropagatedModel(Length::Kilometers(7003.0), referenceInstant_, 200.0, 4.0, 2.2);
    const Shared<const Model> model4_ =
        CreatePropagatedModel(Length::Kilometers(7004.0), referenceInstant_, 210.0, 1.0, 5.0);

    const Interval interval0_ = Interval::Closed(referenceInstant_, referenceInstant_ + Duration::Hours(1.0));
    const Interval interval1_ =
        Interval::Closed(referenceInstant_ + Duration::Minutes(20.0), referenceInstant_ + Duration::Minutes(80.0));
    const Interval interval2_ =
        Interval::Closed(referenceInstant_ + Duration::Minutes(40.0), referenceInstant_ + Duration::Minutes(100.0));
    const Interval interval3_ =
        Interval::Closed(referenceInstant_ + Duration::Hours(2.0), referenceInstant_ + Duration::Hours(3.0));

    const Array<Pair<Shared<const Model>, Interval>> modelSPtrAndIntervalArray_ = {
        {model0_, interval0_},
        {model1_, interval1_},
        {model2_, interval2_},
        {model3_, interval3_},
        {model4_, interval3_},
    };

    const Array<Shared<const CoordinateSubset>> coordinateSubsets_ = {
        CartesianPosition::Default(),
        CartesianVelocity::Default(),
    };

    const Pair<Instant, int> epochAndRevolutionNumber_ = {referenceInstant_ + Duration::Minutes(5.0), 3};

    const Composite composite_ = {
        modelSPtrAndIntervalArray_,
        coordinateSubsets_,
        true,
        Frame::ITRF(),
        epochAndRevolutionNumber_,
    };
};

TEST_F(OpenSpaceToolkit_Astrodynamics_Trajectory_Orbit_Model_Composite, Constructor)
{
    // All arguments
    {
        EXPECT_NO_THROW(
            Composite(modelSPtrAndIntervalArray_, coordinateSubsets_, false, Frame::ITRF(), epochAndRevolutionNumber_)
        );
    }

    // Default arguments
    {
        EXPECT_NO_THROW(Composite {modelSPtrAndIntervalArray_});
    }

    // No models
    {
        EXPECT_THROW(
            try {
                Composite(Array<Pair<Shared<const Model>, Interval>>::Empty());
            } catch (const ostk::core::error::RuntimeError& e) {
                EXPECT_NE(e.getMessage().find("at least one arc"), std::string::npos);
                throw;
            },
            ostk::core::error::RuntimeError
        );
    }

    // Null model
    {
        const Array<Pair<Shared<const Model>, Interval>> modelSPtrAndIntervalArray = {
            {model0_, interval0_},
            {nullptr, interval1_},
        };

        EXPECT_THROW(
            try { Composite {modelSPtrAndIntervalArray}; } catch (const ostk::core::error::RuntimeError& e) {
                EXPECT_NE(e.getMessage().find("cannot be null"), std::string::npos);
                throw;
            },
            ostk::core::error::RuntimeError
        );
    }

    // Null coordinate subset
    {
        const Array<Shared<const CoordinateSubset>> coordinateSubsets = {
            CartesianPosition::Default(),
            nullptr,
        };

        EXPECT_THROW(
            try {
                Composite(modelSPtrAndIntervalArray_, coordinateSubsets);
            } catch (const ostk::core::error::runtime::Undefined& e) {
                EXPECT_NE(e.getMessage().find("Coordinate subset"), std::string::npos);
                throw;
            },
            ostk::core::error::runtime::Undefined
        );
    }

    // Null output frame
    {
        EXPECT_THROW(
            try {
                Composite(modelSPtrAndIntervalArray_, coordinateSubsets_, true, nullptr);
            } catch (const ostk::core::error::runtime::Undefined& e) {
                EXPECT_NE(e.getMessage().find("Frame"), std::string::npos);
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

    // Same arcs as the fixture, with default arguments (GCRF output frame, no epoch nor revolution number given)
    const Composite gcrfComposite = {modelSPtrAndIntervalArray_};

    // Same arguments
    {
        const Composite composite = {modelSPtrAndIntervalArray_};

        EXPECT_TRUE(gcrfComposite == composite);
        EXPECT_FALSE(gcrfComposite != composite);
    }

    // Distinct but equal model instances
    {
        const Array<Pair<Shared<const Model>, Interval>> modelSPtrAndIntervalArray = {
            {CreateKeplerModel(Length::Kilometers(7000.0), referenceInstant_), interval0_},
            {CreateKeplerModel(Length::Kilometers(7001.0), referenceInstant_), interval1_},
            {CreatePropagatedModel(Length::Kilometers(7002.0), referenceInstant_, 190.0), interval2_},
            {CreatePropagatedModel(Length::Kilometers(7003.0), referenceInstant_, 200.0, 4.0, 2.2), interval3_},
            {CreatePropagatedModel(Length::Kilometers(7004.0), referenceInstant_, 210.0, 1.0, 5.0), interval3_},
        };

        const Composite composite = {modelSPtrAndIntervalArray};

        EXPECT_TRUE(gcrfComposite == composite);
        EXPECT_FALSE(gcrfComposite != composite);
    }

    // Epoch and revolution number given, and not given
    {
        const Composite composite = {
            modelSPtrAndIntervalArray_,
            coordinateSubsets_,
            true,
            Frame::GCRF(),
            Pair<Instant, int>(referenceInstant_, 1),
        };

        EXPECT_FALSE(gcrfComposite == composite);
        EXPECT_TRUE(gcrfComposite != composite);
    }

    // Same arguments as the GCRF composite, with a given epoch and revolution number
    const Composite gcrfCompositeWithEpoch = {
        modelSPtrAndIntervalArray_,
        coordinateSubsets_,
        true,
        Frame::GCRF(),
        Pair<Instant, int>(referenceInstant_, 1),
    };

    // Different epoch
    {
        const Composite composite = {
            modelSPtrAndIntervalArray_,
            coordinateSubsets_,
            true,
            Frame::GCRF(),
            Pair<Instant, int>(referenceInstant_ + Duration::Minutes(1.0), 1),
        };

        EXPECT_FALSE(gcrfCompositeWithEpoch == composite);
        EXPECT_TRUE(gcrfCompositeWithEpoch != composite);
    }

    // Different coordinate subsets
    {
        const Composite composite = {
            modelSPtrAndIntervalArray_,
            {CartesianPosition::Default(), CartesianVelocity::Default(), CoordinateSubset::Mass()},
        };

        EXPECT_FALSE(gcrfComposite == composite);
        EXPECT_TRUE(gcrfComposite != composite);
    }

    // Different extrapolation flag
    {
        const Composite composite = {modelSPtrAndIntervalArray_, coordinateSubsets_, false};

        EXPECT_FALSE(gcrfComposite == composite);
        EXPECT_TRUE(gcrfComposite != composite);
    }

    // Different revolution number at epoch
    {
        const Composite composite = {
            modelSPtrAndIntervalArray_,
            coordinateSubsets_,
            true,
            Frame::GCRF(),
            Pair<Instant, int>(referenceInstant_, 2),
        };

        EXPECT_FALSE(gcrfCompositeWithEpoch == composite);
        EXPECT_TRUE(gcrfCompositeWithEpoch != composite);
    }

    // Different output frame
    {
        const Composite composite = {modelSPtrAndIntervalArray_, coordinateSubsets_, true, Frame::ITRF()};

        EXPECT_FALSE(gcrfComposite == composite);
        EXPECT_TRUE(gcrfComposite != composite);
    }

    // Different number of arcs
    {
        const Array<Pair<Shared<const Model>, Interval>> modelSPtrAndIntervalArray = {
            {model0_, interval0_},
            {model1_, interval1_},
            {model2_, interval2_},
        };

        const Composite composite = {modelSPtrAndIntervalArray};

        EXPECT_FALSE(gcrfComposite == composite);
        EXPECT_TRUE(gcrfComposite != composite);
    }

    // Different model for an arc
    {
        const Array<Pair<Shared<const Model>, Interval>> modelSPtrAndIntervalArray = {
            {model0_, interval0_},
            {model1_, interval1_},
            {model2_, interval2_},
            {model0_, interval3_},
            {model4_, interval3_},
        };

        const Composite composite = {modelSPtrAndIntervalArray};

        EXPECT_FALSE(gcrfComposite == composite);
        EXPECT_TRUE(gcrfComposite != composite);
    }

    // Different interval for an arc
    {
        const Array<Pair<Shared<const Model>, Interval>> modelSPtrAndIntervalArray = {
            {model0_, interval0_},
            {model1_, interval1_},
            {model2_, interval2_},
            {model3_, Interval::Closed(interval3_.getStart(), interval3_.getEnd() + Duration::Minutes(10.0))},
            {model4_, interval3_},
        };

        const Composite composite = {modelSPtrAndIntervalArray};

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

    // Multiple arcs, no epoch nor revolution number given: printed as undefined
    {
        const Composite composite = {modelSPtrAndIntervalArray_};

        testing::internal::CaptureStdout();

        EXPECT_NO_THROW(composite.print(std::cout, true));

        EXPECT_NE(testing::internal::GetCapturedStdout().find("Undefined"), std::string::npos);
    }

    // Single arc whose model is a composite with multiple arcs, no epoch nor revolution number given: printed as
    // undefined, as the arc model cannot provide them
    {
        const Array<Pair<Shared<const Model>, Interval>> modelSPtrAndIntervalArray = {
            {std::make_shared<Composite>(modelSPtrAndIntervalArray_), interval0_},
        };

        const Composite composite = {modelSPtrAndIntervalArray};

        // Sanity check: the getters still throw
        ASSERT_THROW(composite.getEpoch(), ostk::core::error::RuntimeError);
        ASSERT_THROW(composite.getRevolutionNumberAtEpoch(), ostk::core::error::RuntimeError);

        testing::internal::CaptureStdout();

        EXPECT_NO_THROW(composite.print(std::cout, true));
        EXPECT_NO_THROW(std::cout << composite << std::endl);

        EXPECT_NE(testing::internal::GetCapturedStdout().find("Undefined"), std::string::npos);
    }
}

TEST_F(OpenSpaceToolkit_Astrodynamics_Trajectory_Orbit_Model_Composite, Getters)
{
    {
        EXPECT_EQ(composite_.getCoordinateSubsets(), coordinateSubsets_);
    }

    {
        EXPECT_TRUE(composite_.getAllowExtrapolation());
    }

    {
        EXPECT_EQ(*composite_.getOutputFrame(), *Frame::ITRF());
    }

    {
        const Array<Pair<Shared<const Model>, Interval>> modelSPtrAndIntervalArray =
            composite_.getModelsWithIntervals();

        ASSERT_EQ(modelSPtrAndIntervalArray.getSize(), modelSPtrAndIntervalArray_.getSize());

        for (Size i = 0; i < modelSPtrAndIntervalArray.getSize(); ++i)
        {
            EXPECT_EQ(modelSPtrAndIntervalArray[i].first, modelSPtrAndIntervalArray_[i].first);
            EXPECT_EQ(modelSPtrAndIntervalArray[i].second, modelSPtrAndIntervalArray_[i].second);
        }
    }
}

TEST_F(OpenSpaceToolkit_Astrodynamics_Trajectory_Orbit_Model_Composite, GetEpoch)
{
    // Single arc, no epoch given: epoch of the arc model
    {
        const Shared<const Model> modelSPtr =
            CreateKeplerModel(Length::Kilometers(7000.0), referenceInstant_ + Duration::Minutes(10.0));

        const Array<Pair<Shared<const Model>, Interval>> modelSPtrAndIntervalArray = {
            {modelSPtr, interval0_},
        };

        const Composite composite = {modelSPtrAndIntervalArray};

        EXPECT_EQ(composite.getEpoch(), modelSPtr->getEpoch());
    }

    // Multiple arcs, no epoch given
    {
        const Composite composite = {modelSPtrAndIntervalArray_};

        EXPECT_THROW(
            try { composite.getEpoch(); } catch (const ostk::core::error::RuntimeError& e) {
                EXPECT_NE(e.getMessage().find("Multiple arcs"), std::string::npos);
                throw;
            },
            ostk::core::error::RuntimeError
        );
    }

    // Multiple arcs, epoch given
    {
        EXPECT_EQ(composite_.getEpoch(), epochAndRevolutionNumber_.first);
    }
}

TEST_F(OpenSpaceToolkit_Astrodynamics_Trajectory_Orbit_Model_Composite, GetRevolutionNumberAtEpoch)
{
    // Single arc, no revolution number given: revolution number at epoch of the arc model
    {
        const Array<Pair<Shared<const Model>, Interval>> modelSPtrAndIntervalArray = {
            {model0_, interval0_},
        };

        const Composite composite = {modelSPtrAndIntervalArray};

        EXPECT_EQ(composite.getRevolutionNumberAtEpoch(), model0_->getRevolutionNumberAtEpoch());
    }

    // Multiple arcs, no revolution number given
    {
        const Composite composite = {modelSPtrAndIntervalArray_};

        EXPECT_THROW(
            try { composite.getRevolutionNumberAtEpoch(); } catch (const ostk::core::error::RuntimeError& e) {
                EXPECT_NE(e.getMessage().find("Multiple arcs"), std::string::npos);
                throw;
            },
            ostk::core::error::RuntimeError
        );
    }

    // Multiple arcs, revolution number given
    {
        EXPECT_EQ(composite_.getRevolutionNumberAtEpoch(), epochAndRevolutionNumber_.second);
    }
}

TEST_F(OpenSpaceToolkit_Astrodynamics_Trajectory_Orbit_Model_Composite, CalculateRevolutionNumberAt)
{
    // Instants away from the ascending nodes of 'model0_' (which starts at the ascending node), within its first and
    // third revolutions
    const Duration orbitalPeriod = CreateCOE(Length::Kilometers(7000.0))
                                       .getOrbitalPeriod(EarthGravitationalModel::EGM2008.gravitationalParameter_);

    const Array<Instant> instants = {
        referenceInstant_ + orbitalPeriod * 0.25,
        referenceInstant_ + orbitalPeriod * 2.25,
    };

    // Single arc, no epoch nor revolution number given: same revolution numbers as the arc model
    {
        const Array<Pair<Shared<const Model>, Interval>> modelSPtrAndIntervalArray = {
            {model0_, interval0_},
        };

        const Composite composite = {modelSPtrAndIntervalArray};

        EXPECT_EQ(composite.calculateRevolutionNumberAt(composite.getEpoch()), model0_->getRevolutionNumberAtEpoch());

        for (const Instant& instant : instants)
        {
            EXPECT_EQ(composite.calculateRevolutionNumberAt(instant), model0_->calculateRevolutionNumberAt(instant));
        }
    }

    // Multiple arcs, no epoch nor revolution number given
    {
        const Composite composite = {modelSPtrAndIntervalArray_};

        EXPECT_THROW(
            try {
                composite.calculateRevolutionNumberAt(instants[0]);
            } catch (const ostk::core::error::RuntimeError& e) {
                EXPECT_NE(e.getMessage().find("Multiple arcs"), std::string::npos);
                throw;
            },
            ostk::core::error::RuntimeError
        );
    }

    // Multiple arcs, epoch and revolution number given: revolution numbers counted from the given ones. Both arcs use
    // equal models, so that the composite follows 'model0_'.
    {
        const Composite composite = {
            {
                {model0_, interval0_},
                {CreateKeplerModel(Length::Kilometers(7000.0), referenceInstant_), interval3_},
            },
            coordinateSubsets_,
            true,
            Frame::GCRF(),
            epochAndRevolutionNumber_,
        };

        const auto& [epoch, revolutionNumberAtEpoch] = epochAndRevolutionNumber_;

        EXPECT_EQ(composite.calculateRevolutionNumberAt(epoch), revolutionNumberAtEpoch);

        for (const Instant& instant : instants)
        {
            EXPECT_EQ(
                composite.calculateRevolutionNumberAt(instant),
                revolutionNumberAtEpoch + model0_->calculateRevolutionNumberAt(instant) -
                    model0_->calculateRevolutionNumberAt(epoch)
            );
        }
    }
}

TEST_F(OpenSpaceToolkit_Astrodynamics_Trajectory_Orbit_Model_Composite, CalculateStateAt)
{
    // Two propagated arcs over the same interval: one with mass only, one with mass, surface area and drag coefficient
    const Array<Pair<Shared<const Model>, Interval>> modelSPtrAndIntervalArray = {
        {model2_, interval0_},
        {model3_, interval0_},
    };

    const Instant instant = referenceInstant_ + Duration::Minutes(10.0);

    // Coordinate subsets provided by both arcs, with an output frame (ITRF) different from the arcs' frame (GCRF)
    {
        const Array<Shared<const CoordinateSubset>> coordinateSubsets = {
            CartesianPosition::Default(),
            CartesianVelocity::Default(),
            CoordinateSubset::Mass(),
        };

        const Composite composite = {
            modelSPtrAndIntervalArray,
            coordinateSubsets,
            true,
            Frame::ITRF(),
        };

        const State state = composite.calculateStateAt(instant);

        EXPECT_EQ(state.getInstant(), instant);
        EXPECT_EQ(*state.getFrame(), *Frame::ITRF());

        ASSERT_EQ(state.getCoordinateSubsets(), coordinateSubsets);

        for (const Shared<const CoordinateSubset>& coordinateSubset : coordinateSubsets)
        {
            // Both arcs contain the instant, so they are weighted equally
            const VectorXd expectedCoordinates = 0.5 * model2_->calculateStateAt(instant)
                                                           .inFrame(composite.getOutputFrame())
                                                           .extractCoordinate(coordinateSubset) +
                                                 0.5 * model3_->calculateStateAt(instant)
                                                           .inFrame(composite.getOutputFrame())
                                                           .extractCoordinate(coordinateSubset);

            EXPECT_TRUE(state.extractCoordinate(coordinateSubset).isApprox(expectedCoordinates, 1e-9));
        }
    }

    // Coordinate subset not provided by one of the arcs
    {
        const Array<Shared<const CoordinateSubset>> coordinateSubsets = {
            CartesianPosition::Default(),
            CartesianVelocity::Default(),
            CoordinateSubset::Mass(),
            CoordinateSubset::DragCoefficient(),
        };

        const Composite composite = {modelSPtrAndIntervalArray, coordinateSubsets};

        EXPECT_THROW(
            try { composite.calculateStateAt(instant); } catch (const ostk::core::error::RuntimeError& e) {
                EXPECT_NE(e.getMessage().find("Missing CoordinateSubset"), std::string::npos);
                throw;
            },
            ostk::core::error::RuntimeError
        );
    }

    // Open interval, calculate state at the bounds
    {
        const Interval openInterval = Interval::Open(interval1_.getStart(), interval1_.getEnd());

        const Array<Pair<Shared<const Model>, Interval>> openModelSPtrAndIntervalArray = {
            {model1_, openInterval},
        };

        const Composite compositeWithExtrapolation = {
            openModelSPtrAndIntervalArray,
            coordinateSubsets_,
            true,
        };

        const Composite compositeWithoutExtrapolation = {
            openModelSPtrAndIntervalArray,
            coordinateSubsets_,
            false,
        };

        for (const Instant& boundInstant : {openInterval.getStart(), openInterval.getEnd()})
        {
            const State state = compositeWithExtrapolation.calculateStateAt(boundInstant);

            EXPECT_EQ(state.getInstant(), boundInstant);

            ASSERT_EQ(state.getCoordinateSubsets(), coordinateSubsets_);

            const State expectedState =
                model1_->calculateStateAt(boundInstant).inFrame(compositeWithExtrapolation.getOutputFrame());

            for (const Shared<const CoordinateSubset>& coordinateSubset : coordinateSubsets_)
            {
                EXPECT_TRUE(state.extractCoordinate(coordinateSubset)
                                .isApprox(expectedState.extractCoordinate(coordinateSubset), 1e-9));
            }

            EXPECT_THROW(
                try {
                    compositeWithoutExtrapolation.calculateStateAt(boundInstant);
                } catch (const ostk::core::error::RuntimeError& e) {
                    EXPECT_NE(e.getMessage().find("extrapolation is not allowed"), std::string::npos);
                    throw;
                },
                ostk::core::error::RuntimeError
            );
        }
    }

    // Contiguous closed and open interval, calculate state at the bounds
    {
        const Instant t0 = referenceInstant_;
        const Instant t1 = referenceInstant_ + Duration::Minutes(20.0);
        const Instant t2 = referenceInstant_ + Duration::Minutes(40.0);
        const Instant t3 = referenceInstant_ + Duration::Minutes(60.0);

        const Composite composite = {
            {
                {model1_, Interval::Closed(t0, t1)},
                {model2_, Interval::Open(t1, t2)},
                {model3_, Interval::Closed(t2, t3)},
            },
            coordinateSubsets_,
        };

        const Array<Pair<Instant, Shared<const Model>>> instantsAndExpectedModels = {
            {t0, model1_},
            {t2, model3_},
        };

        for (const auto& [boundInstant, expectedModelSPtr] : instantsAndExpectedModels)
        {
            const State state = composite.calculateStateAt(boundInstant);

            EXPECT_EQ(state.getInstant(), boundInstant);

            ASSERT_EQ(state.getCoordinateSubsets(), coordinateSubsets_);

            const State expectedState =
                expectedModelSPtr->calculateStateAt(boundInstant).inFrame(composite.getOutputFrame());

            for (const Shared<const CoordinateSubset>& coordinateSubset : coordinateSubsets_)
            {
                EXPECT_TRUE(state.extractCoordinate(coordinateSubset)
                                .isApprox(expectedState.extractCoordinate(coordinateSubset), 1e-9));
            }
        }
    }

    // Contiguous open intervals, state in-between them
    {
        const Instant t0 = referenceInstant_;
        const Instant t1 = referenceInstant_ + Duration::Minutes(20.0);
        const Instant t2 = referenceInstant_ + Duration::Minutes(40.0);

        const Array<Pair<Shared<const Model>, Interval>> openModelSPtrAndIntervalArray = {
            {model1_, Interval::Open(t0, t1)},
            {model2_, Interval::Open(t1, t2)},
        };

        const Composite compositeWithExtrapolation = {
            openModelSPtrAndIntervalArray,
            coordinateSubsets_,
            true,
        };

        const Composite compositeWithoutExtrapolation = {
            openModelSPtrAndIntervalArray,
            coordinateSubsets_,
            false,
        };

        // t1 is contained in neither arc, and both arcs are at a zero distance from it, so they are weighted equally
        {
            const State state = compositeWithExtrapolation.calculateStateAt(t1);

            EXPECT_EQ(state.getInstant(), t1);

            ASSERT_EQ(state.getCoordinateSubsets(), coordinateSubsets_);

            for (const Shared<const CoordinateSubset>& coordinateSubset : coordinateSubsets_)
            {
                const VectorXd expectedCoordinates = 0.5 * model1_->calculateStateAt(t1)
                                                               .inFrame(compositeWithExtrapolation.getOutputFrame())
                                                               .extractCoordinate(coordinateSubset) +
                                                     0.5 * model2_->calculateStateAt(t1)
                                                               .inFrame(compositeWithExtrapolation.getOutputFrame())
                                                               .extractCoordinate(coordinateSubset);

                EXPECT_TRUE(state.extractCoordinate(coordinateSubset).isApprox(expectedCoordinates, 1e-9));
            }
        }

        {
            EXPECT_THROW(
                try {
                    compositeWithoutExtrapolation.calculateStateAt(t1);
                } catch (const ostk::core::error::RuntimeError& e) {
                    EXPECT_NE(e.getMessage().find("extrapolation is not allowed"), std::string::npos);
                    throw;
                },
                ostk::core::error::RuntimeError
            );
        }
    }

    // Contiguous open intervals, state in-between them (2 neighbors to the left, one to the right)
    {
        const Instant t0 = referenceInstant_;
        const Instant t1 = referenceInstant_ + Duration::Minutes(20.0);
        const Instant t2 = referenceInstant_ + Duration::Minutes(40.0);

        const Array<Pair<Shared<const Model>, Interval>> openModelSPtrAndIntervalArray = {
            {model1_, Interval::Open(t0, t1)},
            {model2_, Interval::Open(t0, t1)},
            {model3_, Interval::Open(t1, t2)},
        };

        const Composite compositeWithExtrapolation = {
            openModelSPtrAndIntervalArray,
            coordinateSubsets_,
            true,
        };

        const Composite compositeWithoutExtrapolation = {
            openModelSPtrAndIntervalArray,
            coordinateSubsets_,
            false,
        };

        // t1 is contained in no arc, and both sides are at a zero distance from it, so they are weighted equally: the
        // weight of the left side is shared between its two neighbors
        {
            const State state = compositeWithExtrapolation.calculateStateAt(t1);

            EXPECT_EQ(state.getInstant(), t1);

            ASSERT_EQ(state.getCoordinateSubsets(), coordinateSubsets_);

            for (const Shared<const CoordinateSubset>& coordinateSubset : coordinateSubsets_)
            {
                const VectorXd expectedCoordinates = 0.25 * model1_->calculateStateAt(t1)
                                                                .inFrame(compositeWithExtrapolation.getOutputFrame())
                                                                .extractCoordinate(coordinateSubset) +
                                                     0.25 * model2_->calculateStateAt(t1)
                                                                .inFrame(compositeWithExtrapolation.getOutputFrame())
                                                                .extractCoordinate(coordinateSubset) +
                                                     0.5 * model3_->calculateStateAt(t1)
                                                               .inFrame(compositeWithExtrapolation.getOutputFrame())
                                                               .extractCoordinate(coordinateSubset);

                EXPECT_TRUE(state.extractCoordinate(coordinateSubset).isApprox(expectedCoordinates, 1e-9));
            }
        }

        {
            EXPECT_THROW(
                try {
                    compositeWithoutExtrapolation.calculateStateAt(t1);
                } catch (const ostk::core::error::RuntimeError& e) {
                    EXPECT_NE(e.getMessage().find("extrapolation is not allowed"), std::string::npos);
                    throw;
                },
                ostk::core::error::RuntimeError
            );
        }
    }

    // Contiguous open intervals, state in-between them (1 neighbor to the left, 2 neighbors to the right)
    {
        const Instant t0 = referenceInstant_;
        const Instant t1 = referenceInstant_ + Duration::Minutes(20.0);
        const Instant t2 = referenceInstant_ + Duration::Minutes(40.0);

        const Array<Pair<Shared<const Model>, Interval>> openModelSPtrAndIntervalArray = {
            {model1_, Interval::Open(t0, t1)},
            {model2_, Interval::Open(t1, t2)},
            {model3_, Interval::Open(t1, t2)},
        };

        const Composite compositeWithExtrapolation = {
            openModelSPtrAndIntervalArray,
            coordinateSubsets_,
            true,
        };

        const Composite compositeWithoutExtrapolation = {
            openModelSPtrAndIntervalArray,
            coordinateSubsets_,
            false,
        };

        // t1 is contained in no arc, and both sides are at a zero distance from it, so they are weighted equally: the
        // weight of the right side is shared between its two neighbors
        {
            const State state = compositeWithExtrapolation.calculateStateAt(t1);

            EXPECT_EQ(state.getInstant(), t1);

            ASSERT_EQ(state.getCoordinateSubsets(), coordinateSubsets_);

            for (const Shared<const CoordinateSubset>& coordinateSubset : coordinateSubsets_)
            {
                const VectorXd expectedCoordinates = 0.5 * model1_->calculateStateAt(t1)
                                                               .inFrame(compositeWithExtrapolation.getOutputFrame())
                                                               .extractCoordinate(coordinateSubset) +
                                                     0.25 * model2_->calculateStateAt(t1)
                                                                .inFrame(compositeWithExtrapolation.getOutputFrame())
                                                                .extractCoordinate(coordinateSubset) +
                                                     0.25 * model3_->calculateStateAt(t1)
                                                                .inFrame(compositeWithExtrapolation.getOutputFrame())
                                                                .extractCoordinate(coordinateSubset);

                EXPECT_TRUE(state.extractCoordinate(coordinateSubset).isApprox(expectedCoordinates, 1e-9));
            }
        }

        {
            EXPECT_THROW(
                try {
                    compositeWithoutExtrapolation.calculateStateAt(t1);
                } catch (const ostk::core::error::RuntimeError& e) {
                    EXPECT_NE(e.getMessage().find("extrapolation is not allowed"), std::string::npos);
                    throw;
                },
                ostk::core::error::RuntimeError
            );
        }
    }

    // Gaps between closed and open intervals
    {
        const Instant t0 = referenceInstant_;
        const Instant t1 = referenceInstant_ + Duration::Minutes(20.0);
        const Instant t2 = referenceInstant_ + Duration::Minutes(40.0);
        const Instant t3 = referenceInstant_ + Duration::Minutes(60.0);
        const Instant t4 = referenceInstant_ + Duration::Minutes(80.0);
        const Instant t5 = referenceInstant_ + Duration::Minutes(100.0);

        const Composite composite = {
            {
                {model1_, Interval::Closed(t0, t1)},
                {model2_, Interval::Open(t2, t3)},
                {model3_, Interval::Closed(t4, t5)},
            },
            coordinateSubsets_,
            true,
        };

        // Instants, each with the expected models and their weights
        const Array<Pair<Instant, Array<Pair<Shared<const Model>, double>>>> instantsAndExpectedModelWeights = {
            {t1, {{model1_, 1.0}}},
            {t1 + (t2 - t1) * 0.25, {{model1_, 0.75}, {model2_, 0.25}}},
            {t3 + (t4 - t3) * 0.25, {{model2_, 0.75}, {model3_, 0.25}}},
            {t4, {{model3_, 1.0}}},
        };

        for (const auto& [testInstant, expectedModelWeights] : instantsAndExpectedModelWeights)
        {
            const State state = composite.calculateStateAt(testInstant);

            EXPECT_EQ(state.getInstant(), testInstant);

            ASSERT_EQ(state.getCoordinateSubsets(), coordinateSubsets_);

            for (const Shared<const CoordinateSubset>& coordinateSubset : coordinateSubsets_)
            {
                VectorXd expectedCoordinates = VectorXd::Zero(coordinateSubset->getSize());

                for (const auto& [expectedModelSPtr, weight] : expectedModelWeights)
                {
                    expectedCoordinates += weight * expectedModelSPtr->calculateStateAt(testInstant)
                                                        .inFrame(composite.getOutputFrame())
                                                        .extractCoordinate(coordinateSubset);
                }

                EXPECT_TRUE(state.extractCoordinate(coordinateSubset).isApprox(expectedCoordinates, 1e-9));
            }
        }
    }

    // State contains no covariance, even if the arc model state has one
    {
        const Shared<const Model> covarianceOrbitModelSPtr = std::make_shared<CovarianceOrbitModel>(model0_);

        const Array<Pair<Shared<const Model>, Interval>> covarianceModelSPtrAndIntervalArray = {
            {covarianceOrbitModelSPtr, interval0_},
        };

        const Composite composite = {covarianceModelSPtrAndIntervalArray};

        // Sanity check: the arc model state has a covariance
        ASSERT_TRUE(covarianceOrbitModelSPtr->calculateStateAt(instant).hasCovariance());

        EXPECT_FALSE(composite.calculateStateAt(instant).hasCovariance());
    }
}

TEST_F(OpenSpaceToolkit_Astrodynamics_Trajectory_Orbit_Model_Composite, CalculateStatesAt)
{
    // Same composite as in the parametrized 'CalculateStateAt' test: arcs deliberately provided out of order, and
    // extrapolation allowed
    const Array<Pair<Shared<const Model>, Interval>> modelSPtrAndIntervalArray = {
        modelSPtrAndIntervalArray_[2],
        modelSPtrAndIntervalArray_[0],
        modelSPtrAndIntervalArray_[4],
        modelSPtrAndIntervalArray_[3],
        modelSPtrAndIntervalArray_[1],
    };

    const Composite composite = {
        modelSPtrAndIntervalArray,
        coordinateSubsets_,
        true,
        composite_.getOutputFrame(),
    };

    // Same instants and expected weights as in the parametrized 'CalculateStateAt' test (index of the arc in the
    // fixture, and its weight), in chronological order
    const Array<Pair<Duration, Array<Pair<Index, double>>>> durationsAndExpectedArcWeights = {
        {Duration::Minutes(-10.0), {{0, 1.0}}},                                       // Before the first arc
        {Duration::Minutes(10.0), {{0, 1.0}}},                                        // Within a single arc
        {Duration::Minutes(45.0), {{0, 1.0 / 3.0}, {1, 1.0 / 3.0}, {2, 1.0 / 3.0}}},  // Within multiple arcs
        {Duration::Minutes(105.0), {{2, 0.75}, {3, 0.125}, {4, 0.125}}},              // Between arcs
        {Duration::Hours(3.5), {{3, 0.5}, {4, 0.5}}},                                 // After the last arcs
    };

    Array<Instant> instants = Array<Instant>::Empty();

    for (const auto& [duration, expectedArcWeights] : durationsAndExpectedArcWeights)
    {
        instants.add(referenceInstant_ + duration);
    }

    const Array<State> states = composite.calculateStatesAt(instants);

    ASSERT_EQ(states.getSize(), instants.getSize());

    for (Index k = 0; k < instants.getSize(); ++k)
    {
        const State& state = states[k];
        const Instant& instant = instants[k];

        EXPECT_EQ(state.getInstant(), instant);
        EXPECT_EQ(*state.getFrame(), *composite.getOutputFrame());

        ASSERT_EQ(state.getCoordinateSubsets(), coordinateSubsets_);

        for (const Shared<const CoordinateSubset>& coordinateSubset : coordinateSubsets_)
        {
            // Weighted average of the arc model states, expressed in the output frame
            VectorXd expectedCoordinates = VectorXd::Zero(coordinateSubset->getSize());

            for (const auto& [arcIndex, weight] : durationsAndExpectedArcWeights[k].second)
            {
                expectedCoordinates += weight * modelSPtrAndIntervalArray_[arcIndex]
                                                    .first->calculateStateAt(instant)
                                                    .inFrame(composite.getOutputFrame())
                                                    .extractCoordinate(coordinateSubset);
            }

            EXPECT_TRUE(state.extractCoordinate(coordinateSubset).isApprox(expectedCoordinates, 1e-9));
        }
    }
}

struct CalculateStateAtTestParams
{
    String description;
    Duration durationFromReferenceInstant;
    Array<Pair<Index, double>> expectedArcWeights;  // Index of the arc in the fixture, and its weight
    bool shouldErrorIfExtrapolationIsNotAllowed;
};

TEST_F(OpenSpaceToolkit_Astrodynamics_Trajectory_Orbit_Model_Composite, GetContinuousIntervalAt)
{
    const auto instantAt = [this](const double& aDuration_min) -> Instant
    {
        return referenceInstant_ + Duration::Minutes(aDuration_min);
    };

    const Duration resolution = Duration::Nanoseconds(1.0);

    // Overlapping arcs: the interval changes each time an arc starts or ends
    {
        const Array<Pair<Instant, Interval>> expectedIntervals = {
            {instantAt(0.0), Interval::HalfOpenRight(instantAt(0.0), instantAt(20.0))},
            {instantAt(10.0), Interval::HalfOpenRight(instantAt(0.0), instantAt(20.0))},
            {instantAt(20.0), Interval::HalfOpenRight(instantAt(20.0), instantAt(40.0))},
            {instantAt(50.0), Interval::Closed(instantAt(40.0), instantAt(60.0))},
            {instantAt(60.0), Interval::Closed(instantAt(40.0), instantAt(60.0))},
            {instantAt(70.0), Interval::HalfOpenLeft(instantAt(60.0), instantAt(80.0))},
            {instantAt(100.0), Interval::HalfOpenLeft(instantAt(80.0), instantAt(100.0))},
            {instantAt(110.0), Interval::Open(instantAt(100.0), instantAt(120.0))},
            {instantAt(120.0), Interval::Closed(instantAt(120.0), instantAt(180.0))},
            {instantAt(180.0), Interval::Closed(instantAt(120.0), instantAt(180.0))},
        };

        for (const auto& [instant, expectedInterval] : expectedIntervals)
        {
            EXPECT_EQ(composite_.getContinuousIntervalAt(instant), expectedInterval) << instant.toString();
        }

        // Extrapolation before the first arc, and after the last one

        const Interval intervalBefore = composite_.getContinuousIntervalAt(instantAt(-10.0)).value();

        EXPECT_EQ(intervalBefore.getEnd(), instantAt(0.0));
        EXPECT_FALSE(intervalBefore.contains(instantAt(0.0)));
        EXPECT_TRUE(intervalBefore.contains(instantAt(-10.0) - Duration::Days(365.0)));

        const Interval intervalAfter = composite_.getContinuousIntervalAt(instantAt(190.0)).value();

        EXPECT_EQ(intervalAfter.getStart(), instantAt(180.0));
        EXPECT_FALSE(intervalAfter.contains(instantAt(180.0)));
        EXPECT_TRUE(intervalAfter.contains(instantAt(190.0) + Duration::Days(365.0)));
    }

    const auto generateComposite = [&](const Interval& aFirstInterval,
                                       const Interval& aSecondInterval,
                                       const bool& allowExtrapolation) -> Composite
    {
        return {{{model0_, aFirstInterval}, {model1_, aSecondInterval}}, coordinateSubsets_, allowExtrapolation};
    };

    const Instant start = instantAt(0.0);
    const Instant seam = instantAt(10.0);
    const Instant end = instantAt(20.0);

    // Contiguous arcs, regardless of whether extrapolation is allowed
    for (const bool& allowExtrapolation : {false, true})
    {
        // The seam belongs to the second arc
        {
            const Composite composite = generateComposite(
                Interval::HalfOpenRight(start, seam), Interval::Closed(seam, end), allowExtrapolation
            );

            EXPECT_EQ(composite.getContinuousIntervalAt(start), Interval::HalfOpenRight(start, seam));
            EXPECT_EQ(composite.getContinuousIntervalAt(seam - resolution), Interval::HalfOpenRight(start, seam));
            EXPECT_EQ(composite.getContinuousIntervalAt(seam), Interval::Closed(seam, end));
            EXPECT_EQ(composite.getContinuousIntervalAt(end), Interval::Closed(seam, end));
        }

        // The seam belongs to both arcs: their states are averaged at this instant only
        {
            const Composite composite =
                generateComposite(Interval::Closed(start, seam), Interval::Closed(seam, end), allowExtrapolation);

            EXPECT_EQ(composite.getContinuousIntervalAt(seam - resolution), Interval::HalfOpenRight(start, seam));
            EXPECT_EQ(composite.getContinuousIntervalAt(seam), Interval::Closed(seam, seam));
            EXPECT_EQ(composite.getContinuousIntervalAt(seam + resolution), Interval::HalfOpenLeft(seam, end));
        }
    }

    // The seam belongs to neither of the arcs
    {
        const Composite composite =
            generateComposite(Interval::HalfOpenRight(start, seam), Interval::HalfOpenLeft(seam, end), true);

        EXPECT_EQ(composite.getContinuousIntervalAt(seam - resolution), Interval::HalfOpenRight(start, seam));
        EXPECT_EQ(composite.getContinuousIntervalAt(seam), Interval::Closed(seam, seam));
        EXPECT_EQ(composite.getContinuousIntervalAt(seam + resolution), Interval::HalfOpenLeft(seam, end));
    }

    // Not defined at the instant: the interval of the closest arc is returned, which does not contain the instant
    {
        const Composite composite = generateComposite(
            Interval::Closed(start, seam), Interval::Closed(end, end + Duration::Minutes(10.0)), false
        );

        for (const Instant& instant : {start - resolution, instantAt(11.0), instantAt(19.0), instantAt(31.0)})
        {
            const Interval interval = composite.getContinuousIntervalAt(instant).value();

            EXPECT_FALSE(interval.contains(instant));
            EXPECT_THROW(composite.calculateStateAt(instant), ostk::core::error::RuntimeError);
        }

        EXPECT_EQ(composite.getContinuousIntervalAt(instantAt(11.0)), Interval::Closed(start, seam));
        EXPECT_EQ(composite.getContinuousIntervalAt(instantAt(19.0)), Interval::Closed(end, instantAt(30.0)));
    }

    // The bounds of the arc models themselves apply too
    {
        const Shared<const Model> nestedCompositeSPtr = std::make_shared<Composite>(
            generateComposite(Interval::HalfOpenRight(start, seam), Interval::Closed(seam, end), false)
        );

        const Composite composite = {
            {{nestedCompositeSPtr, Interval::Closed(instantAt(5.0), instantAt(15.0))}}, coordinateSubsets_, false
        };

        EXPECT_EQ(
            composite.getContinuousIntervalAt(instantAt(6.0)), Interval::HalfOpenRight(instantAt(5.0), instantAt(10.0))
        );
        EXPECT_EQ(composite.getContinuousIntervalAt(seam), Interval::Closed(instantAt(10.0), instantAt(15.0)));
    }
}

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
            true,
        },
        // State belonging to a single arc
        CalculateStateAtTestParams {
            "WithinSingleArc",
            Duration::Minutes(10.0),
            {{0, 1.0}},
            false,
        },
        // State belonging to multiple arcs
        CalculateStateAtTestParams {
            "WithinMultipleArcs",
            Duration::Minutes(45.0),
            {{0, 1.0 / 3.0}, {1, 1.0 / 3.0}, {2, 1.0 / 3.0}},
            false,
        },
        // State in-between arcs: 5 min after the end of arc 2, 15 min before the start of arcs 3 and 4
        CalculateStateAtTestParams {
            "BetweenArcs",
            Duration::Minutes(105.0),
            {{2, 0.75}, {3, 0.125}, {4, 0.125}},
            true,
        },
        // State after the last arcs: 30 min after the end of arcs 3 and 4
        CalculateStateAtTestParams {
            "AfterLastArc",
            Duration::Hours(3.5),
            {{3, 0.5}, {4, 0.5}},
            true,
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
    const Array<Pair<Shared<const Model>, Interval>> modelSPtrAndIntervalArray = {
        modelSPtrAndIntervalArray_[2],
        modelSPtrAndIntervalArray_[0],
        modelSPtrAndIntervalArray_[4],
        modelSPtrAndIntervalArray_[3],
        modelSPtrAndIntervalArray_[1],
    };

    const Composite compositeWithExtrapolation = {
        modelSPtrAndIntervalArray,
        coordinateSubsets_,
        true,
        composite_.getOutputFrame(),
    };

    const Composite compositeWithoutExtrapolation = {
        modelSPtrAndIntervalArray,
        coordinateSubsets_,
        false,
        composite_.getOutputFrame(),
    };

    const Instant instant = referenceInstant_ + params.durationFromReferenceInstant;

    const auto checkState = [&](const Composite& aComposite)
    {
        const State state = aComposite.calculateStateAt(instant);

        EXPECT_EQ(state.getInstant(), instant);
        EXPECT_EQ(*state.getFrame(), *aComposite.getOutputFrame());

        ASSERT_EQ(state.getCoordinateSubsets(), coordinateSubsets_);

        for (const Shared<const CoordinateSubset>& coordinateSubset : coordinateSubsets_)
        {
            // Weighted average of the arc model states, expressed in the output frame
            VectorXd expectedCoordinates = VectorXd::Zero(coordinateSubset->getSize());

            for (const auto& [arcIndex, weight] : params.expectedArcWeights)
            {
                expectedCoordinates += weight * modelSPtrAndIntervalArray_[arcIndex]
                                                    .first->calculateStateAt(instant)
                                                    .inFrame(aComposite.getOutputFrame())
                                                    .extractCoordinate(coordinateSubset);
            }

            EXPECT_TRUE(state.extractCoordinate(coordinateSubset).isApprox(expectedCoordinates, 1e-9));
        }
    };

    checkState(compositeWithExtrapolation);

    if (params.shouldErrorIfExtrapolationIsNotAllowed)
    {
        EXPECT_THROW(
            try {
                compositeWithoutExtrapolation.calculateStateAt(instant);
            } catch (const ostk::core::error::RuntimeError& e) {
                EXPECT_NE(e.getMessage().find("extrapolation is not allowed"), std::string::npos);
                throw;
            },
            ostk::core::error::RuntimeError
        );
    }
    else
    {
        checkState(compositeWithoutExtrapolation);
    }
}
