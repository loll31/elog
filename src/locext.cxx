/********************************************************************\

  Name:         locext.c
  Created by:   Stefan Ritt
  Copyright 2000 + Stefan Ritt

  ELOG is free software: you can redistribute it and/or modify
  it under the terms of the GNU General Public License as published by
  the Free Software Foundation, either version 3 of the License, or
  (at your option) any later version.

  ELOG is distributed in the hope that it will be useful,
  but WITHOUT ANY WARRANTY; without even the implied warranty of
  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
  GNU General Public License for more details.

  You should have received a copy of the GNU General Public License
  along with ELOG.  If not, see <http://www.gnu.org/licenses/>.




  Contents:     Extract all localization strings from elogd and put
                them into eloglang.xxxx

  $Id$

\********************************************************************/

#include <stdio.h>
#include <sys/types.h>
#include <fcntl.h>
#include <stdarg.h>
#include <string.h>
#include <stdlib.h>
#include <assert.h>
#include <ctype.h>

#ifdef _WIN32
#include <windows.h>
#include <io.h>
#else
#define O_BINARY 0
#include <unistd.h>
#endif

void read_buf(char *filename, char **buf)
{
   int fh, size, i;

   fh = open(filename, O_RDONLY | O_BINARY);
   if (fh < 0) {
      printf("Cannot open file \"%s\"\n", filename);
      exit(1);
   }

   size = lseek(fh, 0, SEEK_END);
   lseek(fh, 0, SEEK_SET);

   *buf = (char *)malloc(size + 1);
   assert(*buf);

   i = read(fh, *buf, size);
   if (i != size) {
      printf("Cannot read file \"%s\"\n", filename);
      exit(1);
   }
   (*buf)[size] = 0;
   close(fh);
}

/*------------------------------------------------------------------*/

int scan_file(char *infile, char *outfile)
{
   int i, fho, size, first;
   size_t len;
   /* line holds str plus " = " and the line ending */
   char *buf, *bufout, *p, *p2, *p3, str[1000], line[sizeof(str) + 16], eol[3];
   char **found = NULL;
   int n_found = 0;

   read_buf(infile, &buf);

   /* append new lines with the line ending the language file already uses */
   read_buf(outfile, &bufout);
   p = strchr(bufout, '\n');
   strcpy(eol, (p && p > bufout && *(p - 1) == '\r') ? "\r\n" : "\n");
   free(bufout);

   p = buf;
   first = 1;

   do {
      p = strstr(p, "loc(\"");
      if (!p)
         break;

      /* check that we did not find "malloc(" */
      if (isalpha(*(p - 1))) {
         p++;
         continue;
      }

      p += 5;
      p2 = p;
      while (*p2) {
         if (*p2 == '"' && *(p2 - 1) != '\\')
            break;
         p2++;
      }

      size = (int) (p2 - p);
      if (size >= (int) sizeof(str)) {
         printf("Error: string too long\n");
         free(buf);
         return 1;
      }

      memset(str, 0, sizeof(str));
      memcpy(str, p, size < (int) sizeof(str) ? size : (int) sizeof(str));

      /* convert \" to " */
      for (p2 = str; *p2; p2++)
         if (*p2 == '\\')
            memmove(p2, p2 + 1, strlen(p2 + 1) + 1);

      /* remember string for the removal of obsolete strings below */
      found = (char **) realloc(found, sizeof(char *) * (n_found + 1));
      assert(found);
      found[n_found++] = strdup(str);

      /* check if string exists in output file */
      sprintf(line, "\n%s =", str);
      read_buf(outfile, &bufout);
      p2 = strstr(bufout, line);

      if (p2 == NULL) {
         /* append string to output file */
         fho = open(outfile, O_CREAT | O_WRONLY | O_APPEND | O_BINARY, 644);
         if (fho < 0) {
            printf("Cannot open file \"%s\" for append\n", outfile);
            return 1;
         }

         if (first && !strstr(bufout, "please translate following")) {
            sprintf(line, "%s#%s#---- please translate following items and then remove this comment ----#%s#%s",
                    eol, eol, eol, eol);
            write(fho, line, strlen(line));

            first = 0;
         }

         sprintf(line, "%s = %s", str, eol);
         write(fho, line, strlen(line));
         close(fho);

         printf("Added string: ");
         puts(str);
      }

      free(bufout);

   } while (1);

   /* now remove obsolete strings */
   read_buf(outfile, &bufout);
   p = bufout;
   do {
      /* copy the line for the comparison, but always skip the whole line */
      len = strcspn(p, "\r\n");
      memcpy(line, p, len < sizeof(line) ? len : sizeof(line) - 1);
      line[len < sizeof(line) ? len : sizeof(line) - 1] = 0;
      p2 = p;
      p += len;
      while (*p == '\r' || *p == '\n')
         p++;

      if (line[0] == '#' || line[0] == ';' || strlen(line) <= 1)
         continue;

      /* keep the line if it is "<string> = ..." for a string found in the source.
         Compare with the strings as extracted above, so strings containing quotes
         or '=' are recognized as well */
      for (i = 0; i < n_found; i++) {
         size = (int) strlen(found[i]);
         if (strncmp(line, found[i], size) == 0) {
            p3 = line + size;
            while (*p3 == ' ')
               p3++;
            if (*p3 == '=')
               break;
         }
      }
      if (i < n_found)
         continue;

      printf("Removed string: ");
      puts(line);

      /* if not found, remove line */
      memmove(p2, p, strlen(p) + 1);
      p = p2;

   } while (*p);

   fho = open(outfile, O_CREAT | O_WRONLY | O_BINARY | O_TRUNC, 644);
   if (fho < 0) {
      printf("Cannot open file \"%s\" for output\n", outfile);
      return 1;
   }
   write(fho, bufout, strlen(bufout));
   close(fho);


   free(bufout);
   free(buf);
   for (i = 0; i < n_found; i++)
      free(found[i]);
   free(found);
   return 0;
}

/*------------------------------------------------------------------*/

int main(int argc, char *argv[])
{
   int status;

   if (argc != 3) {
      printf("Usage: %s <file.c> <language file>\n", argv[0]);
      return 1;
   }

   status = scan_file(argv[1], argv[2]);
   return status;
}
