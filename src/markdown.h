/********************************************************************\

  Name:         markdown.h
  Created by:   Stefan Ritt

  Contents:     Small, dependency free Markdown to HTML converter
                used by elogd for entries with "Markdown" encoding.

                Supported: ATX and setext headings, paragraphs, hard
                line breaks, emphasis, strong emphasis, strikethrough,
                inline code, fenced and indented code blocks, block
                quotes, ordered, unordered and task lists, tables,
                horizontal rules, inline and reference links, images,
                autolinks and backslash escapes.

                Raw HTML in the source is always escaped, so the output
                is safe to embed into a page.

\********************************************************************/

#ifndef ELOG_MARKDOWN_H
#define ELOG_MARKDOWN_H

/* Rewrite a link or image URL. For links, write the link target into href.
   For images, write the image source into src and the target of a link
   around the image into href (leave href empty for no link). The URL
   passed in has backslash escapes already removed. URLs which execute
   code (javascript:, vbscript:, data:) are blocked after this call. */
typedef void (*MD_URL_FUNC)(void *ctx, const char *url, int is_image, char *href, int href_size,
                            char *src, int src_size);

typedef struct {
   MD_URL_FUNC url_func;   /* optional URL rewriting, may be NULL */
   void *ctx;              /* passed to url_func */
   int hard_breaks;        /* render every newline inside a paragraph as <br> */
   int autolink;           /* turn bare http://, https://, ftp://, mailto:, elog: and www. into links */
   int highlight;          /* treat search highlighting markers (see below) as highlighting */
} MD_OPTIONS;

/* Search highlighting as produced by elogd's highlight_searchtext(..., hidden=TRUE) */
#define MD_HIGHLIGHT_START "\001B\004style=\003color:black;background-color:#ffff66\003\002"
#define MD_HIGHLIGHT_END   "\001/B\002"

/* Convert Markdown text to HTML. Returns a malloc'ed, zero terminated string
   which has to be freed by the caller, or NULL if out of memory. */
char *md_to_html(const char *text, const MD_OPTIONS *options);

#endif
