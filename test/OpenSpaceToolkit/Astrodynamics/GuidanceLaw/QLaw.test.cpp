/// Apache License 2.0

#include <cmath>
#include <limits>

#include <OpenSpaceToolkit/Mathematics/Geometry/3D/Object/Composite.hpp>
#include <OpenSpaceToolkit/Mathematics/Geometry/3D/Object/Cuboid.hpp>
#include <OpenSpaceToolkit/Mathematics/Geometry/3D/Object/Point.hpp>

#include <OpenSpaceToolkit/Physics/Coordinate/Position.hpp>
#include <OpenSpaceToolkit/Physics/Coordinate/Velocity.hpp>
#include <OpenSpaceToolkit/Physics/Environment/Gravitational/Earth.hpp>
#include <OpenSpaceToolkit/Physics/Environment/Object/Celestial/Earth.hpp>
#include <OpenSpaceToolkit/Physics/Time/DateTime.hpp>
#include <OpenSpaceToolkit/Physics/Time/Scale.hpp>

#include <OpenSpaceToolkit/Astrodynamics/Dynamics.hpp>
#include <OpenSpaceToolkit/Astrodynamics/Dynamics/CentralBodyGravity.hpp>
#include <OpenSpaceToolkit/Astrodynamics/Dynamics/PositionDerivative.hpp>
#include <OpenSpaceToolkit/Astrodynamics/Dynamics/Thruster.hpp>
#include <OpenSpaceToolkit/Astrodynamics/Flight/System/PropulsionSystem.hpp>
#include <OpenSpaceToolkit/Astrodynamics/Flight/System/SatelliteSystem.hpp>
#include <OpenSpaceToolkit/Astrodynamics/GuidanceLaw.hpp>
#include <OpenSpaceToolkit/Astrodynamics/GuidanceLaw/QLaw.hpp>
#include <OpenSpaceToolkit/Astrodynamics/Trajectory/Propagator.hpp>
#include <OpenSpaceToolkit/Astrodynamics/Trajectory/State/CoordinateSubset.hpp>
#include <OpenSpaceToolkit/Astrodynamics/Trajectory/State/CoordinateSubset/CartesianPosition.hpp>
#include <OpenSpaceToolkit/Astrodynamics/Trajectory/State/CoordinateSubset/CartesianVelocity.hpp>

#include <Global.test.hpp>

using ostk::core::container::Array;
using ostk::core::container::Map;
using ostk::core::container::Tuple;
using ostk::core::type::Shared;
using ostk::core::type::Size;

using ostk::mathematics::object::Matrix3d;
using ostk::mathematics::object::Vector3d;
using ostk::mathematics::object::Vector6d;
using ostk::mathematics::object::VectorXd;
using Vector5d = Eigen::Matrix<double, 5, 1>;
using Matrix5d = Eigen::Matrix<double, 5, 5>;
using Matrix53d = Eigen::Matrix<double, 5, 3>;
using ostk::mathematics::geometry::d3::object::Composite;
using ostk::mathematics::geometry::d3::object::Cuboid;
using ostk::mathematics::geometry::d3::object::Point;

using ostk::physics::coordinate::Frame;
using ostk::physics::coordinate::Position;
using ostk::physics::coordinate::Velocity;
using ostk::physics::environment::object::celestial::Earth;
using ostk::physics::time::DateTime;
using ostk::physics::time::Duration;
using ostk::physics::time::Instant;
using ostk::physics::time::Scale;
using ostk::physics::unit::Angle;
using ostk::physics::unit::Derived;
using ostk::physics::unit::Length;
using ostk::physics::unit::Mass;
using EarthGravitationalModel = ostk::physics::environment::gravitational::Earth;

using ostk::astrodynamics::Dynamics;
using ostk::astrodynamics::dynamics::CentralBodyGravity;
using ostk::astrodynamics::dynamics::PositionDerivative;
using ostk::astrodynamics::dynamics::Thruster;
using ostk::astrodynamics::flight::system::PropulsionSystem;
using ostk::astrodynamics::flight::system::SatelliteSystem;
using ostk::astrodynamics::GuidanceLaw;
using ostk::astrodynamics::guidancelaw::QLaw;
using ostk::astrodynamics::trajectory::orbit::model::kepler::COE;
using ostk::astrodynamics::trajectory::Propagator;
using ostk::astrodynamics::trajectory::State;
using ostk::astrodynamics::trajectory::state::CoordinateBroker;
using ostk::astrodynamics::trajectory::state::CoordinateSubset;
using ostk::astrodynamics::trajectory::state::coordinatesubset::CartesianPosition;
using ostk::astrodynamics::trajectory::state::coordinatesubset::CartesianVelocity;
using ostk::astrodynamics::trajectory::state::NumericalSolver;

class OpenSpaceToolkit_Astrodynamics_Dynamics_Thruster_GuidanceLaw_QLaw : public ::testing::Test
{
    void SetUp() override
    {
        const COE currentCOE = {
            Length::Meters(7000.0e3),
            0.01,
            Angle::Degrees(0.05),
            Angle::Degrees(0.0),
            Angle::Degrees(0.0),
            Angle::Degrees(0.0),
        };

        const COE::CartesianState cartesianState = currentCOE.getCartesianState(gravitationalParameter_, Frame::GCRF());

        initialState_ = {
            Instant::J2000(),
            cartesianState.first,
            cartesianState.second,
        };
    }

   protected:
    Tuple<QLaw, Vector6d, double> getQLawFullTargeting(const QLaw::GradientStrategy& aGradientStrategy) const
    {
        const Vector6d currentCOEVector = {
            24505900,
            0.725,
            0.001047197551196598,
            0.05235987755982989,
            0.08726646259971647,
            0.0,
        };
        const double thrustAcceleration = 2.0 / 2000.0;

        const COE targetCOE = {
            Length::Meters(26500.0e3),
            0.7,
            Angle::Degrees(116.0),
            Angle::Degrees(180.0),
            Angle::Degrees(270.0),
            Angle::Degrees(0.0),
        };

        const QLaw::Parameters parameters = {
            {
                {COE::Element::SemiMajorAxis, {1.0, 100.0}},
                {COE::Element::Eccentricity, {1.0, 1e-3}},
                {COE::Element::Inclination, {1.0, 1e-4}},
                {COE::Element::Raan, {1.0, 1e-4}},
                {COE::Element::Aop, {1.0, 1e-4}},
            },
            3,
            4,
            2,
            0.01,
            100,
            1.0,
            Length::Kilometers(6578.0),
        };

        QLaw qlaw = {
            targetCOE,
            gravitationalParameter_,
            parameters,
            QLaw::COEDomain::Osculating,
            aGradientStrategy,
        };

        return std::make_tuple(qlaw, currentCOEVector, thrustAcceleration);
    }

    const QLaw::Parameters parameters_ = {
        {
            {COE::Element::SemiMajorAxis, {1.0, 100.0}},
            {COE::Element::Eccentricity, {1.0, 1e-3}},
        },
        3,
        4,
        2,
        0.01,
        100,
        1.0,
        Length::Kilometers(6578.0),
    };

    const COE targetCOE_ = {
        Length::Meters(42000.0e3),
        0.01,
        Angle::Degrees(0.05),
        Angle::Degrees(0.0),
        Angle::Degrees(0.0),
        Angle::Degrees(0.0),
    };

    const Derived gravitationalParameter_ = Derived(398600.49 * 1e9, Derived::Unit::MeterCubedPerSecondSquared());

    const double thrustAcceleration_ = 1.0 / 300.0;

    const QLaw::GradientStrategy gradientStrategy_ = QLaw::GradientStrategy::FiniteDifference;

    const QLaw qlaw_ = {
        targetCOE_,
        gravitationalParameter_,
        parameters_,
        QLaw::COEDomain::Osculating,
        gradientStrategy_,
    };

    // Placeholder, overwritten in SetUp
    State initialState_ = {
        Instant::J2000(),
        Position::Meters({7.0e6, 0.0, 0.0}, Frame::GCRF()),
        Velocity::MetersPerSecond({0.0, 7.5e3, 0.0}, Frame::GCRF())
    };
};

TEST_F(OpenSpaceToolkit_Astrodynamics_Dynamics_Thruster_GuidanceLaw_QLaw, Constructor)
{
    EXPECT_NO_THROW(QLaw qlaw(targetCOE_, gravitationalParameter_, parameters_, QLaw::COEDomain::Osculating));

    EXPECT_NO_THROW(QLaw qlaw(
        targetCOE_, gravitationalParameter_, parameters_, QLaw::COEDomain::BrouwerLyddaneMeanLong, gradientStrategy_
    ));

    EXPECT_THROW(
        QLaw qlaw(targetCOE_, gravitationalParameter_, {{}}, QLaw::COEDomain::Osculating, gradientStrategy_),
        ostk::core::error::RuntimeError
    );

    {
        // When the semi-major axis IS targeted (non-zero control weight), a non-positive target SMA would
        // make the S_a scaling factor diverge.
        const QLaw::Parameters parametersTargetingSMA = {
            {
                {COE::Element::SemiMajorAxis, {1.0, 100.0}},
                {COE::Element::Eccentricity, {1.0, 1e-4}},
            },
        };

        // SMA targeted + zero target SMA -> throws.
        {
            const COE targetCOEZeroSMA = {
                Length::Meters(0.0),
                0.01,
                Angle::Degrees(0.05),
                Angle::Degrees(0.0),
                Angle::Degrees(0.0),
                Angle::Degrees(0.0)
            };

            EXPECT_THROW(
                QLaw(targetCOEZeroSMA, gravitationalParameter_, parametersTargetingSMA, QLaw::COEDomain::Osculating),
                ostk::core::error::RuntimeError
            );
        }

        // SMA NOT targeted + zero target SMA -> allowed (the SMA term is neutralized).
        {
            const COE targetCOEZeroSMA = {
                Length::Meters(0.0),
                0.01,
                Angle::Degrees(0.05),
                Angle::Degrees(0.0),
                Angle::Degrees(0.0),
                Angle::Degrees(0.0)
            };
            const QLaw::Parameters parametersWithoutSMA = {
                {
                    {COE::Element::Eccentricity, {1.0, 1e-4}},
                    {COE::Element::Aop, {1.0, 1e-4}},
                },
            };

            EXPECT_NO_THROW(
                QLaw(targetCOEZeroSMA, gravitationalParameter_, parametersWithoutSMA, QLaw::COEDomain::Osculating)
            );
        }
    }
}

TEST_F(OpenSpaceToolkit_Astrodynamics_Dynamics_Thruster_GuidanceLaw_QLaw, GetParameters)
{
    EXPECT_NO_THROW(qlaw_.getParameters());
}

TEST_F(OpenSpaceToolkit_Astrodynamics_Dynamics_Thruster_GuidanceLaw_QLaw, ParametersEffectivityThresholds)
{
    const Map<COE::Element, Tuple<double, double>> elementWeights = {
        {COE::Element::SemiMajorAxis, {1.0, 100.0}},
    };

    // Not used by default
    {
        const QLaw::Parameters parameters = {elementWeights};

        EXPECT_FALSE(parameters.absoluteEffectivityThreshold.has_value());
        EXPECT_FALSE(parameters.relativeEffectivityThreshold.has_value());
    }

    // Provided
    {
        const QLaw::Parameters parameters = {
            elementWeights, 3, 4, 2, 0.01, 100, 0.0, Length::Kilometers(6578.0), 0.2, std::nullopt
        };

        EXPECT_TRUE(parameters.absoluteEffectivityThreshold.has_value());
        EXPECT_DOUBLE_EQ(0.2, parameters.absoluteEffectivityThreshold.value());
        EXPECT_FALSE(parameters.relativeEffectivityThreshold.has_value());
    }

    // Out of range
    {
        EXPECT_THROW(
            QLaw::Parameters(elementWeights, 3, 4, 2, 0.01, 100, 0.0, Length::Kilometers(6578.0), -0.1, std::nullopt),
            ostk::core::error::RuntimeError
        );
        EXPECT_THROW(
            QLaw::Parameters(elementWeights, 3, 4, 2, 0.01, 100, 0.0, Length::Kilometers(6578.0), std::nullopt, 1.1),
            ostk::core::error::RuntimeError
        );
    }
}

TEST_F(OpenSpaceToolkit_Astrodynamics_Dynamics_Thruster_GuidanceLaw_QLaw, GetControlWeightsAndConvergenceThresholds)
{
    const QLaw::Parameters parametersWithUniqueWeightsAndThresholds = {
        {
            {COE::Element::SemiMajorAxis, {0.1, 100.0}},
            {COE::Element::Eccentricity, {0.2, 1e-3}},
            {COE::Element::Inclination, {0.3, 1.0}},
            {COE::Element::Raan, {0.4, 2.0}},
            {COE::Element::Aop, {0.5, 3.0}},
        },
    };

    const Vector5d controlWeights = parametersWithUniqueWeightsAndThresholds.getControlWeights();
    EXPECT_EQ(controlWeights(0), 0.1);
    EXPECT_EQ(controlWeights(1), 0.2);
    EXPECT_EQ(controlWeights(2), 0.3);
    EXPECT_EQ(controlWeights(3), 0.4);
    EXPECT_EQ(controlWeights(4), 0.5);

    const Vector5d thresholds = parametersWithUniqueWeightsAndThresholds.getConvergenceThresholds();
    EXPECT_EQ(thresholds(0), 100.0);
    EXPECT_EQ(thresholds(1), 1.0e-3);
    EXPECT_EQ(thresholds(2), 1.0);
    EXPECT_EQ(thresholds(3), 2.0);
    EXPECT_EQ(thresholds(4), 3.0);
}

TEST_F(OpenSpaceToolkit_Astrodynamics_Dynamics_Thruster_GuidanceLaw_QLaw, GetTargetCOE)
{
    EXPECT_EQ(qlaw_.getTargetCOE(), targetCOE_);
}

TEST_F(OpenSpaceToolkit_Astrodynamics_Dynamics_Thruster_GuidanceLaw_QLaw, GetGradientStrategy)
{
    EXPECT_EQ(qlaw_.getGradientStrategy(), gradientStrategy_);
}

TEST_F(OpenSpaceToolkit_Astrodynamics_Dynamics_Thruster_GuidanceLaw_QLaw, GetCOEDomain)
{
    // Default should be Osculating
    EXPECT_EQ(qlaw_.getCOEDomain(), QLaw::COEDomain::Osculating);
}

TEST_F(OpenSpaceToolkit_Astrodynamics_Dynamics_Thruster_GuidanceLaw_QLaw, ConstructUngatedGuidanceLaw)
{
    const Shared<GuidanceLaw> ungatedGuidanceLawSPtr = qlaw_.constructUngatedGuidanceLaw();
    const Shared<QLaw> ungatedQLawSPtr = std::dynamic_pointer_cast<QLaw>(ungatedGuidanceLawSPtr);

    ASSERT_NE(ungatedQLawSPtr, nullptr);

    EXPECT_EQ(ungatedQLawSPtr->getTargetCOE(), qlaw_.getTargetCOE());
    EXPECT_EQ(ungatedQLawSPtr->getGradientStrategy(), qlaw_.getGradientStrategy());
    EXPECT_EQ(ungatedQLawSPtr->getCOEDomain(), qlaw_.getCOEDomain());

    const QLaw::Parameters originalParameters = qlaw_.getParameters();
    const QLaw::Parameters ungatedParameters = ungatedQLawSPtr->getParameters();

    EXPECT_TRUE(ungatedParameters.getControlWeights().isApprox(originalParameters.getControlWeights()));
    EXPECT_EQ(ungatedParameters.m, originalParameters.m);
    EXPECT_EQ(ungatedParameters.n, originalParameters.n);
    EXPECT_EQ(ungatedParameters.r, originalParameters.r);
    EXPECT_EQ(ungatedParameters.b, originalParameters.b);
    EXPECT_EQ(ungatedParameters.k, originalParameters.k);
    EXPECT_EQ(ungatedParameters.periapsisWeight, originalParameters.periapsisWeight);
    EXPECT_EQ(ungatedParameters.getMinimumPeriapsisRadius(), originalParameters.getMinimumPeriapsisRadius());
    EXPECT_FALSE(ungatedParameters.absoluteEffectivityThreshold.has_value());
    EXPECT_FALSE(ungatedParameters.relativeEffectivityThreshold.has_value());

    const Vector5d controlWeights = ungatedParameters.getControlWeights();
    const Vector5d convergenceThresholds = ungatedParameters.getConvergenceThresholds();

    for (Size index = 0; index < 5; ++index)
    {
        if (controlWeights(index) != 0.0)
        {
            EXPECT_EQ(convergenceThresholds(index), 0.0);
        }
    }
}

TEST_F(OpenSpaceToolkit_Astrodynamics_Dynamics_Thruster_GuidanceLaw_QLaw, ConstructUngatedGuidanceLaw_AlwaysThrusts)
{
    // The effectivities are evaluated against a discretized true anomaly grid. When the current true anomaly lies
    // in between two grid points, close to the least effective true anomaly, the current thrust can be marginally
    // less effective than every sampled one, which yields a negative relative effectivity. The ungated guidance law
    // must still thrust there.
    //
    // Here, the semi-major axis is raised on an eccentric orbit: the least effective true anomaly is the apoapsis
    // (180 deg), which lies in between two grid points (the default grid has 50 points over [0, 2 pi]).
    const COE targetCOE = {
        Length::Meters(7010.0e3),
        0.0,
        Angle::Degrees(0.0),
        Angle::Degrees(0.0),
        Angle::Degrees(0.0),
        Angle::Degrees(0.0),
    };

    const QLaw::Parameters parameters = {
        {
            {COE::Element::SemiMajorAxis, {1.0, 0.0}},
        },
    };

    const QLaw qlaw = {
        targetCOE,
        gravitationalParameter_,
        parameters,
        QLaw::COEDomain::Osculating,
        QLaw::GradientStrategy::Analytical,
    };

    const COE currentCOE = {
        Length::Meters(7000.0e3),
        0.01,
        Angle::Degrees(98.0),
        Angle::Degrees(0.0),
        Angle::Degrees(0.0),
        Angle::Degrees(180.0),
    };

    const COE::CartesianState cartesianState = currentCOE.getCartesianState(gravitationalParameter_, Frame::GCRF());
    const State state = {Instant::J2000(), cartesianState.first, cartesianState.second};

    const Shared<GuidanceLaw> ungatedGuidanceLawSPtr = qlaw.constructUngatedGuidanceLaw();

    // The relative effectivity is negative, so a 0.0 relative effectivity threshold would gate the thrust
    const Tuple<double, double> effectivity =
        std::dynamic_pointer_cast<QLaw>(ungatedGuidanceLawSPtr)->computeEffectivity(state, thrustAcceleration_);

    EXPECT_LT(std::get<0>(effectivity), 0.0);

    const Vector3d thrustAcceleration = ungatedGuidanceLawSPtr->calculateThrustAccelerationAt(
        state.getInstant(),
        state.getPosition().getCoordinates(),
        state.getVelocity().getCoordinates(),
        thrustAcceleration_,
        Frame::GCRF()
    );

    EXPECT_NEAR(thrustAcceleration.norm(), thrustAcceleration_, 1e-15);
}

TEST_F(OpenSpaceToolkit_Astrodynamics_Dynamics_Thruster_GuidanceLaw_QLaw, ComputeOrbitalElementsMaximalChange)
{
    {
        const Tuple<QLaw, Vector6d, double> parameters = getQLawFullTargeting(QLaw::GradientStrategy::FiniteDifference);
        const QLaw qlaw = std::get<0>(parameters);
        const Vector6d currentCOEVector = std::get<1>(parameters);
        const double thrustAcceleration = std::get<2>(parameters);

        const Vector5d orbitalElements_xx =
            qlaw.computeOrbitalElementsMaximalChange(currentCOEVector.segment(0, 5), thrustAcceleration);

        const Vector5d expectedOrbitalElements_xx = {
            30.4365392373584,
            3.41552372705085E-7,
            6.19291711265385E-7,
            0.000259493025307140,
            0.00000310465071929705,
        };

        for (Size i = 0; i < 5; ++i)
        {
            EXPECT_NEAR(orbitalElements_xx(i), expectedOrbitalElements_xx(i), 1e-12);
        }
    }
}

TEST_F(OpenSpaceToolkit_Astrodynamics_Dynamics_Thruster_GuidanceLaw_QLaw, ComputeQ)
{
    {
        const Tuple<QLaw, Vector6d, double> parameters = getQLawFullTargeting(QLaw::GradientStrategy::FiniteDifference);
        const QLaw qlaw = std::get<0>(parameters);
        const Vector6d currentCOEVector = std::get<1>(parameters);
        const double thrustAcceleration = std::get<2>(parameters);

        const double Q = qlaw.computeQ(currentCOEVector.segment(0, 5), thrustAcceleration);

        const double expectedQ = 11918884993553.0;

        EXPECT_LT(std::abs(Q - expectedQ), 50.0);
    }
}

TEST_F(OpenSpaceToolkit_Astrodynamics_Dynamics_Thruster_GuidanceLaw_QLaw, Compute_dOE_dF)
{
    {
        const Tuple<QLaw, Vector6d, double> parameters = getQLawFullTargeting(QLaw::GradientStrategy::FiniteDifference);
        const QLaw qlaw = std::get<0>(parameters);
        const Vector6d currentCOEVector = std::get<1>(parameters);

        const Matrix53d dOE_dF = QLaw::Compute_dOE_dF(currentCOEVector, gravitationalParameter_);

        Matrix53d expected_dOE_dF = Matrix53d::Zero();
        expected_dOE_dF(0, 0) = 30436.5392373584;
        expected_dOE_dF(1, 0) = 0.000341552372705085;
        expected_dOE_dF(2, 2) = 9.86239602346264e-5;
        expected_dOE_dF(3, 2) = 0.00823959150786049;
        expected_dOE_dF(4, 1) = -0.000235553360486265;
        expected_dOE_dF(4, 2) = -0.00823958698971347;

        for (Size i = 0; i < 5; ++i)
        {
            for (Size j = 0; j < 3; ++j)
            {
                EXPECT_NEAR(dOE_dF(i, j), expected_dOE_dF(i, j), 1e-10);
            }
        }
    }
}

TEST_F(OpenSpaceToolkit_Astrodynamics_Dynamics_Thruster_GuidanceLaw_QLaw, ComputeThrustDirection)
{
    {
        const Tuple<QLaw, Vector6d, double> parameters = getQLawFullTargeting(QLaw::GradientStrategy::FiniteDifference);
        const QLaw qlaw = std::get<0>(parameters);
        const Vector6d currentCOEVector = std::get<1>(parameters);
        const double thrustAcceleration = std::get<2>(parameters);

        const Vector3d thrustDirection = qlaw.computeThrustDirection(currentCOEVector, thrustAcceleration);

        const Vector3d expectedThrustDirection = {0.63856458, 0.00650164, -0.76954078};

        for (Size i = 0; i < 3; ++i)
        {
            EXPECT_NEAR(thrustDirection(i), expectedThrustDirection(i), 1e-8);
        }
    }

    {
        const Tuple<QLaw, Vector6d, double> parameters = getQLawFullTargeting(QLaw::GradientStrategy::Analytical);
        const QLaw qlaw = std::get<0>(parameters);
        const Vector6d currentCOEVector = std::get<1>(parameters);
        const double thrustAcceleration = std::get<2>(parameters);

        const Vector3d thrustDirection = qlaw.computeThrustDirection(currentCOEVector, thrustAcceleration);

        const Vector3d expectedThrustDirection = {0.65328616, 0.00639639, -0.75708406};

        for (Size i = 0; i < 3; ++i)
        {
            EXPECT_NEAR(thrustDirection(i), expectedThrustDirection(i), 1e-8);
        }
    }

    // expect no thrust when within tolerance of targeted orbital elements
    {
        const COE coe = {
            Length::Meters(26500.0e3),
            0.7,
            Angle::Degrees(116.0),
            Angle::Degrees(180.0),
            Angle::Degrees(270.0),
            Angle::Degrees(0.0),
        };
        const Vector6d currentCOEVector = coe.getSIVector(COE::AnomalyType::True);
        const double thrustAcceleration = 0.1;
        const QLaw qlaw = {
            coe,
            gravitationalParameter_,
            {
                {
                    {COE::Element::SemiMajorAxis, {1.0, 100.0}},
                    {COE::Element::Eccentricity, {1.0, 1e-4}},
                    {COE::Element::Inclination, {1.0, 1e-4}},
                    {COE::Element::Raan, {1.0, 1e-4}},
                    {COE::Element::Aop, {1.0, 1e-4}},
                },
                3,
                4,
                2,
                0.01,
                100,
                1.0,
                Length::Kilometers(6578.0),
            },
            QLaw::COEDomain::Osculating,
            gradientStrategy_,
        };

        const Vector3d thrustDirection = qlaw.computeThrustDirection(currentCOEVector, thrustAcceleration);

        const Vector3d expectedThrustDirection = {0.0, 0.0, 0.0};

        for (Size i = 0; i < 3; ++i)
        {
            EXPECT_NEAR(thrustDirection(i), expectedThrustDirection(i), 1e-14);
        }
    }

    /// Absolute effectivity threshold
    {
        const COE currentCOE = {
            Length::Meters(7000.0e3),
            0.01,
            Angle::Degrees(0.05),
            Angle::Degrees(0.0),
            Angle::Degrees(0.0),
            Angle::Degrees(90.0),
        };

        const Vector6d currentCOEVector = currentCOE.getSIVector(COE::AnomalyType::True);
        const double thrustAcceleration = 0.1;
        const QLaw qlaw = {
            targetCOE_,
            gravitationalParameter_,
            {
                {
                    {COE::Element::SemiMajorAxis, {1.0, 100.0}},
                    {COE::Element::Eccentricity, {1.0, 1e-4}},
                    {COE::Element::Inclination, {1.0, 1e-4}},
                    {COE::Element::Raan, {1.0, 1e-4}},
                    {COE::Element::Aop, {1.0, 1e-4}},
                },
                3,
                4,
                2,
                0.01,
                100,
                1.0,
                Length::Kilometers(6578.0),
                0.8,
            },
            QLaw::COEDomain::Osculating,
            gradientStrategy_,
        };

        const Vector3d thrustDirection = qlaw.computeThrustDirection(currentCOEVector, thrustAcceleration);

        const Vector3d expectedThrustDirection = {0.0, 0.0, 0.0};

        for (Size i = 0; i < 3; ++i)
        {
            EXPECT_NEAR(thrustDirection(i), expectedThrustDirection(i), 1e-14);
        }
    }

    /// Relative effectivity threshold
    {
        const COE currentCOE = {
            Length::Meters(7000.0e3),
            0.01,
            Angle::Degrees(0.05),
            Angle::Degrees(0.0),
            Angle::Degrees(0.0),
            Angle::Degrees(90.0),
        };

        const Vector6d currentCOEVector = currentCOE.getSIVector(COE::AnomalyType::True);
        const double thrustAcceleration = 0.1;
        const QLaw qlaw = {
            targetCOE_,
            gravitationalParameter_,
            {
                {
                    {COE::Element::SemiMajorAxis, {1.0, 100.0}},
                    {COE::Element::Eccentricity, {1.0, 1e-4}},
                    {COE::Element::Inclination, {1.0, 1e-4}},
                    {COE::Element::Raan, {1.0, 1e-4}},
                    {COE::Element::Aop, {1.0, 1e-4}},
                },
                3,
                4,
                2,
                0.01,
                100,
                1.0,
                Length::Kilometers(6578.0),
                std::nullopt,
                0.8,
            },
            QLaw::COEDomain::Osculating,
            gradientStrategy_,
        };

        const Vector3d thrustDirection = qlaw.computeThrustDirection(currentCOEVector, thrustAcceleration);

        const Vector3d expectedThrustDirection = {0.0, 0.0, 0.0};

        for (Size i = 0; i < 3; ++i)
        {
            EXPECT_NEAR(thrustDirection(i), expectedThrustDirection(i), 1e-14);
        }
    }
}

TEST_F(OpenSpaceToolkit_Astrodynamics_Dynamics_Thruster_GuidanceLaw_QLaw, Compute_dQ_dOE)
{
    {
        const Tuple<QLaw, Vector6d, double> parameters = getQLawFullTargeting(QLaw::GradientStrategy::FiniteDifference);
        const QLaw qlaw = std::get<0>(parameters);
        const Vector6d currentCOEVector = std::get<1>(parameters);
        const double thrustAcceleration = std::get<2>(parameters);

        const Vector5d dQ_dOE = qlaw.compute_dQ_dOE(currentCOEVector.segment(0, 5), thrustAcceleration);

        // finite differences manually by using sympy
        const Vector5d expected_dQ_dOE = {
            -4458973.44508479,
            308846550517104.0,
            478538133471352.0,
            -99677385.5546418,
            1306605428444.13,
        };

        for (Size i = 0; i < 5; ++i)
        {
            const double relativeError = std::abs((dQ_dOE(i) - expected_dQ_dOE(i)) / expected_dQ_dOE(i));
            EXPECT_LT(relativeError, 1e-5);
        }
    }

    {
        const Tuple<QLaw, Vector6d, double> parameters = getQLawFullTargeting(QLaw::GradientStrategy::Analytical);
        const QLaw qlaw = std::get<0>(parameters);
        const Vector6d currentCOEVector = std::get<1>(parameters);
        const double thrustAcceleration = std::get<2>(parameters);

        const Vector5d dQ_dOE = qlaw.compute_dQ_dOE(currentCOEVector.segment(0, 5), thrustAcceleration);

        // calculated analtyically by using sympy
        const Vector5d expected_dQ_dOE = {
            -4451831.72900846,
            304679993012117.0,
            478538188797579.0,
            -99677391.4654718,
            1306605416901.52,
        };

        for (Size i = 0; i < 5; ++i)
        {
            const double relativeError = std::abs((dQ_dOE(i) - expected_dQ_dOE(i)) / expected_dQ_dOE(i));
            EXPECT_LT(relativeError, 1e-5);
        }
    }
}

TEST_F(OpenSpaceToolkit_Astrodynamics_Dynamics_Thruster_GuidanceLaw_QLaw, CalculateThrustAccelerationAt)
{
    // Self-validated from the python code
    {
        const Vector3d acceleration = qlaw_.calculateThrustAccelerationAt(
            initialState_.getInstant(),
            initialState_.getPosition().getCoordinates(),
            initialState_.getVelocity().getCoordinates(),
            thrustAcceleration_,
            Frame::GCRF()
        );

        const Vector3d accelerationExpected = {0.0, 0.0033333320640941645, 2.9088817174504986e-06};

        EXPECT_TRUE(acceleration.isNear(accelerationExpected, 1e-12));
    }

    // Self-validated from the python code
    {
        const COE targetCOE = {
            Length::Meters(26500.0e3),
            0.7,
            Angle::Degrees(116.0),
            Angle::Degrees(180.0),
            Angle::Degrees(270.0),
            Angle::Degrees(0.0),
        };

        const QLaw::Parameters parameters = {
            {
                {COE::Element::SemiMajorAxis, {1.0, 100.0}},
                {COE::Element::Eccentricity, {1.0, 1e-4}},
                {COE::Element::Inclination, {1.0, 1e-4}},
                {COE::Element::Raan, {1.0, 1e-4}},
                {COE::Element::Aop, {1.0, 1e-4}},
            },
            3,
            4,
            2,
            0.01,
            100,
            1.0,
            Length::Kilometers(6578.0),
        };

        const QLaw qlaw = {
            targetCOE,
            gravitationalParameter_,
            parameters,
            QLaw::COEDomain::Osculating,
            gradientStrategy_,
        };

        const COE currentCOE = {
            Length::Meters(24505.9e3),
            0.725,
            Angle::Degrees(0.06),
            Angle::Degrees(3.0),
            Angle::Degrees(5.0),
            Angle::Degrees(0.0),
        };

        const COE::CartesianState cartesianState = currentCOE.getCartesianState(gravitationalParameter_, Frame::GCRF());

        VectorXd coordinates(7);
        coordinates << cartesianState.first.getCoordinates(), cartesianState.second.getCoordinates(), 2000.0;

        const State initialState = {
            Instant::J2000(),
            coordinates,
            Frame::GCRF(),
            {CartesianPosition::Default(), CartesianVelocity::Default(), CoordinateSubset::Mass()}
        };

        const Vector3d acceleration = qlaw.calculateThrustAccelerationAt(
            initialState.getInstant(),
            initialState.getPosition().getCoordinates(),
            initialState.getVelocity().getCoordinates(),
            2.0 / 2000.0,
            Frame::GCRF()
        );

        const Vector3d accelerationExpected = {
            -8.2474804263461029e-05,
            0.00063405934466644542,
            -0.00076887362687431417,
        };

        for (Size i = 0; i < 3; ++i)
        {
            EXPECT_NEAR(acceleration(i), accelerationExpected(i), 1e-12);
        }
    }
}

TEST_F(
    OpenSpaceToolkit_Astrodynamics_Dynamics_Thruster_GuidanceLaw_QLaw, TargetingWithoutSemiMajorAxisYieldsFiniteGradient
)
{
    // Regression test for the "NaN encountered in dQ_dOE calculation" failure
    //
    // When the Q-Law targets orbital elements *without* the semi-major axis (SMA), the target COE is
    // typically built with the SMA defaulting to 0 m, while the SMA control weight is 0 because
    // SMA is absent from the element-weights map.

    // This is a ~6920 km SMA, near-circular, ~97.6 deg inclination orbit.
    const Vector3d position = {1364745.6311035044, 6081608.288764103, -3009739.0476152804};
    const Vector3d velocity = {368.80982226000657, -3421.284241386021, -6759.820581456799};

    const double thrustAcceleration = 0.0161 / 193.3655889361863;

    // Benign, representative current COE 5-vector (excludes true anomaly). Moderate inclination /
    // eccentricity, so the only previously-singular term was the SMA scaling.
    const Vector5d currentCOEVector = {6.92e6, 0.01, 1.0, 0.0, 0.0};

    // Eccentricity + AoP targeted, SMA NOT targeted (SMA target defaults to 0, SMA weight implicitly 0).
    const COE targetCOEWithoutSMA = {
        Length::Meters(0.0),   // <-- SMA defaults to 0 when not targeted
        1.5e-4,                // eccentricity target
        Angle::Degrees(0.0),   // inclination (not targeted)
        Angle::Degrees(0.0),   // RAAN (not targeted)
        Angle::Degrees(70.0),  // AoP target
        Angle::Degrees(0.0),
    };

    const QLaw::Parameters parametersWithoutSMA = {
        {
            {COE::Element::Eccentricity, {1.0, 0.0}},
            {COE::Element::Aop, {1.0, 0.0}},
        },
    };

    // The fix must hold for both gradient strategies: the analytical partials no longer produce NaN in
    // dQ/da and dQ/de, and the finite-difference path no longer inherits a NaN Q.
    for (const QLaw::GradientStrategy gradientStrategy :
         {QLaw::GradientStrategy::Analytical, QLaw::GradientStrategy::FiniteDifference})
    {
        const QLaw qlawWithoutSMA = {
            targetCOEWithoutSMA,
            gravitationalParameter_,
            parametersWithoutSMA,
            QLaw::COEDomain::BrouwerLyddaneMeanLong,
            gradientStrategy,
        };

        // Q is finite (no 0 * inf in the weighted sum).
        EXPECT_TRUE(std::isfinite(qlawWithoutSMA.computeQ(currentCOEVector, thrustAcceleration)));

        // The gradient is fully finite.
        const Vector5d dQ_dOE = qlawWithoutSMA.compute_dQ_dOE(currentCOEVector, thrustAcceleration);
        EXPECT_TRUE(dQ_dOE.array().isFinite().all());

        // End-to-end: the runtime entry point that used to throw now returns a finite acceleration.
        Vector3d acceleration = Vector3d::Zero();
        EXPECT_NO_THROW(
            acceleration = qlawWithoutSMA.calculateThrustAccelerationAt(
                Instant::J2000(), position, velocity, thrustAcceleration, Frame::GCRF()
            )
        );
        EXPECT_TRUE(acceleration.array().isFinite().all());
    }
}

TEST_F(OpenSpaceToolkit_Astrodynamics_Dynamics_Thruster_GuidanceLaw_QLaw, EcksteinUstinovCOEDomains)
{
    // Near-circular, ~97.6 deg inclination orbit (the Eckstein-Ustinov theories are for near-circular, inclined orbits)
    const Vector3d position = {1364745.6311035044, 6081608.288764103, -3009739.0476152804};
    const Vector3d velocity = {368.80982226000657, -3421.284241386021, -6759.820581456799};
    const Instant instant = Instant::DateTime(DateTime(2025, 3, 14, 6, 30, 0), Scale::UTC);

    const double thrustAcceleration = 0.0161 / 193.3655889361863;

    const COE targetCOE = {
        Length::Kilometers(7000.0),
        1.5e-4,
        Angle::Degrees(97.6),
        Angle::Degrees(0.0),
        Angle::Degrees(90.0),
        Angle::Degrees(0.0),
    };

    const QLaw::Parameters parameters = {
        {
            {COE::Element::SemiMajorAxis, {1.0, 10.0}},
            {COE::Element::Eccentricity, {1.0, 1e-5}},
        },
    };

    const Vector3d osculatingAcceleration =
        QLaw(targetCOE, gravitationalParameter_, parameters, QLaw::COEDomain::Osculating)
            .calculateThrustAccelerationAt(instant, position, velocity, thrustAcceleration, Frame::GCRF());

    for (const QLaw::COEDomain coeDomain : {QLaw::COEDomain::EcksteinUstinov, QLaw::COEDomain::EcksteinUstinovKaula})
    {
        for (const QLaw::GradientStrategy gradientStrategy :
             {QLaw::GradientStrategy::Analytical, QLaw::GradientStrategy::FiniteDifference})
        {
            const QLaw qlaw = {targetCOE, gravitationalParameter_, parameters, coeDomain, gradientStrategy};

            EXPECT_EQ(coeDomain, qlaw.getCOEDomain());

            const Shared<QLaw> ungatedQLawSPtr = std::dynamic_pointer_cast<QLaw>(qlaw.constructUngatedGuidanceLaw());
            EXPECT_EQ(coeDomain, ungatedQLawSPtr->getCOEDomain());

            const Vector3d acceleration =
                qlaw.calculateThrustAccelerationAt(instant, position, velocity, thrustAcceleration, Frame::GCRF());

            EXPECT_TRUE(acceleration.array().isFinite().all());
            EXPECT_NEAR(thrustAcceleration, acceleration.norm(), 1e-12);

            // Mean elements differ from osculating ones: the thrust direction differs
            EXPECT_GT((acceleration - osculatingAcceleration).norm(), 1e-9);

            const State state = {
                instant,
                Position::Meters(position, Frame::GCRF()),
                Velocity::MetersPerSecond(velocity, Frame::GCRF()),
            };

            const Tuple<double, double> effectivity = qlaw.computeEffectivity(state, thrustAcceleration);

            EXPECT_GE(std::get<0>(effectivity), 0.0);
            EXPECT_LE(std::get<0>(effectivity), 1.0);
            EXPECT_GT(std::get<1>(effectivity), 0.0);
            EXPECT_LE(std::get<1>(effectivity), 1.0);
        }
    }
}

class OpenSpaceToolkit_Astrodynamics_Dynamics_Thruster_GuidanceLaw_QLaw_Effectivity
    : public ::testing::TestWithParam<std::tuple<QLaw::GradientStrategy, QLaw::COEDomain>>
{
    void SetUp() override
    {
        const COE currentCOE = {
            Length::Meters(7000.0e3),
            0.01,
            Angle::Degrees(0.05),
            Angle::Degrees(0.0),
            Angle::Degrees(0.0),
            Angle::Degrees(0.0),
        };

        const COE::CartesianState cartesianState = currentCOE.getCartesianState(gravitationalParameter_, Frame::GCRF());

        initialState_ = State {
            Instant::J2000(),
            cartesianState.first,
            cartesianState.second,
        };
    }

   protected:
    const COE targetCOE_ = {
        Length::Meters(42000.0e3),
        0.01,
        Angle::Degrees(0.05),
        Angle::Degrees(0.0),
        Angle::Degrees(0.0),
        Angle::Degrees(0.0),
    };

    const QLaw::Parameters parameters_ = {
        {
            {COE::Element::SemiMajorAxis, {1.0, 100.0}},
            {COE::Element::Eccentricity, {1.0, 1e-4}},
            {COE::Element::Inclination, {1.0, 1e-4}},
            {COE::Element::Raan, {1.0, 1e-4}},
            {COE::Element::Aop, {1.0, 1e-4}},
        },
        3,
        4,
        2,
        0.01,
        100,
        1.0,
        Length::Kilometers(6578.0),
        std::nullopt,
        std::nullopt,
    };

    const Derived gravitationalParameter_ = Derived(398600.49 * 1e9, Derived::Unit::MeterCubedPerSecondSquared());

    const double thrustAcceleration_ = 1.0 / 300.0;

    // Placeholder, overwritten in SetUp
    State initialState_ = {
        Instant::J2000(),
        Position::Meters({7.0e6, 0.0, 0.0}, Frame::GCRF()),
        Velocity::MetersPerSecond({0.0, 7.5e3, 0.0}, Frame::GCRF())
    };
};

static std::string GenerateTestName(
    const ::testing::TestParamInfo<std::tuple<QLaw::GradientStrategy, QLaw::COEDomain>>& info
)
{
    const QLaw::GradientStrategy strategy = std::get<0>(info.param);
    const QLaw::COEDomain domain = std::get<1>(info.param);

    std::string strategyStr = (strategy == QLaw::GradientStrategy::FiniteDifference) ? "FiniteDifference"
                            : (strategy == QLaw::GradientStrategy::Analytical)       ? "Analytical"
                                                                                     : "UnknownGradientStrategy";
    std::string domainStr = (domain == QLaw::COEDomain::Osculating)              ? "Osculating"
                          : (domain == QLaw::COEDomain::BrouwerLyddaneMeanLong)  ? "BrouwerLyddaneMeanLong"
                          : (domain == QLaw::COEDomain::BrouwerLyddaneMeanShort) ? "BrouwerLyddaneMeanShort"
                                                                                 : "UnknownCOEDomain";
    return strategyStr + "_" + domainStr;
}

INSTANTIATE_TEST_SUITE_P(
    OpenSpaceToolkit_Astrodynamics_Dynamics_Thruster_GuidanceLaw_QLaw_Effectivity,
    OpenSpaceToolkit_Astrodynamics_Dynamics_Thruster_GuidanceLaw_QLaw_Effectivity,
    ::testing::Values(
        std::make_tuple(QLaw::GradientStrategy::FiniteDifference, QLaw::COEDomain::Osculating),
        std::make_tuple(QLaw::GradientStrategy::FiniteDifference, QLaw::COEDomain::BrouwerLyddaneMeanLong),
        std::make_tuple(QLaw::GradientStrategy::FiniteDifference, QLaw::COEDomain::BrouwerLyddaneMeanShort),
        std::make_tuple(QLaw::GradientStrategy::Analytical, QLaw::COEDomain::Osculating),
        std::make_tuple(QLaw::GradientStrategy::Analytical, QLaw::COEDomain::BrouwerLyddaneMeanLong),
        std::make_tuple(QLaw::GradientStrategy::Analytical, QLaw::COEDomain::BrouwerLyddaneMeanShort)
    ),
    GenerateTestName
);

TEST_P(OpenSpaceToolkit_Astrodynamics_Dynamics_Thruster_GuidanceLaw_QLaw_Effectivity, ComputeEffectivity)
{
    const QLaw::COEDomain coeDomain = std::get<1>(GetParam());
    const QLaw::GradientStrategy gradientStrategy = std::get<0>(GetParam());

    const QLaw qlaw = {
        targetCOE_,
        gravitationalParameter_,
        parameters_,
        coeDomain,
        gradientStrategy,
    };

    // Test with default true anomaly angles (empty array)
    {
        const Tuple<double, double> effectivity = qlaw.computeEffectivity(initialState_, thrustAcceleration_);

        const double etaRelative = std::get<0>(effectivity);
        const double etaAbsolute = std::get<1>(effectivity);

        // Effectivity values are expected to be in range [0, 1] (or slightly above 1 for absolute)
        EXPECT_GE(etaRelative, 0.0);
        EXPECT_LE(etaRelative, 1.0);
        EXPECT_GT(etaAbsolute, 0.0);
        EXPECT_LE(etaAbsolute, 1.0);

        // Both values should be finite
        EXPECT_TRUE(std::isfinite(etaRelative));
        EXPECT_TRUE(std::isfinite(etaAbsolute));
    }

    // Test with custom true anomaly angles
    {
        const Tuple<double, double> effectivity = qlaw.computeEffectivity(initialState_, thrustAcceleration_, 15);

        const double etaRelative = std::get<0>(effectivity);
        const double etaAbsolute = std::get<1>(effectivity);

        // Effectivity values are expected to be in range [0, 1] (or slightly above 1 for absolute)
        EXPECT_GE(etaRelative, 0.0);
        EXPECT_LE(etaRelative, 1.0);
        EXPECT_GT(etaAbsolute, 0.0);
        EXPECT_LE(etaAbsolute, 1.0);

        // Both values should be finite
        EXPECT_TRUE(std::isfinite(etaRelative));
        EXPECT_TRUE(std::isfinite(etaAbsolute));
    }
}

TEST_F(OpenSpaceToolkit_Astrodynamics_Dynamics_Thruster_GuidanceLaw_QLaw, Frame)
{
    // Default frame is GCRF
    {
        EXPECT_EQ(*qlaw_.getFrame(), *Frame::GCRF());
    }

    {
        const QLaw qlaw = {
            targetCOE_,
            gravitationalParameter_,
            parameters_,
            QLaw::COEDomain::Osculating,
            gradientStrategy_,
            Frame::CIRF(),
        };

        EXPECT_EQ(*qlaw.getFrame(), *Frame::CIRF());

        // The frame is carried over to the ungated guidance law
        const Shared<GuidanceLaw> ungatedGuidanceLawSPtr = qlaw.constructUngatedGuidanceLaw();

        EXPECT_EQ(*std::dynamic_pointer_cast<QLaw>(ungatedGuidanceLawSPtr)->getFrame(), *Frame::CIRF());
    }

    // Undefined frame
    {
        EXPECT_ANY_THROW(QLaw(
            targetCOE_, gravitationalParameter_, parameters_, QLaw::COEDomain::Osculating, gradientStrategy_, nullptr
        ));
    }
}

TEST_F(OpenSpaceToolkit_Astrodynamics_Dynamics_Thruster_GuidanceLaw_QLaw, CalculateThrustAccelerationAt_Frame)
{
    // All five elements are targeted so that the thrust direction depends on the orientation of the pole
    const COE targetCOE = {
        Length::Meters(26500.0e3),
        0.7,
        Angle::Degrees(116.0),
        Angle::Degrees(180.0),
        Angle::Degrees(270.0),
        Angle::Degrees(0.0),
    };

    const QLaw::Parameters parameters = {
        {
            {COE::Element::SemiMajorAxis, {1.0, 100.0}},
            {COE::Element::Eccentricity, {1.0, 1e-4}},
            {COE::Element::Inclination, {1.0, 1e-4}},
            {COE::Element::Raan, {1.0, 1e-4}},
            {COE::Element::Aop, {1.0, 1e-4}},
        },
        3,
        4,
        2,
        0.01,
        100,
        1.0,
        Length::Kilometers(6578.0),
    };

    const Shared<const Frame> cirfSPtr = Frame::CIRF();

    const QLaw qlawGCRF = {
        targetCOE, gravitationalParameter_, parameters, QLaw::COEDomain::Osculating, gradientStrategy_
    };
    const QLaw qlawCIRF = {
        targetCOE, gravitationalParameter_, parameters, QLaw::COEDomain::Osculating, gradientStrategy_, cirfSPtr
    };

    // Precession since J2000 makes the two frames differ by ~0.3 deg at this epoch
    const Instant instant = Instant::DateTime(DateTime::Parse("2026-01-01T00:00:00"), Scale::UTC);

    const COE currentCOE = {
        Length::Meters(24505.9e3),
        0.725,
        Angle::Degrees(10.0),
        Angle::Degrees(3.0),
        Angle::Degrees(5.0),
        Angle::Degrees(40.0),
    };

    const COE::CartesianState cartesianStateCIRF = currentCOE.getCartesianState(gravitationalParameter_, cirfSPtr);

    const State stateCIRF = {instant, cartesianStateCIRF.first, cartesianStateCIRF.second};
    const State stateGCRF = stateCIRF.inFrame(Frame::GCRF());

    const double thrustAcceleration = 2.0 / 2000.0;

    const Vector3d accelerationCIRF = qlawCIRF.calculateThrustAccelerationAt(
        instant,
        stateCIRF.getPosition().getCoordinates(),
        stateCIRF.getVelocity().getCoordinates(),
        thrustAcceleration,
        cirfSPtr
    );

    ASSERT_GT(accelerationCIRF.norm(), 0.0);

    // Dynamics integrated in GCRF: the elements are still computed in CIRF and the thrust is returned in GCRF
    {
        const Vector3d accelerationGCRF = qlawCIRF.calculateThrustAccelerationAt(
            instant,
            stateGCRF.getPosition().getCoordinates(),
            stateGCRF.getVelocity().getCoordinates(),
            thrustAcceleration,
            Frame::GCRF()
        );

        const Vector3d expectedAccelerationGCRF =
            cirfSPtr->getTransformTo(Frame::GCRF(), instant).applyToVector(accelerationCIRF);

        EXPECT_NEAR(accelerationGCRF.norm(), accelerationCIRF.norm(), 1e-9);
        EXPECT_TRUE(accelerationGCRF.isNear(expectedAccelerationGCRF, 1e-9));
    }

    // The frame is not cosmetic: the same GCRF state gives a different thrust if the elements are computed in GCRF
    {
        const Vector3d accelerationGCRF = qlawGCRF.calculateThrustAccelerationAt(
            instant,
            stateGCRF.getPosition().getCoordinates(),
            stateGCRF.getVelocity().getCoordinates(),
            thrustAcceleration,
            Frame::GCRF()
        );

        const Vector3d expectedAccelerationGCRF =
            cirfSPtr->getTransformTo(Frame::GCRF(), instant).applyToVector(accelerationCIRF);

        EXPECT_GT((accelerationGCRF - expectedAccelerationGCRF).norm(), 1e-7);
    }

    // The effectivity is evaluated in the QLaw frame
    {
        const Tuple<double, double> effectivityFromCIRF = qlawCIRF.computeEffectivity(stateCIRF, thrustAcceleration);
        const Tuple<double, double> effectivityFromGCRF = qlawCIRF.computeEffectivity(stateGCRF, thrustAcceleration);

        EXPECT_NEAR(std::get<0>(effectivityFromCIRF), std::get<0>(effectivityFromGCRF), 1e-9);
        EXPECT_NEAR(std::get<1>(effectivityFromCIRF), std::get<1>(effectivityFromGCRF), 1e-9);
    }
}
