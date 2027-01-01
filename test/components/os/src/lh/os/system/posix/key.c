#include <lh/core/key.h>
#include <lh/core/numeric/fixed/types.h>
#include <lh/test/check.h>
#include <lh/test/list.h>

/* Backend-private (src/lh/os/system/posix/key.h), so declared here: the test
   includes only the public tree. */
lh_key_t
lh_os_system_posix_key_from_keysym(unsigned long keysym);
lh_u32_t
lh_os_system_posix_text_from_keysym(unsigned long keysym);

lh_void
os_system_posix_key_the_keys_the_ui_listens_for_are_known(lh_test_t *test)
{
    /* Return. */
    lh_test_check_eq(test, lh_os_system_posix_key_from_keysym(0xff0dUL), lh_key_enter);
    /* The keypad's Enter too. */
    lh_test_check_eq(test, lh_os_system_posix_key_from_keysym(0xff8dUL), lh_key_enter);
    lh_test_check_eq(test, lh_os_system_posix_key_from_keysym(0xff08UL), lh_key_backspace);
    lh_test_check_eq(test, lh_os_system_posix_key_from_keysym(0xff51UL), lh_key_left);
    /* The right Shift is Shift. */
    lh_test_check_eq(test, lh_os_system_posix_key_from_keysym(0xffe2UL), lh_key_shift);
    /* A letter is text, not a key. */
    lh_test_check_eq(test, lh_os_system_posix_key_from_keysym(0x61UL), lh_key_other);
}

lh_void
os_system_posix_key_latin_text_is_its_own_code_point(lh_test_t *test)
{
    lh_test_check_eq(test, lh_os_system_posix_text_from_keysym(0x41UL), 0x41U);
    /* É, Latin-1. */
    lh_test_check_eq(test, lh_os_system_posix_text_from_keysym(0xe9UL), 0xe9U);
    /* Return types nothing. */
    lh_test_check_eq(test, lh_os_system_posix_text_from_keysym(0xff0dUL), 0U);
    /* DEL is not text. */
    lh_test_check_eq(test, lh_os_system_posix_text_from_keysym(0x7fUL), 0U);
}

lh_void
os_system_posix_key_russian_letters_type_russian_letters(lh_test_t *test)
{
    /* X orders its Cyrillic keysyms ю а б ц ..., not by the alphabet, and that is
       where a table goes wrong without anybody noticing until a word is typed. */
    /* А. */
    lh_test_check_eq(test, lh_os_system_posix_text_from_keysym(0x6c1UL), 0x0430U);
    /* Ю. */
    lh_test_check_eq(test, lh_os_system_posix_text_from_keysym(0x6c0UL), 0x044eU);
    /* Ъ. */
    lh_test_check_eq(test, lh_os_system_posix_text_from_keysym(0x6dfUL), 0x044aU);
    /* А. */
    lh_test_check_eq(test, lh_os_system_posix_text_from_keysym(0x6e1UL), 0x0410U);
    /* Ъ. */
    lh_test_check_eq(test, lh_os_system_posix_text_from_keysym(0x6ffUL), 0x042aU);
    /* Ё. */
    lh_test_check_eq(test, lh_os_system_posix_text_from_keysym(0x6a3UL), 0x0451U);
    /* Ё. */
    lh_test_check_eq(test, lh_os_system_posix_text_from_keysym(0x6b3UL), 0x0401U);
    /* №. */
    lh_test_check_eq(test, lh_os_system_posix_text_from_keysym(0x6b0UL), 0x2116U);
}

lh_void
os_system_posix_key_a_unicode_keysym_is_its_code_point(lh_test_t *test)
{
    /* €. */
    lh_test_check_eq(test, lh_os_system_posix_text_from_keysym(0x010020acUL), 0x20acU);
    /* A control character is not text. */
    lh_test_check_eq(test, lh_os_system_posix_text_from_keysym(0x0100001fUL), 0U);
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(os_system_posix_key, the_keys_the_ui_listens_for_are_known),
    lh_test_entry_of(os_system_posix_key, latin_text_is_its_own_code_point),
    lh_test_entry_of(os_system_posix_key, russian_letters_type_russian_letters),
    lh_test_entry_of(os_system_posix_key, a_unicode_keysym_is_its_code_point),
};

const lh_test_list_t lh_os_system_posix_key_tests = lh_test_list_initializer(entries);
