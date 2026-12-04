#include <benchmark/benchmark.h>

#include <lh/core/math/quat.h>
#include <lh/core/util/addr.h>

static void
BM_math_quat_mul(benchmark::State &state)
{
    lh_math_vec3_t axis;
    lh_math_vec3_init(lh_addr_of(axis), 0.0f, 1.0f, 0.0f);
    lh_math_quat_t a, b;
    lh_math_quat_from_axis_angle(axis, 0.3f, lh_addr_of(a));
    lh_math_quat_from_axis_angle(axis, 0.7f, lh_addr_of(b));
    for (auto _ : state)
    {
        lh_math_quat_mul(a, b, lh_addr_of(a));
        benchmark::DoNotOptimize(a);
    }
}
BENCHMARK(BM_math_quat_mul);

static void
BM_math_quat_rotate(benchmark::State &state)
{
    lh_math_vec3_t axis, v;
    lh_math_vec3_init(lh_addr_of(axis), 0.0f, 1.0f, 0.0f);
    lh_math_vec3_init(lh_addr_of(v), 0.4f, -2.0f, 5.0f);
    lh_math_quat_t q;
    lh_math_quat_from_axis_angle(axis, 1.3f, lh_addr_of(q));
    for (auto _ : state)
    {
        lh_math_quat_rotate(q, v, lh_addr_of(v));
        benchmark::DoNotOptimize(v);
    }
}
BENCHMARK(BM_math_quat_rotate);

static void
BM_math_quat_from_axis_angle(benchmark::State &state)
{
    lh_math_vec3_t axis, unit;
    lh_math_vec3_init(lh_addr_of(axis), -1.0f, 2.0f, 0.5f);
    lh_math_vec3_normalize(axis, lh_addr_of(unit));
    lh_math_fscalar_t angle = 0.0f;
    for (auto _ : state)
    {
        lh_math_quat_t q;
        lh_math_quat_from_axis_angle(unit, angle, lh_addr_of(q));
        angle += 0.01f;
        benchmark::DoNotOptimize(q);
    }
}
BENCHMARK(BM_math_quat_from_axis_angle);

static void
BM_math_quat_nlerp(benchmark::State &state)
{
    lh_math_vec3_t axis;
    lh_math_vec3_init(lh_addr_of(axis), 0.0f, 1.0f, 0.0f);
    lh_math_quat_t a, b;
    lh_math_quat_from_axis_angle(axis, 0.0f, lh_addr_of(a));
    lh_math_quat_from_axis_angle(axis, 1.5f, lh_addr_of(b));
    lh_math_fscalar_t t = 0.0f;
    for (auto _ : state)
    {
        lh_math_quat_t q;
        lh_math_quat_nlerp(a, b, t, lh_addr_of(q));
        t += 0.001f;
        if (t > 1.0f)
        {
            t = 0.0f;
        }
        benchmark::DoNotOptimize(q);
    }
}
BENCHMARK(BM_math_quat_nlerp);
