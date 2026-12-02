/**
 * @file code.h
 * @brief Optional code-placement hooks for constrained UI targets.
 *
 * The UI implementation uses these neutral hooks when a target needs code
 * split across callable memory regions. A target toolchain may define them
 * before this header is included. Ordinary targets use the empty/direct
 * defaults and do not need a bank mapper.
 */

#ifndef LH_UI_CODE_H
#define LH_UI_CODE_H

#ifndef LH_UI_CODE_BANK_0
#    define LH_UI_CODE_BANK_0
#endif
#ifndef LH_UI_CODE_BANK_1
#    define LH_UI_CODE_BANK_1
#endif
#ifndef LH_UI_CODE_BANK_2
#    define LH_UI_CODE_BANK_2
#endif
#ifndef LH_UI_CODE_BANK_3
#    define LH_UI_CODE_BANK_3
#endif
#ifndef LH_UI_DATA_BANK_0
#    define LH_UI_DATA_BANK_0
#endif
#ifndef LH_UI_CODE_NOINLINE
#    if defined(__GNUC__) || defined(__clang__)
#        define LH_UI_CODE_NOINLINE __attribute__((noinline))
#    else
#        define LH_UI_CODE_NOINLINE
#    endif
#endif
#ifndef LH_UI_CODE_BANK_0_NOINLINE
#    define LH_UI_CODE_BANK_0_NOINLINE LH_UI_CODE_BANK_0 LH_UI_CODE_NOINLINE
#endif
#ifndef LH_UI_CODE_BANK_1_NOINLINE
#    define LH_UI_CODE_BANK_1_NOINLINE LH_UI_CODE_BANK_1 LH_UI_CODE_NOINLINE
#endif
#ifndef LH_UI_CODE_BANK_2_NOINLINE
#    define LH_UI_CODE_BANK_2_NOINLINE LH_UI_CODE_BANK_2 LH_UI_CODE_NOINLINE
#endif
#ifndef LH_UI_CODE_BANK_3_NOINLINE
#    define LH_UI_CODE_BANK_3_NOINLINE LH_UI_CODE_BANK_3 LH_UI_CODE_NOINLINE
#endif
#ifndef LH_UI_CALL_CODE_BANK
#    define LH_UI_CALL_CODE_BANK(region, callback) callback()
#endif

#endif
