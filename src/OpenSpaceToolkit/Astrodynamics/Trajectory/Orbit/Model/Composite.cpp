/// Apache License 2.0

#include <OpenSpaceToolkit/Core/Error.hpp>
#include <OpenSpaceToolkit/Core/Type/String.hpp>
#include <OpenSpaceToolkit/Core/Utility.hpp>

#include <OpenSpaceToolkit/Mathematics/Object/Vector.hpp>

#include <OpenSpaceToolkit/Physics/Time/Duration.hpp>

#include <OpenSpaceToolkit/Astrodynamics/Trajectory/Orbit/Model/Composite.hpp>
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

using ostk::core::type::String;

using ostk::mathematics::object::VectorXd;

using ostk::physics::time::Duration;

Composite::Composite(
    const Array<Pair<Shared<const trajectory::orbit::Model>, Interval>>& aModelSPtrAndIntervalArray,
    const Array<Shared<const CoordinateSubset>>& aCoordinateSubsetArray,
    bool allowExtrapolation,
    const Shared<const Frame>& anOutputFrameSPtr,
    const std::optional<Pair<Instant, int>>& anEpochAndRevolutionNumber
)
    : trajectory::orbit::Model(),
      modelSPtrAndIntervalArray_(aModelSPtrAndIntervalArray),
      stateBuilder_(anOutputFrameSPtr, aCoordinateSubsetArray),
      allowExtrapolation_(allowExtrapolation),
      epochAndRevolutionNumber_(anEpochAndRevolutionNumber)
{
    if (modelSPtrAndIntervalArray_.isEmpty())
    {
        throw ostk::core::error::RuntimeError("Composite orbit model requires at least one arc.");
    }

    for (Index i = 0; i < modelSPtrAndIntervalArray_.getSize(); ++i)
    {
        const auto& [modelSPtr, interval] = modelSPtrAndIntervalArray_[i];

        if (modelSPtr == nullptr)
        {
            throw ostk::core::error::RuntimeError(String::Format("Model of arc {} cannot be null.", i));
        }
    }
}

Composite* Composite::clone() const
{
    return new Composite(*this);
}

bool Composite::operator==(const Composite& aCompositeModel) const
{
    if ((allowExtrapolation_ != aCompositeModel.allowExtrapolation_) ||
        (epochAndRevolutionNumber_ != aCompositeModel.epochAndRevolutionNumber_) ||
        (stateBuilder_ != aCompositeModel.stateBuilder_) ||
        (modelSPtrAndIntervalArray_.getSize() != aCompositeModel.modelSPtrAndIntervalArray_.getSize()))
    {
        return false;
    }

    for (Index i = 0; i < modelSPtrAndIntervalArray_.getSize(); ++i)
    {
        const auto& [modelSPtr, interval] = modelSPtrAndIntervalArray_[i];
        const auto& [otherModelSPtr, otherInterval] = aCompositeModel.modelSPtrAndIntervalArray_[i];

        if ((interval != otherInterval) || (*modelSPtr != *otherModelSPtr))
        {
            return false;
        }
    }

    return true;
}

bool Composite::operator!=(const Composite& aCompositeModel) const
{
    return !((*this) == aCompositeModel);
}

Array<Pair<Shared<const trajectory::orbit::Model>, Interval>> Composite::getModelsWithIntervals() const
{
    return modelSPtrAndIntervalArray_;
}

Array<Shared<const CoordinateSubset>> Composite::getCoordinateSubsets() const
{
    return stateBuilder_.getCoordinateSubsets();
}

bool Composite::getAllowExtrapolation() const
{
    return allowExtrapolation_;
}

Shared<const Frame> Composite::getOutputFrame() const
{
    return stateBuilder_.getFrame();
}

Instant Composite::getEpoch() const
{
    if (epochAndRevolutionNumber_.has_value())
    {
        return epochAndRevolutionNumber_->first;
    }

    if (modelSPtrAndIntervalArray_.getSize() > 1)
    {
        throw ostk::core::error::RuntimeError(
            "Multiple arcs exist in the composite model and no epoch was given. Cannot get epoch."
        );
    }

    return modelSPtrAndIntervalArray_[0].first->getEpoch();
}

int Composite::getRevolutionNumberAtEpoch() const
{
    if (epochAndRevolutionNumber_.has_value())
    {
        return epochAndRevolutionNumber_->second;
    }

    if (modelSPtrAndIntervalArray_.getSize() > 1)
    {
        throw ostk::core::error::RuntimeError(
            "Multiple arcs exist in the composite model and no revolution number at epoch was given. Cannot get "
            "revolution number at epoch."
        );
    }

    return modelSPtrAndIntervalArray_[0].first->getRevolutionNumberAtEpoch();
}

State Composite::calculateStateAt(const Instant& anInstant) const
{
    const Array<Pair<Index, double>> weights = this->calculateNonZeroWeightsAt(anInstant);

    // Early exit when there is only one applicable arc

    if (weights.getSize() == 1)
    {
        return stateBuilder_.reduce(modelSPtrAndIntervalArray_[weights[0].first].first->calculateStateAt(anInstant));
    }

    // Weighted average of the applicable arc model states, reduced to the coordinate subsets of the composite and
    // expressed in the output frame (no weights are ever 0.0, see 'calculateNonZeroWeightsAt')

    VectorXd coordinates = VectorXd::Zero(stateBuilder_.getSize());

    for (const auto& [arcIndex, weight] : weights)
    {
        const State state = modelSPtrAndIntervalArray_[arcIndex].first->calculateStateAt(anInstant);

        coordinates += weight * stateBuilder_.reduce(state).getCoordinates();
    }

    return stateBuilder_.build(anInstant, coordinates);
}

Array<State> Composite::calculateStatesAt(const Array<Instant>& anInstantArray) const
{
    if (anInstantArray.isEmpty())
    {
        return Array<State>::Empty();
    }

    // For each arc, the instants at which it is used (as indices into the instant array) and their weights

    Array<Array<Pair<Index, double>>> instantIndicesAndWeightsPerArc(
        modelSPtrAndIntervalArray_.getSize(), Array<Pair<Index, double>>::Empty()
    );

    for (Index instantIndex = 0; instantIndex < anInstantArray.getSize(); ++instantIndex)
    {
        for (const auto& [arcIndex, weight] : this->calculateNonZeroWeightsAt(anInstantArray[instantIndex]))
        {
            instantIndicesAndWeightsPerArc[arcIndex].add({instantIndex, weight});
        }
    }

    // Weighted sum of the arc model states, each arc model being called once with all of its instants, in the order
    // they were provided (no weights are ever 0.0, see 'calculateNonZeroWeightsAt')

    Array<VectorXd> coordinatesArray(anInstantArray.getSize(), VectorXd::Zero(stateBuilder_.getSize()));

    for (Index arcIndex = 0; arcIndex < modelSPtrAndIntervalArray_.getSize(); ++arcIndex)
    {
        const Array<Pair<Index, double>>& instantIndicesAndWeights = instantIndicesAndWeightsPerArc[arcIndex];

        if (instantIndicesAndWeights.isEmpty())
        {
            continue;
        }

        Array<Instant> arcInstants = Array<Instant>::Empty();
        arcInstants.reserve(instantIndicesAndWeights.getSize());

        for (const auto& [instantIndex, weight] : instantIndicesAndWeights)
        {
            arcInstants.add(anInstantArray[instantIndex]);
        }

        const Array<State> arcStates = modelSPtrAndIntervalArray_[arcIndex].first->calculateStatesAt(arcInstants);

        for (Index k = 0; k < instantIndicesAndWeights.getSize(); ++k)
        {
            const auto& [instantIndex, weight] = instantIndicesAndWeights[k];

            coordinatesArray[instantIndex] += weight * stateBuilder_.reduce(arcStates[k]).getCoordinates();
        }
    }

    Array<State> states = Array<State>::Empty();
    states.reserve(anInstantArray.getSize());

    for (Index instantIndex = 0; instantIndex < anInstantArray.getSize(); ++instantIndex)
    {
        states.add(stateBuilder_.build(anInstantArray[instantIndex], coordinatesArray[instantIndex]));
    }

    return states;
}

std::optional<Interval> Composite::getContinuousIntervalAt(const Instant& anInstant) const
{
    Array<Interval> intervals = Array<Interval>::Empty();
    bool isWithinArc = false;

    for (const auto& [modelSPtr, interval] : modelSPtrAndIntervalArray_)
    {
        intervals.add(interval);
        isWithinArc = isWithinArc || interval.contains(anInstant);
    }

    if (!isWithinArc && !allowExtrapolation_)
    {
        return utility::GetClosestInterval(anInstant, intervals);
    }

    // The arcs used at the instant either contain it, touch it (it is one of their bounds, which they do not contain),
    // or are the neighbors that are extrapolated at the instant.

    Interval continuousInterval =
        Interval::Closed(anInstant - utility::UnboundedExtent, anInstant + utility::UnboundedExtent);

    Array<bool> isArcUsed(intervals.getSize(), false);
    bool isTouchingEnd = false;
    bool isTouchingStart = false;

    for (const auto& [arcIndex, weight] : this->calculateNonZeroWeightsAt(anInstant))
    {
        isArcUsed[arcIndex] = true;

        if (!isWithinArc)
        {
            isTouchingEnd = isTouchingEnd || (intervals[arcIndex].getEnd() == anInstant);
            isTouchingStart = isTouchingStart || (intervals[arcIndex].getStart() == anInstant);
        }
    }

    if (isTouchingEnd && isTouchingStart)
    {
        // Between contiguous open arcs: the instant is the only one at which both sides are averaged
        return Interval::Closed(anInstant, anInstant);
    }

    Array<Interval> excludedIntervals = Array<Interval>::Empty();

    for (Index arcIndex = 0; arcIndex < intervals.getSize(); ++arcIndex)
    {
        const Interval& interval = intervals[arcIndex];

        if (!isArcUsed[arcIndex] || !(isWithinArc || isTouchingEnd || isTouchingStart))
        {
            excludedIntervals.add(interval);
            continue;
        }

        // The state is that of the arc model at a bound that is touched: it is continuous with the arc

        const bool containsStart = isTouchingStart || interval.contains(interval.getStart());
        const bool containsEnd = isTouchingEnd || interval.contains(interval.getEnd());

        const Interval::Type intervalType = containsStart
                                              ? (containsEnd ? Interval::Type::Closed : Interval::Type::HalfOpenRight)
                                              : (containsEnd ? Interval::Type::HalfOpenLeft : Interval::Type::Open);

        continuousInterval =
            continuousInterval.getIntersectionWith(Interval(interval.getStart(), interval.getEnd(), intervalType))
                .value();
    }

    std::optional<Interval> result = utility::ExcludeIntervals(anInstant, continuousInterval, excludedIntervals);

    for (Index arcIndex = 0; arcIndex < intervals.getSize(); ++arcIndex)
    {
        if (isArcUsed[arcIndex])
        {
            result = utility::IntersectContinuousIntervals(
                anInstant, result, modelSPtrAndIntervalArray_[arcIndex].first->getContinuousIntervalAt(anInstant)
            );
        }
    }

    return result;
}

void Composite::print(std::ostream& anOutputStream, bool displayDecorator) const
{
    displayDecorator ? ostk::core::utils::Print::Header(anOutputStream, "Composite") : void();

    // The epoch and revolution number at epoch are undefined if they were not given and cannot be taken from the arc
    // model: there are multiple arcs, or the model of the single arc cannot provide them (for instance a composite
    // model with multiple arcs)

    String epochString = "Undefined";
    String revolutionNumberAtEpochString = "Undefined";

    try
    {
        epochString = this->getEpoch().toString();
    }
    catch (const ostk::core::error::RuntimeError&)
    {
    }

    try
    {
        revolutionNumberAtEpochString = std::to_string(this->getRevolutionNumberAtEpoch());
    }
    catch (const ostk::core::error::RuntimeError&)
    {
    }

    ostk::core::utils::Print::Line(anOutputStream) << "Epoch:" << epochString;
    ostk::core::utils::Print::Line(anOutputStream)
        << "Allow extrapolation:" << (allowExtrapolation_ ? "True" : "False");
    ostk::core::utils::Print::Line(anOutputStream) << "Revolution number at epoch:" << revolutionNumberAtEpochString;
    ostk::core::utils::Print::Line(anOutputStream) << "Output frame:" << stateBuilder_.getFrame()->getName();

    ostk::core::utils::Print::Separator(anOutputStream, "Coordinate subsets");

    for (const Shared<const CoordinateSubset>& coordinateSubsetSPtr : stateBuilder_.getCoordinateSubsets())
    {
        ostk::core::utils::Print::Line(anOutputStream) << coordinateSubsetSPtr->getName();
    }

    for (Index i = 0; i < modelSPtrAndIntervalArray_.getSize(); ++i)
    {
        const auto& [modelSPtr, interval] = modelSPtrAndIntervalArray_[i];

        ostk::core::utils::Print::Separator(anOutputStream, String::Format("Arc {}", i));

        ostk::core::utils::Print::Line(anOutputStream) << "Interval:" << interval.toString();

        modelSPtr->print(anOutputStream, false);
    }

    displayDecorator ? ostk::core::utils::Print::Footer(anOutputStream) : void();
}

bool Composite::operator==(const trajectory::Model& aModel) const
{
    const Composite* compositeModelPtr = dynamic_cast<const Composite*>(&aModel);

    return (compositeModelPtr != nullptr) && this->operator==(*compositeModelPtr);
}

bool Composite::operator!=(const trajectory::Model& aModel) const
{
    return !((*this) == aModel);
}

Array<Pair<Index, double>> Composite::calculateNonZeroWeightsAt(const Instant& anInstant) const
{
    // Arcs containing the instant are weighted equally

    Array<Index> containingArcIndices = Array<Index>::Empty();

    for (Index i = 0; i < modelSPtrAndIntervalArray_.getSize(); ++i)
    {
        if (modelSPtrAndIntervalArray_[i].second.contains(anInstant))
        {
            containingArcIndices.add(i);
        }
    }

    if (!containingArcIndices.isEmpty())
    {
        const double weight = 1.0 / static_cast<double>(containingArcIndices.getSize());

        Array<Pair<Index, double>> weights = Array<Pair<Index, double>>::Empty();

        for (const Index arcIndex : containingArcIndices)
        {
            weights.add(Pair<Index, double>(arcIndex, weight));
        }

        return weights;
    }

    if (!allowExtrapolation_)
    {
        throw ostk::core::error::RuntimeError(String::Format(
            "Instant {} is not contained in any arc and extrapolation is not allowed.", anInstant.toString()
        ));
    }

    // Otherwise, find the closest arcs ending before the instant (left neighbors) and the closest arcs starting after
    // the instant (right neighbors). Arcs tied at the same distance are all neighbors.

    Array<Index> leftNeighborIndices = Array<Index>::Empty();
    Array<Index> rightNeighborIndices = Array<Index>::Empty();
    Duration distanceToLeftNeighbors = Duration::Zero();
    Duration distanceToRightNeighbors = Duration::Zero();

    for (Index i = 0; i < modelSPtrAndIntervalArray_.getSize(); ++i)
    {
        const Interval& interval = modelSPtrAndIntervalArray_[i].second;

        if (interval.getEnd() <= anInstant)
        {
            const Duration distance = anInstant - interval.getEnd();

            if (leftNeighborIndices.isEmpty() || (distance < distanceToLeftNeighbors))
            {
                leftNeighborIndices = {i};
                distanceToLeftNeighbors = distance;
            }
            else if (distance == distanceToLeftNeighbors)
            {
                leftNeighborIndices.add(i);
            }
        }
        else if (interval.getStart() >= anInstant)
        {
            const Duration distance = interval.getStart() - anInstant;

            if (rightNeighborIndices.isEmpty() || (distance < distanceToRightNeighbors))
            {
                rightNeighborIndices = {i};
                distanceToRightNeighbors = distance;
            }
            else if (distance == distanceToRightNeighbors)
            {
                rightNeighborIndices.add(i);
            }
        }
    }

    // The weight of each side is split equally between the arcs on that side

    double leftWeight = 0.0;
    double rightWeight = 0.0;

    if (leftNeighborIndices.isEmpty())
    {
        // Instant is before the first arcs
        rightWeight = 1.0;
    }
    else if (rightNeighborIndices.isEmpty())
    {
        // Instant is after the last arcs
        leftWeight = 1.0;
    }
    else if ((distanceToLeftNeighbors == Duration::Zero()) && (distanceToRightNeighbors == Duration::Zero()))
    {
        // Instant is on the bounds of both sides (e.g. between contiguous open intervals): both sides are weighted
        // equally
        leftWeight = 0.5;
        rightWeight = 0.5;
    }
    else
    {
        // Instant is in a gap between arcs: the closer side gets the larger weight

        const double leftDistanceInSeconds = distanceToLeftNeighbors.inSeconds();
        const double rightDistanceInSeconds = distanceToRightNeighbors.inSeconds();
        const double totalDistanceInSeconds = leftDistanceInSeconds + rightDistanceInSeconds;

        leftWeight = rightDistanceInSeconds / totalDistanceInSeconds;
        rightWeight = leftDistanceInSeconds / totalDistanceInSeconds;
    }

    Array<Pair<Index, double>> weights = Array<Pair<Index, double>>::Empty();

    if (leftWeight > 0.0)
    {
        for (const Index arcIndex : leftNeighborIndices)
        {
            weights.add(Pair<Index, double>(arcIndex, leftWeight / static_cast<double>(leftNeighborIndices.getSize())));
        }
    }

    if (rightWeight > 0.0)
    {
        for (const Index arcIndex : rightNeighborIndices)
        {
            weights.add(Pair<Index, double>(arcIndex, rightWeight / static_cast<double>(rightNeighborIndices.getSize()))
            );
        }
    }

    return weights;
}

}  // namespace model
}  // namespace orbit
}  // namespace trajectory
}  // namespace astrodynamics
}  // namespace ostk
