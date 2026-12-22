# Apache License 2.0

from datetime import datetime

import pytest

import numpy as np

from ostk.mathematics.geometry.d3.transformation.rotation import Quaternion
from ostk.mathematics.curve_fitting import Interpolator

from ostk.physics import Environment
from ostk.physics.time import DateTime
from ostk.physics.time import Duration
from ostk.physics.time import Time
from ostk.physics.time import Scale
from ostk.physics.time import Instant
from ostk.physics.time import Interval
from ostk.physics.unit import Length
from ostk.physics.unit import Angle
from ostk.physics.coordinate import Transform
from ostk.physics.coordinate import Position
from ostk.physics.coordinate import Velocity
from ostk.physics.coordinate import Frame
from ostk.physics.coordinate import Axes
from ostk.physics.coordinate.frame.provider import Dynamic as DynamicProvider
from ostk.physics.coordinate.spherical import LLA

from ostk.astrodynamics import Trajectory
from ostk.astrodynamics.trajectory import Orbit
from ostk.astrodynamics.trajectory import State
from ostk.astrodynamics.trajectory.model import TargetScan
from ostk.astrodynamics.trajectory.orbit.model import Tabulated as TabulatedOrbitModel
from ostk.astrodynamics.flight import Profile
from ostk.astrodynamics.flight.profile.model import Transform as TransformModel
from ostk.astrodynamics.flight.profile.model import Tabulated as TabulatedModel


@pytest.fixture
def instant() -> Instant:
    return Instant.date_time(DateTime(2020, 1, 1, 0, 0, 30), Scale.UTC)


@pytest.fixture
def environment() -> Environment:
    return Environment.default()


@pytest.fixture
def orbit(instant: Instant, environment: Environment) -> Orbit:
    return Orbit.sun_synchronous(
        epoch=instant,
        altitude=Length.kilometers(500.0),
        local_time_at_descending_node=Time(14, 0, 0),
        celestial_object=environment.get_celestial_object_with_name("Earth"),
    )


@pytest.fixture
def transform_model() -> TransformModel:
    def dynamic_provider_generator(instant: Instant):
        return Transform.identity(instant)

    return TransformModel(
        dynamic_provider=DynamicProvider(dynamic_provider_generator),
        frame=Frame.GCRF(),
    )


@pytest.fixture
def tabulated_model() -> TabulatedModel:
    return TabulatedModel(
        states=[
            State(
                instant=Instant.date_time(datetime(2020, 1, 1, 0, 0, 0), Scale.UTC),
                position=Position.meters((0.0, 0.0, 0.0), Frame.GCRF()),
                velocity=Velocity.meters_per_second((0.0, 0.0, 0.0), Frame.GCRF()),
                attitude=Quaternion.unit(),
                angular_velocity=(0.0, 0.0, 0.0),
                attitude_frame=Frame.GCRF(),
            ),
            State(
                instant=Instant.date_time(datetime(2020, 1, 1, 0, 1, 0), Scale.UTC),
                position=Position.meters((0.0, 0.0, 0.0), Frame.GCRF()),
                velocity=Velocity.meters_per_second((0.0, 0.0, 0.0), Frame.GCRF()),
                attitude=Quaternion.unit(),
                angular_velocity=(0.0, 0.0, 0.0),
                attitude_frame=Frame.GCRF(),
            ),
        ],
        interpolation_type=Interpolator.Type.Linear,
    )


@pytest.fixture(
    params=[
        "transform_model",
        "tabulated_model",
    ]
)
def profile(request) -> Profile:
    model: TransformModel | TabulatedModel = request.getfixturevalue(request.param)
    return Profile(model=model)


@pytest.fixture(
    params=[
        Profile.PointingTarget(
            Profile.PointingTarget.Type.GeocentricNadir, [1.0, 0.0, 0.0]
        ),
        Profile.PointingTarget(Profile.PointingTarget.Type.VelocityECEF, [1.0, 0.0, 0.0]),
        Profile.TrajectoryPointingTarget.target_position(
            Trajectory.position(Position.meters((7000000.0, 0.0, 0.0), Frame.ITRF())),
            [1.0, 0.0, 0.0],
        ),
        Profile.TrajectoryPointingTarget.target_velocity(
            Trajectory.position(Position.meters((7000000.0, 0.0, 0.0), Frame.ITRF())),
            [1.0, 0.0, 0.0],
        ),
        Profile.TrajectoryPointingTarget.target_sliding_ground_velocity(
            Trajectory(
                model=TargetScan(
                    start_lla=LLA.vector([0.0, 0.0, 0.0]),
                    end_lla=LLA.vector([0.0, 1.0, 0.0]),
                    start_instant=Instant.date_time(
                        DateTime(2020, 1, 1, 0, 0, 0), Scale.UTC
                    ),
                    end_instant=Instant.date_time(
                        DateTime(2020, 1, 1, 0, 10, 0), Scale.UTC
                    ),
                )
            ),
            [1.0, 0.0, 0.0],
        ),
        Profile.TabulatedPointingTarget(
            [
                (Instant.J2000(), [1.0, 0.0, 0.0]),
                (Instant.J2000() + Duration.minutes(1.0), [1.0, 0.0, 0.0]),
                (Instant.J2000() + Duration.minutes(2.0), [1.0, 0.0, 0.0]),
                (Instant.J2000() + Duration.minutes(3.0), [1.0, 0.0, 0.0]),
            ],
            [1.0, 0.0, 0.0],
            Interpolator.Type.Linear,
        ),
        Profile.PointingTargetGenerator(
            lambda state: [1.0, 0.0, 0.0],
            [0.0, 0.0, 1.0],
        ),
    ]
)
def alignment_pointing_target(request) -> Profile.PointingTarget:
    return request.param


@pytest.fixture
def clocking_pointing_target() -> Profile.PointingTarget:
    return Profile.PointingTarget(
        Profile.PointingTarget.Type.VelocityECI, [0.0, 1.0, 0.0]
    )


class TestProfile:
    def test_constructors(self, profile: Profile):
        assert profile is not None
        assert isinstance(profile, Profile)

    def test_profile_pointing_target(
        self, alignment_pointing_target: Profile.PointingTarget
    ):
        assert alignment_pointing_target is not None
        assert isinstance(alignment_pointing_target, Profile.PointingTarget)

    def test_get_model(self, profile: Profile):
        model = profile.get_model()

        assert model is not None

        if model.is_transform():
            assert model.as_transform() is not None

        if model.is_tabulated():
            assert model.as_tabulated() is not None

    def test_get_state_at(self, profile: Profile, instant: Instant):
        state: State = profile.get_state_at(instant)

        assert state is not None
        assert isinstance(state, State)

    def test_get_states_at(self, profile: Profile, instant: Instant):
        states = profile.get_states_at([instant, instant])

        assert states is not None

    def test_get_axes_at(self, profile: Profile, instant: Instant):
        axes = profile.get_axes_at(instant)

        assert axes is not None
        assert isinstance(axes, Axes)

    def test_construct_body_frame(self, profile: Profile):
        frame_name: str = "test_construct_body_frame"

        if Frame.exists(frame_name):
            Frame.destruct(frame_name)

        frame: Frame = profile.construct_body_frame(frame_name)
        assert frame is not None

        frame_2: Frame = profile.construct_body_frame(frame_name, True)
        assert frame_2 is not None

    def test_constant_inertial_pointing(self):
        quaternion: Quaternion = Quaternion([0.0, 0.0, 0.0, 1.0], Quaternion.Format.XYZS)

        trajectory: Trajectory = Trajectory.position(
            Position.meters((0.0, 0.0, 0.0), Frame.ITRF())
        )

        profile: Profile = Profile.constant_inertial_pointing(trajectory, quaternion)

        assert profile is not None
        assert isinstance(profile, Profile)

    def test_constant_local_orbital_frame_pointing(
        self,
        orbit: Orbit,
    ):
        profile: Profile = Profile.constant_local_orbital_frame_pointing(
            orbit, Orbit.FrameType.VVLH
        )

        assert profile is not None
        assert isinstance(profile, Profile)

    def test_aligned_and_constrained_pointing(
        self,
        orbit: Orbit,
        alignment_pointing_target: Profile.PointingTarget,
        clocking_pointing_target: Profile.PointingTarget,
    ):
        profile = Profile.aligned_and_constrained_pointing(
            orbit=orbit,
            alignment_pointing_target=alignment_pointing_target,
            clocking_pointing_target=clocking_pointing_target,
        )

        assert profile is not None

        profile = Profile.aligned_and_constrained_pointing(
            orbit=orbit,
            alignment_pointing_target=alignment_pointing_target,
            clocking_pointing_target=clocking_pointing_target,
            angular_clocking_offset=Angle.degrees(90.0),
        )

        assert profile is not None

    def test_custom_pointing(
        self,
        orbit: Orbit,
        alignment_pointing_target: Profile.PointingTarget,
        clocking_pointing_target: Profile.PointingTarget,
    ):
        profile = Profile.custom_pointing(
            orbit=orbit,
            orientation_generator=Profile.align_and_constrain_generator(
                orbit.get_celestial_object(),
                alignment_pointing_target,
                clocking_pointing_target,
            ),
        )

        assert profile is not None

    def test_align_and_constrain_generator(
        self,
        orbit: Orbit,
        instant: Instant,
        alignment_pointing_target: Profile.PointingTarget,
        clocking_pointing_target: Profile.PointingTarget,
    ):
        orientation = Profile.align_and_constrain_generator(
            celestial=orbit.get_celestial_object(),
            alignment_pointing_target=alignment_pointing_target,
            clocking_pointing_target=clocking_pointing_target,
        )

        assert orientation is not None
        assert orientation(orbit.get_state_at(instant)) is not None

        orientation = Profile.align_and_constrain_generator(
            celestial=orbit.get_celestial_object(),
            alignment_pointing_target=alignment_pointing_target,
            clocking_pointing_target=clocking_pointing_target,
            angular_clocking_offset=Angle.degrees(90.0),
        )

        assert orientation is not None
        assert orientation(orbit.get_state_at(instant)) is not None

    def test_custom_pointing_angular_velocity(self, orbit: Orbit, instant: Instant):
        profile = Profile.aligned_and_constrained_pointing(
            orbit=orbit,
            alignment_pointing_target=Profile.PointingTarget(
                Profile.PointingTarget.Type.GeocentricNadir, [0.0, 0.0, 1.0]
            ),
            clocking_pointing_target=Profile.PointingTarget(
                Profile.PointingTarget.Type.VelocityECI, [1.0, 0.0, 0.0]
            ),
        )

        state = profile.get_state_at(instant)

        assert len(state.get_angular_velocity()) == 3
        assert np.linalg.norm(state.get_angular_velocity()) > 0.0

    def test_custom_pointing_angular_velocity_tabulated_orbit(
        self, orbit: Orbit, instant: Instant, environment: Environment
    ):
        interval = Interval.closed(instant, instant + Duration.minutes(10.0))

        tabulated_orbit = Orbit(
            model=TabulatedOrbitModel(
                states=orbit.get_states_at(
                    interval.generate_grid(Duration.seconds(10.0))
                ),
                initial_revolution_number=1,
                interpolation_type=Interpolator.Type.BarycentricRational,
            ),
            celestial_object=environment.get_celestial_object_with_name("Earth"),
        )

        profile = Profile.aligned_and_constrained_pointing(
            orbit=tabulated_orbit,
            alignment_pointing_target=Profile.PointingTarget(
                Profile.PointingTarget.Type.GeocentricNadir, [0.0, 0.0, 1.0]
            ),
            clocking_pointing_target=Profile.PointingTarget(
                Profile.PointingTarget.Type.VelocityECI, [1.0, 0.0, 0.0]
            ),
        )

        assert profile.get_model().get_validity_interval() == interval

        # One-sided differences at the bounds of the validity interval of the tabulated orbit
        for evaluation_instant in (interval.get_start(), interval.get_end()):
            state = profile.get_state_at(evaluation_instant)

            assert np.linalg.norm(state.get_angular_velocity()) > 0.0

        with pytest.raises(RuntimeError):
            profile.get_state_at(interval.get_start() - Duration.seconds(1.0))

        with pytest.raises(RuntimeError):
            profile.get_state_at(interval.get_end() + Duration.seconds(1.0))
