/********************************************************************\

   Name:         elog-image.cxx
   Created by:   Stefan Ritt

   Contents:     Built-in image functions for thumbnails of JPEG, PNG,
                 GIF and BMP attachments, so that elogd can show, scale
                 and rotate these images without ImageMagick. Other
                 formats (PDF, PostScript, TIFF, SVG, ...) still need
                 ImageMagick.

                 Images are decoded with stb_image and written with
                 stb_image_write (public domain, see src/stb/).

\********************************************************************/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <errno.h>
#include <sys/stat.h>

#ifdef _WIN32
#include <io.h>
#else
#include <unistd.h>
#include <signal.h>
#include <sys/wait.h>
#endif

#include "elog-image.h"

/* the libraries are compiled as static functions, not all of them are used */
#if defined(__GNUC__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wunused-function"
#endif
#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC diagnostic ignored "-Wreturn-local-addr" /* false positive in stbi_load_from_memory() */
/* false positive of GCC 12 in the vectorized loops of stbi__convert_format(),
   which assumes that the converted image buffer may have size 0 */
#pragma GCC diagnostic ignored "-Wstringop-overflow"
#endif

/* only the decoders needed, to keep the attack surface small */
#define STBI_ONLY_JPEG
#define STBI_ONLY_PNG
#define STBI_ONLY_GIF
#define STBI_ONLY_BMP
#define STBI_NO_STDIO
#define STBI_NO_LINEAR
#define STBI_NO_HDR
#define STBI_MAX_DIMENSIONS 20000
#define STB_IMAGE_STATIC
#define STB_IMAGE_IMPLEMENTATION
#include "stb/stb_image.h"

#define STBI_WRITE_NO_STDIO
#define STB_IMAGE_WRITE_STATIC
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "stb/stb_image_write.h"

#if defined(__GNUC__)
#pragma GCC diagnostic pop
#endif

/* limits for decoded and generated images */
#define EIMG_MAX_FILE_SIZE  (256*1024*1024)  /* bytes of an image file */
#define EIMG_MAX_PIXELS     (100*1000*1000)  /* pixels of a decoded image */
#define EIMG_MAX_SIDE       10000            /* width or height of a thumbnail */

/*------------------------------------------------------------------*/

static int has_ext(const char *file_name, const char *ext) {
   size_t lf = strlen(file_name), le = strlen(ext);
   if (lf < le)
      return 0;
   for (size_t i = 0; i < le; i++)
      if (tolower((unsigned char) file_name[lf - le + i]) != tolower((unsigned char) ext[i]))
         return 0;
   return 1;
}

int eimg_supported(const char *file_name) {
   return has_ext(file_name, ".jpg") || has_ext(file_name, ".jpeg") || has_ext(file_name, ".png") ||
          has_ext(file_name, ".gif") || has_ext(file_name, ".bmp");
}

/* read a whole file into memory, caller has to free() the buffer */
static unsigned char *read_file(const char *file_name, int *size, int max_size) {
   FILE *f = fopen(file_name, "rb");
   if (f == NULL)
      return NULL;
   if (fseek(f, 0, SEEK_END) != 0) {
      fclose(f);
      return NULL;
   }
   long len = ftell(f);
   if (len <= 0 || len > max_size) {
      fclose(f);
      return NULL;
   }
   rewind(f);
   unsigned char *buf = (unsigned char *) malloc(len);
   if (buf == NULL || fread(buf, 1, len, f) != (size_t) len) {
      free(buf);
      fclose(f);
      return NULL;
   }
   fclose(f);
   *size = (int) len;
   return buf;
}

/*------------------------------------------------------------------*/

int eimg_size(const char *file_name, int *width, int *height) {
   int size, n;

   if (!eimg_supported(file_name))
      return 0;

   /* the header is enough for stbi_info, but JPEG headers can come after large EXIF blocks */
   unsigned char *buf = read_file(file_name, &size, EIMG_MAX_FILE_SIZE);
   if (buf == NULL)
      return 0;
   int status = stbi_info_from_memory(buf, size, width, height, &n);
   free(buf);
   return status;
}

/*------------------------------------------------------------------*/

static unsigned int get_be32(const unsigned char *p) {
   return ((unsigned int) p[0] << 24) | ((unsigned int) p[1] << 16) | ((unsigned int) p[2] << 8) | p[3];
}

int eimg_thumb_info(const char *thumb_name, int *width, int *height, int *rotation) {
   unsigned char head[33], chunk[8];
   char text[64];

   *rotation = 0;
   FILE *f = fopen(thumb_name, "rb");
   if (f == NULL)
      return 0;

   /* PNG signature and IHDR chunk */
   if (fread(head, 1, sizeof(head), f) != sizeof(head) ||
       memcmp(head, "\x89PNG\r\n\x1a\n", 8) != 0 || memcmp(head + 12, "IHDR", 4) != 0) {
      fclose(f);
      return 0;
   }
   *width = (int) get_be32(head + 16);
   *height = (int) get_be32(head + 20);

   /* look for a "comment" text chunk before the image data */
   while (fread(chunk, 1, 8, f) == 8) {
      unsigned int len = get_be32(chunk);
      if (memcmp(chunk + 4, "IDAT", 4) == 0 || memcmp(chunk + 4, "IEND", 4) == 0)
         break;
      if (memcmp(chunk + 4, "tEXt", 4) == 0 && len < sizeof(text)) {
         if (fread(text, 1, len, f) != len)
            break;
         text[len] = 0;
         if (strlen(text) < len && strcmp(text, "comment") == 0 /* ImageMagick */ )
            *rotation = atoi(text + strlen(text) + 1);
         else if (strlen(text) < len && strcmp(text, "Comment") == 0)
            *rotation = atoi(text + strlen(text) + 1);
         if (fseek(f, 4, SEEK_CUR) != 0) /* CRC */
            break;
      } else if (len > 0x7FFFFFFF || fseek(f, (long) len + 4, SEEK_CUR) != 0)
         break;
   }
   fclose(f);

   *rotation = ((*rotation % 360) + 360) % 360;
   return *width > 0 && *height > 0;
}

/*------------------------------------------------------------------*/

/* EXIF orientation (1..8) of a JPEG image, 1 if not found */
static int jpeg_orientation(const unsigned char *buf, int size) {
   int pos = 2;

   if (size < 4 || buf[0] != 0xFF || buf[1] != 0xD8)
      return 1;

   while (pos + 4 <= size && buf[pos] == 0xFF) {
      int marker = buf[pos + 1];
      int len = (buf[pos + 2] << 8) | buf[pos + 3];
      if (marker == 0xDA || len < 2)    /* start of scan: no more headers */
         break;
      if (marker == 0xE1 && len >= 16 && pos + 2 + len <= size && memcmp(buf + pos + 4, "Exif\0\0", 6) == 0) {
         const unsigned char *t = buf + pos + 10;    /* TIFF header */
         int tlen = len - 8;
         int le = (t[0] == 'I' && t[1] == 'I');
         if (!le && !(t[0] == 'M' && t[1] == 'M'))
            return 1;
#define RD16(p) (le ? ((p)[0] | ((p)[1] << 8)) : (((p)[0] << 8) | (p)[1]))
#define RD32(p) (le ? ((unsigned) (p)[0] | ((unsigned) (p)[1] << 8) | ((unsigned) (p)[2] << 16) | ((unsigned) (p)[3] << 24)) \
                    : (((unsigned) (p)[0] << 24) | ((unsigned) (p)[1] << 16) | ((unsigned) (p)[2] << 8) | (unsigned) (p)[3]))
         unsigned int ifd = RD32(t + 4);
         if (ifd + 2 > (unsigned) tlen)
            return 1;
         int n = RD16(t + ifd);
         for (int i = 0; i < n; i++) {
            unsigned int e = ifd + 2 + i * 12;
            if (e + 12 > (unsigned) tlen)
               break;
            if (RD16(t + e) == 0x0112) {
               int o = RD16(t + e + 8);
               return (o >= 1 && o <= 8) ? o : 1;
            }
         }
#undef RD16
#undef RD32
         return 1;
      }
      pos += 2 + len;
   }
   return 1;
}

/* Transform an image according to an EXIF orientation code:
   2: flip horizontal, 3: rotate 180, 4: flip vertical, 5: transpose,
   6: rotate 90 clockwise, 7: transverse, 8: rotate 270 clockwise */
static unsigned char *transform(unsigned char *img, int *w, int *h, int n, int code) {
   int sw = *w, sh = *h;

   if (code < 2 || code > 8)
      return img;

   int dw = code >= 5 ? sh : sw;
   int dh = code >= 5 ? sw : sh;
   unsigned char *dst = (unsigned char *) malloc((size_t) dw * dh * n);
   if (dst == NULL) {
      free(img);
      return NULL;
   }

   for (int y = 0; y < dh; y++)
      for (int x = 0; x < dw; x++) {
         int sx, sy;
         switch (code) {
            case 2: sx = sw - 1 - x; sy = y; break;
            case 3: sx = sw - 1 - x; sy = sh - 1 - y; break;
            case 4: sx = x; sy = sh - 1 - y; break;
            case 5: sx = y; sy = x; break;
            case 6: sx = y; sy = sh - 1 - x; break;
            case 7: sx = sw - 1 - y; sy = sh - 1 - x; break;
            default: sx = sw - 1 - y; sy = x; break;  /* 8 */
         }
         memcpy(dst + ((size_t) y * dw + x) * n, img + ((size_t) sy * sw + sx) * n, n);
      }

   free(img);
   *w = dw;
   *h = dh;
   return dst;
}

/* Scale an image to dw x dh: area average when shrinking, bilinear when enlarging.
   Colors are weighted with alpha to avoid dark fringes at transparent edges. */
static unsigned char *resize(const unsigned char *src, int sw, int sh, int n, int dw, int dh) {
   unsigned char *dst = (unsigned char *) malloc((size_t) dw * dh * n);
   if (dst == NULL)
      return NULL;

   int alpha = (n == 2 || n == 4) ? n - 1 : -1;
   double fx = (double) sw / dw, fy = (double) sh / dh;

   for (int y = 0; y < dh; y++)
      for (int x = 0; x < dw; x++) {
         double acc[4] = {0, 0, 0, 0}, wsum = 0, asum = 0;
         unsigned char *d = dst + ((size_t) y * dw + x) * n;

         if (fx >= 1 && fy >= 1) {
            /* average over the source area of this pixel */
            int x0 = (int) (x * fx), x1 = (int) ((x + 1) * fx);
            int y0 = (int) (y * fy), y1 = (int) ((y + 1) * fy);
            if (x1 <= x0) x1 = x0 + 1;
            if (y1 <= y0) y1 = y0 + 1;
            if (x1 > sw) x1 = sw;
            if (y1 > sh) y1 = sh;
            for (int yy = y0; yy < y1; yy++)
               for (int xx = x0; xx < x1; xx++) {
                  const unsigned char *s = src + ((size_t) yy * sw + xx) * n;
                  double a = alpha >= 0 ? s[alpha] / 255.0 : 1;
                  for (int c = 0; c < n; c++)
                     if (c != alpha)
                        acc[c] += s[c] * a;
                  asum += a;
                  wsum += 1;
               }
         } else {
            /* bilinear interpolation */
            double sx = (x + 0.5) * fx - 0.5, sy = (y + 0.5) * fy - 0.5;
            if (sx < 0) sx = 0;
            if (sy < 0) sy = 0;
            int x0 = (int) sx, y0 = (int) sy;
            int x1 = x0 + 1 < sw ? x0 + 1 : x0, y1 = y0 + 1 < sh ? y0 + 1 : y0;
            double ax = sx - x0, ay = sy - y0;
            int px[4] = {x0, x1, x0, x1}, py[4] = {y0, y0, y1, y1};
            double pw[4] = {(1 - ax) * (1 - ay), ax * (1 - ay), (1 - ax) * ay, ax * ay};
            for (int k = 0; k < 4; k++) {
               const unsigned char *s = src + ((size_t) py[k] * sw + px[k]) * n;
               double a = (alpha >= 0 ? s[alpha] / 255.0 : 1) * pw[k];
               for (int c = 0; c < n; c++)
                  if (c != alpha)
                     acc[c] += s[c] * a;
               asum += a;
               wsum += pw[k];
            }
         }

         for (int c = 0; c < n; c++) {
            double v;
            if (c == alpha)
               v = 255.0 * asum / wsum;
            else
               v = asum > 0 ? acc[c] / asum : 0;
            d[c] = (unsigned char) (v < 0 ? 0 : v > 255 ? 255 : v + 0.5);
         }
      }

   return dst;
}

/* Compute target size from ImageMagick style geometry, return 0 if not understood */
static int parse_geometry(const char *geometry, int w, int h, int *tw, int *th) {
   double gw = 0, gh = 0;
   const char *p = geometry;
   char *end;
   int percent = 0, exact = 0, shrink_only = 0, enlarge_only = 0;

   *tw = w;
   *th = h;
   while (isspace((unsigned char) *p))
      p++;
   if (*p == 0)
      return 1;

   if (*p != 'x' && *p != 'X') {
      gw = strtod(p, &end);
      if (end == p)
         return 0;
      p = end;
   }
   if (*p == 'x' || *p == 'X') {
      p++;
      gh = strtod(p, &end);
      if (end == p)
         return 0;
      p = end;
   }
   for (; *p; p++) {
      if (*p == '%')
         percent = 1;
      else if (*p == '!')
         exact = 1;
      else if (*p == '>')
         shrink_only = 1;
      else if (*p == '<')
         enlarge_only = 1;
      else if (*p == '^' || isspace((unsigned char) *p))
         ;
      else
         return 0;
   }

   if (percent) {
      if (gh == 0)
         gh = gw;
      *tw = (int) (w * gw / 100 + 0.5);
      *th = (int) (h * gh / 100 + 0.5);
   } else {
      if (gw <= 0 && gh <= 0)
         return 0;
      if (shrink_only && (gw <= 0 || w <= gw) && (gh <= 0 || h <= gh))
         return 1;
      if (enlarge_only && (gw <= 0 || w >= gw) && (gh <= 0 || h >= gh))
         return 1;
      if (exact && gw > 0 && gh > 0) {
         *tw = (int) gw;
         *th = (int) gh;
      } else {
         double s;
         if (gw > 0 && gh > 0)
            s = gw / w < gh / h ? gw / w : gh / h;
         else if (gw > 0)
            s = gw / w;
         else
            s = gh / h;
         *tw = (int) (w * s + 0.5);
         *th = (int) (h * s + 0.5);
      }
   }

   if (*tw < 1) *tw = 1;
   if (*th < 1) *th = 1;
   return 1;
}

/* Write PNG with a "comment" text chunk containing the rotation, like ImageMagick
   "-set comment" does, so that both can read each other's thumbnails */
static int write_png(const char *file_name, const unsigned char *img, int w, int h, int n, int rotation,
                     char *error, int error_size) {
   int len;
   unsigned char *png = stbi_write_png_to_mem(img, w * n, w, h, n, &len);
   if (png == NULL) {
      snprintf(error, error_size, "Cannot encode PNG image");
      return 0;
   }

   /* tEXt chunk: length, "tEXt", "comment\0 <rotation>", CRC */
   char text[32];
   int tlen = snprintf(text, sizeof(text), "comment%c %d", 0, rotation);
   unsigned char chunk[48];
   chunk[0] = 0; chunk[1] = 0; chunk[2] = 0; chunk[3] = (unsigned char) tlen;
   memcpy(chunk + 4, "tEXt", 4);
   memcpy(chunk + 8, text, tlen);
   unsigned int crc = stbiw__crc32(chunk + 4, tlen + 4);
   chunk[8 + tlen] = (unsigned char) (crc >> 24);
   chunk[9 + tlen] = (unsigned char) (crc >> 16);
   chunk[10 + tlen] = (unsigned char) (crc >> 8);
   chunk[11 + tlen] = (unsigned char) crc;

   /* write to temporary file, then rename, so that the thumbnail is never seen half written */
   char tmp_name[4096];
   snprintf(tmp_name, sizeof(tmp_name), "%s.tmp", file_name);
   FILE *f = fopen(tmp_name, "wb");
   int ok = f != NULL;
   if (ok) {
      ok = fwrite(png, 1, 33, f) == 33 &&                       /* signature + IHDR */
           fwrite(chunk, 1, 12 + tlen, f) == (size_t) (12 + tlen) &&
           fwrite(png + 33, 1, len - 33, f) == (size_t) (len - 33);
      ok = (fclose(f) == 0) && ok;
   }
   STBIW_FREE(png);

#ifdef _WIN32
   if (ok)
      remove(file_name);
#endif
   if (ok && rename(tmp_name, file_name) != 0)
      ok = 0;
   if (!ok) {
      remove(tmp_name);
      snprintf(error, error_size, "Cannot write thumbnail \"%s\": %s", file_name, strerror(errno));
   }
   return ok;
}

static int make_thumbnail(const char *file_name, const char *thumb_name, const char *geometry, int width,
                          int rotation, char *error, int error_size) {
   int size, w, h, n, tw, th;

   unsigned char *buf = read_file(file_name, &size, EIMG_MAX_FILE_SIZE);
   if (buf == NULL) {
      snprintf(error, error_size, "Cannot read image \"%s\"", file_name);
      return 0;
   }

   if (!stbi_info_from_memory(buf, size, &w, &h, &n) || (double) w * h > EIMG_MAX_PIXELS) {
      free(buf);
      snprintf(error, error_size, "Unsupported or too large image \"%s\"", file_name);
      return 0;
   }

   int orientation = has_ext(file_name, ".jpg") || has_ext(file_name, ".jpeg") ? jpeg_orientation(buf, size) : 1;

   unsigned char *img = stbi_load_from_memory(buf, size, &w, &h, &n, 0);
   free(buf);
   if (img == NULL) {
      snprintf(error, error_size, "Cannot decode image \"%s\": %s", file_name, stbi_failure_reason());
      return 0;
   }

   /* EXIF orientation, then user rotation */
   img = transform(img, &w, &h, n, orientation);
   rotation = ((rotation % 360) + 360) % 360;
   if (img && rotation)
      img = transform(img, &w, &h, n, rotation == 90 ? 6 : rotation == 180 ? 3 : rotation == 270 ? 8 : 1);
   if (img == NULL) {
      snprintf(error, error_size, "Not enough memory for image \"%s\"", file_name);
      return 0;
   }

   if (width > 0) {
      tw = width;
      th = (int) ((double) h * width / w + 0.5);
      if (th < 1)
         th = 1;
   } else if (geometry == NULL || !parse_geometry(geometry, w, h, &tw, &th)) {
      tw = w;
      th = h;
   }

   if (tw > EIMG_MAX_SIDE || th > EIMG_MAX_SIDE) {
      double s = (double) EIMG_MAX_SIDE / (tw > th ? tw : th);
      tw = (int) (tw * s);
      th = (int) (th * s);
      if (tw < 1) tw = 1;
      if (th < 1) th = 1;
   }

   if (tw != w || th != h) {
      unsigned char *scaled = resize(img, w, h, n, tw, th);
      free(img);
      if (scaled == NULL) {
         snprintf(error, error_size, "Not enough memory for image \"%s\"", file_name);
         return 0;
      }
      img = scaled;
   }

   int status = write_png(thumb_name, img, tw, th, n, rotation, error, error_size);
   free(img);
   return status;
}

/*------------------------------------------------------------------*/

int eimg_thumbnail(const char *file_name, const char *thumb_name, const char *geometry, int width,
                   int rotation, char *error, int error_size) {
   error[0] = 0;

   if (!eimg_supported(file_name)) {
      snprintf(error, error_size, "Image format of \"%s\" not supported", file_name);
      return 0;
   }

#ifdef _WIN32
   return make_thumbnail(file_name, thumb_name, geometry, width, rotation, error, error_size);
#else
   /* decode the image in a child process, so a malformed image cannot crash or hang elogd */
   int fd[2];
   if (pipe(fd) != 0)
      return make_thumbnail(file_name, thumb_name, geometry, width, rotation, error, error_size);

   pid_t pid = fork();
   if (pid < 0) {
      close(fd[0]);
      close(fd[1]);
      return make_thumbnail(file_name, thumb_name, geometry, width, rotation, error, error_size);
   }

   if (pid == 0) {
      close(fd[0]);
      signal(SIGALRM, SIG_DFL);
      alarm(60);
      char str[1000];
      int status = make_thumbnail(file_name, thumb_name, geometry, width, rotation, str, sizeof(str));
      if (!status && write(fd[1], str, strlen(str)) < 0)
         status = 0;
      close(fd[1]);
      _exit(status ? 0 : 1);
   }

   close(fd[1]);
   int len = 0;
   ssize_t r;
   while (len < error_size - 1 && ((r = read(fd[0], error + len, error_size - 1 - len)) > 0 ||
                                   (r < 0 && errno == EINTR)))
      if (r > 0)
         len += (int) r;
   error[len] = 0;
   close(fd[0]);

   int wstatus = 0;
   while (waitpid(pid, &wstatus, 0) < 0 && errno == EINTR);

   if (WIFEXITED(wstatus) && WEXITSTATUS(wstatus) == 0)
      return 1;
   if (!error[0])
      snprintf(error, error_size, "Image processing of \"%s\" aborted", file_name);
   return 0;
#endif
}
