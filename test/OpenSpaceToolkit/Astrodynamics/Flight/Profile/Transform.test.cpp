/// Apache License 2.0

#include <OpenSpaceToolkit/Physics/Coordinate/Frame.hpp>
#include <OpenSpaceToolkit/Physics/Coordinate/Position.hpp>
#include <OpenSpaceToolkit/Physics/Coordinate/Velocity.hpp>
#include <OpenSpaceToolkit/Physics/Environment.hpp>
#include <OpenSpaceToolkit/Physics/Environment/Gravitational/Earth.hpp>
#include <OpenSpaceToolkit/Physics/Time/DateTime.hpp>
#include <OpenSpaceToolkit/Physics/Time/Duration.hpp>
#include <OpenSpaceToolkit/Physics/Time/Instant.hpp>
#include <OpenSpaceToolkit/Physics/Time/Interval.hpp>
#include <OpenSpaceToolkit/Physics/Time/Scale.hpp>
#include <OpenSpaceToolkit/Physics/Unit/Derived.hpp>
#include <OpenSpaceToolkit/Physics/Unit/Derived/Angle.hpp>
#include <OpenSpaceToolkit/Physics/Unit/Length.hpp>

#include <OpenSpaceToolkit/Astrodynamics/Flight/Profile/Model/Transform.hpp>
#include <OpenSpaceToolkit/Astrodynamics/Trajectory/Orbit.hpp>
#include <OpenSpaceToolkit/Astrodynamics/Trajectory/Orbit/Model/Kepler.hpp>
#include <OpenSpaceToolkit/Astrodynamics/Trajectory/Orbit/Model/Kepler/COE.hpp>
#include <OpenSpaceToolkit/Astrodynamics/Trajectory/Orbit/Model/Tabulated.hpp>
#include <OpenSpaceToolkit/Astrodynamics/Trajectory/State.hpp>

#include <Global.test.hpp>

using ostk::core::container::Array;
using ostk::core::type::Shared;
using ostk::core::type::String;

using ostk::mathematics::curvefitting::Interpolator;
using ostk::mathematics::geometry::d3::transformation::rotation::Quaternion;
using ostk::mathematics::object::Vector3d;

using ostk::physics::coordinate::Axes;
using ostk::physics::coordinate::Frame;
using ostk::physics::coordinate::Position;
using ostk::physics::coordinate::Velocity;
using ostk::physics::Environment;
using ostk::physics::time::DateTime;
using ostk::physics::time::Duration;
using ostk::physics::time::Instant;
using ostk::physics::time::Interval;
using ostk::physics::time::Scale;
using ostk::physics::unit::Angle;
using ostk::physics::unit::Derived;
using ostk::physics::unit::Length;
using CoordinateTransform = ostk::physics::coordinate::Transform;
using EarthGravitationalModel = ostk::physics::environment::gravitational::Earth;
using DynamicProvider = ostk::physics::coordinate::frame::provider::Dynamic;

using ostk::astrodynamics::flight::profile::model::Transform;
using ostk::astrodynamics::trajectory::Orbit;
using ostk::astrodynamics::trajectory::orbit::model::Kepler;
using ostk::astrodynamics::trajectory::orbit::model::kepler::COE;
using ostk::astrodynamics::trajectory::State;
using TabulatedOrbitModel = ostk::astrodynamics::trajectory::orbit::model::Tabulated;

class OpenSpaceToolkit_Astrodynamics_Flight_Profile_Models_Transform : public ::testing::Test
{
   protected:
    static Orbit GenerateOrbit()
    {
        const Environment environment = Environment::Default();

        const Length semiMajorAxis = Length::Kilometers(7000.0);
        const double eccentricity = 0.0;
        const Angle inclination = Angle::Degrees(0.0);
        const Angle raan = Angle::Degrees(0.0);
        const Angle aop = Angle::Degrees(0.0);
        const Angle trueAnomaly = Angle::Degrees(0.0);

        const COE coe = {semiMajorAxis, eccentricity, inclination, raan, aop, trueAnomaly};

        const Instant epoch = Instant::DateTime(DateTime(2018, 1, 1, 0, 0, 0), Scale::UTC);
        const Derived gravitationalParameter = EarthGravitationalModel::EGM2008.gravitationalParameter_;
        const Length equatorialRadius = EarthGravitationalModel::EGM2008.equatorialRadius_;
        const double J2 = EarthGravitationalModel::EGM2008.J2_;
        const double J4 = EarthGravitationalModel::EGM2008.J4_;

        const Kepler keplerianModel = {
            coe, epoch, gravitationalParameter, equatorialRadius, J2, J4, Kepler::PerturbationType::None
        };

        return {keplerianModel, environment.getCelestialObjectWithName("Earth")};
    }

    Orbit orbit_ = GenerateOrbit();
    Transform transform_ = Transform::LocalOrbitalFramePointing(orbit_, Orbit::FrameType::VVLH);
};

TEST_F(OpenSpaceToolkit_Astrodynamics_Flight_Profile_Models_Transform, Constructor)
{
    const auto dynamicProviderGenerator = [&](const Instant& anInstant) -> CoordinateTransform
    {
        const State state = this->orbit_.getStateAt(anInstant);

        const Position position_GCRF = state.getPosition();
        const Velocity velocity_GCRF = state.getVelocity();

        return CoordinateTransform::Active(
            anInstant,
            -position_GCRF.getCoordinates(),
            -velocity_GCRF.getCoordinates(),
            Quaternion::Unit(),
            Vector3d(0.0, 0.0, 0.0)  // TBM: Artificially set to 0 for now.
        );
    };

    EXPECT_NO_THROW(Transform transform(DynamicProvider(dynamicProviderGenerator), Frame::GCRF()));

    // A null frame is not valid
    EXPECT_THROW(
        Transform transform(DynamicProvider(dynamicProviderGenerator), nullptr), ostk::core::error::runtime::Undefined
    );
}

TEST_F(OpenSpaceToolkit_Astrodynamics_Flight_Profile_Models_Transform, StreamOperator)
{
    {
        testing::internal::CaptureStdout();

        EXPECT_NO_THROW(std::cout << transform_ << std::endl);

        EXPECT_FALSE(testing::internal::GetCapturedStdout().empty());
    }
}

TEST_F(OpenSpaceToolkit_Astrodynamics_Flight_Profile_Models_Transform, Print)
{
    testing::internal::CaptureStdout();

    EXPECT_NO_THROW(transform_.print(std::cout, true));
    EXPECT_NO_THROW(transform_.print(std::cout, false));

    EXPECT_FALSE(testing::internal::GetCapturedStdout().empty());
}

TEST_F(OpenSpaceToolkit_Astrodynamics_Flight_Profile_Models_Transform, CalculateStateAt)
{
    {
        const Instant instant = Instant::DateTime(DateTime(2024, 1, 29, 0, 0, 15), Scale::UTC);

        const State state = transform_.calculateStateAt(instant);

        EXPECT_EQ(state.getInstant(), instant);

        EXPECT_TRUE(state.getFrame() == Frame::GCRF());
    }
}

TEST_F(OpenSpaceToolkit_Astrodynamics_Flight_Profile_Models_Transform, GetContinuousIntervalAt)
{
    const Interval interval = Interval::Closed(
        Instant::DateTime(DateTime(2018, 1, 1, 0, 0, 0), Scale::UTC),
        Instant::DateTime(DateTime(2018, 1, 1, 0, 10, 0), Scale::UTC)
    );

    // Not bounded in time by default, nor when built on a trajectory that is not
    {
        EXPECT_EQ(transform_.getContinuousIntervalAt(interval.getCenter()), std::nullopt);
        EXPECT_EQ(
            Transform::InertialPointing(orbit_, Quaternion::Unit()).getContinuousIntervalAt(interval.getCenter()),
            std::nullopt
        );
    }

    // Provided at construction
    {
        const Transform transform = {
            DynamicProvider(
                [](const Instant& anInstant) -> CoordinateTransform
                {
                    return CoordinateTransform::Identity(anInstant);
                }
            ),
            Frame::GCRF(),
            [interval](const Instant& anInstant) -> std::optional<Interval>
            {
                if (interval.contains(anInstant))
                {
                    return interval;
                }

                return std::nullopt;
            }
        };

        EXPECT_EQ(transform.getContinuousIntervalAt(interval.getCenter()), interval);
        EXPECT_EQ(transform.getContinuousIntervalAt(interval.getEnd() + Duration::Seconds(1.0)), std::nullopt);

        const Transform copiedTransform = transform;
        const std::unique_ptr<const Transform> clonedTransformUPtr(transform.clone());

        EXPECT_EQ(copiedTransform.getContinuousIntervalAt(interval.getCenter()), interval);
        EXPECT_EQ(clonedTransformUPtr->getContinuousIntervalAt(interval.getCenter()), interval);
    }

    // Derived from a bounded trajectory or orbit model
    {
        const Orbit tabulatedOrbit = {
            TabulatedOrbitModel(
                orbit_.getStatesAt(interval.generateGrid(Duration::Seconds(10.0))),
                Interpolator::Type::BarycentricRational
            ),
            orbit_.getCelestialObject()
        };

        EXPECT_EQ(
            Transform::InertialPointing(tabulatedOrbit, Quaternion::Unit())
                .getContinuousIntervalAt(interval.getCenter()),
            interval
        );
        EXPECT_EQ(
            Transform::LocalOrbitalFramePointing(tabulatedOrbit, Orbit::FrameType::VVLH)
                .getContinuousIntervalAt(interval.getCenter()),
            interval
        );
    }
}

TEST_F(OpenSpaceToolkit_Astrodynamics_Flight_Profile_Models_Transform, GetAxesAt)
{
    {
        const Instant instant = Instant::DateTime(DateTime(2024, 1, 29, 0, 0, 15), Scale::UTC);
        const Axes axes = transform_.getAxesAt(instant);
        const State state = transform_.calculateStateAt(instant);
        const Quaternion q_B_GCRF = state.getAttitude();
        EXPECT_VECTORS_ALMOST_EQUAL(q_B_GCRF * axes.x(), Vector3d::X(), 1e-15);
        EXPECT_VECTORS_ALMOST_EQUAL(q_B_GCRF * axes.y(), Vector3d::Y(), 1e-15);
        EXPECT_VECTORS_ALMOST_EQUAL(q_B_GCRF * axes.z(), Vector3d::Z(), 1e-15);
    }
}

TEST_F(OpenSpaceToolkit_Astrodynamics_Flight_Profile_Models_Transform, ConstructBodyFrame)
{
    // name undefined
    {
        const String frameName = String::Empty();
        EXPECT_THROW(transform_.constructBodyFrame(frameName), ostk::core::error::runtime::Undefined);
    }

    {
        const String frameName = "OpenSpaceToolkit_Astrodynamics_Flight_Profile_Models_Transform.ConstructBodyFrame";

        {
            const Shared<const Frame> bodyFrame = transform_.constructBodyFrame(frameName);
            EXPECT_EQ(bodyFrame->getName(), frameName);
        }
    }
}

TEST_F(OpenSpaceToolkit_Astrodynamics_Flight_Profile_Models_Transform, InertialPointing)
{
    {
        EXPECT_NO_THROW(Transform::InertialPointing(orbit_, Quaternion::Unit()));
    }
}

TEST_F(OpenSpaceToolkit_Astrodynamics_Flight_Profile_Models_Transform, LocalOrbitalFramePointing)
{
    {
        EXPECT_NO_THROW(Transform::LocalOrbitalFramePointing(orbit_, Orbit::FrameType::VVLH));
    }

    // Bounded orbit: defined up to the end of the orbit, where the angular velocity is computed by backward difference
    {
        const Interval interval = Interval::Closed(
            Instant::DateTime(DateTime(2018, 1, 1, 0, 0, 0), Scale::UTC),
            Instant::DateTime(DateTime(2018, 1, 1, 0, 10, 0), Scale::UTC)
        );

        const Orbit tabulatedOrbit = {
            TabulatedOrbitModel(
                orbit_.getStatesAt(interval.generateGrid(Duration::Seconds(10.0))),
                Interpolator::Type::BarycentricRational
            ),
            orbit_.getCelestialObject()
        };

        const Transform tabulatedTransform =
            Transform::LocalOrbitalFramePointing(tabulatedOrbit, Orbit::FrameType::VVLH);
        const Transform transform = Transform::LocalOrbitalFramePointing(orbit_, Orbit::FrameType::VVLH);

        const Array<Instant> instants = {
            interval.getStart(),
            interval.getStart() + Duration::Minutes(5.0),
            interval.getEnd() - Duration::Seconds(0.05),
            interval.getEnd(),
        };

        for (const auto& instant : instants)
        {
            const State state = tabulatedTransform.calculateStateAt(instant);

            // Uniform rotation of the VVLH frame along the circular orbit
            EXPECT_VECTORS_ALMOST_EQUAL(
                state.getAngularVelocity(), transform.calculateStateAt(instant).getAngularVelocity(), 1e-9
            );
        }

        EXPECT_THROW(
            tabulatedTransform.calculateStateAt(interval.getEnd() + Duration::Seconds(1.0)),
            ostk::core::error::RuntimeError
        );
    }
}
