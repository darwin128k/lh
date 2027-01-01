/**
 * @file near.h
 * @brief Checks of floating-point numbers.
 *
 * Apart from `lh/test/check.h`: a board without an FPU that does not test such numbers
 * needs none of the arithmetic.
 */

#ifndef LH_TEST_NEAR_H
#define LH_TEST_NEAR_H

#include <lh/core/numeric/float.h>
#include <lh/test/check.h>

/**
 * @def LH_TEST_NEAR_STEPS
 * @brief How many `float`s ::lh_test_check_float_eq lets lie between two equal ones.
 */
#define LH_TEST_NEAR_STEPS 4

LH_COMPILER_EXTERN_C_BEGIN

/**
 * @brief Tell a failure that shows @p left and @p right, unless @p holds.
 *
 * @return @p holds, so that a caller can stop.
 */
lh_bool_t
lh_test_near_tell(lh_test_t *self, lh_bool_t holds, double left, double right, lh_str_cptr file,
                  lh_uint_t line, lh_str_cptr expression);

/**
 * @brief Check that @p left stands in @p relation to @p right; a NaN stands only in
 *        ::lh_test_relation_ne to anything.
 */
lh_bool_t
lh_test_near_compare_at(lh_test_t *self, lh_test_relation_t relation, double left, double right,
                        lh_str_cptr file, lh_uint_t line, lh_str_cptr expression);

/** @brief Check that the two are @p distance apart at most; a NaN is near nothing. */
lh_bool_t
lh_test_near_at(lh_test_t *self, double left, double right, double distance, lh_str_cptr file,
                lh_uint_t line, lh_str_cptr expression);

/** @brief Check that the two are ::LH_TEST_NEAR_STEPS `float`s apart at most. */
lh_bool_t
lh_test_near_float_at(lh_test_t *self, lh_float_t left, lh_float_t right, lh_str_cptr file,
                      lh_uint_t line, lh_str_cptr expression);

/** @brief @p number in thousandths, for ::lh_test_at_real; the ends of the type at most. */
lh_sllong_t
lh_test_near_get_thousandths(double number);

LH_COMPILER_EXTERN_C_END

/**
 * @def lh_test_check_near(test, left, right, distance)
 * @brief Two numbers are @p distance apart at most; `0` for the same number.
 */
#define lh_test_check_near(test, left, right, distance)                                            \
    ((lh_void)lh_test_near_at((test), (left), (right), (distance), __FILE__, __LINE__,             \
                              "|" #left " - " #right "| <= " #distance))

/**
 * @def lh_test_require_near(test, left, right, distance)
 * @brief ::lh_test_check_near, or the test ends here.
 */
#define lh_test_require_near(test, left, right, distance)                                          \
    lh_test_or_return(lh_test_near_at((test), (left), (right), (distance), __FILE__, __LINE__,     \
                                      "|" #left " - " #right "| <= " #distance))

/**
 * @def lh_test_check_float_eq(test, left, right)
 * @brief Two `float`s are equal but for the last rounding.
 */
#define lh_test_check_float_eq(test, left, right)                                                  \
    ((lh_void)lh_test_near_float_at((test), (left), (right), __FILE__, __LINE__,                   \
                                    #left " == " #right))

/**
 * @def lh_test_check_real_eq(test, left, right)
 * @brief `left == right` for floating-point numbers.
 */
#define lh_test_check_real_eq(test, left, right)                                                   \
    ((lh_void)lh_test_near_compare_at((test), lh_test_relation_eq, (left), (right), __FILE__,      \
                                      __LINE__, #left " == " #right))

/**
 * @def lh_test_require_real_eq(test, left, right)
 * @brief ::lh_test_check_real_eq, or the test ends here.
 */
#define lh_test_require_real_eq(test, left, right)                                                 \
    lh_test_or_return(lh_test_near_compare_at((test), lh_test_relation_eq, (left), (right),        \
                                              __FILE__, __LINE__, #left " == " #right))

/**
 * @def lh_test_check_real_ne(test, left, right)
 * @brief `left != right` for floating-point numbers.
 */
#define lh_test_check_real_ne(test, left, right)                                                   \
    ((lh_void)lh_test_near_compare_at((test), lh_test_relation_ne, (left), (right), __FILE__,      \
                                      __LINE__, #left " != " #right))

/**
 * @def lh_test_require_real_ne(test, left, right)
 * @brief ::lh_test_check_real_ne, or the test ends here.
 */
#define lh_test_require_real_ne(test, left, right)                                                 \
    lh_test_or_return(lh_test_near_compare_at((test), lh_test_relation_ne, (left), (right),        \
                                              __FILE__, __LINE__, #left " != " #right))

/**
 * @def lh_test_check_real_lt(test, left, right)
 * @brief `left < right` for floating-point numbers.
 */
#define lh_test_check_real_lt(test, left, right)                                                   \
    ((lh_void)lh_test_near_compare_at((test), lh_test_relation_lt, (left), (right), __FILE__,      \
                                      __LINE__, #left " < " #right))

/**
 * @def lh_test_require_real_lt(test, left, right)
 * @brief ::lh_test_check_real_lt, or the test ends here.
 */
#define lh_test_require_real_lt(test, left, right)                                                 \
    lh_test_or_return(lh_test_near_compare_at((test), lh_test_relation_lt, (left), (right),        \
                                              __FILE__, __LINE__, #left " < " #right))

/**
 * @def lh_test_check_real_le(test, left, right)
 * @brief `left <= right` for floating-point numbers.
 */
#define lh_test_check_real_le(test, left, right)                                                   \
    ((lh_void)lh_test_near_compare_at((test), lh_test_relation_le, (left), (right), __FILE__,      \
                                      __LINE__, #left " <= " #right))

/**
 * @def lh_test_require_real_le(test, left, right)
 * @brief ::lh_test_check_real_le, or the test ends here.
 */
#define lh_test_require_real_le(test, left, right)                                                 \
    lh_test_or_return(lh_test_near_compare_at((test), lh_test_relation_le, (left), (right),        \
                                              __FILE__, __LINE__, #left " <= " #right))

/**
 * @def lh_test_check_real_gt(test, left, right)
 * @brief `left > right` for floating-point numbers.
 */
#define lh_test_check_real_gt(test, left, right)                                                   \
    ((lh_void)lh_test_near_compare_at((test), lh_test_relation_gt, (left), (right), __FILE__,      \
                                      __LINE__, #left " > " #right))

/**
 * @def lh_test_require_real_gt(test, left, right)
 * @brief ::lh_test_check_real_gt, or the test ends here.
 */
#define lh_test_require_real_gt(test, left, right)                                                 \
    lh_test_or_return(lh_test_near_compare_at((test), lh_test_relation_gt, (left), (right),        \
                                              __FILE__, __LINE__, #left " > " #right))

/**
 * @def lh_test_check_real_ge(test, left, right)
 * @brief `left >= right` for floating-point numbers.
 */
#define lh_test_check_real_ge(test, left, right)                                                   \
    ((lh_void)lh_test_near_compare_at((test), lh_test_relation_ge, (left), (right), __FILE__,      \
                                      __LINE__, #left " >= " #right))

/**
 * @def lh_test_require_real_ge(test, left, right)
 * @brief ::lh_test_check_real_ge, or the test ends here.
 */
#define lh_test_require_real_ge(test, left, right)                                                 \
    lh_test_or_return(lh_test_near_compare_at((test), lh_test_relation_ge, (left), (right),        \
                                              __FILE__, __LINE__, #left " >= " #right))

/**
 * @def lh_test_at_real(test, number)
 * @brief ::lh_test_at for a floating-point number; a failure shows it in thousandths.
 */
#define lh_test_at_real(test, number)                                                              \
    lh_test_enter((test), #number " * 1000",                                                       \
                  lh_test_value_from_sint(lh_test_near_get_thousandths(number)))

#endif /* LH_TEST_NEAR_H */
