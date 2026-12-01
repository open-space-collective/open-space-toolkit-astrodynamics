window.BENCHMARK_DATA = {
  "lastUpdate": 1796124458576,
  "repoUrl": "https://github.com/open-space-collective/open-space-toolkit-astrodynamics",
  "entries": {
    "Benchmark": [
      {
        "commit": {
          "author": {
            "email": "98616558+apaletta3@users.noreply.github.com",
            "name": "Antoine Paletta",
            "username": "apaletta3"
          },
          "committer": {
            "email": "noreply@github.com",
            "name": "GitHub",
            "username": "web-flow"
          },
          "distinct": true,
          "id": "ddc1924a0912bfafc89ef3a217ad21cfc2d98b1f",
          "message": "test: add new interpolators to tabulated model tests (#767)",
          "timestamp": "2026-11-17T11:28:36-08:00",
          "tree_id": "ace6c08f10031f625e49f69f9b14e454e7605538",
          "url": "https://github.com/open-space-collective/open-space-toolkit-astrodynamics/commit/ddc1924a0912bfafc89ef3a217ad21cfc2d98b1f"
        },
        "date": 1796124457062,
        "tool": "googlecpp",
        "benches": [
          {
            "name": "Access | Ground Station <> TLE/iterations:10",
            "value": 213173722.1999856,
            "unit": "ns/iter",
            "extra": "iterations: 10\ncpu: 183236647.5 ns\nthreads: 1"
          },
          {
            "name": "Access | Tabulated (ITRF out) | 1 target | 2 weeks/iterations:3",
            "value": 260.6820586666648,
            "unit": "ms/iter",
            "extra": "iterations: 3\ncpu: 260.57360599999976 ms\nthreads: 1"
          },
          {
            "name": "Access | Tabulated (GCRF out) | 1 target | 2 weeks/iterations:3",
            "value": 1144.3039923333345,
            "unit": "ms/iter",
            "extra": "iterations: 3\ncpu: 1144.0332553333335 ms\nthreads: 1"
          },
          {
            "name": "Access | Tabulated (ITRF out) | 100 targets | 1 week | Elevation/iterations:3",
            "value": 61.32309666668334,
            "unit": "ms/iter",
            "extra": "iterations: 3\ncpu: 61.24271933333366 ms\nthreads: 1"
          },
          {
            "name": "Propagation | Numerical | Spherical/iterations:10",
            "value": 1206696579.7000194,
            "unit": "ns/iter",
            "extra": "iterations: 10\ncpu: 1206524021.2000003 ns\nthreads: 1"
          },
          {
            "name": "Propagation | Numerical | EGM1984 {100, 100}/iterations:10",
            "value": 3359860076.7999983,
            "unit": "ns/iter",
            "extra": "iterations: 10\ncpu: 3359646002.700001 ns\nthreads: 1"
          },
          {
            "name": "Propagation | Numerical | EGM1996 {100, 100}/iterations:10",
            "value": 3344919022.900001,
            "unit": "ns/iter",
            "extra": "iterations: 10\ncpu: 3344690342.5000005 ns\nthreads: 1"
          },
          {
            "name": "Propagation | Numerical | EGM2008 {100, 100}/iterations:10",
            "value": 3336972554.799979,
            "unit": "ns/iter",
            "extra": "iterations: 10\ncpu: 3336741863.9000025 ns\nthreads: 1"
          },
          {
            "name": "BM_Segment_ConstantThrust_Intrack_550_to_580/iterations:1",
            "value": 0.32087300500006677,
            "unit": "s/iter",
            "extra": "iterations: 1\ncpu: 0.32081603900000744 s\nthreads: 1"
          },
          {
            "name": "BM_Segment_QLaw_Analytical_SMA_550_to_580/iterations:1",
            "value": 1.0982773689999021,
            "unit": "s/iter",
            "extra": "iterations: 1\ncpu: 1.0981704619999988 s\nthreads: 1"
          },
          {
            "name": "BM_Segment_QLaw_FiniteDifference_SMA_550_to_580/iterations:1",
            "value": 1.1819123380000747,
            "unit": "s/iter",
            "extra": "iterations: 1\ncpu: 1.1818258880000059 s\nthreads: 1"
          },
          {
            "name": "BM_Segment_QLaw_Analytical_Frozen_550_to_580/iterations:1",
            "value": 1.5072249009999723,
            "unit": "s/iter",
            "extra": "iterations: 1\ncpu: 1.5071649540000038 s\nthreads: 1"
          },
          {
            "name": "BM_Segment_ConstantThrust_Intrack_DutyCycle_550_to_580/iterations:1",
            "value": 3.0844382329999007,
            "unit": "s/iter",
            "extra": "iterations: 1\ncpu: 3.084218958000008 s\nthreads: 1"
          },
          {
            "name": "BM_Sequence_QLaw_SSO_540_to_550_SMA_AoP/iterations:1",
            "value": 2.75342410199994,
            "unit": "s/iter",
            "extra": "iterations: 1\ncpu: 2.753004983000011 s\nthreads: 1"
          },
          {
            "name": "BM_Segment_QLaw_SSO_540_to_550_SMA_AoP/iterations:1",
            "value": 2.7173879099999567,
            "unit": "s/iter",
            "extra": "iterations: 1\ncpu: 2.7170598470000016 s\nthreads: 1"
          },
          {
            "name": "BM_Segment_QLaw_SSO_540_to_550_FullHorizon/iterations:1",
            "value": 49.67559544699998,
            "unit": "s/iter",
            "extra": "iterations: 1\ncpu: 49.67062993100001 s\nthreads: 1"
          },
          {
            "name": "BM_Segment_QLaw_SSO_540_to_550_ExtractManeuvers/iterations:1",
            "value": 0.011951208999903429,
            "unit": "s/iter",
            "extra": "iterations: 1\ncpu: 0.011948380999996289 s\nthreads: 1"
          },
          {
            "name": "BM_QLaw_CalculateThrustAccelerationAt",
            "value": 11.49424264072178,
            "unit": "us/iter",
            "extra": "iterations: 60332\ncpu: 11.492919147384402 us\nthreads: 1"
          }
        ]
      }
    ]
  }
}