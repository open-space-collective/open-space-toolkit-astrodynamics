/// Apache License 2.0

#ifndef __OpenSpaceToolkit_Astrodynamics_Utility_FiniteDifference__
#define __OpenSpaceToolkit_Astrodynamics_Utility_FiniteDifference__

#include <functional>
#include <optional>

#include <OpenSpaceToolkit/Core/Container/Array.hpp>
#include <OpenSpaceToolkit/Core/Type/Size.hpp>

#include <OpenSpaceToolkit/Mathematics/Geometry/3D/Transformation/Rotation/Quaternion.hpp>
#include <OpenSpaceToolkit/Mathematics/Object/Vector.hpp>

#include <OpenSpaceToolkit/Physics/Time/Duration.hpp>
#include <OpenSpaceToolkit/Physics/Time/Instant.hpp>
#include <OpenSpaceToolkit/Physics/Time/Interval.hpp>

namespace ostk
{
namespace astrodynamics
{
namespace utility
{

using ostk::core::container::Array;
using ostk::core::type::Size;

using ostk::mathematics::geometry::d3::transformation::rotation::Quaternion;
using ostk::mathematics::object::Vector3d;

using ostk::physics::time::Duration;
using ostk::physics::time::Instant;
using ostk::physics::time::Interval;

/// @brief Function returning the continuous interval around an instant, with the semantics of
/// `trajectory::Model::getContinuousIntervalAt`: std::nullopt if no bound applies, and an interval that does not
/// contain the instant if the underlying model is not defined there.
using ContinuousIntervalProvider = std::function<std::optional<Interval>(const Instant&)>;

/// @brief Extent given to continuous intervals on the sides on which they are not bounded.
extern const Duration UnboundedExtent;

/// @brief Placement of the samples of a finite difference.
struct Stencil
{
    Instant origin;  ///< Instant at which the derivative is taken.
    Duration step;   ///< Signed step between samples: negative if they are taken before the origin.
    bool isCentral;  ///< True if samples are taken on both sides of the origin.

    /// @brief Get the instant of a sample.
    ///
    /// @param aStepCount The number of steps between the origin and the sample
    /// @return The instant of the sample
    Instant getInstantAt(int aStepCount) const;
};

/// @brief Place the samples of a finite difference within the continuous interval around an instant.
///
/// @details The samples are one step away on both sides of the instant if they fit. They are otherwise all on the same
/// side, up to a given number of steps away, the step being shortened if the interval is too short for them.
///
/// An interval that is too short to be sampled (e.g. the instant shared by two contiguous closed arcs, at which both
/// are used) has no derivative of its own: the origin is then moved to the interval right after it, or right before it.
///
/// @param aContinuousIntervalProvider A continuous interval provider
/// @param anInstant An instant
/// @param aStepSize A step size
/// @param aOneSidedStepCount The number of steps spanned by the samples when they are all on the same side
/// @return The placement of the samples, or std::nullopt if there is none: the instant is either not in its continuous
/// interval (it is not defined there), or isolated
std::optional<Stencil> PlaceStencil(
    const ContinuousIntervalProvider& aContinuousIntervalProvider,
    const Instant& anInstant,
    const Duration& aStepSize,
    const Size& aOneSidedStepCount
);

/// @brief Intersect the continuous intervals of two models around the same instant.
///
/// @param anInstant An instant
/// @param aFirstInterval The continuous interval of the first model around the instant
/// @param aSecondInterval The continuous interval of the second model around the instant
/// @return The continuous interval of the combination of both models. If one of them is not defined at the instant, its
/// interval is returned as is, and does not contain the instant
std::optional<Interval> IntersectContinuousIntervals(
    const Instant& anInstant,
    const std::optional<Interval>& aFirstInterval,
    const std::optional<Interval>& aSecondInterval
);

/// @brief Restrict an interval to its largest part around an instant that does not overlap a set of other intervals.
///
/// @param anInstant An instant, contained in the interval
/// @param anInterval An interval
/// @param anIntervalArray The intervals not to overlap, none of which contains the instant
/// @return The restricted interval
Interval ExcludeIntervals(const Instant& anInstant, const Interval& anInterval, const Array<Interval>& anIntervalArray);

/// @brief Get the interval that is closest to an instant.
///
/// @param anInstant An instant, not contained in any of the intervals
/// @param anIntervalArray An array of intervals, not empty
/// @return The closest interval
Interval GetClosestInterval(const Instant& anInstant, const Array<Interval>& anIntervalArray);

/// @brief Compute the rotation vector between two orientations of a body frame, expressed in the body frame.
///
/// @param anOrientation An orientation of the body frame (q_B2_REF)
/// @param anOriginOrientation The orientation of the body frame it is relative to (q_B1_REF)
/// @return The rotation vector from B1 to B2 [rad], of norm lower than or equal to π
Vector3d ComputeRotationVector(const Quaternion& anOrientation, const Quaternion& anOriginOrientation);

}  // namespace utility
}  // namespace astrodynamics
}  // namespace ostk

#endif
