/**
 * @file fields.h
 * @brief Macro for declaring the members of ::lh_os_fs_backend_t.
 */

#ifndef LH_OS_FS_BACKEND_FIELDS_H
#define LH_OS_FS_BACKEND_FIELDS_H

/**
 * @def lh_os_fs_backend_fields(open_fn, close_fn, read_fn, write_fn, remove_fn)
 * @brief The slots of the filesystem contract: one pointer per call.
 */
#define lh_os_fs_backend_fields(open_fn, close_fn, read_fn, write_fn, remove_fn)                   \
    open_fn *open;                                                                                 \
    close_fn *close;                                                                               \
    read_fn *read;                                                                                 \
    write_fn *write;                                                                               \
    remove_fn *remove

#endif /* LH_OS_FS_BACKEND_FIELDS_H */
