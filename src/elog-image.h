/********************************************************************\

   Name:         elog-image.h
   Created by:   Stefan Ritt

   Contents:     Built-in image functions for thumbnails of JPEG, PNG,
                 GIF and BMP attachments, used instead of ImageMagick
                 for these formats

\********************************************************************/

#ifndef ELOG_IMAGE_H
#define ELOG_IMAGE_H

/* Return 1 if the file can be handled by the built-in functions (by extension) */
int eimg_supported(const char *file_name);

/* Get width and height of an image without decoding it, return 1 on success */
int eimg_size(const char *file_name, int *width, int *height);

/* Get width, height and rotation stored in the comment of a PNG thumbnail
   (written by eimg_thumbnail() or by ImageMagick "-set comment"), return 1 on success */
int eimg_thumb_info(const char *thumb_name, int *width, int *height, int *rotation);

/* Create PNG thumbnail "thumb_name" of image "file_name". The EXIF orientation of
   JPEG images is applied first, then the image is rotated clockwise by "rotation"
   degrees (0, 90, 180, 270). If "width" > 0, the result is scaled to this width,
   else it is scaled according to "geometry" in ImageMagick syntax ("640", "640x480",
   "x480", "50%", optionally followed by "!", ">" or "<"). An empty or NULL geometry
   keeps the original size. The rotation is stored in the PNG comment. On Unix the
   image is decoded in a child process, so a malformed image cannot crash elogd.
   Return 1 on success, 0 on error with a message in "error". */
int eimg_thumbnail(const char *file_name, const char *thumb_name, const char *geometry, int width,
                   int rotation, char *error, int error_size);

#endif
