/**
 * @file image.c
 * @brief Native dyld and Mach-O image inspection for the shared backend.
 *
 * The dyld indexed introspection API is not thread-safe against concurrent
 * unrelated image loading/unloading; callers must serialize such operations.
 */

#include <lh/os/system/apple/shared/image.h>

#include <lh/core/assert.h>
#include <lh/core/char/map.h>
#include <lh/core/util/str/ptr.h>
#include <lh/os/system/error/capture.h>

#include <dlfcn.h>
#include <errno.h>
#include <mach-o/dyld.h>
#include <mach-o/nlist.h>
#include <mach/vm_prot.h>

lh_bool_t
lh_os_system_apple_shared_find_image(lh_os_system_shared_handle_t handle, uint32_t *index)
{
    lh_assert_runtime_ref(handle);
    lh_assert_runtime_ref(index);

    /* The main executable is opened by null, not by its file name. */
    const lh_os_system_shared_handle_t program = dlopen(lh_null, RTLD_NOW);
    if (lh_null_ne(program))
    {
        const lh_bool_t match = handle == program;
        dlclose(program);
        if (match)
        {
            *index = 0U;
            return lh_bool_true;
        }
    }

    const uint32_t count = _dyld_image_count();
    for (uint32_t i = 1U; i < count; ++i)
    {
        const char *path = _dyld_get_image_name(i);
        if (lh_null_eq(path))
        {
            continue;
        }
        lh_ptr const candidate = dlopen(path, RTLD_NOW | RTLD_NOLOAD);
        if (lh_null_ne(candidate))
        {
            const lh_bool_t match = candidate == handle;
            dlclose(candidate);
            if (match)
            {
                *index = i;
                return lh_bool_true;
            }
        }
    }
    errno = ENOENT;
    lh_os_system_error_capture();
    return lh_bool_false;
}

lh_os_system_shared_handle_t
lh_os_system_apple_shared_find_name(lh_str_cptr name)
{
    lh_assert_runtime_ref(name);
    const uint32_t count = _dyld_image_count();
    const lh_usize_t name_size = lh_str_ptr_len(name);
    const lh_bool_t bare =
        lh_null_eq(lh_str_ptr_find_of_char(name, name_size, lh_char_map_slash));

    for (uint32_t i = 1U; i < count; ++i)
    {
        const char *path = _dyld_get_image_name(i);
        if (lh_null_eq(path))
        {
            continue;
        }
        const char *file = path;
        if (bare)
        {
            const char *slash =
                lh_str_ptr_rfind_of_char(path, lh_str_ptr_len(path), lh_char_map_slash);
            if (lh_null_ne(slash))
            {
                file = slash + 1;
            }
        }
        if (lh_str_ptr_equals(file, name, lh_bool_false))
        {
            lh_ptr const handle = dlopen(path, RTLD_NOW | RTLD_NOLOAD);
            if (lh_null_ne(handle))
            {
                return handle;
            }
        }
    }
    return lh_null;
}

const struct load_command *
lh_os_system_apple_shared_find_command(const struct mach_header *header, uint32_t kind,
                                        lh_str_cptr segment_name, int protection)
{
    if (lh_null_eq(header) || header->magic != MH_MAGIC_64)
    {
        return lh_null;
    }
    const struct mach_header_64 *mh = (const struct mach_header_64 *)header;
    const lh_byte_t *bytes = (const lh_byte_t *)(mh + 1);
    uint32_t remaining = mh->sizeofcmds;

    for (uint32_t i = 0U; i < mh->ncmds; ++i)
    {
        if (remaining < sizeof(struct load_command))
        {
            return lh_null;
        }
        const struct load_command *command = (const struct load_command *)bytes;
        if (command->cmdsize < sizeof(*command) || command->cmdsize > remaining ||
            command->cmdsize % 8U != 0U)
        {
            return lh_null;
        }
        if (command->cmd == kind)
        {
            if (kind != LC_SEGMENT_64)
            {
                return command;
            }
            if (command->cmdsize < sizeof(struct segment_command_64))
            {
                return lh_null;
            }
            const struct segment_command_64 *segment = (const struct segment_command_64 *)command;
            const char *end = lh_str_ptr_find_of_null_terminator_by_size(
                segment->segname, sizeof(segment->segname));
            const lh_usize_t length =
                lh_null_eq(end) ? sizeof(segment->segname) : (lh_usize_t)(end - segment->segname);
            if ((segment->initprot & protection) == protection &&
                (lh_null_eq(segment_name) ||
                 lh_str_ptr_equals_by_size(segment->segname, length, segment_name,
                                           lh_str_ptr_len(segment_name), lh_bool_false)))
            {
                return command;
            }
        }
        bytes += command->cmdsize;
        remaining -= command->cmdsize;
    }
    return lh_null;
}

const lh_byte_t *
lh_os_system_apple_shared_file_bytes(const struct segment_command_64 *segment, intptr_t slide,
                                    uint64_t offset, uint64_t size)
{
    lh_assert_runtime_ref(segment);
    if ((segment->initprot & VM_PROT_READ) == 0 || offset < segment->fileoff)
    {
        return lh_null;
    }
    const uint64_t relative = offset - segment->fileoff;
    if (relative > segment->filesize || size > segment->filesize - relative ||
        relative > segment->vmsize || size > segment->vmsize - relative)
    {
        return lh_null;
    }
    return (const lh_byte_t *)(uintptr_t)(segment->vmaddr + (uintptr_t)slide + relative);
}

lh_ptr
lh_os_system_apple_shared_find_symbol(const struct mach_header *header, intptr_t slide,
                                     lh_str_cptr name)
{
    lh_assert_runtime_ref(name);
    const struct symtab_command *symtab = (const struct symtab_command *)
        lh_os_system_apple_shared_find_command(header, LC_SYMTAB, lh_null, 0);
    const struct segment_command_64 *linkedit = (const struct segment_command_64 *)
        lh_os_system_apple_shared_find_command(header, LC_SEGMENT_64, "__LINKEDIT", VM_PROT_READ);
    if (lh_null_eq(symtab) || lh_null_eq(linkedit) || symtab->cmdsize < sizeof(*symtab))
    {
        return lh_null;
    }

    const struct nlist_64 *symbols = (const struct nlist_64 *)
        lh_os_system_apple_shared_file_bytes(linkedit, slide, symtab->symoff,
                                             (uint64_t)symtab->nsyms * sizeof(*symbols));
    const char *strings = (const char *)
        lh_os_system_apple_shared_file_bytes(linkedit, slide, symtab->stroff, symtab->strsize);
    if (lh_null_eq(symbols) || lh_null_eq(strings))
    {
        return lh_null;
    }

    const lh_usize_t name_size = lh_str_ptr_len(name);
    for (uint32_t i = 0U; i < symtab->nsyms; ++i)
    {
        const struct nlist_64 *symbol = symbols + i;
        const uint32_t offset = symbol->n_un.n_strx;
        if ((symbol->n_type & N_STAB) != 0 || (symbol->n_type & N_TYPE) != N_SECT ||
            symbol->n_value == 0U || offset >= symtab->strsize)
        {
            continue;
        }
        const char *spelling = strings + offset;
        const char *end = lh_str_ptr_find_of_null_terminator_by_size(
            spelling, symtab->strsize - offset);
        /* Mach-O C symbols begin with an underscore. The LH name does not. */
        if (lh_null_ne(end) && end > spelling && *spelling == lh_char_map_underscore &&
            lh_str_ptr_equals_by_size(spelling + 1, (lh_usize_t)(end - spelling - 1),
                                       name, name_size, lh_bool_false))
        {
            return (lh_ptr)(uintptr_t)(symbol->n_value + (uintptr_t)slide);
        }
    }
    return lh_null;
}
