window.BENCHMARK_DATA = {
  "lastUpdate": 1796920585686,
  "repoUrl": "https://github.com/open-space-collective/open-space-toolkit-astrodynamics",
  "entries": {
    "Benchmark": [
      {
        "commit": {
          "author": {
            "email": "65550121+phc1990@users.noreply.github.com",
            "name": "Pau Hebrero",
            "username": "phc1990"
          },
          "committer": {
            "email": "noreply@github.com",
            "name": "GitHub",
            "username": "web-flow"
          },
          "distinct": true,
          "id": "3a2d0daf4dc5544a997962b0db664dd0b0a7c534",
          "message": "docs: improve documentation on Tabulated and SGP4 models regarding extrapolation (#775)\n\nCo-authored-by: Pau Hebrero <pau.hebrero@gmail.com>",
          "timestamp": "2026-12-10T16:11:27Z",
          "tree_id": "8a69e9e1d573d09a5694e768319e886cdca05ac3",
          "url": "https://github.com/open-space-collective/open-space-toolkit-astrodynamics/commit/3a2d0daf4dc5544a997962b0db664dd0b0a7c534"
        },
        "date": 1796920584852,
        "tool": "googlecpp",
        "benches": [
          {
            "name": "Access | Ground Station <> TLE/iterations:10",
            "value": 236503285.9999985,
            "unit": "ns/iter",
            "extra": "iterations: 10\ncpu: 201699010.59999996 ns\nthreads: 1"
          },
          {
            "name": "Access | Tabulated (ITRF out) | 1 target | 2 weeks/iterations:3",
            "value": 297.90095700000546,
            "unit": "ms/iter",
            "extra": "iterations: 3\ncpu: 297.81039633333336 ms\nthreads: 1"
          },
          {
            "name": "Access | Tabulated (GCRF out) | 1 target | 2 weeks/iterations:3",
            "value": 1256.3778593333268,
            "unit": "ms/iter",
            "extra": "iterations: 3\ncpu: 1256.0772270000002 ms\nthreads: 1"
          },
          {
            "name": "Access | Tabulated (ITRF out) | 100 targets | 1 week | Elevation/iterations:3",
            "value": 69.32225499999352,
            "unit": "ms/iter",
            "extra": "iterations: 3\ncpu: 69.31838366666672 ms\nthreads: 1"
          },
          {
            "name": "Propagation | Numerical | Spherical/iterations:10",
            "value": 1331311904.2000096,
            "unit": "ns/iter",
            "extra": "iterations: 10\ncpu: 1330995269.8000002 ns\nthreads: 1"
          },
          {
            "name": "Propagation | Numerical | EGM1984 {100, 100}/iterations:10",
            "value": 3196763757.499997,
            "unit": "ns/iter",
            "extra": "iterations: 10\ncpu: 3196577958.8999996 ns\nthreads: 1"
          },
          {
            "name": "Propagation | Numerical | EGM1996 {100, 100}/iterations:10",
            "value": 3199067019.499995,
            "unit": "ns/iter",
            "extra": "iterations: 10\ncpu: 3198881841.7 ns\nthreads: 1"
          },
          {
            "name": "Propagation | Numerical | EGM2008 {100, 100}/iterations:10",
            "value": 3190319474.200015,
            "unit": "ns/iter",
            "extra": "iterations: 10\ncpu: 3190160782.9000015 ns\nthreads: 1"
          },
          {
            "name": "BM_Segment_ConstantThrust_Intrack_550_to_580/iterations:1",
            "value": 0.3549138780000476,
            "unit": "s/iter",
            "extra": "iterations: 1\ncpu: 0.35489626599999724 s\nthreads: 1"
          },
          {
            "name": "BM_Segment_QLaw_Analytical_SMA_550_to_580/iterations:1",
            "value": 1.1800263880000443,
            "unit": "s/iter",
            "extra": "iterations: 1\ncpu: 1.179955512999996 s\nthreads: 1"
          },
          {
            "name": "BM_Segment_QLaw_FiniteDifference_SMA_550_to_580/iterations:1",
            "value": 1.2812121579999598,
            "unit": "s/iter",
            "extra": "iterations: 1\ncpu: 1.2811671670000209 s\nthreads: 1"
          },
          {
            "name": "BM_Segment_QLaw_Analytical_Frozen_550_to_580/iterations:1",
            "value": 1.6437008169999672,
            "unit": "s/iter",
            "extra": "iterations: 1\ncpu: 1.6436161769999984 s\nthreads: 1"
          },
          {
            "name": "BM_Segment_ConstantThrust_Intrack_DutyCycle_550_to_580/iterations:1",
            "value": 3.806305011999939,
            "unit": "s/iter",
            "extra": "iterations: 1\ncpu: 3.8059688310000013 s\nthreads: 1"
          },
          {
            "name": "BM_Sequence_QLaw_SSO_540_to_550_SMA_AoP/iterations:1",
            "value": 2.6894003499999712,
            "unit": "s/iter",
            "extra": "iterations: 1\ncpu: 2.6892702940000106 s\nthreads: 1"
          },
          {
            "name": "BM_Segment_QLaw_SSO_540_to_550_SMA_AoP/iterations:1",
            "value": 2.685836800000061,
            "unit": "s/iter",
            "extra": "iterations: 1\ncpu: 2.6856761090000134 s\nthreads: 1"
          },
          {
            "name": "BM_Segment_QLaw_SSO_540_to_550_FullHorizon/iterations:1",
            "value": 50.16483069499998,
            "unit": "s/iter",
            "extra": "iterations: 1\ncpu: 50.16167465999999 s\nthreads: 1"
          },
          {
            "name": "BM_Segment_QLaw_SSO_540_to_550_ExtractManeuvers/iterations:1",
            "value": 0.012684532000037052,
            "unit": "s/iter",
            "extra": "iterations: 1\ncpu: 0.012681928999995762 s\nthreads: 1"
          },
          {
            "name": "BM_QLaw_CalculateThrustAccelerationAt",
            "value": 11.881236112057016,
            "unit": "us/iter",
            "extra": "iterations: 58756\ncpu: 11.88097120294114 us\nthreads: 1"
          }
        ]
      }
    ]
  }
}