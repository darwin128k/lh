/**
 * @file winmm.h
 * @brief Backend-private: the part of winmm.dll the Windows audio output uses, declared
 *        by us instead of `<windows.h>`.
 *
 * Same rules as kernel32.h. Everything here exists since Windows 95 / NT 3.1.
 */

#ifndef LH_SRC_OS_SYSTEM_WIN_WINMM_H
#define LH_SRC_OS_SYSTEM_WIN_WINMM_H

#include <lh/os/system/win/types.h>

/** `HWAVEOUT`. */
typedef lh_ptr lh_os_system_win_hwaveout_t;

/** `WAVE_MAPPER`: whatever output the user has chosen. */
#define LH_OS_SYSTEM_WIN_WAVE_MAPPER 0xFFFFFFFFU
/** `WAVE_FORMAT_PCM`. */
#define LH_OS_SYSTEM_WIN_WAVE_FORMAT_PCM 1U
/** `CALLBACK_NULL`: nobody is told of a played block; its flags are looked at. */
#define LH_OS_SYSTEM_WIN_CALLBACK_NULL 0UL
/** `MMSYSERR_NOERROR`. */
#define LH_OS_SYSTEM_WIN_MMSYSERR_NOERROR 0U
/** `WHDR_DONE`: the block has been played. */
#define LH_OS_SYSTEM_WIN_WHDR_DONE 0x00000001UL

/**
 * @struct lh_os_system_win_waveformatex
 * @brief `WAVEFORMATEX`, packed to 18 bytes as `mmsystem.h` has it.
 */
#pragma pack(push, 1)

struct lh_os_system_win_waveformatex
{
    lh_os_system_win_word_t wFormatTag;       /**< ::LH_OS_SYSTEM_WIN_WAVE_FORMAT_PCM */
    lh_os_system_win_word_t nChannels;        /**< samples of a frame */
    lh_os_system_win_dword_t nSamplesPerSec;  /**< frames per second */
    lh_os_system_win_dword_t nAvgBytesPerSec; /**< bytes per second */
    lh_os_system_win_word_t nBlockAlign;      /**< bytes of a frame */
    lh_os_system_win_word_t wBitsPerSample;   /**< 16 */
    lh_os_system_win_word_t cbSize;           /**< 0 for PCM */
};

#pragma pack(pop)
/** @copybrief lh_os_system_win_waveformatex */
typedef struct lh_os_system_win_waveformatex lh_os_system_win_waveformatex_t;

/**
 * @struct lh_os_system_win_wavehdr
 * @brief `WAVEHDR`: one block of samples, the driver's from the write until it is played.
 */
struct lh_os_system_win_wavehdr
{
    lh_ptr lpData;                            /**< the samples */
    lh_os_system_win_dword_t dwBufferLength;  /**< bytes of them */
    lh_os_system_win_dword_t dwBytesRecorded; /**< of recording only */
    lh_usize_t dwUser;                        /**< ours; not used */
    lh_os_system_win_dword_t dwFlags;         /**< ::LH_OS_SYSTEM_WIN_WHDR_DONE and others */
    lh_os_system_win_dword_t dwLoops;         /**< not used */
    struct lh_os_system_win_wavehdr *lpNext;  /**< the driver's */
    lh_usize_t reserved;                      /**< the driver's */
};
/** @copybrief lh_os_system_win_wavehdr */
typedef struct lh_os_system_win_wavehdr lh_os_system_win_wavehdr_t;

/** Open an output for a format. */
LH_OS_SYSTEM_WIN_IMPORT lh_os_system_win_uint_t LH_OS_SYSTEM_WIN_CALL
waveOutOpen(lh_os_system_win_hwaveout_t *phwo, lh_os_system_win_uint_t uDeviceID,
            const lh_os_system_win_waveformatex_t *pwfx, lh_usize_t dwCallback,
            lh_usize_t dwInstance, lh_os_system_win_dword_t fdwOpen);

/** Stop, and give every block back. */
LH_OS_SYSTEM_WIN_IMPORT lh_os_system_win_uint_t LH_OS_SYSTEM_WIN_CALL
waveOutReset(lh_os_system_win_hwaveout_t hwo);

/** Close an output that has no blocks left. */
LH_OS_SYSTEM_WIN_IMPORT lh_os_system_win_uint_t LH_OS_SYSTEM_WIN_CALL
waveOutClose(lh_os_system_win_hwaveout_t hwo);

/** @{ */
/** Lock a block for the driver, hand it over, and unlock it again. */
LH_OS_SYSTEM_WIN_IMPORT lh_os_system_win_uint_t LH_OS_SYSTEM_WIN_CALL
waveOutPrepareHeader(lh_os_system_win_hwaveout_t hwo, lh_os_system_win_wavehdr_t *pwh,
                     lh_os_system_win_uint_t cbwh);

LH_OS_SYSTEM_WIN_IMPORT lh_os_system_win_uint_t LH_OS_SYSTEM_WIN_CALL
waveOutWrite(lh_os_system_win_hwaveout_t hwo, lh_os_system_win_wavehdr_t *pwh,
             lh_os_system_win_uint_t cbwh);

LH_OS_SYSTEM_WIN_IMPORT lh_os_system_win_uint_t LH_OS_SYSTEM_WIN_CALL
waveOutUnprepareHeader(lh_os_system_win_hwaveout_t hwo, lh_os_system_win_wavehdr_t *pwh,
                       lh_os_system_win_uint_t cbwh);
/** @} */

#endif /* LH_SRC_OS_SYSTEM_WIN_WINMM_H */
