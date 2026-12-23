/// Apache License 2.0

#include <OpenSpaceToolkit/Core/Error.hpp>
#include <OpenSpaceToolkit/Core/Utility.hpp>

#include <OpenSpaceToolkit/Astrodynamics/Trajectory/Model.hpp>

namespace ostk
{
namespace astrodynamics
{
namespace trajectory
{

Model::Model() {}

Model::~Model() {}

std::ostream& operator<<(std::ostream& anOutputStream, const Model& aModel)
{
    aModel.print(anOutputStream);

    return anOutputStream;
}

std::optional<Interval> Model::getContinuousIntervalAt([[maybe_unused]] const Instant& anInstant) const
{
    return std::nullopt;
}

Array<State> Model::calculateStatesAt(const Array<Instant>& anInstantArray) const
{
    Array<State> stateArray = Array<State>::Empty();

    stateArray.reserve(anInstantArray.getSize());

    for (const auto& instant : anInstantArray)
    {
        stateArray.add(this->calculateStateAt(instant));
    }

    return stateArray;
}

}  // namespace trajectory
}  // namespace astrodynamics
}  // namespace ostk
