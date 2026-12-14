window.BENCHMARK_DATA = {
  "lastUpdate": 1797250085738,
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
      },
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
          "id": "6e072a74542344d5eaecbda2e259d3b4771f1bdb",
          "message": "feat: add Composite Orbit Model (#773)\n\n* feat: add Composite Orbit Model\n\n* refactor: apply MR suggestions\n\n* refactor: improve performance and addressed MR suggestions\n\n* refactor: apply code-rabbit suggestions\n\n* refactor: make epoch and rev. number an optional pair\n\n* refactor: apply code rabbit suggestions\n\n* fix: amend Composite Cpp test\n\n---------\n\nCo-authored-by: Pau Hebrero <pau.hebrero@gmail.com>",
          "timestamp": "2026-12-14T11:41:00Z",
          "tree_id": "606ba0fa44f5183f3bbb2a743b1c0e2a548690bd",
          "url": "https://github.com/open-space-collective/open-space-toolkit-astrodynamics/commit/6e072a74542344d5eaecbda2e259d3b4771f1bdb"
        },
        "date": 1797250084773,
        "tool": "googlecpp",
        "benches": [
          {
            "name": "Access | Ground Station <> TLE/iterations:10",
            "value": 392038061.1000155,
            "unit": "ns/iter",
            "extra": "iterations: 10\ncpu: 255711855.9 ns\nthreads: 1"
          },
          {
            "name": "Access | Tabulated (ITRF out) | 1 target | 2 weeks/iterations:3",
            "value": 363.4409539999979,
            "unit": "ms/iter",
            "extra": "iterations: 3\ncpu: 363.3544046666666 ms\nthreads: 1"
          },
          {
            "name": "Access | Tabulated (GCRF out) | 1 target | 2 weeks/iterations:3",
            "value": 1580.501783333337,
            "unit": "ms/iter",
            "extra": "iterations: 3\ncpu: 1580.0020526666667 ms\nthreads: 1"
          },
          {
            "name": "Access | Tabulated (ITRF out) | 100 targets | 1 week | Elevation/iterations:3",
            "value": 79.23875433332721,
            "unit": "ms/iter",
            "extra": "iterations: 3\ncpu: 79.23682333333322 ms\nthreads: 1"
          },
          {
            "name": "Propagation | Numerical | Spherical/iterations:10",
            "value": 1675668101.8000052,
            "unit": "ns/iter",
            "extra": "iterations: 10\ncpu: 1675492692.1 ns\nthreads: 1"
          },
          {
            "name": "Propagation | Numerical | EGM1984 {100, 100}/iterations:10",
            "value": 4400993154.300011,
            "unit": "ns/iter",
            "extra": "iterations: 10\ncpu: 4400596364.7 ns\nthreads: 1"
          },
          {
            "name": "Propagation | Numerical | EGM1996 {100, 100}/iterations:10",
            "value": 4389283024.699995,
            "unit": "ns/iter",
            "extra": "iterations: 10\ncpu: 4388850925.400003 ns\nthreads: 1"
          },
          {
            "name": "Propagation | Numerical | EGM2008 {100, 100}/iterations:10",
            "value": 4379291931.600005,
            "unit": "ns/iter",
            "extra": "iterations: 10\ncpu: 4378895063.500001 ns\nthreads: 1"
          },
          {
            "name": "BM_Segment_ConstantThrust_Intrack_550_to_580/iterations:1",
            "value": 0.44571981200004984,
            "unit": "s/iter",
            "extra": "iterations: 1\ncpu: 0.4456547180000143 s\nthreads: 1"
          },
          {
            "name": "BM_Segment_QLaw_Analytical_SMA_550_to_580/iterations:1",
            "value": 1.4970842810000136,
            "unit": "s/iter",
            "extra": "iterations: 1\ncpu: 1.496902519000031 s\nthreads: 1"
          },
          {
            "name": "BM_Segment_QLaw_FiniteDifference_SMA_550_to_580/iterations:1",
            "value": 1.5892526839999732,
            "unit": "s/iter",
            "extra": "iterations: 1\ncpu: 1.5890995759999953 s\nthreads: 1"
          },
          {
            "name": "BM_Segment_QLaw_Analytical_Frozen_550_to_580/iterations:1",
            "value": 2.0885485939998603,
            "unit": "s/iter",
            "extra": "iterations: 1\ncpu: 2.0883068400000013 s\nthreads: 1"
          },
          {
            "name": "BM_Segment_ConstantThrust_Intrack_DutyCycle_550_to_580/iterations:1",
            "value": 4.438010157000008,
            "unit": "s/iter",
            "extra": "iterations: 1\ncpu: 4.4374525400000095 s\nthreads: 1"
          },
          {
            "name": "BM_Sequence_QLaw_SSO_540_to_550_SMA_AoP/iterations:1",
            "value": 3.738947342000074,
            "unit": "s/iter",
            "extra": "iterations: 1\ncpu: 3.7384660840000095 s\nthreads: 1"
          },
          {
            "name": "BM_Segment_QLaw_SSO_540_to_550_SMA_AoP/iterations:1",
            "value": 3.7145715960000416,
            "unit": "s/iter",
            "extra": "iterations: 1\ncpu: 3.71408813299999 s\nthreads: 1"
          },
          {
            "name": "BM_Segment_QLaw_SSO_540_to_550_FullHorizon/iterations:1",
            "value": 53.83193704000007,
            "unit": "s/iter",
            "extra": "iterations: 1\ncpu: 53.82688282999999 s\nthreads: 1"
          },
          {
            "name": "BM_Segment_QLaw_SSO_540_to_550_ExtractManeuvers/iterations:1",
            "value": 0.014878803999977208,
            "unit": "s/iter",
            "extra": "iterations: 1\ncpu: 0.014867889000015566 s\nthreads: 1"
          },
          {
            "name": "BM_QLaw_CalculateThrustAccelerationAt",
            "value": 14.258635417304104,
            "unit": "us/iter",
            "extra": "iterations: 49089\ncpu: 14.257793680864882 us\nthreads: 1"
          }
        ]
      }
    ]
  }
}