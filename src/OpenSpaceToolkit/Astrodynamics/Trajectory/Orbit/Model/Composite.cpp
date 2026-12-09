/// Apache License 2.0

#include <algorithm>
#include <optional>

#include <OpenSpaceToolkit/Core/Error.hpp>
#include <OpenSpaceToolkit/Core/Type/String.hpp>
#include <OpenSpaceToolkit/Core/Utility.hpp>

#include <OpenSpaceToolkit/Mathematics/Object/Vector.hpp>

#include <OpenSpaceToolkit/Physics/Time/Duration.hpp>

#include <OpenSpaceToolkit/Astrodynamics/Trajectory/Orbit/Model/Composite.hpp>
#include <OpenSpaceToolkit/Astrodynamics/Trajectory/State/CoordinateSubset.hpp>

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

using ostk::astrodynamics::trajectory::state::CoordinateSubset;

Composite::Composite(
    const Instant& anEpoch,
    const Array<Pair<Shared<const trajectory::orbit::Model>, Interval>>& aModelWithIntervalArray,
    int anInitialRevolutionNumber,
    const Shared<const Frame>& anOutputFrameSPtr
)
    : trajectory::orbit::Model(),
      epoch_(anEpoch),
      modelsWithIntervals_(aModelWithIntervalArray),
      initialRevolutionNumber_(anInitialRevolutionNumber),
      outputFrameSPtr_(anOutputFrameSPtr)
{
    if (modelsWithIntervals_.isEmpty())
    {
        throw ostk::core::error::RuntimeError("Composite orbit model requires at least one arc.");
    }

    if (outputFrameSPtr_ == nullptr)
    {
        throw ostk::core::error::runtime::Undefined("Output frame");
    }

    for (Index i = 0; i < modelsWithIntervals_.getSize(); ++i)
    {
        const auto& [model, interval] = modelsWithIntervals_[i];

        if (model == nullptr)
        {
            throw ostk::core::error::RuntimeError(String::Format("Model of arc {} cannot be null.", i));
        }

        for (Index j = 0; j < i; ++j)
        {
            const Interval& previousInterval = modelsWithIntervals_[j].second;

            if (previousInterval.getStart() == interval.getStart())
            {
                throw ostk::core::error::RuntimeError(String::Format(
                    "Arcs {} and {} have the same start instant: {}.", j, i, interval.getStart().toString()
                ));
            }

            if (previousInterval.getEnd() == interval.getEnd())
            {
                throw ostk::core::error::RuntimeError(
                    String::Format("Arcs {} and {} have the same end instant: {}.", j, i, interval.getEnd().toString())
                );
            }
        }
    }
}

Composite* Composite::clone() const
{
    return new Composite(*this);
}

bool Composite::operator==(const Composite& aCompositeModel) const
{
    if ((epoch_ != aCompositeModel.epoch_) || (initialRevolutionNumber_ != aCompositeModel.initialRevolutionNumber_) ||
        (*outputFrameSPtr_ != *aCompositeModel.outputFrameSPtr_) ||
        (modelsWithIntervals_.getSize() != aCompositeModel.modelsWithIntervals_.getSize()))
    {
        return false;
    }

    for (Index i = 0; i < modelsWithIntervals_.getSize(); ++i)
    {
        const auto& [model, interval] = modelsWithIntervals_[i];
        const auto& [otherModel, otherInterval] = aCompositeModel.modelsWithIntervals_[i];

        if ((interval != otherInterval) || (*model != *otherModel))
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
    return modelsWithIntervals_;
}

Shared<const Frame> Composite::getOutputFrame() const
{
    return outputFrameSPtr_;
}

Instant Composite::getEpoch() const
{
    return epoch_;
}

int Composite::getRevolutionNumberAtEpoch() const
{
    return initialRevolutionNumber_;
}

State Composite::calculateStateAt(const Instant& anInstant) const
{
    const Array<Pair<Index, Real>> weights = this->calculateWeightsAt(anInstant);

    // Early exit when there is only one applicable arc

    if (weights.getSize() == 1)
    {
        return modelsWithIntervals_[weights[0].first].first->calculateStateAt(anInstant).inFrame(outputFrameSPtr_);
    }

    // States of the applicable arc models, expressed in the output frame

    Array<State> states = Array<State>::Empty();
    states.reserve(weights.getSize());

    for (const auto& [arcIndex, weight] : weights)
    {
        states.add(modelsWithIntervals_[arcIndex].first->calculateStateAt(anInstant).inFrame(outputFrameSPtr_));
    }

    // Coordinate subsets common to all states, in the order of the first state

    Array<Shared<const CoordinateSubset>> coordinateSubsets = Array<Shared<const CoordinateSubset>>::Empty();
    Size coordinatesSize = 0;

    for (const Shared<const CoordinateSubset>& coordinateSubsetSPtr : states.accessFirst().getCoordinateSubsets())
    {
        const bool isCommon = std::all_of(
            states.begin(),
            states.end(),
            [&coordinateSubsetSPtr](const State& aState) -> bool
            {
                return aState.hasSubset(coordinateSubsetSPtr);
            }
        );

        if (isCommon)
        {
            coordinateSubsets.add(coordinateSubsetSPtr);
            coordinatesSize += coordinateSubsetSPtr->getSize();
        }
    }

    // Weighted average of the coordinates

    VectorXd coordinates = VectorXd::Zero(coordinatesSize);

    for (Index i = 0; i < states.getSize(); ++i)
    {
        coordinates += static_cast<double>(weights[i].second) * states[i].extractCoordinates(coordinateSubsets);
    }

    return {anInstant, coordinates, outputFrameSPtr_, coordinateSubsets};
}

void Composite::print(std::ostream& anOutputStream, bool displayDecorator) const
{
    displayDecorator ? ostk::core::utils::Print::Header(anOutputStream, "Composite") : void();

    ostk::core::utils::Print::Line(anOutputStream) << "Epoch:" << epoch_.toString();
    ostk::core::utils::Print::Line(anOutputStream) << "Revolution number at epoch:" << initialRevolutionNumber_;
    ostk::core::utils::Print::Line(anOutputStream) << "Output frame:" << outputFrameSPtr_->getName();

    for (Index i = 0; i < modelsWithIntervals_.getSize(); ++i)
    {
        const auto& [model, interval] = modelsWithIntervals_[i];

        ostk::core::utils::Print::Separator(anOutputStream, String::Format("Arc {}", i));

        ostk::core::utils::Print::Line(anOutputStream) << "Interval:" << interval.toString();

        model->print(anOutputStream, false);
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

Array<Pair<Index, Real>> Composite::calculateWeightsAt(const Instant& anInstant) const
{
    // Arcs containing the instant are weighted equally

    Array<Index> containingArcIndices = Array<Index>::Empty();

    for (Index i = 0; i < modelsWithIntervals_.getSize(); ++i)
    {
        if (modelsWithIntervals_[i].second.contains(anInstant))
        {
            containingArcIndices.add(i);
        }
    }

    if (!containingArcIndices.isEmpty())
    {
        const Real weight = 1.0 / static_cast<double>(containingArcIndices.getSize());

        Array<Pair<Index, Real>> weights = Array<Pair<Index, Real>>::Empty();

        for (const Index arcIndex : containingArcIndices)
        {
            weights.add(Pair<Index, Real>(arcIndex, weight));
        }

        return weights;
    }

    // Otherwise, find the closest arc ending before the instant (left neighbor) and the closest arc starting after the
    // instant (right neighbor)

    std::optional<Index> leftNeighborIndex = std::nullopt;
    std::optional<Index> rightNeighborIndex = std::nullopt;
    Duration distanceToLeftNeighbor = Duration::Zero();
    Duration distanceToRightNeighbor = Duration::Zero();

    for (Index i = 0; i < modelsWithIntervals_.getSize(); ++i)
    {
        const Interval& interval = modelsWithIntervals_[i].second;

        if (interval.getEnd() <= anInstant)
        {
            const Duration distance = anInstant - interval.getEnd();

            if (!leftNeighborIndex.has_value() || (distance < distanceToLeftNeighbor))
            {
                leftNeighborIndex = i;
                distanceToLeftNeighbor = distance;
            }
        }
        else if (interval.getStart() >= anInstant)
        {
            const Duration distance = interval.getStart() - anInstant;

            if (!rightNeighborIndex.has_value() || (distance < distanceToRightNeighbor))
            {
                rightNeighborIndex = i;
                distanceToRightNeighbor = distance;
            }
        }
    }

    // Instant is before the first arc
    if (!leftNeighborIndex.has_value())
    {
        return {Pair<Index, Real>(rightNeighborIndex.value(), 1.0)};
    }

    // Instant is after the last arc
    if (!rightNeighborIndex.has_value())
    {
        return {Pair<Index, Real>(leftNeighborIndex.value(), 1.0)};
    }

    // Instant is in a gap between two arcs: the closer arc gets the larger weight

    const double leftDistanceInSeconds = distanceToLeftNeighbor.inSeconds();
    const double rightDistanceInSeconds = distanceToRightNeighbor.inSeconds();
    const double totalDistanceInSeconds = leftDistanceInSeconds + rightDistanceInSeconds;

    return {
        Pair<Index, Real>(leftNeighborIndex.value(), rightDistanceInSeconds / totalDistanceInSeconds),
        Pair<Index, Real>(rightNeighborIndex.value(), leftDistanceInSeconds / totalDistanceInSeconds),
    };
}

}  // namespace model
}  // namespace orbit
}  // namespace trajectory
}  // namespace astrodynamics
}  // namespace ostk
