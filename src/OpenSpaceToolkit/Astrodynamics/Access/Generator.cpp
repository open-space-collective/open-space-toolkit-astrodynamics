/// Apache License 2.0

#include <chrono>
#include <cmath>
#include <optional>
#include <vector>

#include <OpenSpaceToolkit/Core/Container/Triple.hpp>

#include <OpenSpaceToolkit/Mathematics/Geometry/3D/Object/Point.hpp>
#include <OpenSpaceToolkit/Mathematics/Geometry/3D/Object/Segment.hpp>

#include <OpenSpaceToolkit/Physics/Coordinate/Spherical/LLA.hpp>
#include <OpenSpaceToolkit/Physics/Environment/Object/Celestial/Earth.hpp>

#include <OpenSpaceToolkit/Astrodynamics/Access/Generator.hpp>
#include <OpenSpaceToolkit/Astrodynamics/RootSolver.hpp>
#include <OpenSpaceToolkit/Astrodynamics/Solver/TemporalConditionSolver.hpp>

using ostk::core::container::Map;
using ostk::core::container::Triple;

using ostk::mathematics::geometry::d3::object::Point;
using ostk::mathematics::geometry::d3::object::Segment;
using ostk::mathematics::object::MatrixXd;
using ostk::mathematics::object::MatrixXi;
using ostk::mathematics::object::Vector2d;
using ostk::mathematics::object::Vector3d;
using ostk::mathematics::object::VectorXd;
using ostk::mathematics::object::VectorXi;
using ArrayXb = Eigen::Array<bool, Eigen::Dynamic, 1>;

using ostk::physics::coordinate::Frame;
using ostk::physics::coordinate::spherical::LLA;
using ostk::physics::environment::Object;
using ostk::physics::environment::object::celestial::Earth;

using ostk::astrodynamics::RootSolver;
using ostk::astrodynamics::solver::TemporalConditionSolver;

namespace ostk
{
namespace astrodynamics
{
namespace access
{

AccessTarget::Type AccessTarget::getType() const
{
    return type_;
}

const VisibilityCriterion& AccessTarget::getVisibilityCriterion() const
{
    return visibilityCriterion_;
}

const Trajectory& AccessTarget::getTrajectory() const
{
    return trajectory_;
}

Position AccessTarget::getPosition(const Shared<const Celestial>& aCelestialSPtr) const
{
    if (type_ != Type::Fixed)
    {
        throw ostk::core::error::RuntimeError("Position is only defined for fixed targets.");
    }

    return trajectory_.getStateAt(Instant::J2000()).inFrame(aCelestialSPtr->getFrame()).getPosition();
}

LLA AccessTarget::getLLA(const Shared<const Celestial>& aCelestialSPtr) const
{
    return LLA::Cartesian(
        getPosition(aCelestialSPtr).getCoordinates(),
        aCelestialSPtr->getEquatorialRadius(),
        aCelestialSPtr->getFlattening()
    );
}

Matrix3d AccessTarget::computeR_SEZ_ECEF(const Shared<const Celestial>& aCelestialSPtr) const
{
    const LLA lla = this->getLLA(aCelestialSPtr);

    // TBM: Move this to OSTk physics as a utility function
    const double sinLat = std::sin(lla.getLatitude().inRadians());
    const double cosLat = std::cos(lla.getLatitude().inRadians());
    const double sinLon = std::sin(lla.getLongitude().inRadians());
    const double cosLon = std::cos(lla.getLongitude().inRadians());

    Matrix3d SEZRotation;
    SEZRotation << sinLat * cosLon, sinLat * sinLon, -cosLat, -sinLon, cosLon, 0.0, cosLat * cosLon, cosLat * sinLon,
        sinLat;

    return SEZRotation;
}

AccessTarget AccessTarget::FromLLA(
    const VisibilityCriterion& aVisibilityCriterion, const LLA& anLLA, const Shared<const Celestial>& aCelestialSPtr
)
{
    return AccessTarget(
        AccessTarget::Type::Fixed,
        aVisibilityCriterion,
        Trajectory::Position(Position::Meters(
            anLLA.toCartesian(aCelestialSPtr->getEquatorialRadius(), aCelestialSPtr->getFlattening()),
            aCelestialSPtr->getFrame()
        ))
    );
}

AccessTarget AccessTarget::FromPosition(const VisibilityCriterion& aVisibilityCriterion, const Position& aPosition)
{
    return AccessTarget(AccessTarget::Type::Fixed, aVisibilityCriterion, Trajectory::Position(aPosition));
}

AccessTarget AccessTarget::FromTrajectory(
    const VisibilityCriterion& aVisibilityCriterion, const Trajectory& aTrajectory
)
{
    return AccessTarget(AccessTarget::Type::Trajectory, aVisibilityCriterion, aTrajectory);
}

AccessTarget::AccessTarget(
    const AccessTarget::Type& aType, const VisibilityCriterion& aVisibilityCriterion, const Trajectory& aTrajectory
)
    : type_(aType),
      visibilityCriterion_(aVisibilityCriterion),
      trajectory_(aTrajectory)
{
}

Generator::Generator(
    const Environment& anEnvironment,
    const Duration& aStep,
    const Duration& aTolerance,
    const std::function<bool(const Access&)>& anAccessFilter,
    const std::function<bool(const State&, const State&)>& aStateFilter
)
    : environment_(anEnvironment),
      step_(aStep),
      tolerance_(aTolerance),
      accessFilter_(anAccessFilter),
      stateFilter_(aStateFilter)
{
    if (!anEnvironment.hasCentralCelestialObject())
    {
        std::cerr << "Warning: Environment must have a central celestial object for Access Generator." << std::endl;

        if (anEnvironment.getCelestialObjectWithName("Earth") == nullptr)
        {
            throw ostk::core::error::RuntimeError(
                "Environment must have an Earth celestial object for Access Generator."
            );
        }
    }
}

const Duration& Generator::getStep() const
{
    return this->step_;
}

const Duration& Generator::getTolerance() const
{
    return this->tolerance_;
}

const std::function<bool(const Access&)>& Generator::getAccessFilter() const
{
    return this->accessFilter_;
}

const std::function<bool(const State&, const State&)>& Generator::getStateFilter() const
{
    return this->stateFilter_;
}

std::function<bool(const Instant&)> Generator::getConditionFunction(
    const AccessTarget& anAccessTarget, const Trajectory& aToTrajectory
) const
{
    // TBR: Deprecate the Earth fallback in a future release
    const Shared<const Celestial> celestialSPtr = this->environment_.hasCentralCelestialObject()
                                                    ? this->environment_.getCentralCelestialObject()
                                                    : this->environment_.getCelestialObjectWithName("Earth");
    const std::function<bool(const State&, const State&)> stateFilter = this->stateFilter_;

    return [&anAccessTarget, &aToTrajectory, celestialSPtr, stateFilter](const Instant& anInstant) -> bool
    {
        const State fromState = anAccessTarget.getTrajectory().getStateAt(anInstant);
        const State toState = aToTrajectory.getStateAt(anInstant);

        if (stateFilter && (!stateFilter(fromState, toState)))
        {
            return false;
        }

        const Position fromPosition = fromState.getPosition();
        const Position toPosition = toState.getPosition();

        const Position fromPosition_ITRF = fromPosition.inFrame(celestialSPtr->getFrame(), anInstant);
        const Position toPosition_ITRF = toPosition.inFrame(celestialSPtr->getFrame(), anInstant);

        const VisibilityCriterion& visibilityCriterion = anAccessTarget.getVisibilityCriterion();

        if (visibilityCriterion.is<VisibilityCriterion::LineOfSight>())
        {
            return visibilityCriterion.as<VisibilityCriterion::LineOfSight>().value().isSatisfied(
                anInstant, fromPosition_ITRF.getCoordinates(), toPosition_ITRF.getCoordinates()
            );
        }

        const AER aer = Generator::CalculateAer(anInstant, fromPosition, toPosition, celestialSPtr);

        if (visibilityCriterion.is<VisibilityCriterion::AERMask>())
        {
            return visibilityCriterion.as<VisibilityCriterion::AERMask>().value().isSatisfied(aer);
        }

        if (visibilityCriterion.is<VisibilityCriterion::AERInterval>())
        {
            return visibilityCriterion.as<VisibilityCriterion::AERInterval>().value().isSatisfied(aer);
        }

        if (visibilityCriterion.is<VisibilityCriterion::ElevationInterval>())
        {
            return visibilityCriterion.as<VisibilityCriterion::ElevationInterval>().value().isSatisfied(
                aer.getElevation()
            );
        }

        return false;
    };
}

Array<Access> Generator::computeAccesses(
    const physics::time::Interval& anInterval,
    const AccessTarget& anAccessTarget,
    const Trajectory& aToTrajectory,
    const bool& coarse
) const
{
    if (anAccessTarget.getType() == AccessTarget::Type::Trajectory)
    {
        if (coarse)
        {
            throw ostk::core::error::RuntimeError("Coarse mode is not supported for trajectory targets.");
        }

        return this->computeAccessesForTrajectoryTarget(anInterval, anAccessTarget, aToTrajectory);
    }

    return this->computeAccessesForFixedTargets(
        anInterval, Array<AccessTarget> {anAccessTarget}, aToTrajectory, coarse
    )[0];
}

Array<Array<Access>> Generator::computeAccesses(
    const physics::time::Interval& anInterval,
    const Array<AccessTarget>& someAccessTargets,
    const Trajectory& aToTrajectory,
    const bool& coarse
) const
{
    if (someAccessTargets.isEmpty())
    {
        throw ostk::core::error::runtime::Undefined("Access targets");
    }

    if (std::all_of(
            someAccessTargets.begin(),
            someAccessTargets.end(),
            [](const auto& accessTarget)
            {
                return accessTarget.getType() == AccessTarget::Type::Trajectory;
            }
        ))
    {
        if (coarse)
        {
            throw ostk::core::error::RuntimeError("Coarse mode is not supported for trajectory targets.");
        }

        Array<Array<Access>> accessesPerTarget;
        accessesPerTarget.reserve(someAccessTargets.getSize());

        for (const auto& accessTarget : someAccessTargets)
        {
            accessesPerTarget.add(this->computeAccessesForTrajectoryTarget(anInterval, accessTarget, aToTrajectory));
        }

        return accessesPerTarget;
    }

    if (std::all_of(
            someAccessTargets.begin(),
            someAccessTargets.end(),
            [](const auto& accessTarget)
            {
                return accessTarget.getType() == AccessTarget::Type::Fixed;
            }
        ))
    {
        return this->computeAccessesForFixedTargets(anInterval, someAccessTargets, aToTrajectory, coarse);
    }

    throw ostk::core::error::RuntimeError("All targets must be of same type.");

    return {};
}

void Generator::setStep(const Duration& aStep)
{
    this->step_ = aStep;
}

void Generator::setTolerance(const Duration& aTolerance)
{
    this->tolerance_ = aTolerance;
}

void Generator::setAccessFilter(const std::function<bool(const Access&)>& anAccessFilter)
{
    this->accessFilter_ = anAccessFilter;
}

void Generator::setStateFilter(const std::function<bool(const State&, const State&)>& aStateFilter)
{
    this->stateFilter_ = aStateFilter;
}

Array<Access> Generator::computeAccessesForTrajectoryTarget(
    const physics::time::Interval& anInterval, const AccessTarget& anAccessTarget, const Trajectory& aToTrajectory
) const
{
    const TemporalConditionSolver temporalConditionSolver = {this->step_, this->tolerance_};

    const Array<physics::time::Interval> accessIntervals =
        temporalConditionSolver.solve(this->getConditionFunction(anAccessTarget, aToTrajectory), anInterval);

    const Trajectory& fromTrajectory = anAccessTarget.getTrajectory();

    return generateAccessesFromIntervals(accessIntervals, anInterval, fromTrajectory, aToTrajectory);
}

Array<Array<Access>> Generator::computeAccessesForFixedTargets(
    const physics::time::Interval& anInterval,
    const Array<AccessTarget>& someAccessTargets,
    const Trajectory& aToTrajectory,
    const bool& coarse
) const
{
    const Shared<const Celestial> celestialSPtr = this->environment_.hasCentralCelestialObject()
                                                    ? this->environment_.getCentralCelestialObject()
                                                    : this->environment_.getCelestialObjectWithName("Earth");

    // create a stacked matrix of SEZ rotations for all access targets

    const Index targetCount = someAccessTargets.getSize();
    Eigen::Matrix<double, Eigen::Dynamic, Eigen::Dynamic, Eigen::RowMajor> SEZRotations(3, 3 * targetCount);

    const Shared<const Celestial> earthSPtr = this->environment_.getCelestialObjectWithName("Earth");

    for (Index i = 0; i < targetCount; ++i)
    {
        SEZRotations.block<3, 3>(0, 3 * i) = someAccessTargets[i].computeR_SEZ_ECEF(earthSPtr);
    }

    // create a stacked matrix of ITRF positions for all access targets

    MatrixXd fromPositionCoordinates_ITRF = MatrixXd::Zero(3, targetCount);

    for (Index i = 0; i < targetCount; ++i)
    {
        fromPositionCoordinates_ITRF.col(i) = someAccessTargets[i].getPosition(celestialSPtr).getCoordinates();
    }

    const bool allAccessTargetsHaveMasks = std::all_of(
        someAccessTargets.begin(),
        someAccessTargets.end(),
        [](const auto& accessTarget)
        {
            return accessTarget.getVisibilityCriterion().template is<VisibilityCriterion::AERMask>();
        }
    );
    const bool allAccessTargetsHaveAERIntervals = std::all_of(
        someAccessTargets.begin(),
        someAccessTargets.end(),
        [](const auto& accessTarget)
        {
            return accessTarget.getVisibilityCriterion().template is<VisibilityCriterion::AERInterval>();
        }
    );
    const bool allAccessTargetsHaveLineOfSight = std::all_of(
        someAccessTargets.begin(),
        someAccessTargets.end(),
        [](const auto& accessTarget)
        {
            return accessTarget.getVisibilityCriterion().template is<VisibilityCriterion::LineOfSight>();
        }
    );
    const bool allAccessTargetsHaveElevationIntervals = std::all_of(
        someAccessTargets.begin(),
        someAccessTargets.end(),
        [](const auto& accessTarget)
        {
            return accessTarget.getVisibilityCriterion().template is<VisibilityCriterion::ElevationInterval>();
        }
    );

    const auto computeAer = [&SEZRotations, &fromPositionCoordinates_ITRF](const Vector3d& aToPositionCoordinates_ITRF
                            ) -> Triple<VectorXd, VectorXd, VectorXd>
    {
        const MatrixXd dx = (-fromPositionCoordinates_ITRF).colwise() + aToPositionCoordinates_ITRF;

        // Not worth optimizing using eigen operations, it's slower for lower N values.
        MatrixXd dx_SEZ = MatrixXd::Zero(3, dx.cols());
        for (Eigen::Index i = 0; i < dx.cols(); ++i)
        {
            dx_SEZ.col(i) = SEZRotations.block<3, 3>(0, 3 * i) * dx.col(i);
        }

        // calculate azimuth, elevation, and range
        const VectorXd range_m = dx_SEZ.colwise().norm();
        const VectorXd elevation_rad = (dx_SEZ.row(2).transpose().array() / range_m.array()).asin();
        VectorXd azimuth_rad = dx_SEZ.row(0).array().binaryExpr(
            dx_SEZ.row(1).array(),
            [](double x, double y)
            {
                return std::atan2(y, -x);
            }
        );

        azimuth_rad = azimuth_rad.unaryExpr(
            [](double x)
            {
                return x < 0.0 ? x + 2.0 * M_PI : x;
            }
        );

        return {azimuth_rad, elevation_rad, range_m};
    };

    std::function<ArrayXb(const MatrixXd&, const Vector3d&, const Instant&)> visibilityCriterionFilter;

    if (allAccessTargetsHaveAERIntervals)
    {
        // create a stacked matrix of azimuth, elevation, and range bounds for all access targets
        MatrixXd aerLowerBounds = MatrixXd::Zero(targetCount, 3);
        MatrixXd aerUpperBounds = MatrixXd::Zero(targetCount, 3);

        for (Index i = 0; i < targetCount; ++i)
        {
            const VisibilityCriterion::AERInterval visibilityCriterion =
                someAccessTargets[i].getVisibilityCriterion().as<VisibilityCriterion::AERInterval>().value();

            aerLowerBounds(i, 0) = visibilityCriterion.azimuth.getLowerBound();
            aerLowerBounds(i, 1) = visibilityCriterion.elevation.getLowerBound();
            aerLowerBounds(i, 2) = visibilityCriterion.range.getLowerBound();

            aerUpperBounds(i, 0) = visibilityCriterion.azimuth.getUpperBound();
            aerUpperBounds(i, 1) = visibilityCriterion.elevation.getUpperBound();
            aerUpperBounds(i, 2) = visibilityCriterion.range.getUpperBound();
        }

        visibilityCriterionFilter = [aerLowerBounds, aerUpperBounds, &computeAer](
                                        const MatrixXd& aFromPositionCoordinates_ITRF,
                                        const Vector3d& aToPositionCoordinates_ITRF,
                                        const Instant& anInstant
                                    )
        {
            (void)anInstant;
            (void)aFromPositionCoordinates_ITRF;

            const auto [azimuths, elevations, ranges] = computeAer(aToPositionCoordinates_ITRF);

            return (azimuths.array() > aerLowerBounds.col(0).array() &&
                    azimuths.array() < aerUpperBounds.col(0).array() &&
                    elevations.array() > aerLowerBounds.col(1).array() &&
                    elevations.array() < aerUpperBounds.col(1).array() &&
                    ranges.array() > aerLowerBounds.col(2).array() && ranges.array() < aerUpperBounds.col(2).array())
                .eval();
        };
    }
    else if (allAccessTargetsHaveMasks)
    {
        visibilityCriterionFilter = [&someAccessTargets, &computeAer](
                                        const MatrixXd& aFromPositionCoordinates_ITRF,
                                        const Vector3d& aToPositionCoordinates_ITRF,
                                        const Instant& anInstant
                                    )
        {
            (void)anInstant;
            (void)aFromPositionCoordinates_ITRF;

            const auto [azimuths_rad, elevations_rad, ranges_m] = computeAer(aToPositionCoordinates_ITRF);

            ArrayXb mask(azimuths_rad.rows());
            for (Eigen::Index i = 0; i < mask.rows(); ++i)
            {
                const VisibilityCriterion::AERMask visibilityCriterion =
                    someAccessTargets[i].getVisibilityCriterion().as<VisibilityCriterion::AERMask>().value();

                const double& azimuth_rad = azimuths_rad(i);
                const double& elevation_rad = elevations_rad(i);
                const double& range_m = ranges_m(i);

                mask(i) = visibilityCriterion.isSatisfied(azimuth_rad, elevation_rad, range_m);
            }

            return mask;
        };
    }
    else if (allAccessTargetsHaveLineOfSight)
    {
        visibilityCriterionFilter = [&someAccessTargets](
                                        const MatrixXd& aFromPositionCoordinates_ITRF,
                                        const Vector3d& aToPositionCoordinates_ITRF,
                                        const Instant& anInstant
                                    )
        {
            ArrayXb mask(aFromPositionCoordinates_ITRF.cols());

            for (Eigen::Index i = 0; i < mask.rows(); ++i)
            {
                const VisibilityCriterion::LineOfSight visibilityCriterion =
                    someAccessTargets[i].getVisibilityCriterion().as<VisibilityCriterion::LineOfSight>().value();

                const Vector3d& fromPositionCoordinate_ITRF = aFromPositionCoordinates_ITRF.col(i);

                mask(i) = visibilityCriterion.isSatisfied(
                    anInstant, fromPositionCoordinate_ITRF, aToPositionCoordinates_ITRF
                );
            }

            return mask;
        };
    }
    else if (allAccessTargetsHaveElevationIntervals)
    {
        // create a stacked matrix of azimuth, elevation, and range bounds for all ground targets
        VectorXd elevationLowerBounds = VectorXd::Zero(targetCount);
        VectorXd elevationUpperBounds = VectorXd::Zero(targetCount);

        for (Index i = 0; i < targetCount; ++i)
        {
            const VisibilityCriterion::ElevationInterval visibilityCriterion =
                someAccessTargets[i].getVisibilityCriterion().as<VisibilityCriterion::ElevationInterval>().value();

            elevationLowerBounds(i) = visibilityCriterion.elevation.getLowerBound();
            elevationUpperBounds(i) = visibilityCriterion.elevation.getUpperBound();
        }

        // The sine function of the elevation is monotonic increasing over [-90, 90] deg, so the bounds are compared in sine space: this
        // avoids a per-target asin, which is computationally expensive.
        //
        // With r the target position, u = r / |r| and s the satellite position, the target-to-satellite vector is
        // d = s - r, so d.u = s.u - |r| and |d|^2 = |s|^2 - 2 |r| (s.u) + |r|^2. The only per-step product is then the
        // (targets x 3) * 3 matrix-vector product s.u, and the rest are element-wise array operations. The bounds are
        // compared as d.u against sin(bound) |d| (|d| > 0), which avoids a division.
        const MatrixXd fromPositionDirections_ITRF = fromPositionCoordinates_ITRF.colwise().normalized().transpose();
        const Eigen::ArrayXd fromPositionNorms = fromPositionCoordinates_ITRF.colwise().norm().transpose().array();
        const Eigen::ArrayXd fromPositionSquaredNorms = fromPositionNorms.square();
        const Eigen::ArrayXd sinElevationLowerBounds = elevationLowerBounds.array().sin();
        const Eigen::ArrayXd sinElevationUpperBounds = elevationUpperBounds.array().sin();

        visibilityCriterionFilter = [fromPositionDirections_ITRF,
                                     fromPositionNorms,
                                     fromPositionSquaredNorms,
                                     sinElevationLowerBounds,
                                     sinElevationUpperBounds](
                                        const MatrixXd& aFromPositionCoordinates_ITRF,
                                        const Vector3d& aToPositionCoordinates_ITRF,
                                        const Instant& anInstant
                                    )
        {
            (void)aFromPositionCoordinates_ITRF;
            (void)anInstant;

            const Eigen::ArrayXd toPositionProjections =
                (fromPositionDirections_ITRF * aToPositionCoordinates_ITRF).array();

            const Eigen::ArrayXd sinElevationNumerators = toPositionProjections - fromPositionNorms;
            const Eigen::ArrayXd ranges = (aToPositionCoordinates_ITRF.squaredNorm() -
                                           2.0 * fromPositionNorms * toPositionProjections + fromPositionSquaredNorms)
                                              .sqrt();

            return ArrayXb(
                (sinElevationNumerators > sinElevationLowerBounds * ranges) &&
                (sinElevationNumerators < sinElevationUpperBounds * ranges)
            );
        };
    }
    else
    {
        throw ostk::core::error::RuntimeError("All access targets must have the same type of Visibility Criteria.");
    }

    const Array<Instant> instants = anInterval.generateGrid(this->step_);

    Array<Array<physics::time::Interval>> accessIntervalsPerTarget =
        Array<Array<physics::time::Interval>>(targetCount, Array<physics::time::Interval>::Empty());

    ArrayXb previousInAccess = ArrayXb::Constant(targetCount, false);
    std::vector<Index> accessStartIndices(targetCount, 0);

    // Bind the state filter once, rather than copying the std::function on every step.
    const std::function<bool(const State&, const State&)>& stateFilter = this->stateFilter_;

    for (Index index = 0; index < instants.getSize(); ++index)
    {
        const Instant& instant = instants[index];

        const State toTrajectoryState = aToTrajectory.getStateAt(instant);

        // calculate target to satellite vector in ITRF (transform only the position, not the whole state)
        const Vector3d toPositionCoordinates_ITRF =
            toTrajectoryState.getPosition().inFrame(celestialSPtr->getFrame(), instant).getCoordinates();

        // check if satellite is in access
        auto inAccess = visibilityCriterionFilter(fromPositionCoordinates_ITRF, toPositionCoordinates_ITRF, instant);

        if (stateFilter)
        {
            for (Index i = 0; i < targetCount; ++i)
            {
                const State fromState = someAccessTargets[i].getTrajectory().getStateAt(instant);

                inAccess(i) = inAccess(i) && stateFilter(fromState, toTrajectoryState);
            }
        }

        // Same intervals as ComputeIntervals: closed, from the first to the last grid instant of each visible run.
        for (Index i = 0; i < targetCount; ++i)
        {
            if (inAccess(i) == previousInAccess(i))
            {
                continue;
            }

            if (inAccess(i))
            {
                accessStartIndices[i] = index;
            }
            else
            {
                accessIntervalsPerTarget[i].add(
                    physics::time::Interval::Closed(instants[accessStartIndices[i]], instants[index - 1])
                );
            }
        }

        previousInAccess = inAccess;
    }

    // Close the accesses still open at the last grid instant.
    for (Index i = 0; i < targetCount; ++i)
    {
        if (previousInAccess(i))
        {
            accessIntervalsPerTarget[i].add(
                physics::time::Interval::Closed(instants[accessStartIndices[i]], instants.getLast())
            );
        }
    }

    if (!coarse)
    {
        for (Index i = 0; i < accessIntervalsPerTarget.getSize(); ++i)
        {
            accessIntervalsPerTarget[i] = this->computePreciseCrossings(
                accessIntervalsPerTarget[i],
                anInterval,
                fromPositionCoordinates_ITRF.col(i),
                aToTrajectory,
                someAccessTargets[i],
                celestialSPtr
            );
        }
    }

    Array<Array<Access>> accesses = Array<Array<Access>>(targetCount, Array<Access>::Empty());
    for (Index i = 0; i < accessIntervalsPerTarget.getSize(); ++i)
    {
        const Trajectory& fromTrajectory = someAccessTargets[i].getTrajectory();
        accesses[i] = this->generateAccessesFromIntervals(
            accessIntervalsPerTarget[i],
            anInterval,
            fromTrajectory,
            aToTrajectory,
            Vector3d(fromPositionCoordinates_ITRF.col(i))
        );
    }

    return accesses;
}

Array<Access> Generator::generateAccessesFromIntervals(
    const Array<physics::time::Interval>& someIntervals,
    const physics::time::Interval& anInterval,
    const Trajectory& aFromTrajectory,
    const Trajectory& aToTrajectory,
    const std::optional<Vector3d>& aFixedFromPositionCoordinates
) const
{
    const Shared<const Celestial> celestialSPtr = this->environment_.hasCentralCelestialObject()
                                                    ? this->environment_.getCentralCelestialObject()
                                                    : this->environment_.getCelestialObjectWithName("Earth");

    return someIntervals
        .map<Access>(
            [&anInterval, &aFromTrajectory, &aToTrajectory, &celestialSPtr, &aFixedFromPositionCoordinates, this](
                const physics::time::Interval& anAccessInterval
            ) -> Access
            {
                return Generator::GenerateAccess(
                    anAccessInterval,
                    anInterval,
                    aFromTrajectory,
                    aToTrajectory,
                    this->tolerance_,
                    celestialSPtr,
                    aFixedFromPositionCoordinates
                );
            }
        )
        .getWhere(
            [this](const Access& anAccess) -> bool
            {
                return this->accessFilter_ ? this->accessFilter_(anAccess) : true;
            }
        );
}

Array<physics::time::Interval> Generator::computePreciseCrossings(
    const Array<physics::time::Interval>& accessIntervals,
    const physics::time::Interval& anAnalysisInterval,
    const Vector3d& fromPositionCoordinate_ITRF,
    const Trajectory& aToTrajectory,
    const AccessTarget& anAccessTarget,
    const Shared<const Celestial>& aCelestialSPtr
) const
{
    const RootSolver rootSolver = RootSolver(100, this->tolerance_.inSeconds());

    const Matrix3d SEZRotation = anAccessTarget.computeR_SEZ_ECEF(aCelestialSPtr);

    // A signed residual: strictly positive while the criterion is satisfied, negative while it is not, so that a
    // crossing is a sign change.
    std::function<double(const Instant&)> condition;

    const auto computeAER = [&fromPositionCoordinate_ITRF, &SEZRotation, &aToTrajectory, &aCelestialSPtr](
                                const Instant& instant
                            ) -> Triple<double, double, double>
    {
        const Vector3d toPositionCoordinates_ITRF = aToTrajectory.getStateAt(instant)
                                                        .getPosition()
                                                        .inFrame(aCelestialSPtr->getFrame(), instant)
                                                        .getCoordinates();

        const Vector3d dx = toPositionCoordinates_ITRF - fromPositionCoordinate_ITRF;

        const Vector3d dx_SEZ = SEZRotation * dx;

        const double range_m = dx_SEZ.norm();
        const double elevation_rad = std::asin(dx_SEZ(2) / range_m);
        double azimuth_rad = std::atan2(dx_SEZ(1), -dx_SEZ(0));
        azimuth_rad = azimuth_rad < 0.0 ? azimuth_rad + 2.0 * M_PI : azimuth_rad;

        return {azimuth_rad, elevation_rad, range_m};
    };

    if (anAccessTarget.getVisibilityCriterion().is<VisibilityCriterion::AERInterval>())
    {
        const VisibilityCriterion::AERInterval visibilityCriterion =
            anAccessTarget.getVisibilityCriterion().as<VisibilityCriterion::AERInterval>().value();

        condition = [&computeAER, visibilityCriterion](const Instant& instant) -> double
        {
            const auto [azimuth_rad, elevation_rad, range_m] = computeAER(instant);

            return visibilityCriterion.isSatisfied(azimuth_rad, elevation_rad, range_m) ? +1.0 : -1.0;
        };
    }
    else if (anAccessTarget.getVisibilityCriterion().is<VisibilityCriterion::AERMask>())
    {
        const VisibilityCriterion::AERMask visibilityCriterion =
            anAccessTarget.getVisibilityCriterion().as<VisibilityCriterion::AERMask>().value();

        condition = [&computeAER, visibilityCriterion](const Instant& instant) -> double
        {
            const auto [azimuth_rad, elevation_rad, range_m] = computeAER(instant);

            return visibilityCriterion.isSatisfied(azimuth_rad, elevation_rad, range_m) ? +1.0 : -1.0;
        };
    }
    else if (anAccessTarget.getVisibilityCriterion().is<VisibilityCriterion::LineOfSight>())
    {
        const VisibilityCriterion::LineOfSight visibilityCriterion =
            anAccessTarget.getVisibilityCriterion().as<VisibilityCriterion::LineOfSight>().value();

        condition = [&fromPositionCoordinate_ITRF, &aToTrajectory, &aCelestialSPtr, visibilityCriterion](
                        const Instant& instant
                    ) -> double
        {
            const Vector3d toPositionCoordinates_ITRF = aToTrajectory.getStateAt(instant)
                                                            .getPosition()
                                                            .inFrame(aCelestialSPtr->getFrame(), instant)
                                                            .getCoordinates();

            return visibilityCriterion.isSatisfied(instant, fromPositionCoordinate_ITRF, toPositionCoordinates_ITRF)
                     ? +1.0
                     : -1.0;
        };
    }
    else if (anAccessTarget.getVisibilityCriterion().is<VisibilityCriterion::ElevationInterval>())
    {
        const VisibilityCriterion::ElevationInterval visibilityCriterion =
            anAccessTarget.getVisibilityCriterion().as<VisibilityCriterion::ElevationInterval>().value();

        const double lowerBound_rad = visibilityCriterion.elevation.getLowerBound();
        const double upperBound_rad = visibilityCriterion.elevation.getUpperBound();

        // Distance to whichever elevation bound is nearer, in radians. Positive between the bounds, negative
        // outside them, and zero exactly on a crossing - so the solver can leverage a continuous function.
        // For example, if f(t₁) = −0.02 rad and f(t₂) = +0.06 rad, the root is probably about a quarter
        // of the way in, not halfway.
        condition = [&fromPositionCoordinate_ITRF, &aToTrajectory, &aCelestialSPtr, lowerBound_rad, upperBound_rad](
                        const Instant& instant
                    ) -> double
        {
            const Vector3d toPositionCoordinates_ITRF = aToTrajectory.getStateAt(instant)
                                                            .getPosition()
                                                            .inFrame(aCelestialSPtr->getFrame(), instant)
                                                            .getCoordinates();

            const Vector3d dx = toPositionCoordinates_ITRF - fromPositionCoordinate_ITRF;

            const double elevation_rad = std::asin(dx.dot(fromPositionCoordinate_ITRF.normalized()) / dx.norm());

            return std::min(elevation_rad - lowerBound_rad, upperBound_rad - elevation_rad);
        };
    }
    else
    {
        throw ostk::core::error::RuntimeError("VisibilityCriterion type not supported.");
    }

    const Trajectory& fromTrajectory = anAccessTarget.getTrajectory();

    const auto conditionWithStateFilter = [this, &condition, &fromTrajectory, &aToTrajectory](const Instant& instant
                                          ) -> double
    {
        if (this->stateFilter_ &&
            !this->stateFilter_(fromTrajectory.getStateAt(instant), aToTrajectory.getStateAt(instant)))
        {
            return -1.0;
        }

        return condition(instant);
    };

    Array<physics::time::Interval> preciseAccessIntervals = accessIntervals;

    for (Index i = 0; i < preciseAccessIntervals.getSize(); ++i)
    {
        const physics::time::Interval& interval = accessIntervals[i];

        // If the analysisInterval is closed at the right-hand endpoint, then the final Instant is possibly less than
        // `step_` after the previous Instant. If we take `step_` back, we could "overshoot" the previous coarse step
        // and potentially miss a gap in the access.
        //
        // e.g. if `step_` = 10s:
        // t  | coarse step | inAccess
        // 0  |      y      | true
        // 10 |      y      | true
        // 20 |      y      | true
        // 25 |             | true
        // 26 |             | false
        // 30 |      y      | false
        // 35 |      y      | true   <- end of analysisInterval
        //
        // At t=35, if we took a 10s step back to t=25, then both endpoints appear to be in an access, and the root
        // finder will fail because it doesn't bracket a zero-crossing.
        // In the general case, we should start from whichever is greater: the previous interval plus one step, or the
        // current interval minus one step.

        const Instant intervalPreviousStep = interval.getStart() - this->step_;

        const Instant lowerBoundPreviousInstant =
            i == 0 ? intervalPreviousStep
                   : std::max(intervalPreviousStep, accessIntervals[i - 1].getEnd() + this->step_);

        const Instant lowerBoundInstant = interval.getStart();

        Instant intervalStart = anAnalysisInterval.getStart();

        // Compute start crossing if both bounding instants are within the analysis interval
        if (lowerBoundPreviousInstant >= anAnalysisInterval.getStart())
        {
            const auto startCrossingDurationSeconds = rootSolver.solve(
                [&lowerBoundPreviousInstant, &conditionWithStateFilter](double aDurationInSeconds) -> double
                {
                    return conditionWithStateFilter(lowerBoundPreviousInstant + Duration::Seconds(aDurationInSeconds));
                },
                0.0,
                Duration::Between(lowerBoundPreviousInstant, lowerBoundInstant).inSeconds()
            );
            intervalStart = lowerBoundPreviousInstant + Duration::Seconds(startCrossingDurationSeconds.root);
        }

        const Instant upperBoundInstant = interval.getEnd();
        const Instant upperBoundNextInstant = std::min(interval.getEnd() + this->step_, anAnalysisInterval.getEnd());

        Instant intervalEnd = anAnalysisInterval.getEnd();

        // Compute end crossing if both bounding instants are within the analysis interval
        if (upperBoundNextInstant <= anAnalysisInterval.getEnd() && upperBoundNextInstant != upperBoundInstant)
        {
            const auto endCrossingDurationSeconds = rootSolver.solve(
                [&upperBoundInstant, &conditionWithStateFilter](double aDurationInSeconds) -> double
                {
                    return conditionWithStateFilter(upperBoundInstant + Duration::Seconds(aDurationInSeconds));
                },
                0.0,
                Duration::Between(upperBoundInstant, upperBoundNextInstant).inSeconds()
            );
            intervalEnd = upperBoundInstant + Duration::Seconds(endCrossingDurationSeconds.root);
        }

        preciseAccessIntervals[i] = physics::time::Interval::Closed(intervalStart, intervalEnd);
    }

    return preciseAccessIntervals;
}

Array<physics::time::Interval> Generator::ComputeIntervals(const VectorXi& inAccess, const Array<Instant>& instants)
{
    Array<physics::time::Interval> accessIntervals = Array<physics::time::Interval>::Empty();

    VectorXi padded = VectorXi::Zero(inAccess.size() + 2);  // adding zeros to start and end
    padded.segment(1, inAccess.size()) = inAccess;

    const Index paddedSize = padded.size() - 1;
    const VectorXi diff = padded.tail(paddedSize) - padded.head(paddedSize);

    std::optional<Instant> startInstant;

    for (Eigen::Index j = 0; j < diff.size() - 1; ++j)
    {
        if (!diff[j])
        {
            continue;
        }

        if (diff[j] == 1)
        {
            startInstant = instants[j];
        }

        if (diff[j] == -1)
        {
            const Instant endInstant = instants[j - 1];

            accessIntervals.add(physics::time::Interval::Closed(startInstant.value(), endInstant));
        }
    }

    // account for last partial interval

    if (diff.tail<1>().value() == -1)
    {
        accessIntervals.add(physics::time::Interval::Closed(startInstant.value(), instants.getLast()));
    }

    return accessIntervals;
}

Access Generator::GenerateAccess(
    const physics::time::Interval& anAccessInterval,
    const physics::time::Interval& aGlobalInterval,
    const Trajectory& aFromTrajectory,
    const Trajectory& aToTrajectory,
    const Duration& aTolerance,
    const Shared<const Celestial>& aCelestialSPtr,
    const std::optional<Vector3d>& aFixedFromPositionCoordinates
)
{
    const Access::Type type = ((aGlobalInterval.getStart() != anAccessInterval.getStart()) &&
                               (aGlobalInterval.getEnd() != anAccessInterval.getEnd()))
                                ? Access::Type::Complete
                                : Access::Type::Partial;

    const Instant acquisitionOfSignal = anAccessInterval.getStart();

    const std::optional<Instant> timeOfClosestApproach = Generator::FindTimeOfClosestApproach(
        anAccessInterval, aFromTrajectory, aToTrajectory, aTolerance, aCelestialSPtr, aFixedFromPositionCoordinates
    );

    const Instant lossOfSignal = anAccessInterval.getEnd();

    if (!timeOfClosestApproach.has_value() && type == Access::Type::Complete)
    {
        throw ostk::core::error::RuntimeError(
            "Cannot find TCA (solution did not converge): {} - {}.",
            acquisitionOfSignal.toString(),
            lossOfSignal.toString()
        );
    }

    const std::optional<Angle> maxElevation = timeOfClosestApproach.has_value()
                                                ? std::optional<Angle>(Generator::CalculateElevationAt(
                                                      timeOfClosestApproach.value(),
                                                      aFromTrajectory,
                                                      aToTrajectory,
                                                      aCelestialSPtr,
                                                      aFixedFromPositionCoordinates
                                                  ))
                                                : std::nullopt;

    return Access {type, acquisitionOfSignal, timeOfClosestApproach, lossOfSignal, maxElevation};
}

std::optional<Instant> Generator::FindTimeOfClosestApproach(
    const physics::time::Interval& anAccessInterval,
    const Trajectory& aFromTrajectory,
    const Trajectory& aToTrajectory,
    const Duration& aTolerance,
    const Shared<const Celestial>& aCelestialSPtr,
    const std::optional<Vector3d>& aFixedFromPositionCoordinates
)
{
    const Shared<const Frame>& celestialFrameSPtr = aCelestialSPtr->getFrame();

    const Instant startInstant = anAccessInterval.getStart();

    // Range is smooth across an access and has a single minimum, so its time derivative changes sign exactly
    // once. This solves for that sign change rather than minimizing the range itself: a range minimum is locally
    // flat, which makes it expensive to localize, whereas the derivative crosses zero once.
    // ⍴² = r·r
    // 2·(d⍴/dt)·⍴ = r·(dr/dt)
    // d⍴/dt = r·v
    const auto squaredRangeRateAt = [&aToTrajectory,
                                     &aFromTrajectory,
                                     &celestialFrameSPtr,
                                     &startInstant,
                                     &aFixedFromPositionCoordinates](const double& aDurationFromStart) -> double
    {
        const Instant instant = startInstant + Duration::Seconds(aDurationFromStart);

        // TBI: The frame should be selected based on what frames are outputted by the from and to Trajectory
        const State toState = aToTrajectory.getStateAt(instant).inFrame(celestialFrameSPtr);

        Vector3d deltaPosition = toState.getPosition().getCoordinates();
        Vector3d deltaVelocity = toState.getVelocity().getCoordinates();

        // A fixed target does not move in the celestial frame, so its coordinates are a constant and its velocity is
        // zero there: when they are supplied, the target's state needs neither propagating nor transforming.
        if (aFixedFromPositionCoordinates.has_value())
        {
            deltaPosition -= aFixedFromPositionCoordinates.value();
        }
        else
        {
            const State fromState = aFromTrajectory.getStateAt(instant).inFrame(celestialFrameSPtr);

            deltaPosition -= fromState.getPosition().getCoordinates();
            deltaVelocity -= fromState.getVelocity().getCoordinates();
        }

        return deltaPosition.dot(deltaVelocity);
    };

    const double accessDuration_s = anAccessInterval.getDuration().inSeconds();

    // An access captured by a single coarse sample has a zero-length interval and nowhere to search.
    if (accessDuration_s <= 0.0)
    {
        return startInstant;
    }

    // The access can be clipped by the analysis interval, leaving the satellite already receding at the start or
    // still approaching at the end. Either way the closest approach sits on the corresponding endpoint, and there
    // is no sign change to bracket.
    if (squaredRangeRateAt(0.0) >= 0.0)
    {
        return startInstant;
    }

    if (squaredRangeRateAt(accessDuration_s) <= 0.0)
    {
        return anAccessInterval.getEnd();
    }

    const RootSolver rootSolver = {DEFAULT_TCA_MAXIMUM_ITERATION_COUNT, aTolerance.inSeconds()};

    const RootSolver::Solution solution = rootSolver.solve(squaredRangeRateAt, 0.0, accessDuration_s);

    if (!solution.hasConverged)
    {
        return std::nullopt;
    }

    return startInstant + Duration::Seconds(solution.root);
}

Angle Generator::CalculateElevationAt(
    const Instant& anInstant,
    const Trajectory& aFromTrajectory,
    const Trajectory& aToTrajectory,
    const Shared<const Celestial>& aCelestialSPtr,
    const std::optional<Vector3d>& aFixedFromPositionCoordinates
)
{
    const Vector3d fromPositionCoordinates_ITRF = aFixedFromPositionCoordinates.has_value()
                                                    ? aFixedFromPositionCoordinates.value()
                                                    : aFromTrajectory.getStateAt(anInstant)
                                                          .getPosition()
                                                          .inFrame(aCelestialSPtr->getFrame(), anInstant)
                                                          .getCoordinates();
    const Vector3d toPositionCoordinates_ITRF = aToTrajectory.getStateAt(anInstant)
                                                    .getPosition()
                                                    .inFrame(aCelestialSPtr->getFrame(), anInstant)
                                                    .getCoordinates();

    const Vector3d dx = toPositionCoordinates_ITRF - fromPositionCoordinates_ITRF;

    return Angle::Radians(std::asin(dx.dot(fromPositionCoordinates_ITRF.normalized()) / dx.norm()));
}

AER Generator::CalculateAer(
    const Instant& anInstant,
    const Position& aFromPosition,
    const Position& aToPosition,
    const Shared<const Celestial>& aCelestialSPtr
)
{
    const Vector3d referenceCoordinates_ITRF =
        aFromPosition.inFrame(aCelestialSPtr->getFrame(), anInstant).getCoordinates();

    const LLA referencePoint_LLA = LLA::Cartesian(
        referenceCoordinates_ITRF, aCelestialSPtr->getEquatorialRadius(), aCelestialSPtr->getFlattening()
    );

    const Shared<const Frame> nedFrameSPtr = aCelestialSPtr->getFrameAt(referencePoint_LLA, Celestial::FrameType::NED);

    const Position fromPosition_NED = aFromPosition.inFrame(nedFrameSPtr, anInstant);
    const Position toPosition_NED = aToPosition.inFrame(nedFrameSPtr, anInstant);

    return AER::FromPositionToPosition(fromPosition_NED, toPosition_NED, true);
}

}  // namespace access
}  // namespace astrodynamics
}  // namespace ostk
