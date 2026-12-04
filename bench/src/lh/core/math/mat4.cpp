#include <benchmark/benchmark.h>

#include <lh/core/math/mat4.h>
#include <lh/core/util/addr.h>

static void
BM_math_mat4_mul(benchmark::State &state)
{
    lh_math_vec3_t t, s;
    lh_math_vec3_init(lh_addr_of(t), 1.0f, 2.0f, 3.0f);
    lh_math_vec3_init(lh_addr_of(s), 2.0f, 3.0f, -1.0f);
    lh_math_mat4_t a, b;
    lh_math_mat4_from_translation(t, lh_addr_of(a));
    lh_math_mat4_from_scale(s, lh_addr_of(b));
    for (auto _ : state)
    {
        lh_math_mat4_mul(a, b, lh_addr_of(a));
        benchmark::DoNotOptimize(a);
    }
}
BENCHMARK(BM_math_mat4_mul);

static void
BM_math_mat4_transform_point(benchmark::State &state)
{
    lh_math_vec3_t t, p;
    lh_math_vec3_init(lh_addr_of(t), 1.0f, 2.0f, 3.0f);
    lh_math_vec3_init(lh_addr_of(p), 10.0f, 20.0f, 30.0f);
    lh_math_mat4_t m;
    lh_math_mat4_from_translation(t, lh_addr_of(m));
    for (auto _ : state)
    {
        lh_math_mat4_transform_point(m, p, lh_addr_of(p));
        benchmark::DoNotOptimize(p);
    }
}
BENCHMARK(BM_math_mat4_transform_point);

static void
BM_math_mat4_inverse(benchmark::State &state)
{
    lh_math_vec3_t t;
    lh_math_vec3_init(lh_addr_of(t), 1.0f, 2.0f, 3.0f);
    lh_math_mat4_t m;
    lh_math_mat4_from_translation(t, lh_addr_of(m));
    lh_math_mat4_t out;
    for (auto _ : state)
    {
        benchmark::DoNotOptimize(lh_math_mat4_inverse(m, lh_addr_of(out)));
        benchmark::DoNotOptimize(out);
        m = out;
    }
}
BENCHMARK(BM_math_mat4_inverse);

static void
BM_math_mat4_transpose(benchmark::State &state)
{
    lh_math_vec3_t t;
    lh_math_vec3_init(lh_addr_of(t), 1.0f, 2.0f, 3.0f);
    lh_math_mat4_t m;
    lh_math_mat4_from_translation(t, lh_addr_of(m));
    for (auto _ : state)
    {
        lh_math_mat4_transpose(m, lh_addr_of(m));
        benchmark::DoNotOptimize(m);
    }
}
BENCHMARK(BM_math_mat4_transpose);

static void
BM_math_mat4_from_quat(benchmark::State &state)
{
    lh_math_vec3_t axis, unit;
    lh_math_vec3_init(lh_addr_of(axis), -1.0f, 2.0f, 0.5f);
    lh_math_vec3_normalize(axis, lh_addr_of(unit));
    lh_math_quat_t q;
    lh_math_quat_from_axis_angle(unit, 1.3f, lh_addr_of(q));
    for (auto _ : state)
    {
        lh_math_mat4_t m;
        lh_math_mat4_from_quat(q, lh_addr_of(m));
        benchmark::DoNotOptimize(m);
    }
}
BENCHMARK(BM_math_mat4_from_quat);
