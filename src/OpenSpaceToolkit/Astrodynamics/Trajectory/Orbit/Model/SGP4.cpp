/// Apache License 2.0

#include <algorithm>
#include <cmath>
#include <iostream>
#include <memory>

#include <OpenSpaceToolkit/Core/Error.hpp>
#include <OpenSpaceToolkit/Core/Utility.hpp>

#include <OpenSpaceToolkit/Physics/Coordinate/Transform.hpp>
#include <OpenSpaceToolkit/Physics/Time/Duration.hpp>

#include <OpenSpaceToolkit/Astrodynamics/Trajectory/Orbit/Model/SGP4.hpp>
#include <OpenSpaceToolkit/Astrodynamics/Trajectory/Orbit/Model/SGP4/SGP4FullPrecision.hpp>
#include <OpenSpaceToolkit/Astrodynamics/Utility/FiniteDifference.hpp>

namespace ostk
{
namespace astrodynamics
{
namespace trajectory
{
namespace orbit
{
namespace model
{

using ostk::core::container::Pair;

using ostk::physics::coordinate::Transform;
using ostk::physics::time::Interval;

const Duration SGP4::epochBuffer_ = Duration::Days(36525.0);  // 100 years

/// @brief Propagates one TLE.
///
/// @details The TLE is decoded into its mean elements once, here, and everything downstream
/// runs on SGP4FullPrecision. Both entry points into SGP4 therefore share a single propagator.
class SGP4::Impl
{
   public:
    Impl(const TLE& aTle, const Shared<const Frame>& anOutputFrameSPtr);

    Impl(const SGP4::Impl& anImpl) = default;

    SGP4::Impl& operator=(const SGP4::Impl& anImpl) = delete;

    State calculateStateAt(const Instant& anInstant) const;

   private:
    sgp4::SGP4FullPrecision sgp4FullPrecision_;
};

SGP4::Impl::Impl(const TLE& aTle, const Shared<const Frame>& anOutputFrameSPtr)
    : sgp4FullPrecision_(sgp4::SGP4FullPrecision::FromTLE(aTle, anOutputFrameSPtr))
{
    // Validation is done by the propagator's constructor.
}

State SGP4::Impl::calculateStateAt(const Instant& anInstant) const
{
    return this->sgp4FullPrecision_.calculateStateAt(anInstant);
}

SGP4::SGP4(const TLE& aTle, const Shared<const Frame>& anOutputFrameSPtr)
    : Model(),
      tleArray_({aTle}),
      validityIntervals_(),
      outputFrameSPtr_(anOutputFrameSPtr),
      implArray_()
{
    implArray_.add(std::make_shared<SGP4::Impl>(aTle, outputFrameSPtr_));
}

SGP4::SGP4(const Array<TLE>& aTleArray, const Shared<const Frame>& anOutputFrameSPtr)
    : Model(),
      tleArray_(aTleArray),
      validityIntervals_(),
      outputFrameSPtr_(anOutputFrameSPtr),
      implArray_()
{
    if (tleArray_.isEmpty())
    {
        throw ostk::core::error::RuntimeError("TLE array is empty.");
    }

    std::sort(
        tleArray_.begin(),
        tleArray_.end(),
        [](const TLE& a, const TLE& b)
        {
            return a.getEpoch() < b.getEpoch();
        }
    );

    validityIntervals_ = SGP4::GenerateIntervalsFromEpochs(tleArray_);

    implArray_.reserve(tleArray_.getSize());
    for (const auto& tle : tleArray_)
    {
        implArray_.add(std::make_shared<SGP4::Impl>(tle, outputFrameSPtr_));
    }
}

SGP4::SGP4(const Array<Pair<TLE, Interval>>& aTleIntervalArray, const Shared<const Frame>& anOutputFrameSPtr)
    : Model(),
      tleArray_(),
      validityIntervals_(),
      outputFrameSPtr_(anOutputFrameSPtr),
      implArray_()
{
    if (aTleIntervalArray.isEmpty())
    {
        throw ostk::core::error::RuntimeError("TLE-Interval array is empty.");
    }

    // Build parallel arrays and sort by TLE epoch
    Array<Pair<TLE, Interval>> sortedTleIntervals = aTleIntervalArray;
    std::sort(
        sortedTleIntervals.begin(),
        sortedTleIntervals.end(),
        [](const Pair<TLE, Interval>& a, const Pair<TLE, Interval>& b)
        {
            return a.first.getEpoch() < b.first.getEpoch();
        }
    );

    for (const auto& tleWithInterval : sortedTleIntervals)
    {
        if (!tleWithInterval.second.contains(tleWithInterval.first.getEpoch()))
        {
            throw ostk::core::error::RuntimeError("TLE interval does not contain the TLE epoch.");
        }
        tleArray_.add(tleWithInterval.first);
        validityIntervals_.add(tleWithInterval.second);
    }

    implArray_.reserve(tleArray_.getSize());
    for (const auto& tle : tleArray_)
    {
        implArray_.add(std::make_shared<SGP4::Impl>(tle, outputFrameSPtr_));
    }
}

SGP4::SGP4(const SGP4& aSGP4Model)
    : Model(aSGP4Model),
      tleArray_(aSGP4Model.tleArray_),
      validityIntervals_(aSGP4Model.validityIntervals_),
      outputFrameSPtr_(aSGP4Model.outputFrameSPtr_),
      implArray_(SGP4::CopyImplArray(aSGP4Model.implArray_))
{
}

SGP4::~SGP4() {}

SGP4& SGP4::operator=(const SGP4& aSGP4Model)
{
    if (this != &aSGP4Model)
    {
        Model::operator=(aSGP4Model);

        this->tleArray_ = aSGP4Model.tleArray_;
        this->validityIntervals_ = aSGP4Model.validityIntervals_;
        this->outputFrameSPtr_ = aSGP4Model.outputFrameSPtr_;
        this->implArray_ = SGP4::CopyImplArray(aSGP4Model.implArray_);
    }

    return *this;
}

Array<Shared<SGP4::Impl>> SGP4::CopyImplArray(const Array<Shared<SGP4::Impl>>& anImplArray)
{
    Array<Shared<SGP4::Impl>> implArray = Array<Shared<SGP4::Impl>>::Empty();

    implArray.reserve(anImplArray.getSize());

    for (const Shared<SGP4::Impl>& implSPtr : anImplArray)
    {
        implArray.add(std::make_shared<SGP4::Impl>(*implSPtr));
    }

    return implArray;
}

SGP4* SGP4::clone() const
{
    return new SGP4(*this);
}

bool SGP4::operator==(const SGP4& aSGP4Model) const
{
    return (this->tleArray_ == aSGP4Model.tleArray_) && (this->validityIntervals_ == aSGP4Model.validityIntervals_) &&
           ((*this->outputFrameSPtr_) == (*aSGP4Model.outputFrameSPtr_));
}

bool SGP4::operator!=(const SGP4& aSGP4Model) const
{
    return !((*this) == aSGP4Model);
}

std::ostream& operator<<(std::ostream& anOutputStream, const SGP4& aSGP4Model)
{
    aSGP4Model.print(anOutputStream);

    return anOutputStream;
}

const TLE& SGP4::getTle() const
{
    if (this->tleArray_.getSize() > 1)
    {
        throw ostk::core::error::RuntimeError("Multiple TLEs exist in the model. Use getTles() instead.");
    }

    return this->tleArray_.getFirst();
}

const Array<TLE>& SGP4::getTles() const
{
    return this->tleArray_;
}

const Array<Interval>& SGP4::getValidityIntervals() const
{
    return this->validityIntervals_;
}

const Shared<const Frame>& SGP4::getOutputFrame() const
{
    return this->outputFrameSPtr_;
}

Instant SGP4::getEpoch() const
{
    if (this->tleArray_.getSize() > 1)
    {
        throw ostk::core::error::RuntimeError("Multiple TLEs exist in the model. Cannot get epoch.");
    }

    return this->tleArray_.getFirst().getEpoch();
}

int SGP4::getRevolutionNumberAtEpoch() const
{
    if (this->tleArray_.getSize() > 1)
    {
        throw ostk::core::error::RuntimeError("Multiple TLEs exist in the model. Cannot get revolution number at epoch."
        );
    }

    return this->tleArray_.getFirst().getRevolutionNumberAtEpoch();
}

State SGP4::calculateStateAt(const Instant& anInstant) const
{
    if (tleArray_.getSize() > 1 && !validityIntervals_[this->tleIndex_].contains(anInstant))
    {
        this->tleIndex_ = this->findTleIndexForInstant(anInstant);
    }

    return this->implArray_[tleIndex_]->calculateStateAt(anInstant);
}

Array<State> SGP4::calculateStatesAt(const Array<Instant>& anInstantArray) const
{
    // TBI: Performance can be improved by pre-calculating intervals and TLEs in a single pass.

    Array<State> stateArray = Array<State>::Empty();
    stateArray.reserve(anInstantArray.getSize());

    for (const auto& instant : anInstantArray)
    {
        stateArray.add(this->calculateStateAt(instant));
    }

    return stateArray;
}

std::optional<Interval> SGP4::getContinuousIntervalAt(const Instant& anInstant) const
{
    if (tleArray_.getSize() == 1)
    {
        return std::nullopt;
    }

    Array<Interval> containingIntervals = Array<Interval>::Empty();
    Array<Interval> otherIntervals = Array<Interval>::Empty();

    for (const Interval& validityInterval : validityIntervals_)
    {
        (validityInterval.contains(anInstant) ? containingIntervals : otherIntervals).add(validityInterval);
    }

    if (containingIntervals.isEmpty())
    {
        return utility::GetClosestInterval(anInstant, validityIntervals_);
    }

    // Where TLE intervals overlap, the TLE used depends on the states calculated before. Stop at the bounds of all of
    // them, for the same TLE to be used over the continuous interval in any case.

    Interval continuousInterval = containingIntervals.getFirst();

    for (const Interval& containingInterval : containingIntervals)
    {
        continuousInterval = continuousInterval.getIntersectionWith(containingInterval).value();
    }

    if (continuousInterval.isDegenerate())
    {
        // Instant shared by contiguous intervals. Same selection as when calculating a state: the last TLE used if its
        // interval contains the instant, the first one whose interval contains it otherwise.

        continuousInterval = validityIntervals_[tleIndex_].contains(anInstant) ? validityIntervals_[tleIndex_]
                                                                               : containingIntervals.getFirst();
    }

    return utility::ExcludeIntervals(anInstant, continuousInterval, otherIntervals);
}

void SGP4::print(std::ostream& anOutputStream, bool displayDecorator) const
{
    displayDecorator ? ostk::core::utils::Print::Header(anOutputStream, "SGP4") : void();

    if (tleArray_.getSize() == 1)
    {
        ostk::core::utils::Print::Line(anOutputStream) << "Epoch:" << this->getEpoch().toString();
    }
    else
    {
        ostk::core::utils::Print::Line(anOutputStream) << "Epoch:"
                                                       << "Undefined";
    }

    if (!tleArray_.isEmpty())
    {
        ostk::core::utils::Print::Line(anOutputStream) << "TLE count:" << tleArray_.getSize();
    }

    ostk::core::utils::Print::Separator(anOutputStream, "Two-Line Elements");

    for (const auto& tle : tleArray_)
    {
        tle.print(anOutputStream, false);
    }

    displayDecorator ? ostk::core::utils::Print::Footer(anOutputStream) : void();
}

Size SGP4::findTleIndexForInstant(const Instant& anInstant) const
{
    for (Size i = 0; i < validityIntervals_.getSize(); ++i)
    {
        if (validityIntervals_[i].contains(anInstant))
        {
            return i;
        }
    }

    throw ostk::core::error::RuntimeError(
        "No TLE validity interval contains the requested instant [{}].", anInstant.toString()
    );
}

Array<Interval> SGP4::GenerateIntervalsFromEpochs(const Array<TLE>& aTleArray)
{
    using ostk::physics::time::Duration;

    Array<Interval> intervals = Array<Interval>::Empty();
    intervals.reserve(aTleArray.getSize());

    if (aTleArray.getSize() == 1)
    {
        // Single TLE: interval spans far past to far future
        const Instant farPast = aTleArray[0].getEpoch() - epochBuffer_;
        const Instant farFuture = aTleArray[0].getEpoch() + epochBuffer_;
        intervals.add(Interval::Closed(farPast, farFuture));
        return intervals;
    }

    for (Size i = 0; i < aTleArray.getSize(); ++i)
    {
        const Instant start = [&]() -> Instant
        {
            if (i == 0)
            {
                // First TLE: start at far past
                return aTleArray[0].getEpoch() - epochBuffer_;
            }

            // Midpoint between previous and current epoch
            const Duration halfGap = Duration::Between(aTleArray[i - 1].getEpoch(), aTleArray[i].getEpoch()) / 2.0;
            return aTleArray[i - 1].getEpoch() + halfGap;
        }();

        const Instant end = [&]() -> Instant
        {
            if (i == aTleArray.getSize() - 1)
            {
                // Last TLE: end at far future
                return aTleArray[i].getEpoch() + epochBuffer_;
            }

            // Midpoint between current and next epoch
            const Duration halfGap = Duration::Between(aTleArray[i].getEpoch(), aTleArray[i + 1].getEpoch()) / 2.0;
            return aTleArray[i].getEpoch() + halfGap;
        }();

        // Use HalfOpenRight [start, end) for all except the last, which is Closed [start, end]
        if (i < aTleArray.getSize() - 1)
        {
            intervals.add(Interval::HalfOpenRight(start, end));
        }
        else
        {
            intervals.add(Interval::Closed(start, end));
        }
    }

    return intervals;
}

bool SGP4::operator==(const trajectory::Model& aModel) const
{
    const SGP4* aSGP4ModelPtr = dynamic_cast<const SGP4*>(&aModel);

    return (aSGP4ModelPtr != nullptr) && this->operator==(*aSGP4ModelPtr);
}

bool SGP4::operator!=(const trajectory::Model& aModel) const
{
    return !((*this) == aModel);
}

}  // namespace model
}  // namespace orbit
}  // namespace trajectory
}  // namespace astrodynamics
}  // namespace ostk
