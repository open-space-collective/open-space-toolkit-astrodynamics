/// Apache License 2.0

#include <cmath>
#include <limits>
#include <sstream>
#include <vector>

#include <OpenSpaceToolkit/Core/Container/Array.hpp>
#include <OpenSpaceToolkit/Core/Type/Shared.hpp>

#include <OpenSpaceToolkit/Mathematics/Object/Vector.hpp>

#include <OpenSpaceToolkit/Physics/Coordinate/Frame.hpp>
#include <OpenSpaceToolkit/Physics/Coordinate/Position.hpp>
#include <OpenSpaceToolkit/Physics/Coordinate/Velocity.hpp>
#include <OpenSpaceToolkit/Physics/Environment/Gravitational/Earth.hpp>
#include <OpenSpaceToolkit/Physics/Environment/Object/Celestial/Earth.hpp>
#include <OpenSpaceToolkit/Physics/Time/DateTime.hpp>
#include <OpenSpaceToolkit/Physics/Time/Duration.hpp>
#include <OpenSpaceToolkit/Physics/Time/Instant.hpp>
#include <OpenSpaceToolkit/Physics/Time/Scale.hpp>
#include <OpenSpaceToolkit/Physics/Unit/Derived.hpp>
#include <OpenSpaceToolkit/Physics/Unit/Derived/Angle.hpp>
#include <OpenSpaceToolkit/Physics/Unit/Length.hpp>

#include <OpenSpaceToolkit/Astrodynamics/Dynamics/CentralBodyGravity.hpp>
#include <OpenSpaceToolkit/Astrodynamics/Dynamics/PositionDerivative.hpp>
#include <OpenSpaceToolkit/Astrodynamics/Trajectory/Orbit/Model/EcksteinUstinov/EcksteinUstinov.hpp>
#include <OpenSpaceToolkit/Astrodynamics/Trajectory/Orbit/Model/Kepler/COE.hpp>
#include <OpenSpaceToolkit/Astrodynamics/Trajectory/Propagator.hpp>
#include <OpenSpaceToolkit/Astrodynamics/Trajectory/State.hpp>
#include <OpenSpaceToolkit/Astrodynamics/Trajectory/State/NumericalSolver.hpp>

#include <Global.test.hpp>

using ostk::core::container::Array;
using ostk::core::type::Shared;

using ostk::mathematics::object::Vector6d;

using ostk::physics::coordinate::Frame;
using ostk::physics::coordinate::Position;
using ostk::physics::coordinate::Velocity;
using EarthGravitationalModel = ostk::physics::environment::gravitational::Earth;
using ostk::physics::environment::object::celestial::Earth;
using ostk::physics::time::DateTime;
using ostk::physics::time::Duration;
using ostk::physics::time::Instant;
using ostk::physics::time::Scale;
using ostk::physics::unit::Angle;
using ostk::physics::unit::Derived;
using ostk::physics::unit::Length;

using ostk::astrodynamics::Dynamics;
using ostk::astrodynamics::dynamics::CentralBodyGravity;
using ostk::astrodynamics::dynamics::PositionDerivative;
using ostk::astrodynamics::trajectory::orbit::model::eu::EcksteinUstinov;
using ostk::astrodynamics::trajectory::orbit::model::kepler::COE;
using ostk::astrodynamics::trajectory::Propagator;
using ostk::astrodynamics::trajectory::State;
using ostk::astrodynamics::trajectory::state::NumericalSolver;

namespace
{

/// @brief Peak-to-peak of a series after removing its linear trend (least squares).
double DetrendedPeakToPeak(const std::vector<double>& aTimeArray, const std::vector<double>& aValueArray)
{
    const double n = static_cast<double>(aTimeArray.size());

    double sumT = 0.0;
    double sumY = 0.0;
    double sumTT = 0.0;
    double sumTY = 0.0;

    for (std::size_t i = 0; i < aTimeArray.size(); ++i)
    {
        sumT += aTimeArray[i];
        sumY += aValueArray[i];
        sumTT += aTimeArray[i] * aTimeArray[i];
        sumTY += aTimeArray[i] * aValueArray[i];
    }

    const double slope = (n * sumTY - sumT * sumY) / (n * sumTT - sumT * sumT);
    const double intercept = (sumY - slope * sumT) / n;

    double minimum = std::numeric_limits<double>::max();
    double maximum = std::numeric_limits<double>::lowest();

    for (std::size_t i = 0; i < aTimeArray.size(); ++i)
    {
        const double residual = aValueArray[i] - (intercept + slope * aTimeArray[i]);

        minimum = std::min(minimum, residual);
        maximum = std::max(maximum, residual);
    }

    return maximum - minimum;
}

}  // namespace

class OpenSpaceToolkit_Astrodynamics_Trajectory_Orbit_Model_EcksteinUstinov : public ::testing::Test
{
   protected:
    // Gravitational parameter used by the osculating2mean reference implementation
    const Derived gravitationalParameter_ =
        Derived(3.986004418e14, EarthGravitationalModel::EGM2008.gravitationalParameter_.getUnit());

    const Position position_ = Position::Meters({6432900.0, -1577700.0, -2004100.0}, Frame::GCRF());
    const Velocity velocity_ = Velocity::MetersPerSecond({2800.0, 4200.0, 5600.0}, Frame::GCRF());

    const EcksteinUstinov ecksteinUstinov_ = {
        Length::Meters(6900000.0),
        Angle::Radians(1.2),
        0.0003,
        -0.0009,
        Angle::Radians(1.7016),
        Angle::Radians(2.1),
    };
};

TEST_F(OpenSpaceToolkit_Astrodynamics_Trajectory_Orbit_Model_EcksteinUstinov, Constructor)
{
    {
        EXPECT_NO_THROW(EcksteinUstinov(
            Length::Kilometers(6900.0), Angle::Degrees(45.0), 0.0001, 0.0002, Angle::Degrees(53.0), Angle::Degrees(10.0)
        ));
    }
}

TEST_F(OpenSpaceToolkit_Astrodynamics_Trajectory_Orbit_Model_EcksteinUstinov, EqualToOperator)
{
    {
        EXPECT_TRUE(ecksteinUstinov_ == ecksteinUstinov_);
        EXPECT_FALSE(ecksteinUstinov_ != ecksteinUstinov_);
    }

    {
        const EcksteinUstinov other = {
            Length::Meters(6900000.0),
            Angle::Radians(1.2),
            0.0003,
            -0.0008,
            Angle::Radians(1.7016),
            Angle::Radians(2.1),
        };

        EXPECT_FALSE(ecksteinUstinov_ == other);
        EXPECT_TRUE(ecksteinUstinov_ != other);
    }
}

TEST_F(OpenSpaceToolkit_Astrodynamics_Trajectory_Orbit_Model_EcksteinUstinov, StreamOperator)
{
    {
        testing::internal::CaptureStdout();

        EXPECT_NO_THROW(std::cout << ecksteinUstinov_ << std::endl);

        EXPECT_FALSE(testing::internal::GetCapturedStdout().empty());
    }
}

TEST_F(OpenSpaceToolkit_Astrodynamics_Trajectory_Orbit_Model_EcksteinUstinov, Getters)
{
    {
        EXPECT_EQ(Length::Meters(6900000.0), ecksteinUstinov_.getSemiMajorAxis());
        EXPECT_EQ(Angle::Radians(1.2), ecksteinUstinov_.getArgumentOfLatitude());
        EXPECT_EQ(0.0003, ecksteinUstinov_.getEccentricityX());
        EXPECT_EQ(-0.0009, ecksteinUstinov_.getEccentricityY());
        EXPECT_EQ(Angle::Radians(1.7016), ecksteinUstinov_.getInclination());
        EXPECT_EQ(Angle::Radians(2.1), ecksteinUstinov_.getRaan());

        EXPECT_NEAR(std::sqrt(0.0003 * 0.0003 + 0.0009 * 0.0009), ecksteinUstinov_.getEccentricity(), 1e-15);

        const double aop = std::atan2(-0.0009, 0.0003) + 2.0 * M_PI;
        EXPECT_NEAR(aop, ecksteinUstinov_.getAop().inRadians(), 1e-12);
        EXPECT_NEAR(1.2 - aop + 2.0 * M_PI, ecksteinUstinov_.getMeanAnomaly().inRadians(), 1e-12);

        const Vector6d expectedVector = {6900000.0, 1.2, 0.0003, -0.0009, 1.7016, 2.1};
        EXPECT_TRUE(ecksteinUstinov_.getSIVector().isApprox(expectedVector, 1e-15));
    }

    {
        const EcksteinUstinov circular = {
            Length::Meters(6900000.0),
            Angle::Radians(1.2),
            0.0,
            0.0,
            Angle::Radians(1.0),
            Angle::Radians(2.1),
        };

        EXPECT_EQ(0.0, circular.getEccentricity());
        EXPECT_EQ(0.0, circular.getAop().inRadians());
        EXPECT_NEAR(1.2, circular.getMeanAnomaly().inRadians(), 1e-15);
    }
}

TEST_F(OpenSpaceToolkit_Astrodynamics_Trajectory_Orbit_Model_EcksteinUstinov, ComputeShortPeriodicVariations)
{
    {
        const Vector6d variations =
            EcksteinUstinov::ComputeShortPeriodicVariations({6915000.0, 1.2, 0.0003, -0.0009, 1.7016, 2.1});

        EXPECT_NEAR(-6.905893684086402e+03, variations[0], 1e-6);
        EXPECT_NEAR(6.770604120714525e-04, variations[1], 1e-12);
        EXPECT_NEAR(-8.234800281618904e-04, variations[2], 1e-12);
        EXPECT_NEAR(-1.280402828655763e-03, variations[3], 1e-12);
        EXPECT_NEAR(6.601474734797336e-05, variations[4], 1e-12);
        EXPECT_NEAR(-6.041656517269841e-05, variations[5], 1e-12);
    }

    {
        EXPECT_ANY_THROW(EcksteinUstinov::ComputeShortPeriodicVariations({0.0, 1.2, 0.0003, -0.0009, 1.7016, 2.1}));
    }
}

TEST_F(OpenSpaceToolkit_Astrodynamics_Trajectory_Orbit_Model_EcksteinUstinov, Cartesian)
{
    {
        const EcksteinUstinov ecksteinUstinov =
            EcksteinUstinov::Cartesian({position_, velocity_}, gravitationalParameter_);

        EXPECT_NEAR(6.825592940188e+06, ecksteinUstinov.getSemiMajorAxis().inMeters(), 1e-4);
        EXPECT_NEAR(5.905885267443440, ecksteinUstinov.getArgumentOfLatitude().inRadians(), 1e-11);
        EXPECT_NEAR(-1.391342871223641e-02, ecksteinUstinov.getEccentricityX(), 1e-11);
        EXPECT_NEAR(2.327522618990048e-03, ecksteinUstinov.getEccentricityY(), 1e-11);
        EXPECT_NEAR(0.923869301069856, ecksteinUstinov.getInclination().inRadians(), 1e-11);
        EXPECT_NEAR(6.273440269811836, ecksteinUstinov.getRaan().inRadians(), 1e-11);

        // Round trip
        const COE::CartesianState cartesianState =
            ecksteinUstinov.getCartesianState(gravitationalParameter_, Frame::GCRF());

        EXPECT_TRUE(cartesianState.first.getCoordinates().isApprox(position_.getCoordinates(), 1e-12));
        EXPECT_TRUE(cartesianState.second.getCoordinates().isApprox(velocity_.getCoordinates(), 1e-12));
    }
}

TEST_F(OpenSpaceToolkit_Astrodynamics_Trajectory_Orbit_Model_EcksteinUstinov, COE)
{
    {
        const COE osculatingCOE = ecksteinUstinov_.toCOE();

        // Mean and osculating elements differ by the short-periodic variations
        EXPECT_GT(std::abs(osculatingCOE.getSemiMajorAxis().inMeters() - 6900000.0), 1000.0);

        const EcksteinUstinov ecksteinUstinov = EcksteinUstinov::COE(osculatingCOE);

        EXPECT_NEAR(6900000.0, ecksteinUstinov.getSemiMajorAxis().inMeters(), 1e-6);
        EXPECT_NEAR(1.2, ecksteinUstinov.getArgumentOfLatitude().inRadians(), 1e-12);
        EXPECT_NEAR(0.0003, ecksteinUstinov.getEccentricityX(), 1e-12);
        EXPECT_NEAR(-0.0009, ecksteinUstinov.getEccentricityY(), 1e-12);
        EXPECT_NEAR(1.7016, ecksteinUstinov.getInclination().inRadians(), 1e-12);
        EXPECT_NEAR(2.1, ecksteinUstinov.getRaan().inRadians(), 1e-12);
    }

    {
        // Circular osculating orbit
        const COE osculatingCOE = {
            Length::Kilometers(7000.0),
            0.0,
            Angle::Degrees(97.8),
            Angle::Degrees(359.9),
            Angle::Degrees(0.0),
            Angle::Degrees(0.05),
        };

        const EcksteinUstinov ecksteinUstinov = EcksteinUstinov::COE(osculatingCOE);

        EXPECT_GE(ecksteinUstinov.getRaan().inRadians(), 0.0);
        EXPECT_LT(ecksteinUstinov.getRaan().inRadians(), 2.0 * M_PI);
        EXPECT_GE(ecksteinUstinov.getArgumentOfLatitude().inRadians(), 0.0);
        EXPECT_LT(ecksteinUstinov.getArgumentOfLatitude().inRadians(), 2.0 * M_PI);

        const Vector6d osculatingVector = EcksteinUstinov::NonSingularVectorFromCOE(ecksteinUstinov.toCOE());
        const Vector6d expectedVector = EcksteinUstinov::NonSingularVectorFromCOE(osculatingCOE);

        EXPECT_NEAR(expectedVector[0], osculatingVector[0], 1e-6);
        EXPECT_NEAR(0.0, std::remainder(expectedVector[1] - osculatingVector[1], 2.0 * M_PI), 1e-12);
        EXPECT_NEAR(expectedVector[2], osculatingVector[2], 1e-12);
        EXPECT_NEAR(expectedVector[3], osculatingVector[3], 1e-12);
        EXPECT_NEAR(expectedVector[4], osculatingVector[4], 1e-12);
        EXPECT_NEAR(0.0, std::remainder(expectedVector[5] - osculatingVector[5], 2.0 * M_PI), 1e-12);
    }
}

TEST_F(OpenSpaceToolkit_Astrodynamics_Trajectory_Orbit_Model_EcksteinUstinov, NonSingularVectorConversions)
{
    {
        const COE coe = COE::FromSIVector({7000000.0, 0.001, 1.0, 2.0, 0.5, 6.0}, COE::AnomalyType::Mean);

        const Vector6d vector = EcksteinUstinov::NonSingularVectorFromCOE(coe);

        EXPECT_NEAR(7000000.0, vector[0], 1e-9);
        EXPECT_NEAR(std::fmod(0.5 + 6.0, 2.0 * M_PI), vector[1], 1e-12);
        EXPECT_NEAR(0.001 * std::cos(0.5), vector[2], 1e-15);
        EXPECT_NEAR(0.001 * std::sin(0.5), vector[3], 1e-15);
        EXPECT_NEAR(1.0, vector[4], 1e-15);
        EXPECT_NEAR(2.0, vector[5], 1e-15);

        const COE coeBack = EcksteinUstinov::COEFromNonSingularVector(vector);

        EXPECT_NEAR(7000000.0, coeBack.getSemiMajorAxis().inMeters(), 1e-9);
        EXPECT_NEAR(0.001, coeBack.getEccentricity(), 1e-15);
        EXPECT_NEAR(1.0, coeBack.getInclination().inRadians(), 1e-15);
        EXPECT_NEAR(2.0, coeBack.getRaan().inRadians(), 1e-15);
        EXPECT_NEAR(0.5, coeBack.getAop().inRadians(), 1e-12);
        EXPECT_NEAR(6.0, coeBack.getMeanAnomaly().inRadians(), 1e-12);
    }
}

TEST_F(OpenSpaceToolkit_Astrodynamics_Trajectory_Orbit_Model_EcksteinUstinov, MeanElementsAreSmooth)
{
    // Propagate a near-circular orbit under J2 only: the osculating elements oscillate by kilometers over an orbit,
    // the Eckstein-Ustinov mean ones remain within a few tens of meters (second order J2 terms are not modeled).

    const Shared<EarthGravitationalModel> gravitationalModel =
        std::make_shared<EarthGravitationalModel>(EarthGravitationalModel::Type::EGM2008, 2, 0);
    const Shared<Earth> earth = std::make_shared<Earth>(Earth::FromModels(gravitationalModel, nullptr, nullptr));

    const Propagator propagator = {
        NumericalSolver(
            NumericalSolver::LogType::NoLog, NumericalSolver::StepperType::RungeKuttaFehlberg78, 5.0, 1e-12, 1e-12
        ),
        {std::make_shared<PositionDerivative>(), std::make_shared<CentralBodyGravity>(earth)},
    };

    const Instant epoch = Instant::DateTime(DateTime(2025, 3, 14, 6, 30, 0), Scale::UTC);

    const COE initialCOE = {
        Length::Kilometers(6900.0),
        0.001,
        Angle::Degrees(53.0),
        Angle::Degrees(30.0),
        Angle::Degrees(90.0),
        Angle::Degrees(0.0),
    };

    const COE::CartesianState initialCartesianState =
        initialCOE.getCartesianState(gravitationalParameter_, Frame::GCRF());

    Array<Instant> instants = Array<Instant>::Empty();
    for (int i = 0; i <= 95; ++i)
    {
        instants.add(epoch + Duration::Seconds(60.0 * i));
    }

    const Array<State> states =
        propagator.calculateStatesAt(State(epoch, initialCartesianState.first, initialCartesianState.second), instants);

    std::vector<double> times;
    std::vector<double> osculatingSemiMajorAxes;
    std::vector<double> meanSemiMajorAxes;
    std::vector<double> osculatingInclinations;
    std::vector<double> meanInclinations;

    for (const State& state : states)
    {
        const COE::CartesianState cartesianState = {state.getPosition(), state.getVelocity()};

        const COE osculatingCOE = COE::Cartesian(cartesianState, gravitationalParameter_);
        const EcksteinUstinov ecksteinUstinov = EcksteinUstinov::Cartesian(cartesianState, gravitationalParameter_);

        times.push_back((state.getInstant() - epoch).inSeconds());
        osculatingSemiMajorAxes.push_back(osculatingCOE.getSemiMajorAxis().inMeters());
        meanSemiMajorAxes.push_back(ecksteinUstinov.getSemiMajorAxis().inMeters());
        osculatingInclinations.push_back(osculatingCOE.getInclination().inRadians() * 6900000.0);
        meanInclinations.push_back(ecksteinUstinov.getInclination().inRadians() * 6900000.0);
    }

    // The mean inclination drifts slightly, as J2 is applied about the ITRF pole while the elements are expressed in
    // GCRF: the linear trend is removed.

    EXPECT_GT(DetrendedPeakToPeak(times, osculatingSemiMajorAxes), 10000.0);
    EXPECT_LT(DetrendedPeakToPeak(times, meanSemiMajorAxes), 100.0);
    EXPECT_GT(DetrendedPeakToPeak(times, osculatingInclinations), 2000.0);
    EXPECT_LT(DetrendedPeakToPeak(times, meanInclinations), 30.0);
}
