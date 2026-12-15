/********************************************************************\

  Name:         markdown.cxx
  Created by:   Stefan Ritt

  Contents:     Small, dependency free Markdown to HTML converter used
                by elogd for entries with "Markdown" encoding.

                The converter follows CommonMark for the block structure
                and for emphasis, plus the GitHub extensions for tables,
                strikethrough, task lists and bare URLs. Raw HTML in the
                source is escaped, so the output can be put into a page
                without further checks.

\********************************************************************/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#include "markdown.h"

#define HL_ON      '\001'       /* internal: start of search highlighting */
#define HL_OFF     '\002'       /* internal: end of search highlighting */
#define MAX_DEPTH  32           /* nesting limit for block quotes, lists and links */
#define MAX_COLS   64           /* maximum number of table columns */
#define URL_SIZE   4096
#define TITLE_SIZE 1024

static const char *hl_on_html = "<b style=\"color:black;background-color:#ffff66\">";
static const char *hl_off_html = "</b>";

/*---- growing string buffer ---------------------------------------*/

typedef struct {
   char *s;
   size_t len, cap;
   int err;
} BUF;

static void buf_need(BUF *b, size_t n) {
   if (b->err)
      return;
   if (b->len + n + 1 > b->cap) {
      size_t cap = b->cap ? b->cap : 256;
      while (cap < b->len + n + 1)
         cap *= 2;
      char *p = (char *) realloc(b->s, cap);
      if (p == NULL) {
         b->err = 1;
         return;
      }
      b->s = p;
      b->cap = cap;
   }
}

static void buf_putn(BUF *b, const char *s, size_t n) {
   buf_need(b, n);
   if (b->err)
      return;
   memcpy(b->s + b->len, s, n);
   b->len += n;
   b->s[b->len] = 0;
}

static void buf_puts(BUF *b, const char *s) {
   buf_putn(b, s, strlen(s));
}

static void buf_putc(BUF *b, char c) {
   buf_putn(b, &c, 1);
}

static void buf_prepend(BUF *b, const char *s) {
   size_t n = strlen(s);
   buf_need(b, n);
   if (b->err)
      return;
   memmove(b->s + n, b->s, b->len + 1);
   memcpy(b->s, s, n);
   b->len += n;
}

static void buf_append(BUF *b, const BUF *src) {
   if (src->err)
      b->err = 1;
   if (src->len)
      buf_putn(b, src->s, src->len);
}

static void buf_free(BUF *b) {
   free(b->s);
   b->s = NULL;
   b->len = b->cap = 0;
}

/*---- escaping ----------------------------------------------------*/

/* escape text for element content, highlighting markers become tags */
static void put_esc(BUF *b, const char *s, size_t n) {
   size_t i;

   for (i = 0; i < n; i++) {
      switch (s[i]) {
         case '&': buf_puts(b, "&amp;"); break;
         case '<': buf_puts(b, "&lt;"); break;
         case '>': buf_puts(b, "&gt;"); break;
         case '"': buf_puts(b, "&quot;"); break;
         case HL_ON: buf_puts(b, hl_on_html); break;
         case HL_OFF: buf_puts(b, hl_off_html); break;
         default:
            if ((unsigned char) s[i] >= 0x20 || s[i] == '\n' || s[i] == '\t')
               buf_putc(b, s[i]);
      }
   }
}

/* escape text for a quoted attribute value, control characters are dropped */
static void put_attr(BUF *b, const char *s) {
   for (; *s; s++) {
      switch (*s) {
         case '&': buf_puts(b, "&amp;"); break;
         case '<': buf_puts(b, "&lt;"); break;
         case '>': buf_puts(b, "&gt;"); break;
         case '"': buf_puts(b, "&quot;"); break;
         case '\'': buf_puts(b, "&#39;"); break;
         default:
            if ((unsigned char) *s >= 0x20)
               buf_putc(b, *s);
      }
   }
}

/* remove highlighting markers and other control characters in place */
static void strip_controls(char *s) {
   char *d = s;
   for (; *s; s++)
      if ((unsigned char) *s >= 0x20)
         *d++ = *s;
   *d = 0;
}

static int is_punct(char c) {
   return (unsigned char) c < 0x80 && ispunct((unsigned char) c);
}

static int is_space(char c) {
   return c == ' ' || c == '\t' || c == '\n' || c == '\r' || c == '\f' || c == '\v';
}

static void copy_str(char *dst, const char *src, int size) {
   int n = (int) strlen(src);
   if (n > size - 1)
      n = size - 1;
   memcpy(dst, src, n);
   dst[n] = 0;
}

/* URLs which execute code in the browser */
static int is_script_url(const char *url) {
   char scheme[16];
   int n = 0;
   const char *p;

   for (p = url; *p && *p != ':' && n < (int) sizeof(scheme) - 1; p++) {
      if ((unsigned char) *p <= ' ')
         continue;
      scheme[n++] = (char) tolower((unsigned char) *p);
   }
   if (*p != ':')
      return 0;
   scheme[n] = 0;
   return strcmp(scheme, "javascript") == 0 || strcmp(scheme, "vbscript") == 0 || strcmp(scheme, "data") == 0;
}

/*---- context -----------------------------------------------------*/

typedef struct {
   char *label;
   char *url;
   char *title;
} REF;

typedef struct {
   const MD_OPTIONS *opt;
   REF *refs;
   int n_refs;
   int depth;
} CTX;

/* normalize a reference label: lower case, white space collapsed */
static void normalize_label(const char *s, int n, char *dst, int size) {
   int i, j = 0, space = 0;

   for (i = 0; i < n && j < size - 1; i++) {
      if (is_space(s[i])) {
         space = 1;
         continue;
      }
      if (space && j > 0 && j < size - 1)
         dst[j++] = ' ';
      space = 0;
      if (j < size - 1)
         dst[j++] = (char) tolower((unsigned char) s[i]);
   }
   dst[j] = 0;
}

static REF *find_ref(CTX *ctx, const char *s, int n) {
   char label[1024];
   int i;

   normalize_label(s, n, label, sizeof(label));
   if (!label[0])
      return NULL;
   for (i = 0; i < ctx->n_refs; i++)
      if (strcmp(ctx->refs[i].label, label) == 0)
         return &ctx->refs[i];
   return NULL;
}

static void resolve_url(CTX *ctx, const char *url_in, int is_image, char *href, char *src) {
   char url[URL_SIZE];

   copy_str(url, url_in, sizeof(url));
   strip_controls(url);
   href[0] = src[0] = 0;
   if (ctx->opt && ctx->opt->url_func)
      ctx->opt->url_func(ctx->opt->ctx, url, is_image, href, URL_SIZE, src, URL_SIZE);
   else if (is_image)
      copy_str(src, url, URL_SIZE);
   else
      copy_str(href, url, URL_SIZE);

   if (is_script_url(href))
      strcpy(href, "#");
   if (is_script_url(src))
      src[0] = 0;
}

/*---- inline parsing ----------------------------------------------*/

typedef struct {
   int delim;                   /* 0: text, 1: delimiter run (* _ ~) */
   BUF text;                    /* HTML for text nodes */
   char ch;
   int count, orig, can_open, can_close, active;
   BUF pre, post;               /* closing tags before, opening tags after the delimiter */
} NODE;

typedef struct {
   NODE *n;
   int len, cap;
   int err;
} NODES;

static NODE *node_add(NODES *nd) {
   if (nd->len == nd->cap) {
      int cap = nd->cap ? nd->cap * 2 : 16;
      NODE *p = (NODE *) realloc(nd->n, cap * sizeof(NODE));
      if (p == NULL) {
         nd->err = 1;
         return NULL;
      }
      nd->n = p;
      nd->cap = cap;
   }
   memset(&nd->n[nd->len], 0, sizeof(NODE));
   return &nd->n[nd->len++];
}

/* return text node at the end of the list, create one if needed */
static BUF *cur_text(NODES *nd) {
   static BUF dummy;
   NODE *n;

   if (nd->len > 0 && !nd->n[nd->len - 1].delim)
      return &nd->n[nd->len - 1].text;
   n = node_add(nd);
   if (n == NULL) {
      dummy.err = 1;
      return &dummy;
   }
   return &n->text;
}

static void nodes_free(NODES *nd) {
   int i;
   for (i = 0; i < nd->len; i++) {
      buf_free(&nd->n[i].text);
      buf_free(&nd->n[i].pre);
      buf_free(&nd->n[i].post);
   }
   free(nd->n);
}

static void render_inline(CTX *ctx, const char *s, int len, BUF *out, int in_link);

/* Skip a code span starting at s[i] == '`', return index after it or -1 if not closed.
   If no_close is given, it caches for each run length the position from which on no
   closing run exists, which keeps the scan linear for many unmatched backticks. */
static int skip_code_span(const char *s, int len, int i, int *content_start, int *content_end, int *no_close) {
   int r = 0, k, r2;

   while (i + r < len && s[i + r] == '`')
      r++;
   if (no_close && r < 32 && no_close[r] >= 0 && i >= no_close[r])
      return -1;
   for (k = i + r; k < len;) {
      if (s[k] == '`') {
         for (r2 = 0; k + r2 < len && s[k + r2] == '`'; r2++);
         if (r2 == r) {
            if (content_start)
               *content_start = i + r;
            if (content_end)
               *content_end = k;
            return k + r;
         }
         k += r2;
      } else
         k++;
   }
   if (no_close && r < 32)
      no_close[r] = i;
   return -1;
}

/* find matching brackets in one pass, match[b] is the index of the ']' matching '[' at b or -1 */
static void match_brackets(const char *s, int len, int *match, int *no_close) {
   int k, e, sp = 0;
   int *stack = (int *) malloc((len + 1) * sizeof(int));

   for (k = 0; k < len; k++)
      match[k] = -1;
   if (stack == NULL)
      return;
   for (k = 0; k < len; k++) {
      if (s[k] == '\\' && k + 1 < len) {
         k++;
      } else if (s[k] == '`') {
         e = skip_code_span(s, len, k, NULL, NULL, no_close);
         if (e > 0)
            k = e - 1;
         else
            while (k + 1 < len && s[k + 1] == '`')
               k++;
      } else if (s[k] == '[') {
         stack[sp++] = k;
      } else if (s[k] == ']' && sp > 0) {
         match[stack[--sp]] = k;
      }
   }
   free(stack);
}

static void skip_ws(const char *s, int len, int *q) {
   int nl = 0;
   while (*q < len && (s[*q] == ' ' || s[*q] == '\t' || (s[*q] == '\n' && !nl))) {
      if (s[*q] == '\n')
         nl = 1;
      (*q)++;
   }
}

/* parse "(destination "title")" starting at s[p] == '(' */
static int parse_inline_dest(const char *s, int len, int p, char *url, char *title, int *end) {
   int q = p + 1, u = 0, t = 0, depth = 0;
   char close;

   skip_ws(s, len, &q);
   if (q < len && s[q] == '<') {
      q++;
      while (q < len && s[q] != '>' && s[q] != '\n' && s[q] != '<') {
         if (s[q] == '\\' && q + 1 < len && is_punct(s[q + 1]))
            q++;
         if (u < URL_SIZE - 1)
            url[u++] = s[q];
         q++;
      }
      if (q >= len || s[q] != '>')
         return 0;
      q++;
   } else {
      while (q < len) {
         char c = s[q];
         if (c == ' ' || c == '\t' || c == '\n')
            break;
         if (c == '\\' && q + 1 < len && is_punct(s[q + 1])) {
            if (u < URL_SIZE - 1)
               url[u++] = s[q + 1];
            q += 2;
            continue;
         }
         if (c == '(')
            depth++;
         if (c == ')') {
            if (depth == 0)
               break;
            depth--;
         }
         if (u < URL_SIZE - 1)
            url[u++] = c;
         q++;
      }
      if (depth != 0)
         return 0;
   }
   url[u] = 0;

   skip_ws(s, len, &q);
   title[0] = 0;
   if (q < len && (s[q] == '"' || s[q] == '\'' || s[q] == '(')) {
      close = s[q] == '(' ? ')' : s[q];
      q++;
      while (q < len && s[q] != close) {
         if (s[q] == '\\' && q + 1 < len && is_punct(s[q + 1]))
            q++;
         if (t < TITLE_SIZE - 1)
            title[t++] = s[q];
         q++;
      }
      if (q >= len)
         return 0;
      title[t] = 0;
      q++;
      skip_ws(s, len, &q);
   }
   if (q >= len || s[q] != ')')
      return 0;
   *end = q + 1;
   return 1;
}

/* remove HTML tags from rendered inline text, used for image alt text */
static void strip_tags(const char *html, BUF *out) {
   int in_tag = 0;
   for (; html && *html; html++) {
      if (*html == '<')
         in_tag = 1;
      else if (*html == '>' && in_tag)
         in_tag = 0;
      else if (!in_tag)
         buf_putc(out, *html);
   }
}

/* try to parse a link or image whose text starts with '[' at s[b] */
static int try_link(CTX *ctx, const char *s, int len, int b, const int *match, int is_image, int *end, BUF *out) {
   char url[URL_SIZE], title[TITLE_SIZE], href[URL_SIZE], src[URL_SIZE];
   int k, p, k2, found = 0;
   REF *ref;
   BUF inner = {}, alt = {};

   k = match ? match[b] : -1;
   if (k < 0)
      return 0;

   p = k + 1;
   if (p < len && s[p] == '(' && parse_inline_dest(s, len, p, url, title, end))
      found = 1;
   else {
      if (p < len && s[p] == '[') {
         for (k2 = p + 1; k2 < len && s[k2] != ']' && s[k2] != '['; k2++)
            if (s[k2] == '\\' && k2 + 1 < len)
               k2++;
         if (k2 >= len || s[k2] != ']')
            return 0;
         if (k2 == p + 1)               /* collapsed reference [text][] */
            ref = find_ref(ctx, s + b + 1, k - b - 1);
         else                           /* full reference [text][label] */
            ref = find_ref(ctx, s + p + 1, k2 - p - 1);
         if (ref == NULL)
            return 0;
         *end = k2 + 1;
      } else {                          /* shortcut reference [label] */
         ref = find_ref(ctx, s + b + 1, k - b - 1);
         if (ref == NULL)
            return 0;
         *end = k + 1;
      }
      copy_str(url, ref->url, sizeof(url));
      copy_str(title, ref->title, sizeof(title));
      found = 1;
   }
   if (!found)
      return 0;

   resolve_url(ctx, url, is_image, href, src);
   render_inline(ctx, s + b + 1, k - b - 1, &inner, 1);

   if (!is_image) {
      buf_puts(out, "<a href=\"");
      put_attr(out, href);
      buf_puts(out, "\"");
      if (title[0]) {
         buf_puts(out, " title=\"");
         put_attr(out, title);
         buf_puts(out, "\"");
      }
      buf_puts(out, ">");
      buf_append(out, &inner);
      buf_puts(out, "</a>");
   } else {
      strip_tags(inner.s, &alt);
      if (href[0]) {
         buf_puts(out, "<a href=\"");
         put_attr(out, href);
         buf_puts(out, "\">");
      }
      buf_puts(out, "<img src=\"");
      put_attr(out, src);
      buf_puts(out, "\" alt=\"");
      if (alt.s)
         buf_puts(out, alt.s);      /* already escaped */
      buf_puts(out, "\"");
      if (title[0]) {
         buf_puts(out, " title=\"");
         put_attr(out, title);
         buf_puts(out, "\"");
      }
      buf_puts(out, ">");
      if (href[0])
         buf_puts(out, "</a>");
   }
   buf_free(&inner);
   buf_free(&alt);
   return 1;
}

/* length of a bare URL at s, 0 if none */
static int bare_url_len(const char *s, int n) {
   static const char *prefix[] = {"http://", "https://", "ftp://", "mailto:", "elog:", "www.", NULL};
   int i, k = 0, e, open, close, j;

   for (i = 0; prefix[i]; i++) {
      k = (int) strlen(prefix[i]);
      if (n > k && strncasecmp(s, prefix[i], k) == 0 && !is_space(s[k]) && s[k] != '<')
         break;
   }
   if (prefix[i] == NULL)
      return 0;

   for (e = k; e < n && !is_space(s[e]) && s[e] != '<' && s[e] != '>' && s[e] != '"' && s[e] != '`'; e++);

   /* trailing punctuation is not part of the URL */
   while (e > k) {
      char c = s[e - 1];
      if (strchr("?!.,:;*_~'", c) || c == HL_OFF) {
         if (c == HL_OFF)
            break;
         e--;
      } else if (c == ')') {
         for (j = open = close = 0; j < e; j++) {
            if (s[j] == '(')
               open++;
            if (s[j] == ')')
               close++;
         }
         if (close > open)
            e--;
         else
            break;
      } else
         break;
   }
   return e > k ? e : 0;
}

/* length of an HTML entity at s, 0 if none */
static int entity_len(const char *s, int n) {
   int k, d = 0;

   if (n < 3 || s[0] != '&')
      return 0;
   if (s[1] == '#') {
      k = 2;
      if (k < n && (s[k] == 'x' || s[k] == 'X')) {
         k++;
         while (k < n && isxdigit((unsigned char) s[k]) && d < 6) {
            k++;
            d++;
         }
      } else {
         while (k < n && isdigit((unsigned char) s[k]) && d < 7) {
            k++;
            d++;
         }
      }
   } else {
      k = 1;
      if (!isalpha((unsigned char) s[1]))
         return 0;
      while (k < n && isalnum((unsigned char) s[k]) && d < 32) {
         k++;
         d++;
      }
      if (d < 2)
         return 0;
   }
   if (d == 0 || k >= n || s[k] != ';')
      return 0;
   return k + 1;
}

/* autolink <scheme:...> or <user@host>, return length or 0 */
static int angle_autolink(const char *s, int n, int *is_email) {
   int k = 1, j;

   *is_email = 0;
   /* URI */
   if (k < n && isalpha((unsigned char) s[k])) {
      for (j = k; j < n && j - k < 32 && (isalnum((unsigned char) s[j]) || s[j] == '+' || s[j] == '.' || s[j] == '-'); j++);
      if (j < n && s[j] == ':' && j - k >= 2) {
         for (j++; j < n && s[j] != '>' && s[j] != '<' && !is_space(s[j]) && (unsigned char) s[j] >= 0x20; j++);
         if (j < n && s[j] == '>')
            return j + 1;
      }
   }
   /* email */
   for (j = k; j < n && (isalnum((unsigned char) s[j]) || strchr(".!#$%&'*+/=?^_`{|}~-", s[j])); j++);
   if (j > k && j < n && s[j] == '@') {
      int h = ++j;
      for (; j < n && (isalnum((unsigned char) s[j]) || s[j] == '.' || s[j] == '-'); j++);
      if (j > h && j < n && s[j] == '>') {
         *is_email = 1;
         return j + 1;
      }
   }
   return 0;
}

static void emit_link_simple(CTX *ctx, BUF *out, const char *url, const char *text, int text_len) {
   char href[URL_SIZE], src[URL_SIZE];

   resolve_url(ctx, url, 0, href, src);
   buf_puts(out, "<a href=\"");
   put_attr(out, href);
   buf_puts(out, "\">");
   put_esc(out, text, text_len);
   buf_puts(out, "</a>");
}

static void process_emphasis(NODES *nd) {
   int bottom[3][2][3];
   int c, o, k, found, use, ci, lo;
   const char *ot, *ct;

   for (c = 0; c < 18; c++)
      ((int *) bottom)[c] = -1;

   for (c = 0; c < nd->len; c++) {
      NODE *cl = &nd->n[c];
      if (!cl->delim || !cl->can_close || !cl->active)
         continue;

      while (cl->count > 0) {
         ci = cl->ch == '*' ? 0 : (cl->ch == '_' ? 1 : 2);
         lo = bottom[ci][cl->can_open ? 1 : 0][cl->orig % 3];
         found = -1;
         for (o = c - 1; o > lo; o--) {
            NODE *op = &nd->n[o];
            if (!op->delim || !op->active || op->ch != cl->ch || !op->can_open || op->count == 0)
               continue;
            if (cl->ch != '~' && (op->can_close || cl->can_open) && (op->orig + cl->orig) % 3 == 0 &&
                !(op->orig % 3 == 0 && cl->orig % 3 == 0))
               continue;
            found = o;
            break;
         }

         if (found < 0) {
            bottom[ci][cl->can_open ? 1 : 0][cl->orig % 3] = c - 1;
            if (!cl->can_open)
               cl->active = 0;
            break;
         }

         NODE *op = &nd->n[found];
         if (cl->ch == '~') {
            use = 2;
            ot = "<del>";
            ct = "</del>";
         } else if (op->count >= 2 && cl->count >= 2) {
            use = 2;
            ot = "<strong>";
            ct = "</strong>";
         } else {
            use = 1;
            ot = "<em>";
            ct = "</em>";
         }
         op->count -= use;
         cl->count -= use;
         buf_prepend(&op->post, ot);
         buf_puts(&cl->pre, ct);

         for (k = found + 1; k < c; k++)
            if (nd->n[k].delim)
               nd->n[k].active = 0;
         if (op->count == 0)
            op->active = 0;
      }
   }
}

static void trim_trailing_spaces(BUF *b) {
   while (b->len > 0 && b->s[b->len - 1] == ' ')
      b->s[--b->len] = 0;
}

static void render_inline(CTX *ctx, const char *s, int len, BUF *out, int in_link) {
   NODES nd = {};
   int i = 0, r, k, cs, ce, e, is_email;
   char prev, next, url[URL_SIZE];
   BUF *t;

   if (ctx->depth >= MAX_DEPTH) {
      put_esc(out, s, len);
      return;
   }
   ctx->depth++;

   int no_close[32];
   for (k = 0; k < 32; k++)
      no_close[k] = -1;
   int *match = NULL;
   if (memchr(s, '[', len)) {
      match = (int *) malloc(len * sizeof(int));
      if (match)
         match_brackets(s, len, match, no_close);
      for (k = 0; k < 32; k++)
         no_close[k] = -1;
   }

   while (i < len) {
      char c = s[i];

      /* backslash escapes and hard line breaks */
      if (c == '\\' && i + 1 < len) {
         if (s[i + 1] == '\n') {
            t = cur_text(&nd);
            trim_trailing_spaces(t);
            buf_puts(t, "<br>\n");
            i += 2;
            while (i < len && s[i] == ' ')
               i++;
            continue;
         }
         if (is_punct(s[i + 1])) {
            put_esc(cur_text(&nd), s + i + 1, 1);
            i += 2;
            continue;
         }
      }

      /* code spans */
      if (c == '`') {
         e = skip_code_span(s, len, i, &cs, &ce, no_close);
         if (e > 0) {
            char *code = (char *) malloc(ce - cs + 1);
            if (code) {
               int n = 0;
               for (k = cs; k < ce; k++)
                  code[n++] = s[k] == '\n' ? ' ' : s[k];
               code[n] = 0;
               char *p = code;
               if (n >= 2 && code[0] == ' ' && code[n - 1] == ' ' && strspn(code, " ") != (size_t) n) {
                  p++;
                  code[n - 1] = 0;
               }
               t = cur_text(&nd);
               buf_puts(t, "<code>");
               put_esc(t, p, strlen(p));
               buf_puts(t, "</code>");
               free(code);
            }
            i = e;
         } else {
            for (r = 0; i + r < len && s[i + r] == '`'; r++);
            buf_putn(cur_text(&nd), s + i, r);
            i += r;
         }
         continue;
      }

      /* emphasis and strikethrough delimiters */
      if (c == '*' || c == '_' || c == '~') {
         for (r = 0; i + r < len && s[i + r] == c; r++);
         if (c == '~' && r != 2) {
            buf_putn(cur_text(&nd), s + i, r);
            i += r;
            continue;
         }
         prev = i > 0 ? s[i - 1] : '\n';
         next = i + r < len ? s[i + r] : '\n';
         int left = !is_space(next) && (!is_punct(next) || is_space(prev) || is_punct(prev));
         int right = !is_space(prev) && (!is_punct(prev) || is_space(next) || is_punct(next));
         NODE *n = node_add(&nd);
         if (n) {
            n->delim = 1;
            n->ch = c;
            n->count = n->orig = r;
            n->active = 1;
            if (c == '_') {
               n->can_open = left && (!right || is_punct(prev));
               n->can_close = right && (!left || is_punct(next));
            } else {
               n->can_open = left;
               n->can_close = right;
            }
         }
         i += r;
         continue;
      }

      /* images and links */
      if (c == '!' && i + 1 < len && s[i + 1] == '[') {
         if (try_link(ctx, s, len, i + 1, match, 1, &e, cur_text(&nd))) {
            i = e;
            continue;
         }
         buf_putc(cur_text(&nd), '!');
         i++;
         continue;
      }
      if (c == '[') {
         if (!in_link && try_link(ctx, s, len, i, match, 0, &e, cur_text(&nd))) {
            i = e;
            continue;
         }
         buf_putc(cur_text(&nd), '[');
         i++;
         continue;
      }

      /* autolinks <http://...> and <user@host> */
      if (c == '<') {
         if (!in_link && (e = angle_autolink(s + i, len - i, &is_email)) > 0) {
            if (is_email) {
               snprintf(url, sizeof(url), "mailto:%.*s", e - 2, s + i + 1);
            } else
               snprintf(url, sizeof(url), "%.*s", e - 2, s + i + 1);
            emit_link_simple(ctx, cur_text(&nd), url, s + i + 1, e - 2);
            i += e;
            continue;
         }
         buf_puts(cur_text(&nd), "&lt;");
         i++;
         continue;
      }

      /* bare URLs */
      if (ctx->opt && ctx->opt->autolink && !in_link && (i == 0 || !isalnum((unsigned char) s[i - 1])) &&
          (c == 'h' || c == 'H' || c == 'f' || c == 'F' || c == 'm' || c == 'M' || c == 'e' || c == 'E' ||
           c == 'w' || c == 'W') && (e = bare_url_len(s + i, len - i)) > 0) {
         if (strncasecmp(s + i, "www.", 4) == 0)
            snprintf(url, sizeof(url), "http://%.*s", e, s + i);
         else
            snprintf(url, sizeof(url), "%.*s", e, s + i);
         emit_link_simple(ctx, cur_text(&nd), url, s + i, e);
         i += e;
         continue;
      }

      /* entities are passed through */
      if (c == '&') {
         e = entity_len(s + i, len - i);
         if (e > 0) {
            buf_putn(cur_text(&nd), s + i, e);
            i += e;
         } else {
            buf_puts(cur_text(&nd), "&amp;");
            i++;
         }
         continue;
      }

      /* line breaks */
      if (c == '\n') {
         int hard = i >= 2 && s[i - 1] == ' ' && s[i - 2] == ' ';
         t = cur_text(&nd);
         trim_trailing_spaces(t);
         if (hard || (ctx->opt && ctx->opt->hard_breaks))
            buf_puts(t, "<br>\n");
         else
            buf_putc(t, '\n');
         i++;
         while (i < len && s[i] == ' ')
            i++;
         continue;
      }

      put_esc(cur_text(&nd), s + i, 1);
      i++;
   }

   process_emphasis(&nd);

   for (k = 0; k < nd.len; k++) {
      NODE *n = &nd.n[k];
      if (!n->delim)
         buf_append(out, &n->text);
      else {
         buf_append(out, &n->pre);
         for (r = 0; r < n->count; r++)
            buf_putc(out, n->ch);
         buf_append(out, &n->post);
      }
   }
   if (nd.err)
      out->err = 1;
   nodes_free(&nd);
   free(match);
   ctx->depth--;
}

/*---- block structure ---------------------------------------------*/

typedef struct {
   char **l;
   int n, cap;
   int err;
} LINES;

static void lines_add(LINES *ls, const char *s, size_t n) {
   char *p;

   if (ls->err)
      return;
   if (ls->n == ls->cap) {
      int cap = ls->cap ? ls->cap * 2 : 64;
      char **pl = (char **) realloc(ls->l, cap * sizeof(char *));
      if (pl == NULL) {
         ls->err = 1;
         return;
      }
      ls->l = pl;
      ls->cap = cap;
   }
   p = (char *) malloc(n + 1);
   if (p == NULL) {
      ls->err = 1;
      return;
   }
   memcpy(p, s, n);
   p[n] = 0;
   ls->l[ls->n++] = p;
}

static void lines_free(LINES *ls) {
   int i;
   for (i = 0; i < ls->n; i++)
      free(ls->l[i]);
   free(ls->l);
   ls->l = NULL;
   ls->n = ls->cap = 0;
}

static int is_blank(const char *l) {
   while (*l == ' ' || *l == '\t')
      l++;
   return *l == 0;
}

static int indent_of(const char *l) {
   int n = 0;
   while (l[n] == ' ')
      n++;
   return n;
}

static int is_hr(const char *l) {
   int n = indent_of(l), cnt = 0;
   char c;

   if (n > 3)
      return 0;
   l += n;
   c = *l;
   if (c != '-' && c != '*' && c != '_')
      return 0;
   for (; *l; l++) {
      if (*l == c)
         cnt++;
      else if (*l != ' ' && *l != '\t')
         return 0;
   }
   return cnt >= 3;
}

/* ATX heading "# title #", returns level and content range */
static int atx_heading(const char *l, const char **cs, const char **ce) {
   int n = indent_of(l), lev = 0;
   const char *p, *s, *e, *q;

   if (n > 3)
      return 0;
   p = l + n;
   while (p[lev] == '#')
      lev++;
   if (lev < 1 || lev > 6 || (p[lev] && p[lev] != ' ' && p[lev] != '\t'))
      return 0;
   s = p + lev;
   while (*s == ' ' || *s == '\t')
      s++;
   e = s + strlen(s);
   while (e > s && (e[-1] == ' ' || e[-1] == '\t'))
      e--;
   q = e;
   while (q > s && q[-1] == '#')
      q--;
   if (q == s)
      e = s;
   else if (q < e && (q[-1] == ' ' || q[-1] == '\t')) {
      e = q;
      while (e > s && (e[-1] == ' ' || e[-1] == '\t'))
         e--;
   }
   *cs = s;
   *ce = e;
   return lev;
}

/* setext underline: 1 for "===", 2 for "---" */
static int setext_level(const char *l) {
   int n = indent_of(l);
   char c;

   if (n > 3)
      return 0;
   l += n;
   c = *l;
   if (c != '=' && c != '-')
      return 0;
   while (*l == c)
      l++;
   while (*l == ' ' || *l == '\t')
      l++;
   if (*l)
      return 0;
   return c == '=' ? 1 : 2;
}

/* opening code fence, returns fence length */
static int code_fence(const char *l, char *fch, int *ind, const char **info) {
   int n = indent_of(l), r = 0;
   const char *p;

   if (n > 3)
      return 0;
   p = l + n;
   if (*p != '`' && *p != '~')
      return 0;
   while (p[r] == *p)
      r++;
   if (r < 3)
      return 0;
   if (*p == '`' && strchr(p + r, '`'))
      return 0;
   *fch = *p;
   *ind = n;
   *info = p + r;
   while (**info == ' ')
      (*info)++;
   return r;
}

static int is_closing_fence(const char *l, char fch, int flen) {
   int n = indent_of(l), r = 0;

   if (n > 3)
      return 0;
   l += n;
   while (l[r] == fch)
      r++;
   if (r < flen)
      return 0;
   return is_blank(l + r);
}

static int is_quote(const char *l) {
   int n = indent_of(l);
   return n <= 3 && l[n] == '>';
}

/* list item marker, returns 1 if found */
static int list_marker(const char *l, char *type, long *start, int *width, int *empty) {
   int n = indent_of(l), ml, sp = 0, d = 0;
   const char *p, *q;

   if (n > 3)
      return 0;
   p = l + n;
   *start = 0;
   if (*p == '-' || *p == '+' || *p == '*') {
      *type = *p;
      ml = 1;
   } else if (isdigit((unsigned char) *p)) {
      while (isdigit((unsigned char) p[d]) && d < 10) {
         *start = *start * 10 + (p[d] - '0');
         d++;
      }
      if (d > 9 || (p[d] != '.' && p[d] != ')'))
         return 0;
      *type = p[d];
      ml = d + 1;
   } else
      return 0;

   q = p + ml;
   if (*q && *q != ' ')
      return 0;
   while (q[sp] == ' ')
      sp++;
   *empty = q[sp] == 0;
   if (*empty || sp > 4)
      *width = n + ml + 1;
   else
      *width = n + ml + sp;
   return 1;
}

/* check if a line interrupts a paragraph */
static int starts_block(const char *l) {
   const char *cs, *ce, *info;
   char t;
   long start;
   int w, empty, ind;

   if (is_blank(l))
      return 1;
   if (indent_of(l) > 3)
      return 0;
   if (atx_heading(l, &cs, &ce) || code_fence(l, &t, &ind, &info) || is_hr(l) || is_quote(l))
      return 1;
   if (list_marker(l, &t, &start, &w, &empty) && !empty && (t == '-' || t == '+' || t == '*' || start == 1))
      return 1;
   return 0;
}

/* split a table row into cells */
typedef struct {
   const char *s;
   int n;
} CELL;

static int split_row(const char *l, CELL *cell, int max) {
   const char *p = l, *e, *q, *s;
   int n = 0, ee, no_close[32];

   for (ee = 0; ee < 32; ee++)
      no_close[ee] = -1;

   while (*p == ' ')
      p++;
   e = p + strlen(p);
   while (e > p && e[-1] == ' ')
      e--;
   if (p < e && *p == '|')
      p++;
   if (e > p && e[-1] == '|' && !(e - 2 >= p && e[-2] == '\\'))
      e--;

   s = p;
   for (q = p;; q++) {
      if (q >= e || *q == '|') {
         const char *a = s, *b = q < e ? q : e;
         while (a < b && *a == ' ')
            a++;
         while (b > a && b[-1] == ' ')
            b--;
         if (n < max) {
            cell[n].s = a;
            cell[n].n = (int) (b - a);
            n++;
         }
         if (q >= e)
            break;
         s = q + 1;
      } else if (*q == '\\' && q + 1 < e)
         q++;
      else if (*q == '`') {
         ee = skip_code_span(p, (int) (e - p), (int) (q - p), NULL, NULL, no_close);
         if (ee > 0)
            q = p + ee - 1;
         else
            while (q + 1 < e && q[1] == '`')
               q++;
      }
   }
   return n;
}

/* table delimiter row "| --- | :-: |", returns number of columns */
static int table_delim(const char *l, int *align, int max) {
   CELL cell[MAX_COLS];
   int n, i, k;

   if (!strchr(l, '|') && !strchr(l, '-'))
      return 0;
   n = split_row(l, cell, max);
   for (i = 0; i < n; i++) {
      const char *s = cell[i].s;
      int m = cell[i].n, left = 0, right = 0, dashes = 0;
      if (m == 0)
         return 0;
      k = 0;
      if (s[k] == ':') {
         left = 1;
         k++;
      }
      while (k < m && s[k] == '-') {
         dashes++;
         k++;
      }
      if (k < m && s[k] == ':') {
         right = 1;
         k++;
      }
      if (k != m || dashes == 0)
         return 0;
      align[i] = left && right ? 2 : (right ? 3 : (left ? 1 : 0));
   }
   return n;
}

static void parse_blocks(CTX *ctx, char **l, int n, int tight, BUF *out);

static void render_paragraph(CTX *ctx, char **l, int a, int b, BUF *out, int tight, int heading) {
   BUF raw = {};
   int k;
   char tag[8];

   for (k = a; k < b; k++) {
      buf_puts(&raw, l[k] + indent_of(l[k]));
      if (k < b - 1)
         buf_putc(&raw, '\n');
   }
   while (raw.len > 0 && is_space(raw.s[raw.len - 1]))
      raw.s[--raw.len] = 0;

   if (heading) {
      snprintf(tag, sizeof(tag), "<h%d>", heading);
      buf_puts(out, tag);
   } else if (!tight)
      buf_puts(out, "<p>");
   if (raw.len)
      render_inline(ctx, raw.s, (int) raw.len, out, 0);
   if (heading) {
      snprintf(tag, sizeof(tag), "</h%d>", heading);
      buf_puts(out, tag);
   } else if (!tight)
      buf_puts(out, "</p>");
   buf_putc(out, '\n');
   buf_free(&raw);
}

static void emit_code(BUF *out, char **l, int a, int b, int strip, const char *info) {
   int k, m;
   char lang[256];

   buf_puts(out, "<pre><code");
   if (info && *info) {
      for (m = 0; info[m] && info[m] != ' ' && m < (int) sizeof(lang) - 1; m++)
         lang[m] = info[m];
      lang[m] = 0;
      buf_puts(out, " class=\"language-");
      put_attr(out, lang);
      buf_puts(out, "\"");
   }
   buf_puts(out, ">");
   for (k = a; k < b; k++) {
      const char *s = l[k];
      for (m = 0; m < strip && *s == ' '; m++)
         s++;
      put_esc(out, s, strlen(s));
      buf_putc(out, '\n');
   }
   buf_puts(out, "</code></pre>\n");
}

static int parse_table(CTX *ctx, char **l, int n, int i, BUF *out) {
   CELL head[MAX_COLS], cell[MAX_COLS];
   int align[MAX_COLS], nh, nd, j, k, nc;
   static const char *astyle[] = {"", " style=\"text-align:left\"", " style=\"text-align:center\"",
                                  " style=\"text-align:right\""};

   nh = split_row(l[i], head, MAX_COLS);
   nd = table_delim(l[i + 1], align, MAX_COLS);
   if (nh != nd)
      return i;

   buf_puts(out, "<table>\n<thead>\n<tr>");
   for (k = 0; k < nh; k++) {
      buf_puts(out, "<th");
      buf_puts(out, astyle[align[k]]);
      buf_puts(out, ">");
      render_inline(ctx, head[k].s, head[k].n, out, 0);
      buf_puts(out, "</th>");
   }
   buf_puts(out, "</tr>\n</thead>\n");

   for (j = i + 2; j < n && !is_blank(l[j]) && strchr(l[j], '|') && !is_quote(l[j]); j++) {
      if (j == i + 2)
         buf_puts(out, "<tbody>\n");
      nc = split_row(l[j], cell, MAX_COLS);
      buf_puts(out, "<tr>");
      for (k = 0; k < nh; k++) {
         buf_puts(out, "<td");
         buf_puts(out, astyle[align[k]]);
         buf_puts(out, ">");
         if (k < nc)
            render_inline(ctx, cell[k].s, cell[k].n, out, 0);
         buf_puts(out, "</td>");
      }
      buf_puts(out, "</tr>\n");
   }
   if (j > i + 2)
      buf_puts(out, "</tbody>\n");
   buf_puts(out, "</table>\n");
   return j;
}

static int same_list(const char *l, char type) {
   char t;
   long s;
   int w, e;
   return !is_hr(l) && list_marker(l, &t, &s, &w, &e) && t == type;
}

static int parse_list(CTX *ctx, char **l, int n, int i, BUF *out) {
   char type, fch = 0;
   long start, s2;
   int w, empty, j, k, loose = 0, n_items = 0, in_fence, flen, find, trailing;
   LINES *items = NULL;
   const char *info;
   char str[64];

   list_marker(l[i], &type, &start, &w, &empty);
   int ordered = type == '.' || type == ')';

   /* collect items */
   while (i < n && same_list(l[i], type)) {
      LINES item = {};
      char t2;
      int w2, e2;

      list_marker(l[i], &t2, &s2, &w, &empty);
      if ((int) strlen(l[i]) > w)
         lines_add(&item, l[i] + w, strlen(l[i] + w));
      else
         lines_add(&item, "", 0);

      in_fence = item.n > 0 && (flen = code_fence(item.l[0], &fch, &find, &info)) > 0;
      for (j = i + 1; j < n; j++) {
         const char *lj = l[j];
         if (is_blank(lj)) {
            lines_add(&item, "", 0);
            continue;
         }
         if (indent_of(lj) >= w)
            lines_add(&item, lj + w, strlen(lj + w));
         else if (!in_fence && item.n > 0 && !is_blank(item.l[item.n - 1]) && !starts_block(lj) &&
                  !list_marker(lj, &t2, &s2, &w2, &e2))
            lines_add(&item, lj, strlen(lj));   /* lazy continuation of a paragraph */
         else
            break;

         /* keep track of fenced code inside the item */
         if (item.n > 0) {
            const char *f = item.l[item.n - 1];
            if (in_fence) {
               if (is_closing_fence(f, fch, flen))
                  in_fence = 0;
            } else if ((flen = code_fence(f, &fch, &find, &info)) > 0)
               in_fence = 1;
         }
      }

      /* trailing blank lines do not belong to the item */
      trailing = 0;
      while (item.n > 1 && is_blank(item.l[item.n - 1])) {
         free(item.l[--item.n]);
         trailing++;
      }
      /* a blank line between two blocks of the item makes the list loose */
      in_fence = 0;
      for (k = 0; k < item.n - 1; k++) {
         if (in_fence) {
            if (is_closing_fence(item.l[k], fch, flen))
               in_fence = 0;
         } else if ((flen = code_fence(item.l[k], &fch, &find, &info)) > 0)
            in_fence = 1;
         else if (k > 0 && is_blank(item.l[k]))
            loose = 1;
      }

      i = j;
      /* a blank line between two items makes the list loose */
      if (trailing && i < n && same_list(l[i], type))
         loose = 1;

      LINES *p = (LINES *) realloc(items, (n_items + 1) * sizeof(LINES));
      if (p == NULL) {
         lines_free(&item);
         break;
      }
      items = p;
      items[n_items++] = item;
   }

   if (ordered) {
      if (start != 1) {
         snprintf(str, sizeof(str), "<ol start=\"%ld\">\n", start);
         buf_puts(out, str);
      } else
         buf_puts(out, "<ol>\n");
   } else
      buf_puts(out, "<ul>\n");

   for (k = 0; k < n_items; k++) {
      LINES *item = &items[k];
      char *f = item->n > 0 ? item->l[0] : NULL;

      /* task list items "[ ]" and "[x]" */
      if (f && f[0] == '[' && (f[1] == ' ' || f[1] == 'x' || f[1] == 'X') && f[2] == ']' &&
          (f[3] == ' ' || f[3] == 0)) {
         buf_puts(out, "<li class=\"task-list-item\"><input type=\"checkbox\" disabled");
         if (f[1] != ' ')
            buf_puts(out, " checked");
         buf_puts(out, "> ");
         memmove(f, f + 3, strlen(f + 3) + 1);
         if (*f == ' ')
            memmove(f, f + 1, strlen(f));
      } else
         buf_puts(out, "<li>");

      /* tight items starting with a paragraph are rendered inline */
      if (loose || item->n == 0 || is_blank(item->l[0]) || starts_block(item->l[0]) ||
          indent_of(item->l[0]) >= 4)
         buf_putc(out, '\n');
      parse_blocks(ctx, item->l, item->n, !loose, out);
      if (!loose && out->len > 0 && out->s[out->len - 1] == '\n')
         out->s[--out->len] = 0;
      buf_puts(out, "</li>\n");
      lines_free(item);
   }
   free(items);

   buf_puts(out, ordered ? "</ol>\n" : "</ul>\n");
   return i;
}

static void parse_blocks(CTX *ctx, char **l, int n, int tight, BUF *out) {
   int i = 0, j, k, lev, flen, find, nh, nd;
   const char *cs, *ce, *info;
   char fch, tag[16];
   int align[MAX_COLS];
   CELL cell[MAX_COLS];

   if (ctx->depth >= MAX_DEPTH) {
      for (k = 0; k < n; k++) {
         put_esc(out, l[k], strlen(l[k]));
         buf_puts(out, "<br>\n");
      }
      return;
   }
   ctx->depth++;

   while (i < n) {
      const char *li = l[i];

      if (is_blank(li)) {
         i++;
         continue;
      }

      /* indented code block */
      if (indent_of(li) >= 4) {
         for (j = i; j < n && (is_blank(l[j]) || indent_of(l[j]) >= 4); j++);
         while (j > i && is_blank(l[j - 1]))
            j--;
         emit_code(out, l, i, j, 4, NULL);
         i = j;
         continue;
      }

      /* fenced code block */
      if ((flen = code_fence(li, &fch, &find, &info)) > 0) {
         for (j = i + 1; j < n && !is_closing_fence(l[j], fch, flen); j++);
         emit_code(out, l, i + 1, j, find, info);
         i = j < n ? j + 1 : j;
         continue;
      }

      /* ATX heading */
      if ((lev = atx_heading(li, &cs, &ce)) > 0) {
         snprintf(tag, sizeof(tag), "<h%d>", lev);
         buf_puts(out, tag);
         render_inline(ctx, cs, (int) (ce - cs), out, 0);
         snprintf(tag, sizeof(tag), "</h%d>\n", lev);
         buf_puts(out, tag);
         i++;
         continue;
      }

      /* horizontal rule */
      if (is_hr(li)) {
         buf_puts(out, "<hr>\n");
         i++;
         continue;
      }

      /* block quote */
      if (is_quote(li)) {
         LINES q = {};
         for (j = i; j < n; j++) {
            const char *lj = l[j];
            if (is_quote(lj)) {
               lj += indent_of(lj) + 1;
               if (*lj == ' ')
                  lj++;
               lines_add(&q, lj, strlen(lj));
            } else if (!is_blank(lj) && q.n > 0 && !is_blank(q.l[q.n - 1]) && !starts_block(lj) &&
                       indent_of(lj) < 4)
               lines_add(&q, lj, strlen(lj));   /* lazy continuation */
            else
               break;
         }
         buf_puts(out, "<blockquote>\n");
         parse_blocks(ctx, q.l, q.n, 0, out);
         buf_puts(out, "</blockquote>\n");
         lines_free(&q);
         i = j;
         continue;
      }

      /* list */
      {
         char t;
         long st;
         int w, em;
         if (list_marker(li, &t, &st, &w, &em)) {
            i = parse_list(ctx, l, n, i, out);
            continue;
         }
      }

      /* table */
      if (i + 1 < n && strchr(li, '|') && strchr(l[i + 1], '|')) {
         nh = split_row(li, cell, MAX_COLS);
         nd = table_delim(l[i + 1], align, MAX_COLS);
         if (nh > 0 && nh == nd) {
            i = parse_table(ctx, l, n, i, out);
            continue;
         }
      }

      /* paragraph, possibly a setext heading */
      lev = 0;
      for (j = i + 1; j < n; j++) {
         if ((lev = setext_level(l[j])) > 0)
            break;
         if (starts_block(l[j]))
            break;
         /* a table can start after a paragraph line */
         if (j + 1 < n && strchr(l[j], '|') && strchr(l[j + 1], '|') &&
             split_row(l[j], cell, MAX_COLS) == table_delim(l[j + 1], align, MAX_COLS) &&
             table_delim(l[j + 1], align, MAX_COLS) > 0)
            break;
      }
      render_paragraph(ctx, l, i, j, out, tight, lev);
      i = lev ? j + 1 : j;
   }

   ctx->depth--;
}

/*---- reference definitions ---------------------------------------*/

/* parse "[label]: url "title"", return 1 on success */
static int parse_ref_def(CTX *ctx, const char *l) {
   int n = indent_of(l), k, u = 0, t = 0;
   const char *p, *lb, *le;
   char url[URL_SIZE], title[TITLE_SIZE], label[1024], close;

   if (n > 3)
      return 0;
   p = l + n;
   if (*p != '[' || p[1] == '^')
      return 0;
   lb = p + 1;
   for (le = lb; *le && *le != ']'; le++)
      if (*le == '\\' && le[1])
         le++;
   if (*le != ']' || le == lb || le[1] != ':')
      return 0;
   p = le + 2;
   while (*p == ' ' || *p == '\t')
      p++;
   if (*p == '<') {
      p++;
      while (*p && *p != '>' && u < URL_SIZE - 1)
         url[u++] = *p++;
      if (*p != '>')
         return 0;
      p++;
   } else {
      while (*p && *p != ' ' && *p != '\t' && u < URL_SIZE - 1) {
         if (*p == '\\' && is_punct(p[1]))
            p++;
         url[u++] = *p++;
      }
   }
   url[u] = 0;
   if (u == 0)
      return 0;
   while (*p == ' ' || *p == '\t')
      p++;
   title[0] = 0;
   if (*p == '"' || *p == '\'' || *p == '(') {
      close = *p == '(' ? ')' : *p;
      p++;
      while (*p && *p != close && t < TITLE_SIZE - 1) {
         if (*p == '\\' && is_punct(p[1]))
            p++;
         title[t++] = *p++;
      }
      if (*p != close)
         return 0;
      title[t] = 0;
      p++;
      while (*p == ' ' || *p == '\t')
         p++;
   }
   if (*p)
      return 0;

   normalize_label(lb, (int) (le - lb), label, sizeof(label));
   for (k = 0; k < ctx->n_refs; k++)
      if (strcmp(ctx->refs[k].label, label) == 0)
         return 1;              /* first definition wins */

   REF *r = (REF *) realloc(ctx->refs, (ctx->n_refs + 1) * sizeof(REF));
   if (r == NULL)
      return 1;
   ctx->refs = r;
   r[ctx->n_refs].label = strdup(label);
   r[ctx->n_refs].url = strdup(url);
   r[ctx->n_refs].title = strdup(title);
   if (r[ctx->n_refs].label && r[ctx->n_refs].url && r[ctx->n_refs].title)
      ctx->n_refs++;
   return 1;
}

/*---- main entry --------------------------------------------------*/

char *md_to_html(const char *text, const MD_OPTIONS *options) {
   CTX ctx;
   LINES lines = {}, body = {};
   BUF line = {}, out = {};
   const char *p, *hs = MD_HIGHLIGHT_START, *he = MD_HIGHLIGHT_END;
   size_t hsl = strlen(MD_HIGHLIGHT_START), hel = strlen(MD_HIGHLIGHT_END);
   int col, i, in_fence = 0, flen = 0, find, prev_blank = 1;
   char fch = 0;
   const char *info;

   memset(&ctx, 0, sizeof(ctx));
   ctx.opt = options;

   /* split into lines: normalize line ends, expand tabs, map highlighting markers */
   col = 0;
   for (p = text ? text : ""; ; p++) {
      if (*p == 0 || *p == '\n') {
         if (line.len > 0 && line.s[line.len - 1] == '\r')
            line.s[--line.len] = 0;
         lines_add(&lines, line.s ? line.s : "", line.len);
         line.len = 0;
         if (line.s)
            line.s[0] = 0;
         col = 0;
         if (*p == 0)
            break;
         continue;
      }
      if (*p == '\t') {
         do {
            buf_putc(&line, ' ');
            col++;
         } while (col % 4);
         continue;
      }
      if (*p == '\001' || *p == '\002' || *p == '\003' || *p == '\004') {
         if (options && options->highlight && strncmp(p, hs, hsl) == 0) {
            buf_putc(&line, HL_ON);
            p += hsl - 1;
         } else if (options && options->highlight && strncmp(p, he, hel) == 0) {
            buf_putc(&line, HL_OFF);
            p += hel - 1;
         }
         continue;
      }
      if (*p == '\r' && p[1] != '\n') {
         /* old Mac line end */
         lines_add(&lines, line.s ? line.s : "", line.len);
         line.len = 0;
         if (line.s)
            line.s[0] = 0;
         col = 0;
         continue;
      }
      buf_putc(&line, *p);
      col++;
   }
   buf_free(&line);

   /* collect link reference definitions outside of code blocks */
   for (i = 0; i < lines.n; i++) {
      const char *l = lines.l[i];
      if (in_fence) {
         if (is_closing_fence(l, fch, flen))
            in_fence = 0;
         lines_add(&body, l, strlen(l));
      } else if ((flen = code_fence(l, &fch, &find, &info)) > 0) {
         in_fence = 1;
         lines_add(&body, l, strlen(l));
      } else if (prev_blank && parse_ref_def(&ctx, l)) {
         /* definition, removed from output */
      } else {
         lines_add(&body, l, strlen(l));
         /* a definition cannot interrupt a paragraph */
         prev_blank = is_blank(l) || starts_block(l) || setext_level(l);
      }
      if (in_fence)
         prev_blank = 0;
   }
   lines_free(&lines);

   parse_blocks(&ctx, body.l, body.n, 0, &out);
   lines_free(&body);

   for (i = 0; i < ctx.n_refs; i++) {
      free(ctx.refs[i].label);
      free(ctx.refs[i].url);
      free(ctx.refs[i].title);
   }
   free(ctx.refs);

   if (out.err || lines.err || body.err) {
      buf_free(&out);
      return NULL;
   }
   if (out.s == NULL)
      return strdup("");
   return out.s;
}
