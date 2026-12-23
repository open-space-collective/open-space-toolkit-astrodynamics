/// Apache License 2.0

#include <algorithm>
#include <optional>

#include <OpenSpaceToolkit/Core/Container/Array.hpp>
#include <OpenSpaceToolkit/Core/Container/Pair.hpp>

#include <OpenSpaceToolkit/Mathematics/Geometry/3D/Transformation/Rotation/Quaternion.hpp>
#include <OpenSpaceToolkit/Mathematics/Geometry/3D/Transformation/Rotation/RotationVector.hpp>
#include <OpenSpaceToolkit/Mathematics/Object/Vector.hpp>

#include <OpenSpaceToolkit/Physics/Time/Duration.hpp>
#include <OpenSpaceToolkit/Physics/Time/Instant.hpp>
#include <OpenSpaceToolkit/Physics/Time/Interval.hpp>
#include <OpenSpaceToolkit/Physics/Unit/Derived/Angle.hpp>

#include <OpenSpaceToolkit/Astrodynamics/Utility/FiniteDifference.hpp>

#include <Global.test.hpp>

using ostk::core::container::Array;
using ostk::core::container::Pair;

using ostk::mathematics::geometry::d3::transformation::rotation::Quaternion;
using ostk::mathematics::geometry::d3::transformation::rotation::RotationVector;
using ostk::mathematics::object::Vector3d;

using ostk::physics::time::Duration;
using ostk::physics::time::Instant;
using ostk::physics::time::Interval;
using ostk::physics::unit::Angle;

using ostk::astrodynamics::utility::ComputeRotationVector;
using ostk::astrodynamics::utility::ContinuousIntervalProvider;
using ostk::astrodynamics::utility::ExcludeIntervals;
using ostk::astrodynamics::utility::GetClosestInterval;
using ostk::astrodynamics::utility::IntersectContinuousIntervals;
using ostk::astrodynamics::utility::PlaceStencil;
using ostk::astrodynamics::utility::Stencil;

class OpenSpaceToolkit_Astrodynamics_Utility_FiniteDifference : public ::testing::Test
{
   protected:
    Instant instantAt(const double& aDuration_s) const
    {
        return epoch_ + Duration::Seconds(aDuration_s);
    }

    Interval closedInterval(const double& aStart_s, const double& anEnd_s) const
    {
        return Interval::Closed(instantAt(aStart_s), instantAt(anEnd_s));
    }

    static ContinuousIntervalProvider ProvideInterval(const std::optional<Interval>& anInterval)
    {
        return [anInterval](const Instant&) -> std::optional<Interval>
        {
            return anInterval;
        };
    }

    static void ExpectStencil(
        const std::optional<Stencil>& aStencil, const Instant& anOrigin, const Duration& aStep, const bool& isCentral
    )
    {
        ASSERT_TRUE(aStencil.has_value());

        EXPECT_EQ(aStencil->origin, anOrigin);
        EXPECT_EQ(aStencil->step, aStep);
        EXPECT_EQ(aStencil->isCentral, isCentral);
    }

    const Instant epoch_ = Instant::J2000();
    const Duration step_ = Duration::Seconds(0.1);
    const Duration resolution_ = Duration::Nanoseconds(1.0);
};

TEST_F(OpenSpaceToolkit_Astrodynamics_Utility_FiniteDifference, Stencil)
{
    EXPECT_EQ((Stencil {epoch_, step_, true}.getInstantAt(-1)), instantAt(-0.1));
    EXPECT_EQ((Stencil {epoch_, step_, true}.getInstantAt(0)), epoch_);
    EXPECT_EQ((Stencil {epoch_, step_, true}.getInstantAt(1)), instantAt(0.1));
    EXPECT_EQ((Stencil {epoch_, -step_, false}.getInstantAt(3)), instantAt(-0.3));
}

TEST_F(OpenSpaceToolkit_Astrodynamics_Utility_FiniteDifference, PlaceStencil)
{
    // No bound applies
    {
        ExpectStencil(PlaceStencil(ProvideInterval(std::nullopt), epoch_, step_, 3), epoch_, step_, true);
    }

    // Closed interval
    {
        const ContinuousIntervalProvider provider = ProvideInterval(closedInterval(0.0, 10.0));

        ExpectStencil(PlaceStencil(provider, instantAt(5.0), step_, 3), instantAt(5.0), step_, true);
        ExpectStencil(PlaceStencil(provider, instantAt(0.1), step_, 3), instantAt(0.1), step_, true);
        ExpectStencil(PlaceStencil(provider, instantAt(0.05), step_, 3), instantAt(0.05), step_, false);
        ExpectStencil(PlaceStencil(provider, instantAt(0.0), step_, 3), instantAt(0.0), step_, false);
        ExpectStencil(PlaceStencil(provider, instantAt(9.9), step_, 3), instantAt(9.9), step_, true);
        ExpectStencil(PlaceStencil(provider, instantAt(9.95), step_, 3), instantAt(9.95), -step_, false);
        ExpectStencil(PlaceStencil(provider, instantAt(10.0), step_, 3), instantAt(10.0), -step_, false);

        // Not defined at the instant
        EXPECT_FALSE(PlaceStencil(provider, instantAt(0.0) - resolution_, step_, 3).has_value());
        EXPECT_FALSE(PlaceStencil(provider, instantAt(10.0) + resolution_, step_, 3).has_value());
    }

    // Open interval: its bounds are not sampled
    {
        const ContinuousIntervalProvider provider = ProvideInterval(Interval::Open(instantAt(0.0), instantAt(10.0)));

        ExpectStencil(PlaceStencil(provider, instantAt(0.1), step_, 3), instantAt(0.1), step_, false);
        ExpectStencil(PlaceStencil(provider, instantAt(9.9), step_, 3), instantAt(9.9), -step_, false);
        ExpectStencil(
            PlaceStencil(provider, instantAt(0.1) + resolution_, step_, 3), instantAt(0.1) + resolution_, step_, true
        );
    }

    // Interval that is too short: all of its longest side is used
    {
        const ContinuousIntervalProvider provider = ProvideInterval(closedInterval(0.0, 0.15));

        ExpectStencil(PlaceStencil(provider, instantAt(0.0), step_, 3), instantAt(0.0), Duration::Seconds(0.05), false);
        ExpectStencil(
            PlaceStencil(provider, instantAt(0.03), step_, 3), instantAt(0.03), Duration::Seconds(0.04), false
        );
        ExpectStencil(
            PlaceStencil(provider, instantAt(0.12), step_, 3), instantAt(0.12), Duration::Seconds(-0.04), false
        );
        ExpectStencil(
            PlaceStencil(provider, instantAt(0.15), step_, 3), instantAt(0.15), Duration::Seconds(-0.05), false
        );
    }

    // The samples never lie outside of the interval, whatever its bounds and duration
    {
        for (const Interval::Type& intervalType :
             {Interval::Type::Closed, Interval::Type::Open, Interval::Type::HalfOpenLeft, Interval::Type::HalfOpenRight
             })
        {
            for (const Duration& duration :
                 {Duration::Nanoseconds(1000001.0),
                  Duration::Milliseconds(7.0),
                  Duration::Nanoseconds(1e8 + 1.0),
                  Duration::Milliseconds(299.0),
                  Duration::Milliseconds(601.0)})
            {
                const Interval interval = {epoch_, epoch_ + duration, intervalType};

                for (const double& fraction : {0.0, 0.1, 0.5, 0.7, 1.0})
                {
                    const Instant instant =
                        std::clamp(epoch_ + duration * fraction, epoch_ + resolution_, epoch_ + duration - resolution_);

                    const std::optional<Stencil> stencil = PlaceStencil(ProvideInterval(interval), instant, step_, 3);

                    ASSERT_TRUE(stencil.has_value());

                    EXPECT_EQ(stencil->origin, instant);
                    EXPECT_FALSE(stencil->step.isZero());

                    for (const int& stepCount : stencil->isCentral ? Array<int> {-1, 1} : Array<int> {1, 2, 3})
                    {
                        EXPECT_TRUE(interval.contains(stencil->getInstantAt(stepCount)));
                    }
                }
            }
        }
    }

    // Instant shared by two intervals: the one after it is used, or the one before it if there is none
    {
        const Instant seam = instantAt(5.0);

        const auto generateProvider = [this, seam](const bool& hasNextInterval) -> ContinuousIntervalProvider
        {
            return [this, seam, hasNextInterval](const Instant& anInstant) -> std::optional<Interval>
            {
                if (anInstant < seam)
                {
                    return Interval::HalfOpenRight(instantAt(0.0), seam);
                }

                if ((anInstant > seam) && hasNextInterval)
                {
                    return Interval::HalfOpenLeft(seam, instantAt(10.0));
                }

                return Interval::Closed(seam, seam);
            };
        };

        ExpectStencil(PlaceStencil(generateProvider(true), seam, step_, 3), seam + resolution_, step_, false);
        ExpectStencil(PlaceStencil(generateProvider(false), seam, step_, 3), seam - resolution_, -step_, false);
    }

    // Isolated instant
    {
        EXPECT_FALSE(PlaceStencil(ProvideInterval(closedInterval(5.0, 5.0)), instantAt(5.0), step_, 3).has_value());
    }
}

TEST_F(OpenSpaceToolkit_Astrodynamics_Utility_FiniteDifference, IntersectContinuousIntervals)
{
    const Instant instant = instantAt(5.0);
    const Interval interval = closedInterval(0.0, 10.0);

    EXPECT_EQ(IntersectContinuousIntervals(instant, std::nullopt, std::nullopt), std::nullopt);
    EXPECT_EQ(IntersectContinuousIntervals(instant, interval, std::nullopt), interval);
    EXPECT_EQ(IntersectContinuousIntervals(instant, std::nullopt, interval), interval);

    EXPECT_EQ(IntersectContinuousIntervals(instant, interval, closedInterval(3.0, 12.0)), closedInterval(3.0, 10.0));
    EXPECT_EQ(
        IntersectContinuousIntervals(instant, interval, Interval::HalfOpenRight(instantAt(-1.0), instantAt(6.0))),
        Interval::HalfOpenRight(instantAt(0.0), instantAt(6.0))
    );
    EXPECT_EQ(IntersectContinuousIntervals(instant, interval, closedInterval(5.0, 12.0)), closedInterval(5.0, 10.0));

    // One of the models is not defined at the instant: neither is their combination
    EXPECT_EQ(IntersectContinuousIntervals(instant, interval, closedInterval(6.0, 12.0)), closedInterval(6.0, 12.0));
    EXPECT_EQ(IntersectContinuousIntervals(instant, closedInterval(6.0, 12.0), interval), closedInterval(6.0, 12.0));
    EXPECT_EQ(IntersectContinuousIntervals(instant, closedInterval(12.0, 15.0), interval), closedInterval(12.0, 15.0));
}

TEST_F(OpenSpaceToolkit_Astrodynamics_Utility_FiniteDifference, ExcludeIntervals)
{
    const Instant instant = instantAt(5.0);
    const Interval interval = closedInterval(0.0, 10.0);

    EXPECT_EQ(ExcludeIntervals(instant, interval, Array<Interval>::Empty()), interval);

    // The bounds of the excluded intervals are only left out if they contain them
    EXPECT_EQ(
        ExcludeIntervals(instant, interval, {closedInterval(-5.0, 2.0), closedInterval(8.0, 20.0)}),
        Interval::Open(instantAt(2.0), instantAt(8.0))
    );
    EXPECT_EQ(
        ExcludeIntervals(
            instant,
            interval,
            {Interval::Open(instantAt(1.0), instantAt(2.0)), Interval::Open(instantAt(8.0), instantAt(9.0))}
        ),
        closedInterval(2.0, 8.0)
    );
    EXPECT_EQ(ExcludeIntervals(instant, interval, {closedInterval(12.0, 20.0)}), interval);

    // Intervals next to the instant
    EXPECT_EQ(
        ExcludeIntervals(
            instant,
            interval,
            {Interval::HalfOpenRight(instantAt(0.0), instant), Interval::HalfOpenLeft(instant, instantAt(10.0))}
        ),
        Interval::Closed(instant, instant)
    );
}

TEST_F(OpenSpaceToolkit_Astrodynamics_Utility_FiniteDifference, GetClosestInterval)
{
    const Array<Interval> intervals = {closedInterval(0.0, 1.0), closedInterval(5.0, 10.0), closedInterval(20.0, 30.0)};

    EXPECT_EQ(GetClosestInterval(instantAt(-1.0), intervals), intervals[0]);
    EXPECT_EQ(GetClosestInterval(instantAt(2.0), intervals), intervals[0]);
    EXPECT_EQ(GetClosestInterval(instantAt(4.0), intervals), intervals[1]);
    EXPECT_EQ(GetClosestInterval(instantAt(16.0), intervals), intervals[2]);
    EXPECT_EQ(GetClosestInterval(instantAt(100.0), intervals), intervals[2]);
}

TEST_F(OpenSpaceToolkit_Astrodynamics_Utility_FiniteDifference, ComputeRotationVector)
{
    const Quaternion q_B1_REF =
        Quaternion::RotationVector(RotationVector(Vector3d(1.0, -2.0, 0.5).normalized(), Angle::Degrees(70.0)));

    const Vector3d axis = Vector3d(1.0, 2.0, 3.0).normalized();

    // The relative precision does not degrade for small angles, down to the rounding of the quaternions
    for (const Pair<double, double>& angleAndTolerance :
         Array<Pair<double, double>> {{3.0, 1e-14}, {1.0, 1e-14}, {1e-3, 1e-15}, {1e-6, 1e-15}, {1e-9, 1e-15}})
    {
        const auto& [angle_rad, tolerance] = angleAndTolerance;

        const Quaternion q_B2_B1 = Quaternion::RotationVector(RotationVector(axis, Angle::Radians(angle_rad)));
        const Quaternion q_B2_REF = q_B2_B1 * q_B1_REF;

        EXPECT_VECTORS_ALMOST_EQUAL(ComputeRotationVector(q_B2_REF, q_B1_REF), axis * angle_rad, tolerance);
        EXPECT_VECTORS_ALMOST_EQUAL(ComputeRotationVector(q_B1_REF, q_B2_REF), -axis * angle_rad, tolerance);

        // Both signs of a quaternion represent the same orientation
        const Quaternion q_B2_REF_opposite =
            Quaternion::XYZS(-q_B2_REF.x(), -q_B2_REF.y(), -q_B2_REF.z(), -q_B2_REF.s());

        EXPECT_VECTORS_ALMOST_EQUAL(ComputeRotationVector(q_B2_REF_opposite, q_B1_REF), axis * angle_rad, tolerance);
    }

    EXPECT_EQ(ComputeRotationVector(Quaternion::Unit(), Quaternion::Unit()), Vector3d::Zero());
}
