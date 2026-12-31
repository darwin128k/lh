/**
 * @file alsa.c
 * @brief libasound, opened when the first audio output is.
 */

#include <lh/os/system/posix/alsa.h>

#include <dlfcn.h>

/** libasound's entry points, once loaded. */
static lh_os_system_posix_alsa_t lh_os_system_posix_alsa;

/** 0 not tried yet, 1 loaded, -1 tried and there is none, as for libX11 (x11.c). */
static int lh_os_system_posix_alsa_state;

/** Each pointer is filled from the symbol of its own name, through a `void **` for the
   reason x11.c gives. */
#define LH_OS_SYSTEM_POSIX_ALSA_LOAD(name)                                                         \
    do                                                                                             \
    {                                                                                              \
        void *symbol = dlsym(library, #name);                                                      \
        if (lh_null_eq(symbol))                                                                    \
        {                                                                                          \
            return lh_null;                                                                        \
        }                                                                                          \
        *(void **)(lh_addr_of(lh_os_system_posix_alsa.name)) = symbol;                             \
    } while (0)

/** Load libasound and every symbol the backend calls; ::lh_null when it is not there. */
const lh_os_system_posix_alsa_t *
lh_os_system_posix_alsa_open(void)
{
    /* The versioned name comes with the runtime, the bare one only with the development
       package. */
    void *library = dlopen("libasound.so.2", RTLD_NOW | RTLD_LOCAL);

    if (lh_null_eq(library))
    {
        library = dlopen("libasound.so", RTLD_NOW | RTLD_LOCAL);
    }
    if (lh_null_eq(library))
    {
        return lh_null;
    }
    LH_OS_SYSTEM_POSIX_ALSA_LOAD(snd_pcm_open);
    LH_OS_SYSTEM_POSIX_ALSA_LOAD(snd_pcm_close);
    LH_OS_SYSTEM_POSIX_ALSA_LOAD(snd_pcm_set_params);
    LH_OS_SYSTEM_POSIX_ALSA_LOAD(snd_pcm_get_params);
    LH_OS_SYSTEM_POSIX_ALSA_LOAD(snd_pcm_writei);
    LH_OS_SYSTEM_POSIX_ALSA_LOAD(snd_pcm_avail_update);
    LH_OS_SYSTEM_POSIX_ALSA_LOAD(snd_pcm_state);
    LH_OS_SYSTEM_POSIX_ALSA_LOAD(snd_pcm_start);
    LH_OS_SYSTEM_POSIX_ALSA_LOAD(snd_pcm_drop);
    LH_OS_SYSTEM_POSIX_ALSA_LOAD(snd_pcm_recover);
    /* The library stays open: every pointer above points into it. */
    return lh_addr_of(lh_os_system_posix_alsa);
}

const lh_os_system_posix_alsa_t *
lh_os_system_posix_alsa_load(void)
{
    if (lh_os_system_posix_alsa_state == 0)
    {
        lh_os_system_posix_alsa_state = lh_null_ne(lh_os_system_posix_alsa_open()) ? 1 : -1;
    }
    return lh_os_system_posix_alsa_state > 0 ? lh_addr_of(lh_os_system_posix_alsa) : lh_null;
}
