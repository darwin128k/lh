/**
 * @file image.h
 * @brief Native dyld / Mach-O image inspection for the Apple shared backend.
 */

#ifndef LH_SRC_OS_SYSTEM_APPLE_SHARED_IMAGE_H
#define LH_SRC_OS_SYSTEM_APPLE_SHARED_IMAGE_H

#include <lh/os/system/shared.h>

#include <mach-o/loader.h>
#include <stdint.h>

LH_COMPILER_EXTERN_C_BEGIN

/** @brief Find the dyld index for an open native handle, without retaining an extra reference. */
lh_bool_t
lh_os_system_apple_shared_find_image(lh_os_system_shared_handle_t handle, uint32_t *index);

/** @brief Open an already loaded image by its exact file name; never loads an image. */
lh_os_system_shared_handle_t
lh_os_system_apple_shared_find_name(const lh_str_ptr name);

/**
 * @brief Find a 64-bit Mach-O load command by kind.
 *
 * For LC_SEGMENT_64, optional segment_name and required protection bits filter
 * the result. Returns null for a malformed command table or no match.
 */
const struct load_command *
lh_os_system_apple_shared_find_command(const struct mach_header *header, uint32_t kind,
                                        const lh_str_ptr segment_name, int protection);

/** @brief Map a file range within a loaded segment to its readable memory address. */
const lh_byte_t *
lh_os_system_apple_shared_file_bytes(const struct segment_command_64 *segment, intptr_t slide,
                                    uint64_t offset, uint64_t size);

/** @brief Find a defined symbol in the mapped Mach-O symbol table. */
lh_ptr
lh_os_system_apple_shared_find_symbol(const struct mach_header *header, intptr_t slide,
                                     const lh_str_ptr name);

LH_COMPILER_EXTERN_C_END

#endif /* LH_SRC_OS_SYSTEM_APPLE_SHARED_IMAGE_H */
