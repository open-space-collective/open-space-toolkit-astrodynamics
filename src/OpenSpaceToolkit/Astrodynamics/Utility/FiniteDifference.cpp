/// Apache License 2.0

#include <algorithm>
#include <cmath>

#include <OpenSpaceToolkit/Astrodynamics/Utility/FiniteDifference.hpp>

namespace ostk
{
namespace astrodynamics
{
namespace utility
{

const Duration UnboundedExtent = Duration::Days(36525.0);  // 100 years

/// Resolution of an instant.
static const Duration InstantResolution = Duration::Nanoseconds(1.0);

/// Intervals shorter than this are not sampled: rounding errors (about 5e-11 rad for a body frame that depends on the
/// rotation of the Earth) would no longer be negligible in the difference.
static const Duration ShortestSampledDuration = Duration::Milliseconds(1.0);

Instant Stencil::getInstantAt(int aStepCount) const
{
    return this->origin + this->step * static_cast<double>(aStepCount);
}

std::optional<Stencil> PlaceStencil(
    const ContinuousIntervalProvider& aContinuousIntervalProvider,
    const Instant& anInstant,
    const Duration& aStepSize,
    const Size& aOneSidedStepCount
)
{
    Instant origin = anInstant;
    std::optional<Interval> interval = aContinuousIntervalProvider(anInstant);

    if (interval.has_value() && !interval->contains(anInstant))
    {
        return std::nullopt;
    }

    if (interval.has_value() && (interval->getDuration() < ShortestSampledDuration))
    {
        const Interval shortInterval = *interval;
        bool isIsolated = true;

        for (const Instant& neighbor :
             {shortInterval.getEnd() + InstantResolution, shortInterval.getStart() - InstantResolution})
        {
            interval = aContinuousIntervalProvider(neighbor);

            if (!interval.has_value() ||
                (interval->contains(neighbor) && (interval->getDuration() >= ShortestSampledDuration)))
            {
                origin = neighbor;
                isIsolated = false;
                break;
            }
        }

        if (isIsolated)
        {
            return std::nullopt;
        }
    }

    if (!interval.has_value() || (interval->contains(origin - aStepSize) && interval->contains(origin + aStepSize)))
    {
        return Stencil {origin, aStepSize, true};
    }

    const double stepCount = static_cast<double>(aOneSidedStepCount);

    if (interval->contains(origin + aStepSize * stepCount))
    {
        return Stencil {origin, aStepSize, false};
    }

    if (interval->contains(origin - aStepSize * stepCount))
    {
        return Stencil {origin, -aStepSize, false};
    }

    // The interval is too short: use all of the longest side. The division rounds towards zero.

    const Instant firstInstant =
        interval->contains(interval->getStart()) ? interval->getStart() : interval->getStart() + InstantResolution;
    const Instant lastInstant =
        interval->contains(interval->getEnd()) ? interval->getEnd() : interval->getEnd() - InstantResolution;

    const Duration durationBefore = origin - firstInstant;
    const Duration durationAfter = lastInstant - origin;

    return (durationAfter >= durationBefore) ? Stencil {origin, durationAfter / stepCount, false}
                                             : Stencil {origin, -(durationBefore / stepCount), false};
}

std::optional<Interval> IntersectContinuousIntervals(
    const Instant& anInstant,
    const std::optional<Interval>& aFirstInterval,
    const std::optional<Interval>& aSecondInterval
)
{
    if (!aFirstInterval.has_value())
    {
        return aSecondInterval;
    }

    if (!aSecondInterval.has_value() || !aFirstInterval->contains(anInstant))
    {
        return aFirstInterval;
    }

    if (!aSecondInterval->contains(anInstant))
    {
        return aSecondInterval;
    }

    return aFirstInterval->getIntersectionWith(*aSecondInterval);
}

Interval ExcludeIntervals(const Instant& anInstant, const Interval& anInterval, const Array<Interval>& anIntervalArray)
{
    Interval interval = anInterval;

    for (const Interval& excludedInterval : anIntervalArray)
    {
        const Instant& excludedStart = excludedInterval.getStart();
        const Instant& excludedEnd = excludedInterval.getEnd();

        // The instants before the excluded interval if it is after the instant, the instants after it otherwise. Its
        // bounds are only left out if it contains them.
        const Interval remainingInterval =
            (excludedStart >= anInstant)
                ? Interval(
                      interval.getStart(),
                      excludedStart,
                      excludedInterval.contains(excludedStart) ? Interval::Type::HalfOpenRight : Interval::Type::Closed
                  )
                : Interval(
                      excludedEnd,
                      interval.getEnd(),
                      excludedInterval.contains(excludedEnd) ? Interval::Type::HalfOpenLeft : Interval::Type::Closed
                  );

        interval = interval.getIntersectionWith(remainingInterval).value();
    }

    return interval;
}

Interval GetClosestInterval(const Instant& anInstant, const Array<Interval>& anIntervalArray)
{
    const auto distanceTo = [&anInstant](const Interval& anInterval) -> Duration
    {
        return std::max(anInterval.getStart() - anInstant, anInstant - anInterval.getEnd());
    };

    return *std::min_element(
        anIntervalArray.begin(),
        anIntervalArray.end(),
        [&distanceTo](const Interval& aFirstInterval, const Interval& aSecondInterval) -> bool
        {
            return distanceTo(aFirstInterval) < distanceTo(aSecondInterval);
        }
    );
}

Vector3d ComputeRotationVector(const Quaternion& anOrientation, const Quaternion& anOriginOrientation)
{
    // q_B2_B1 = q_B2_REF * q_REF_B1, rectified so that the rotation angle lies in [0, π].
    const Quaternion q_B2_B1 = (anOrientation * anOriginOrientation.toConjugate()).toNormalized().toRectify();

    const Vector3d vectorPart = q_B2_B1.getVectorPart();
    const double vectorPartNorm = vectorPart.norm();

    if (vectorPartNorm == 0.0)
    {
        return Vector3d::Zero();
    }

    // Rotation angle from atan2 rather than acos, as the latter is ill-conditioned for small angles.
    return vectorPart * (2.0 * std::atan2(vectorPartNorm, q_B2_B1.getScalarPart()) / vectorPartNorm);
}

}  // namespace utility
}  // namespace astrodynamics
}  // namespace ostk
