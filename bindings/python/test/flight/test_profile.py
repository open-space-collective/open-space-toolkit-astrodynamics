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
from ostk.physics.environment.object.celestial import Earth

from ostk.astrodynamics import Trajectory
from ostk.astrodynamics.trajectory import Orbit
from ostk.astrodynamics.trajectory import State
from ostk.astrodynamics.trajectory.model import Tabulated as TabulatedTrajectoryModel
from ostk.astrodynamics.trajectory.model import TargetScan
from ostk.astrodynamics.trajectory.orbit.model import Composite
from ostk.astrodynamics.trajectory.orbit.model import Kepler
from ostk.astrodynamics.trajectory.orbit.model import SGP4
from ostk.astrodynamics.trajectory.orbit.model import Tabulated as TabulatedOrbitModel
from ostk.astrodynamics.trajectory.orbit.model.kepler import COE
from ostk.astrodynamics.trajectory.orbit.model.sgp4 import TLE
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

    def test_get_angular_acceleration_at(self, profile: Profile, instant: Instant):
        angular_acceleration = profile.get_angular_acceleration_at(instant)

        assert isinstance(angular_acceleration, np.ndarray)
        assert angular_acceleration == pytest.approx([0.0, 0.0, 0.0], abs=1e-15)

    def test_transform_continuous_interval_provider(self, instant: Instant):
        interval = Interval.closed(instant, instant + Duration.seconds(10.0))

        def generate_model(**kwargs) -> TransformModel:
            return TransformModel(
                dynamic_provider=DynamicProvider(
                    lambda instant: Transform.identity(instant)
                ),
                frame=Frame.GCRF(),
                **kwargs,
            )

        assert generate_model().get_continuous_interval_at(instant) is None

        assert (
            generate_model(
                continuous_interval_provider=lambda _: interval
            ).get_continuous_interval_at(instant)
            == interval
        )
        assert (
            generate_model(
                continuous_interval_provider=lambda _: None
            ).get_continuous_interval_at(instant)
            is None
        )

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

    def test_step_size(self, orbit: Orbit, instant: Instant):
        alignment_pointing_target = Profile.PointingTarget(
            Profile.PointingTarget.Type.GeocentricNadir, [0.0, 0.0, 1.0]
        )
        clocking_pointing_target = Profile.PointingTarget(
            Profile.PointingTarget.Type.VelocityECI, [1.0, 0.0, 0.0]
        )

        orientation_generator = Profile.align_and_constrain_generator(
            orbit.get_celestial_object(),
            alignment_pointing_target,
            clocking_pointing_target,
        )

        def generate_profiles(*args, **kwargs) -> list[Profile]:
            return [
                Profile.custom_pointing(orbit, orientation_generator, *args, **kwargs),
                Profile.aligned_and_constrained_pointing(
                    orbit,
                    alignment_pointing_target,
                    clocking_pointing_target,
                    Angle.zero(),
                    *args,
                    **kwargs,
                ),
            ]

        for default_profile, explicit_profile, keyword_profile in zip(
            generate_profiles(),
            generate_profiles(Duration.seconds(0.1)),
            generate_profiles(step_size=Duration.seconds(1.0)),
        ):
            default_state = default_profile.get_state_at(instant)

            assert explicit_profile.get_state_at(instant) == default_state
            assert keyword_profile.get_state_at(
                instant
            ).get_angular_velocity() == pytest.approx(
                default_state.get_angular_velocity(), abs=1e-9
            )

        with pytest.raises(RuntimeError):
            generate_profiles(step_size=Duration.zero())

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

        assert profile.get_model().get_continuous_interval_at(instant) == interval

        # One-sided differences at the bounds of the tabulated orbit
        for evaluation_instant in (interval.get_start(), interval.get_end()):
            state = profile.get_state_at(evaluation_instant)

            assert np.linalg.norm(state.get_angular_velocity()) > 0.0

        with pytest.raises(RuntimeError):
            profile.get_state_at(interval.get_start() - Duration.seconds(1.0))

        with pytest.raises(RuntimeError):
            profile.get_state_at(interval.get_end() + Duration.seconds(1.0))


def compute_rotation_vector(
    orientation: Quaternion, origin_orientation: Quaternion
) -> np.ndarray:
    coefficients = (orientation * origin_orientation.to_conjugate()).to_vector(
        Quaternion.Format.XYZS
    )

    if coefficients[3] < 0.0:
        coefficients = -coefficients

    vector_part_norm = np.linalg.norm(coefficients[:3])

    if vector_part_norm == 0.0:
        return np.zeros(3)

    return (
        coefficients[:3]
        * 2.0
        * np.arctan2(vector_part_norm, coefficients[3])
        / vector_part_norm
    )


class TestAngularRates:
    """
    Tracking of a ground target, from a low Earth orbit that passes next to it 5 minutes after the epoch: unlike nadir
    pointing on a circular orbit, neither its angular velocity (up to 1.5e-2 rad/s) nor its angular acceleration (up
    to 1.3e-4 rad/s^2) are constant.
    """

    # Measured maximum errors: 1.1e-8 rad/s and 1.9e-7 rad/s^2
    ANGULAR_VELOCITY_TOLERANCE: float = 1.5e-8
    ANGULAR_ACCELERATION_TOLERANCE: float = 2.5e-7

    VELOCITY_TARGET = Profile.PointingTarget(
        Profile.PointingTarget.Type.VelocityECI, [1.0, 0.0, 0.0]
    )

    @pytest.fixture
    def epoch(self) -> Instant:
        return Instant.date_time(DateTime(2024, 1, 1, 0, 0, 0), Scale.UTC)

    @pytest.fixture
    def earth(self) -> Earth:
        return Earth.default()

    @staticmethod
    def generate_kepler(
        epoch: Instant,
        earth: Earth,
        true_anomaly: Angle = Angle.degrees(0.0),
        semi_major_axis: Length = Length.kilometers(6878.137),
        eccentricity: float = 0.001,
    ) -> Kepler:
        return Kepler(
            COE(
                semi_major_axis,
                eccentricity,
                Angle.degrees(97.4),
                Angle.degrees(10.0),
                Angle.degrees(30.0),
                true_anomaly,
            ),
            epoch,
            earth,
            Kepler.PerturbationType.No,
        )

    @pytest.fixture
    def kepler(self, epoch: Instant, earth: Earth) -> Kepler:
        return self.generate_kepler(epoch, earth)

    @pytest.fixture
    def ahead_kepler(self, epoch: Instant, earth: Earth) -> Kepler:
        # Same orbit, 1 km ahead
        return self.generate_kepler(epoch, earth, Angle.radians(1000.0 / 6878137.0))

    @pytest.fixture
    def kepler_orbit(self, kepler: Kepler, earth: Earth) -> Orbit:
        return Orbit(kepler, earth)

    @staticmethod
    def generate_ground_trajectory(
        orbit: Orbit, instant: Instant, earth: Earth
    ) -> Trajectory:
        # Next to the ground track of the orbit at the given instant
        subsatellite_lla = LLA.from_position(
            orbit.get_state_at(instant).get_position().in_frame(Frame.ITRF(), instant),
            earth,
        )

        target_lla = LLA(
            subsatellite_lla.get_latitude(),
            subsatellite_lla.get_longitude() + Angle.degrees(2.0),
            Length.meters(0.0),
        )

        return Trajectory.position(
            Position.meters(
                target_lla.to_cartesian(
                    earth.get_equatorial_radius(), earth.get_flattening()
                ),
                Frame.ITRF(),
            )
        )

    @pytest.fixture
    def ground_trajectory(
        self, kepler_orbit: Orbit, epoch: Instant, earth: Earth
    ) -> Trajectory:
        return self.generate_ground_trajectory(
            kepler_orbit, epoch + Duration.seconds(300.0), earth
        )

    def generate_tracking_profile(
        self, orbit: Orbit, target_trajectory: Trajectory
    ) -> Profile:
        return Profile.aligned_and_constrained_pointing(
            orbit=orbit,
            alignment_pointing_target=Profile.TrajectoryPointingTarget.target_position(
                target_trajectory, [0.0, 0.0, 1.0]
            ),
            clocking_pointing_target=self.VELOCITY_TARGET,
        )

    def calculate_reference_rates_at(
        self, orbit: Orbit, target_trajectory: Trajectory, instant: Instant
    ) -> tuple[np.ndarray, np.ndarray]:
        # Eighth-order central differences of the attitude, on an orbit without bounds

        orientation_generator = Profile.align_and_constrain_generator(
            orbit.get_celestial_object(),
            Profile.TrajectoryPointingTarget.target_position(
                target_trajectory, [0.0, 0.0, 1.0]
            ),
            self.VELOCITY_TARGET,
        )

        def orientation_at(step_count: int) -> Quaternion:
            return orientation_generator(
                orbit.get_state_at(instant + Duration.seconds(float(step_count)))
            )

        angular_velocity = np.zeros(3)
        angular_acceleration = np.zeros(3)

        for step_count, first_coefficient, second_coefficient in [
            (1, 4.0 / 5.0, 8.0 / 5.0),
            (2, -1.0 / 5.0, -1.0 / 5.0),
            (3, 4.0 / 105.0, 8.0 / 315.0),
            (4, -1.0 / 280.0, -1.0 / 560.0),
        ]:
            next_rotation = compute_rotation_vector(
                orientation_at(step_count), orientation_at(0)
            )
            previous_rotation = compute_rotation_vector(
                orientation_at(-step_count), orientation_at(0)
            )

            angular_velocity += first_coefficient * (next_rotation - previous_rotation)
            angular_acceleration += second_coefficient * (
                next_rotation + previous_rotation
            )

        return angular_velocity, angular_acceleration

    def assert_rates(
        self,
        profile: Profile,
        reference_orbit: Orbit,
        target_trajectory: Trajectory,
        instant: Instant,
        angular_velocity_tolerance: float = ANGULAR_VELOCITY_TOLERANCE,
        angular_acceleration_tolerance: float = ANGULAR_ACCELERATION_TOLERANCE,
    ) -> None:
        (
            angular_velocity,
            angular_acceleration,
        ) = self.calculate_reference_rates_at(reference_orbit, target_trajectory, instant)

        assert np.linalg.norm(angular_velocity) > 9e-3

        assert (
            np.linalg.norm(
                profile.get_state_at(instant).get_angular_velocity() - angular_velocity
            )
            < angular_velocity_tolerance
        )
        assert (
            np.linalg.norm(
                profile.get_angular_acceleration_at(instant) - angular_acceleration
            )
            < angular_acceleration_tolerance
        )

    def test_bounded_orbit(
        self,
        epoch: Instant,
        earth: Earth,
        kepler: Kepler,
        kepler_orbit: Orbit,
        ground_trajectory: Trajectory,
    ):
        interval = Interval.closed(
            epoch + Duration.seconds(280.0), epoch + Duration.seconds(340.0)
        )

        profile = self.generate_tracking_profile(
            Orbit(Composite([(kepler, interval)], allow_extrapolation=False), earth),
            ground_trajectory,
        )

        for instant in [
            interval.get_start(),
            interval.get_start() + Duration.seconds(0.05),
            interval.get_start() + Duration.seconds(0.15),
            interval.get_center(),
            interval.get_end() - Duration.seconds(0.15),
            interval.get_end() - Duration.seconds(0.05),
            interval.get_end(),
        ]:
            self.assert_rates(profile, kepler_orbit, ground_trajectory, instant)

        # Measured maximum error inside: 8.7e-9 rad/s^2
        self.assert_rates(
            profile,
            kepler_orbit,
            ground_trajectory,
            interval.get_center(),
            angular_acceleration_tolerance=1.2e-8,
        )

        for instant in [
            interval.get_start() - Duration.nanoseconds(1.0),
            interval.get_end() + Duration.nanoseconds(1.0),
        ]:
            with pytest.raises(RuntimeError):
                profile.get_state_at(instant)

            with pytest.raises(RuntimeError):
                profile.get_angular_acceleration_at(instant)

    @pytest.mark.parametrize(
        "interval_generator",
        [Interval.half_open_right, Interval.closed],
    )
    def test_composite_orbit_seam(
        self,
        interval_generator,
        epoch: Instant,
        earth: Earth,
        kepler: Kepler,
        ahead_kepler: Kepler,
        kepler_orbit: Orbit,
        ground_trajectory: Trajectory,
    ):
        start = epoch + Duration.seconds(280.0)
        seam = epoch + Duration.seconds(300.0)
        end = epoch + Duration.seconds(320.0)

        profile = self.generate_tracking_profile(
            Orbit(
                Composite(
                    [
                        (kepler, interval_generator(start, seam)),
                        (ahead_kepler, Interval.closed(seam, end)),
                    ],
                    allow_extrapolation=False,
                ),
                earth,
            ),
            ground_trajectory,
        )

        for instant in [start, seam - Duration.seconds(0.05)]:
            self.assert_rates(profile, kepler_orbit, ground_trajectory, instant)

        for instant in [seam, seam + Duration.seconds(0.05), end]:
            self.assert_rates(
                profile, Orbit(ahead_kepler, earth), ground_trajectory, instant
            )

    def test_sgp4_orbit_seam(self, earth: Earth):
        first_line = (
            "1 25544U 98067A   18231.17878740  .00000187  00000-0  10196-4 0  9994"
        )
        second_line = (
            "2 25544  51.6447  64.7824 0005971  73.1467  36.4366 15.53848234128316"
        )

        tle = TLE(first_line, second_line)
        next_tle = TLE(first_line, second_line)
        next_tle.set_epoch(tle.get_epoch() + Duration.days(1.0))

        start = tle.get_epoch() - Duration.seconds(1.0)
        seam = tle.get_epoch() + Duration.hours(12.0)
        end = next_tle.get_epoch() + Duration.seconds(1.0)

        orbit = Orbit(
            SGP4(
                [
                    (tle, Interval.half_open_right(start, seam)),
                    (next_tle, Interval.closed(seam, end)),
                ],
                Frame.GCRF(),
            ),
            earth,
        )

        for instant, reference_tle in [
            (start, tle),
            (seam - Duration.seconds(0.05), tle),
            (seam, next_tle),
            (seam + Duration.seconds(0.05), next_tle),
            (end, next_tle),
        ]:
            reference_orbit = Orbit(SGP4(reference_tle, Frame.GCRF()), earth)

            ground_trajectory = self.generate_ground_trajectory(
                reference_orbit, instant + Duration.seconds(20.0), earth
            )

            self.assert_rates(
                self.generate_tracking_profile(orbit, ground_trajectory),
                reference_orbit,
                ground_trajectory,
                instant,
                3e-9,
                7e-8,
            )

    def test_tabulated_target_trajectory(
        self,
        epoch: Instant,
        kepler_orbit: Orbit,
        ground_trajectory: Trajectory,
    ):
        interval = Interval.closed(
            epoch + Duration.seconds(280.0), epoch + Duration.seconds(340.0)
        )

        profile = self.generate_tracking_profile(
            kepler_orbit,
            Trajectory(
                TabulatedTrajectoryModel(
                    states=ground_trajectory.get_states_at(
                        interval.generate_grid(Duration.seconds(1.0))
                    ),
                    interpolation_type=Interpolator.Type.BarycentricRational,
                )
            ),
        )

        assert profile.get_model().get_continuous_interval_at(epoch) == interval

        for instant in [
            interval.get_start(),
            interval.get_start() + Duration.seconds(0.05),
            interval.get_center(),
            interval.get_end(),
        ]:
            self.assert_rates(profile, kepler_orbit, ground_trajectory, instant)

    @pytest.mark.parametrize(
        ("interpolation_type", "angular_velocity_tolerance", "is_extrapolated"),
        [
            (Interpolator.Type.Linear, 3e-6, True),
            (Interpolator.Type.QuinticSpline, 2e-11, False),
        ],
    )
    def test_tabulated_pointing_target(
        self,
        interpolation_type: Interpolator.Type,
        angular_velocity_tolerance: float,
        is_extrapolated: bool,
        epoch: Instant,
        kepler_orbit: Orbit,
    ):
        # Direction that rotates at a constant rate about Z, tabulated every 10 seconds
        rate = 5e-3

        times = np.arange(0.0, 201.0, 10.0)

        profile = Profile.aligned_and_constrained_pointing(
            orbit=kepler_orbit,
            alignment_pointing_target=Profile.TabulatedPointingTarget(
                [
                    (
                        epoch + Duration.seconds(time),
                        np.array([np.cos(rate * time), np.sin(rate * time), 0.0]),
                    )
                    for time in times
                ],
                [0.0, 0.0, 1.0],
                interpolation_type,
            ),
            clocking_pointing_target=Profile.PointingTargetGenerator(
                lambda _: np.array([0.0, 0.0, 1.0]), [1.0, 0.0, 0.0]
            ),
        )

        start = epoch
        end = epoch + Duration.seconds(times[-1])

        for instant in [
            start,
            start + Duration.seconds(0.05),
            start + Duration.seconds(105.0),
            end - Duration.seconds(0.05),
            end,
        ]:
            assert profile.get_state_at(instant).get_angular_velocity() == pytest.approx(
                [rate, 0.0, 0.0], abs=angular_velocity_tolerance
            )
            assert profile.get_angular_acceleration_at(instant) == pytest.approx(
                [0.0, 0.0, 0.0], abs=2e-6
            )

        # Beyond the table, the target still behaves as its interpolator does

        for instant in [start - Duration.seconds(5.0), end + Duration.seconds(5.0)]:
            if is_extrapolated:
                assert profile.get_state_at(
                    instant
                ).get_angular_velocity() == pytest.approx([0.0, 0.0, 0.0], abs=1e-12)
            else:
                with pytest.raises(Exception):
                    profile.get_state_at(instant)

    def test_short_intervals(
        self,
        epoch: Instant,
        earth: Earth,
        kepler: Kepler,
        kepler_orbit: Orbit,
        ground_trajectory: Trajectory,
    ):
        start = epoch + Duration.seconds(300.0)

        def generate_profile(duration: Duration) -> Profile:
            return self.generate_tracking_profile(
                Orbit(
                    Composite(
                        [(kepler, Interval.closed(start, start + duration))],
                        allow_extrapolation=False,
                    ),
                    earth,
                ),
                ground_trajectory,
            )

        # The step is shortened. Measured maximum errors: 1.8e-7 rad/s and 6.3e-5 rad/s^2
        for instant in [
            start,
            start + Duration.milliseconds(5.0),
            start + Duration.milliseconds(10.0),
        ]:
            self.assert_rates(
                generate_profile(Duration.milliseconds(10.0)),
                kepler_orbit,
                ground_trajectory,
                instant,
                1e-6,
                3e-4,
            )

        # Isolated instant: the attitude is defined, but not its derivatives
        profile = generate_profile(Duration.zero())

        assert (
            profile.get_state_at(start)
            .get_attitude()
            .is_near(
                self.generate_tracking_profile(kepler_orbit, ground_trajectory)
                .get_state_at(start)
                .get_attitude(),
                Angle.radians(1e-12),
            )
        )
        assert profile.get_state_at(start).get_angular_velocity() == pytest.approx(
            [0.0, 0.0, 0.0], abs=0.0
        )

        with pytest.raises(RuntimeError, match="Angular acceleration is not defined"):
            profile.get_angular_acceleration_at(start)

    def test_disjoint_intervals(
        self,
        epoch: Instant,
        earth: Earth,
        kepler: Kepler,
        kepler_orbit: Orbit,
        ground_trajectory: Trajectory,
    ):
        # The profile can be constructed, and the error is raised by the models when it is evaluated

        orbit_interval = Interval.closed(epoch, epoch + Duration.seconds(10.0))
        target_interval = Interval.closed(
            epoch + Duration.seconds(20.0), epoch + Duration.seconds(30.0)
        )

        profile = self.generate_tracking_profile(
            Orbit(
                Composite([(kepler, orbit_interval)], allow_extrapolation=False), earth
            ),
            Trajectory(
                TabulatedTrajectoryModel(
                    states=ground_trajectory.get_states_at(
                        target_interval.generate_grid(Duration.seconds(1.0))
                    ),
                    interpolation_type=Interpolator.Type.Linear,
                )
            ),
        )

        for instant in [orbit_interval.get_center(), target_interval.get_center()]:
            with pytest.raises(RuntimeError):
                profile.get_state_at(instant)

    def test_orientation_generator_error(self, epoch: Instant, kepler_orbit: Orbit):
        failure_instant = epoch + Duration.seconds(60.0)

        def orientation_generator(state: State) -> Quaternion:
            if state.get_instant() > failure_instant:
                raise ValueError("Out of the bounds of the generator.")

            return Quaternion.unit()

        profile = Profile.custom_pointing(kepler_orbit, orientation_generator)

        assert profile.get_state_at(failure_instant - Duration.seconds(0.1)) is not None

        # The bounds of the generator are not known: it is evaluated one step away from the instant
        with pytest.raises(ValueError, match="Out of the bounds of the generator."):
            profile.get_state_at(failure_instant)

        with pytest.raises(ValueError, match="Out of the bounds of the generator."):
            profile.get_angular_acceleration_at(failure_instant)

    def test_get_angular_acceleration_at_local_orbital_frame(
        self, epoch: Instant, earth: Earth
    ):
        # The body frame rotates about the opposite of the orbital momentum, at the rate of the true anomaly h / r^2,
        # whose derivative is -2 h v_r / r^3
        kepler = self.generate_kepler(
            epoch, earth, Angle.degrees(40.0), Length.kilometers(9500.0), 0.3
        )

        interval = Interval.closed(epoch, epoch + Duration.seconds(60.0))

        kepler_orbit = Orbit(kepler, earth)
        bounded_orbit = Orbit(
            Composite([(kepler, interval)], allow_extrapolation=False), earth
        )

        for orbit in [kepler_orbit, bounded_orbit]:
            profile = Profile.constant_local_orbital_frame_pointing(
                orbit, Orbit.FrameType.VVLH
            )

            for instant in [
                interval.get_start(),
                interval.get_center(),
                interval.get_end() - Duration.seconds(0.05),
                interval.get_end(),
            ]:
                state = kepler_orbit.get_state_at(instant)

                position = state.get_position().get_coordinates()
                velocity = state.get_velocity().get_coordinates()

                angular_acceleration = (
                    -2.0
                    * np.linalg.norm(np.cross(position, velocity))
                    * np.dot(position, velocity)
                    / np.linalg.norm(position) ** 4
                )

                assert angular_acceleration < -4e-7

                assert profile.get_angular_acceleration_at(instant) == pytest.approx(
                    [0.0, -angular_acceleration, 0.0], abs=2e-9
                )

    def test_get_angular_acceleration_at_tabulated(self, epoch: Instant):
        # Spinning up at a constant rate
        angular_acceleration = 1e-4

        profile = Profile(
            TabulatedModel(
                states=[
                    State(
                        instant=epoch + Duration.seconds(time),
                        position=Position.meters((0.0, 0.0, 0.0), Frame.GCRF()),
                        velocity=Velocity.meters_per_second(
                            (0.0, 0.0, 0.0), Frame.GCRF()
                        ),
                        attitude=Quaternion(
                            [
                                0.0,
                                0.0,
                                np.sin(angular_acceleration * time**2 / 4.0),
                                np.cos(angular_acceleration * time**2 / 4.0),
                            ],
                            Quaternion.Format.XYZS,
                        ),
                        angular_velocity=(0.0, 0.0, angular_acceleration * time),
                        attitude_frame=Frame.GCRF(),
                    )
                    for time in np.arange(0.0, 101.0, 10.0)
                ],
                interpolation_type=Interpolator.Type.Linear,
            )
        )

        for time in [0.0, 0.05, 50.0, 99.95, 100.0]:
            assert profile.get_angular_acceleration_at(
                epoch + Duration.seconds(time)
            ) == pytest.approx([0.0, 0.0, angular_acceleration], abs=1e-12)

        with pytest.raises(RuntimeError):
            profile.get_angular_acceleration_at(epoch + Duration.seconds(101.0))
