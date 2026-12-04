/**
 * @file layout.h
 * @brief Where an archive's members are listed: a central directory, or local
 *        file headers alone.
 *
 * A complete archive ends with an end of central directory record and a central
 * directory that lists every member. An archive that was cut short — a download
 * that stopped early, a stream that never got its trailer — has neither, and its
 * members can only be found by walking the local file headers from the start.
 * ::lh_zip_t remembers which of the two it is walking.
 */

#ifndef LH_ZIP_LAYOUT_H
#define LH_ZIP_LAYOUT_H

/** @brief Where ::lh_zip_t reads the archive's members from. */
typedef enum lh_zip_layout
{
    /** Not opened yet: ::lh_zip_next hands out nothing. */
    lh_zip_layout_none = 0,

    /** A central directory: the record list of a complete archive. */
    lh_zip_layout_central_directory = 1,

    /** Local file headers only: what is left of a truncated archive. */
    lh_zip_layout_local_headers = 2
} lh_zip_layout_t;

#endif /* LH_ZIP_LAYOUT_H */
