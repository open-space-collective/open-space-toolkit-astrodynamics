/// Apache License 2.0

#include <OpenSpaceToolkit/Physics/Coordinate/Frame.hpp>
#include <OpenSpaceToolkit/Physics/Coordinate/Spherical/LLA.hpp>
#include <OpenSpaceToolkit/Physics/Environment/Object/Celestial/Earth.hpp>
#include <OpenSpaceToolkit/Physics/Time/DateTime.hpp>
#include <OpenSpaceToolkit/Physics/Time/Duration.hpp>
#include <OpenSpaceToolkit/Physics/Time/Instant.hpp>
#include <OpenSpaceToolkit/Physics/Time/Interval.hpp>
#include <OpenSpaceToolkit/Physics/Time/Scale.hpp>

#include <OpenSpaceToolkit/Astrodynamics/Trajectory/Model/Nadir.hpp>
#include <OpenSpaceToolkit/Astrodynamics/Trajectory/Model/Static.hpp>
#include <OpenSpaceToolkit/Astrodynamics/Trajectory/Orbit.hpp>
#include <OpenSpaceToolkit/Astrodynamics/Trajectory/Orbit/Model/Composite.hpp>
#include <OpenSpaceToolkit/Astrodynamics/Trajectory/Orbit/Model/Kepler.hpp>
#include <OpenSpaceToolkit/Astrodynamics/Trajectory/Orbit/Model/Kepler/COE.hpp>
#include <OpenSpaceToolkit/Astrodynamics/Trajectory/Orbit/Model/Tabulated.hpp>
#include <OpenSpaceToolkit/Astrodynamics/Trajectory/State/CoordinateSubset/CartesianPosition.hpp>
#include <OpenSpaceToolkit/Astrodynamics/Trajectory/State/CoordinateSubset/CartesianVelocity.hpp>

#include <Global.test.hpp>

using ostk::core::container::Array;
using ostk::core::type::Shared;

using ostk::mathematics::curvefitting::Interpolator;
using ostk::mathematics::object::Vector6d;
using ostk::mathematics::object::VectorXd;

using ostk::physics::coordinate::Frame;
using ostk::physics::coordinate::Position;
using ostk::physics::coordinate::spherical::LLA;
using ostk::physics::environment::object::Celestial;
using ostk::physics::environment::object::celestial::Earth;
using ostk::physics::time::DateTime;
using ostk::physics::time::Duration;
using ostk::physics::time::Instant;
using ostk::physics::time::Interval;
using ostk::physics::time::Scale;
using ostk::physics::unit::Angle;
using ostk::physics::unit::Length;
using EarthGravitationalModel = ostk::physics::environment::gravitational::Earth;

using ostk::astrodynamics::trajectory::model::Nadir;
using ostk::astrodynamics::trajectory::model::Static;
using ostk::astrodynamics::trajectory::Orbit;
using ostk::astrodynamics::trajectory::orbit::model::Composite;
using ostk::astrodynamics::trajectory::orbit::model::Kepler;
using ostk::astrodynamics::trajectory::orbit::model::kepler::COE;
using ostk::astrodynamics::trajectory::State;
using ostk::astrodynamics::trajectory::state::coordinatesubset::CartesianPosition;
using ostk::astrodynamics::trajectory::state::coordinatesubset::CartesianVelocity;
using TabulatedOrbitModel = ostk::astrodynamics::trajectory::orbit::model::Tabulated;

class OpenSpaceToolkit_Astrodynamics_Trajectory_Model_Nadir : public ::testing::Test
{
   protected:
    static Orbit BuildOrbit(const Instant& anEpoch, const Length& aSemiMajorAxis)
    {
        const Earth earth = Earth::WGS84();

        const COE coe = {
            aSemiMajorAxis,        // Semi-major axis
            0.0,                   // Eccentricity
            Angle::Degrees(98.0),  // Inclination
            Angle::Degrees(0.0),   // RAAN
            Angle::Degrees(0.0),   // AOP
            Angle::Degrees(0.0)    // True anomaly
        };

        const Kepler keplerianModel = {
            coe,
            anEpoch,
            EarthGravitationalModel::EGM2008.gravitationalParameter_,
            EarthGravitationalModel::EGM2008.equatorialRadius_,
            EarthGravitationalModel::EGM2008.J2_,
            EarthGravitationalModel::EGM2008.J4_,
            Kepler::PerturbationType::None
        };

        return {keplerianModel, std::make_shared<Earth>(earth)};
    }

    const Instant epoch_ = Instant::DateTime(DateTime(2018, 1, 1, 0, 0, 0), Scale::UTC);
    const Duration stepSize_ = Duration::Seconds(1e-2);
    const Orbit orbit_ = BuildOrbit(epoch_, Length::Kilometers(7000.0));
    const Orbit differentOrbit_ = BuildOrbit(epoch_, Length::Kilometers(7100.0));
    const Interval tabulatedInterval_ = Interval::Closed(epoch_, epoch_ + Duration::Minutes(2.0));
    const Orbit tabulatedOrbit_ = {
        TabulatedOrbitModel(
            orbit_.getStatesAt(tabulatedInterval_.generateGrid(Duration::Seconds(1.0))),
            Interpolator::Type::BarycentricRational
        ),
        orbit_.getCelestialObject()
    };
};

TEST_F(OpenSpaceToolkit_Astrodynamics_Trajectory_Model_Nadir, Constructor)
{
    EXPECT_NO_THROW(Nadir nadirModel(orbit_));
    EXPECT_NO_THROW(Nadir nadirModel(orbit_, stepSize_));
}

TEST_F(OpenSpaceToolkit_Astrodynamics_Trajectory_Model_Nadir, GetContinuousIntervalAt)
{
    // Neither the nadir model nor the Kepler orbit model it is built on are bounded in time
    {
        EXPECT_EQ(Nadir(orbit_).getContinuousIntervalAt(epoch_), std::nullopt);
        EXPECT_EQ(orbit_.getModel().getContinuousIntervalAt(epoch_), std::nullopt);
    }

    // The nadir model is defined wherever its orbit is
    {
        const Nadir nadirModel(tabulatedOrbit_);

        EXPECT_EQ(nadirModel.getContinuousIntervalAt(epoch_), tabulatedInterval_);

        const Nadir copiedNadirModel = nadirModel;
        const std::unique_ptr<const Nadir> clonedNadirModelUPtr(nadirModel.clone());

        EXPECT_EQ(copiedNadirModel.getContinuousIntervalAt(epoch_), tabulatedInterval_);
        EXPECT_EQ(clonedNadirModelUPtr->getContinuousIntervalAt(epoch_), tabulatedInterval_);
    }
}

TEST_F(OpenSpaceToolkit_Astrodynamics_Trajectory_Model_Nadir, CalculateStateAt)
{
    {
        const Nadir nadirModel(orbit_);

        const State state = nadirModel.calculateStateAt(epoch_);

        const VectorXd coordinates = state.getCoordinates();

        // Value obtained from Orekit

        const Vector6d expectedCoordinates = {
            6378136.936099239,
            2.6122573763132095E-4,
            -6.584354159011127,
            -0.07204923298218091,
            -956.9095709619337,
            6804.692417661864,
        };

        EXPECT_VECTORS_ALMOST_EQUAL(coordinates, expectedCoordinates, 1e-5);
    }

    // Bounded orbit: defined up to the bounds of the orbit, where the stencil of the velocity interpolation is
    // one-sided (the orbit is densely tabulated, for its interpolation error not to mask that of the stencil)
    {
        const Nadir nadirModel(orbit_);
        const Nadir tabulatedNadirModel(tabulatedOrbit_);

        const Array<Instant> instants = {
            tabulatedInterval_.getStart(),
            tabulatedInterval_.getStart() + Duration::Milliseconds(5.0),
            tabulatedInterval_.getStart() + Duration::Minutes(1.0),
            tabulatedInterval_.getEnd() - Duration::Milliseconds(5.0),
            tabulatedInterval_.getEnd(),
        };

        for (const auto& instant : instants)
        {
            const State state = tabulatedNadirModel.calculateStateAt(instant);

            const State expectedState = nadirModel.calculateStateAt(instant);

            EXPECT_VECTORS_ALMOST_EQUAL(
                state.getPosition().getCoordinates(), expectedState.getPosition().getCoordinates(), 1e-6
            );
            EXPECT_VECTORS_ALMOST_EQUAL(
                state.getVelocity().getCoordinates(), expectedState.getVelocity().getCoordinates(), 1e-5
            );
        }

        EXPECT_THROW(
            tabulatedNadirModel.calculateStateAt(tabulatedInterval_.getStart() - Duration::Seconds(1.0)),
            ostk::core::error::RuntimeError
        );
        EXPECT_THROW(
            tabulatedNadirModel.calculateStateAt(tabulatedInterval_.getEnd() + Duration::Seconds(1.0)),
            ostk::core::error::RuntimeError
        );
    }

    // Composite orbit whose semi-major axis changes by 100 km at a seam: the velocity on each side is that of the arc
    {
        const Instant seam = epoch_ + Duration::Minutes(5.0);

        const Nadir compositeNadirModel(Orbit(
            Composite(
                {
                    {Shared<const Kepler>(orbit_.getModel().as<Kepler>().clone()), Interval::HalfOpenRight(epoch_, seam)
                    },
                    {Shared<const Kepler>(differentOrbit_.getModel().as<Kepler>().clone()),
                     Interval::Closed(seam, seam + Duration::Minutes(5.0))},
                },
                {CartesianPosition::Default(), CartesianVelocity::Default()},
                false
            ),
            orbit_.getCelestialObject()
        ));

        for (const Instant& instant : {seam - Duration::Milliseconds(5.0), seam, seam + Duration::Milliseconds(5.0)})
        {
            const Nadir nadirModel(instant < seam ? orbit_ : differentOrbit_);

            // Measured maximum error: 1.9e-6 m/s
            EXPECT_VECTORS_ALMOST_EQUAL(
                compositeNadirModel.calculateStateAt(instant).getCoordinates(),
                nadirModel.calculateStateAt(instant).getCoordinates(),
                5e-6
            );
        }
    }
}

TEST_F(OpenSpaceToolkit_Astrodynamics_Trajectory_Model_Nadir, Clone)
{
    const Nadir nadirModel(orbit_);

    Nadir* clonedModel = nadirModel.clone();

    EXPECT_TRUE(clonedModel != nullptr);
    EXPECT_TRUE(*clonedModel == nadirModel);

    delete clonedModel;
}

TEST_F(OpenSpaceToolkit_Astrodynamics_Trajectory_Model_Nadir, Print)
{
    const Nadir nadirModel(orbit_);

    testing::internal::CaptureStdout();

    EXPECT_NO_THROW(nadirModel.print(std::cout, true));
    EXPECT_NO_THROW(nadirModel.print(std::cout, false));

    const std::string output = testing::internal::GetCapturedStdout();
    EXPECT_FALSE(output.empty());
}

TEST_F(OpenSpaceToolkit_Astrodynamics_Trajectory_Model_Nadir, StreamOperator)
{
    const Nadir nadirModel(orbit_);

    testing::internal::CaptureStdout();

    EXPECT_NO_THROW(std::cout << nadirModel);

    const std::string output = testing::internal::GetCapturedStdout();
    EXPECT_FALSE(output.empty());
}

TEST_F(OpenSpaceToolkit_Astrodynamics_Trajectory_Model_Nadir, EqualityOperator)
{
    const Nadir nadirModel1(orbit_);
    const Nadir nadirModel2(orbit_);

    EXPECT_TRUE(nadirModel1 == nadirModel2);

    const Nadir nadirModel3(differentOrbit_);

    EXPECT_FALSE(nadirModel1 == nadirModel3);
}

TEST_F(OpenSpaceToolkit_Astrodynamics_Trajectory_Model_Nadir, InequalityOperator)
{
    const Nadir nadirModel1(orbit_);
    const Nadir nadirModel2(orbit_);

    EXPECT_FALSE(nadirModel1 != nadirModel2);

    const Nadir nadirModel3(differentOrbit_);

    EXPECT_TRUE(nadirModel1 != nadirModel3);
}

TEST_F(OpenSpaceToolkit_Astrodynamics_Trajectory_Model_Nadir, GetOrbit)
{
    const Nadir nadirModel(orbit_);

    EXPECT_TRUE(nadirModel.getOrbit() == orbit_);
}

TEST_F(OpenSpaceToolkit_Astrodynamics_Trajectory_Model_Nadir, GetStepSize)
{
    const Nadir nadirModel(orbit_, stepSize_);

    EXPECT_EQ(nadirModel.getStepSize(), stepSize_);
}
