/// Apache License 2.0

#ifndef __OpenSpaceToolkit_Astrodynamics_Trajectory_Orbit_Model_Composite__
#define __OpenSpaceToolkit_Astrodynamics_Trajectory_Orbit_Model_Composite__

#include <OpenSpaceToolkit/Core/Container/Array.hpp>
#include <OpenSpaceToolkit/Core/Container/Pair.hpp>
#include <OpenSpaceToolkit/Core/Type/Index.hpp>
#include <OpenSpaceToolkit/Core/Type/Real.hpp>
#include <OpenSpaceToolkit/Core/Type/Shared.hpp>

#include <OpenSpaceToolkit/Physics/Coordinate/Frame.hpp>
#include <OpenSpaceToolkit/Physics/Time/Instant.hpp>
#include <OpenSpaceToolkit/Physics/Time/Interval.hpp>

#include <OpenSpaceToolkit/Astrodynamics/Trajectory/Model.hpp>
#include <OpenSpaceToolkit/Astrodynamics/Trajectory/Orbit/Model.hpp>
#include <OpenSpaceToolkit/Astrodynamics/Trajectory/State.hpp>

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

using ostk::core::container::Array;
using ostk::core::container::Pair;
using ostk::core::type::Index;
using ostk::core::type::Real;
using ostk::core::type::Shared;

using ostk::physics::coordinate::Frame;
using ostk::physics::time::Instant;
using ostk::physics::time::Interval;

using ostk::astrodynamics::trajectory::State;

#define DEFAULT_COMPOSITE_ORBIT_INITIAL_REVOLUTION_NUMBER 1
#define DEFAULT_COMPOSITE_ORBIT_OUTPUT_FRAME Frame::GCRF()

/// @brief Composite orbit model.
///
/// @details Orbit model made of a sequence of arcs, each arc being an orbit model paired with the interval over which
/// it applies. Any orbit model can be used for an arc. Arcs can be provided in any order, do not need to be contiguous
/// and may overlap, but no two arcs can share the same start instant or the same end instant.
///
/// At a given instant, the state is the weighted average of the states calculated by the applicable arc models:
///     - If the instant falls within one arc, the state of that arc is used.
///     - If the instant falls within one or more arcs, these arcs are weighted equally.
///     - If the instant falls in a gap between two arcs, the closest arc on each side (left and right neighbors) is
///       used, and each is weighted linearly by its temporal proximity to the instant, the closer arc getting the
///       larger weight.
///     - If the instant is before the earliest arc or after the latest arc, the model of the closest arc is used on its
///       own.
///
/// @note Arcs can use heterogeneous orbit models, for instance a Kepler model for one arc and a Propagated model for
/// another.
///
/// @note The state at a given instant contains the coordinate subsets common to the states of all the arcs used at
/// that instant. For instance, the state in a gap between a Kepler arc (position and velocity) and a Propagated arc
/// with mass (position, velocity and mass) only contains position and velocity.
class Composite : public virtual trajectory::orbit::Model
{
   public:
    /// @brief Constructor.
    ///
    /// @code{.cpp}
    ///     const Kepler kepler = {coe, epoch, earth, Kepler::PerturbationType::None};
    ///     const Propagated propagated = {propagator, state};
    ///
    ///     Array<Pair<Shared<const orbit::Model>, Interval>> arcs = {
    ///         {std::make_shared<Kepler>(kepler), firstInterval},
    ///         {std::make_shared<Propagated>(propagated), secondInterval},
    ///     };
    ///     Composite composite = {epoch, arcs};
    /// @endcode
    ///
    /// @param anEpoch The epoch of the composite orbit model.
    /// @param aModelWithIntervalArray An array of pairs, each containing an orbit model and the interval over which it
    /// applies. Must not be empty.
    /// @param anInitialRevolutionNumber The revolution number at epoch. Defaults to 1.
    /// @param anOutputFrameSPtr The frame in which states are averaged and expressed. Defaults to GCRF.
    Composite(
        const Instant& anEpoch,
        const Array<Pair<Shared<const trajectory::orbit::Model>, Interval>>& aModelWithIntervalArray,
        int anInitialRevolutionNumber = DEFAULT_COMPOSITE_ORBIT_INITIAL_REVOLUTION_NUMBER,
        const Shared<const Frame>& anOutputFrameSPtr = DEFAULT_COMPOSITE_ORBIT_OUTPUT_FRAME
    );

    /// @brief Clone the composite orbit model.
    ///
    /// @return A pointer to a cloned composite orbit model.
    virtual Composite* clone() const override;

    /// @brief Equal to operator.
    ///
    /// @param aCompositeModel A composite orbit model to compare against.
    /// @return True if the models are equal.
    bool operator==(const Composite& aCompositeModel) const;

    /// @brief Not equal to operator.
    ///
    /// @param aCompositeModel A composite orbit model to compare against.
    /// @return True if the models are not equal.
    bool operator!=(const Composite& aCompositeModel) const;

    /// @brief Get the orbit models with their corresponding intervals.
    ///
    /// @code{.cpp}
    ///     Composite composite = {epoch, arcs};
    ///     auto modelsWithIntervals = composite.getModelsWithIntervals();
    /// @endcode
    ///
    /// @return An array of pairs, each containing an orbit model and its interval.
    Array<Pair<Shared<const trajectory::orbit::Model>, Interval>> getModelsWithIntervals() const;

    /// @brief Get the output frame.
    ///
    /// @return The frame in which states are averaged and expressed.
    Shared<const Frame> getOutputFrame() const;

    /// @brief Get the epoch of the composite orbit model.
    ///
    /// @return The epoch instant.
    virtual Instant getEpoch() const override;

    /// @brief Get the revolution number at epoch.
    ///
    /// @return The revolution number at epoch.
    virtual int getRevolutionNumberAtEpoch() const override;

    /// @brief Calculate the state at a given instant as the weighted average of the applicable arc model states.
    ///
    /// @code{.cpp}
    ///     Composite composite = {epoch, arcs};
    ///     State state = composite.calculateStateAt(Instant::Now());
    /// @endcode
    ///
    /// @param anInstant An instant at which to calculate the state.
    /// @return The state at the given instant, expressed in the output frame.
    virtual State calculateStateAt(const Instant& anInstant) const override;

    /// @brief Print the composite orbit model to an output stream.
    ///
    /// @param anOutputStream An output stream.
    /// @param displayDecorator If true, display a decorator around the output.
    virtual void print(std::ostream& anOutputStream, bool displayDecorator = true) const override;

   protected:
    virtual bool operator==(const trajectory::Model& aModel) const override;

    virtual bool operator!=(const trajectory::Model& aModel) const override;

   private:
    Instant epoch_;
    Array<Pair<Shared<const trajectory::orbit::Model>, Interval>> modelsWithIntervals_;
    int initialRevolutionNumber_;
    Shared<const Frame> outputFrameSPtr_;

    /// @brief Calculate the weight of each applicable arc at a given instant.
    ///
    /// @param anInstant An instant.
    /// @return An array of pairs, each containing the index of an applicable arc and its weight. The weights sum to
    /// 1.0.
    Array<Pair<Index, Real>> calculateWeightsAt(const Instant& anInstant) const;
};

}  // namespace model
}  // namespace orbit
}  // namespace trajectory
}  // namespace astrodynamics
}  // namespace ostk

#endif
