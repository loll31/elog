/********************************************************************\

 Name:         preview.js
 Created by:   Stefan Ritt

 Contents:     Live preview for the Markdown and ELCode editors of elogd.
               The "Preview" buttons (class "pv-toggle") switch a split
               view on and off: the text on the left, the rendered text
               on the right. Rendering is done by elogd ("jcmd=Render"),
               at most once per second while typing. Scrolling of both
               sides is kept in step. The divider between the two sides
               can be dragged to change their widths.

 \********************************************************************/

(function () {
   if (window.ElogPreview)
      return;

   var INTERVAL = 1000;          // minimum time between two render requests in ms
   var STORE = 'elog_preview';   // remembers the switch across page reloads
   var STORE_SPLIT = 'elog_preview_split'; // remembers the position of the divider
   var MIN_SPLIT = 15;           // narrowest side in percent of the width

   var text = null;              // the textarea
   var split = null;             // flex container around textarea and pane
   var pane = null;              // rendered text
   var divider = null;           // draggable bar between text and pane
   var left = 50;                // width of the text side in percent
   var on = false;
   var busy = false;             // a request is running
   var last_sent = 0;            // time of the last request
   var sent_text = null;         // text of the last request
   var timer = null;
   var scroll_lock = null;       // side whose scroll event is an echo of our own sync
   var resize_observer = null;
   var poll = null;              // catches changes without "input" event (toolbar, uploads)

   function encoding() {
      var e = document.form1.elements['encoding'];
      if (!e)
         return 'plain';
      if (e.value !== undefined && e.length === undefined)
         return e.value;
      for (var i = 0; i < e.length; i++)
         if (e[i].checked || e[i].type == 'hidden')
            return e[i].value;
      return 'plain';
   }

   /* table character -> byte of a single-byte charset like windows-1252 or
      windows-1251, built with the decoder of the browser; null for UTF-8 and
      multi-byte charsets */
   var byte_map;

   function charset_map() {
      if (byte_map !== undefined)
         return byte_map;
      byte_map = null;
      var cs = (document.characterSet || document.charset || 'UTF-8').toLowerCase();
      if (cs == 'utf-8' || cs == 'utf8')
         return byte_map;
      try {
         var all = new Uint8Array(256);
         for (var i = 0; i < 256; i++)
            all[i] = i;
         var s = new TextDecoder(cs).decode(all);
         if (s.length == 256) {
            byte_map = {};
            for (i = 0; i < 256; i++)
               if (s.charCodeAt(i) != 0xFFFD)
                  byte_map[s.charCodeAt(i)] = i;
         }
      } catch (e) {
      }
      return byte_map;
   }

   /* bytes of a string in the charset of the page, like a browser submitting the
      form: UTF-8, or one byte per character and "&#n;" for characters the
      charset does not have */
   function encode(s) {
      var cs = (document.characterSet || document.charset || 'UTF-8').toLowerCase();
      if (cs == 'utf-8' || cs == 'utf8')
         return new TextEncoder().encode(s);
      var map = charset_map();
      var out = [];
      for (var i = 0; i < s.length; i++) {
         var c = s.codePointAt(i);
         if (c > 0xFFFF)
            i++;
         var b = map ? map[c] : (c < 128 ? c : undefined);
         if (b !== undefined)
            out.push(b);
         else {
            var r = '&#' + c + ';';
            for (var j = 0; j < r.length; j++)
               out.push(r.charCodeAt(j));
         }
      }
      return new Uint8Array(out);
   }

   /* multipart body, which is what elogd reads from POST requests */
   function multipart(fields, boundary) {
      var parts = [];
      var size = 0;
      for (var k in fields) {
         var head = encode('--' + boundary + '\r\nContent-Disposition: form-data; name="' + k + '"\r\n\r\n');
         var value = encode(String(fields[k]));
         var tail = encode('\r\n');
         parts.push(head, value, tail);
         size += head.length + value.length + tail.length;
      }
      var end = encode('--' + boundary + '--\r\n');
      parts.push(end);
      size += end.length;
      var body = new Uint8Array(size);
      var pos = 0;
      parts.forEach(function (p) {
         body.set(p, pos);
         pos += p.length;
      });
      return body;
   }

   function render() {
      timer = null;
      if (!on)
         return;
      var t = text.value;
      if (t === sent_text)
         return;
      busy = true;
      sent_text = t;
      last_sent = Date.now();

      var fields = {jcmd: 'Render', encoding: encoding(), Text: t};
      var id = document.getElementById('edit_id');
      if (id && id.value)
         fields.edit_id = id.value;
      // attachments of the form, so that "elog:/1" also works before saving
      document.querySelectorAll("input[name^='attachment']").forEach(function (a) {
         if (/^attachment\d+$/.test(a.name) && a.value)
            fields[a.name] = a.value;
      });
      var boundary = 'elogpreview' + Math.random().toString(36).slice(2);

      var xhr = new XMLHttpRequest();
      xhr.open('POST', '.');
      xhr.setRequestHeader('Content-Type', 'multipart/form-data; boundary=' + boundary);
      xhr.onload = function () {
         busy = false;
         if (on && xhr.status == 200) {
            var ratio = scroll_ratio(pane);
            pane.innerHTML = xhr.responseText;
            set_scroll(pane, ratio);
            sync_from(text);
         } else if (on)
            show_error(xhr);
         schedule();
      };
      xhr.onerror = function () {
         busy = false;
         if (on)
            show_error(xhr);
         schedule();
      };
      xhr.send(multipart(fields, boundary));
   }

   /* show why the preview failed, e.g. the error message of elogd */
   function show_error(xhr) {
      var msg = '';
      if (xhr.responseText) {
         var doc = new DOMParser().parseFromString(xhr.responseText, 'text/html');
         var e = doc.querySelector('.errormsg');
         msg = (e ? e.textContent : '').trim();
      }
      if (!msg)
         msg = 'Preview not available' + (xhr.status ? ' (HTTP ' + xhr.status + ')' : '');
      pane.innerHTML = '';
      var div = document.createElement('div');
      div.className = 'pv-error';
      div.textContent = msg;
      pane.appendChild(div);
   }

   /* render now if the last request is long enough ago, otherwise when it is */
   function schedule() {
      if (!on || busy || timer || text.value === sent_text)
         return;
      var wait = Math.max(0, last_sent + INTERVAL - Date.now());
      timer = setTimeout(render, wait);
   }

   function scroll_ratio(el) {
      var max = el.scrollHeight - el.clientHeight;
      return max > 0 ? el.scrollTop / max : 0;
   }

   function set_scroll(el, ratio) {
      el.scrollTop = ratio * (el.scrollHeight - el.clientHeight);
   }

   /* keep the other side at the same relative position */
   function sync_from(src) {
      var dst = src === text ? pane : text;
      var top = Math.round(scroll_ratio(src) * (dst.scrollHeight - dst.clientHeight));
      if (Math.abs(dst.scrollTop - top) < 1)
         return;
      scroll_lock = dst;
      dst.scrollTop = top;
   }

   function on_scroll(e) {
      if (scroll_lock === e.target) {
         scroll_lock = null;
         return;
      }
      sync_from(e.target);
   }

   function fit_height() {
      pane.style.height = text.offsetHeight + 'px';
   }

   function set_split(p, save) {
      left = Math.min(100 - MIN_SPLIT, Math.max(MIN_SPLIT, p));
      split.style.setProperty('--pv-left', left + '%');
      divider.setAttribute('aria-valuenow', Math.round(left));
      if (save)
         try {
            localStorage.setItem(STORE_SPLIT, String(left));
         } catch (e) {
         }
   }

   /* drag the divider with mouse, pen or finger */
   function on_divider_down(e) {
      if (e.button !== undefined && e.button != 0)
         return;
      e.preventDefault();
      divider.focus();
      divider.setPointerCapture(e.pointerId);
      split.classList.add('pv-dragging');
      var rect = split.getBoundingClientRect();
      // keep the offset between pointer and divider center while dragging
      var d = divider.getBoundingClientRect();
      var offset = e.clientX - (d.left + d.width / 2);

      function move(ev) {
         set_split((ev.clientX - offset - rect.left) / rect.width * 100, false);
      }

      function up(ev) {
         divider.removeEventListener('pointermove', move);
         divider.removeEventListener('pointerup', up);
         divider.removeEventListener('pointercancel', up);
         split.classList.remove('pv-dragging');
         set_split(left, true);
         sync_from(text);
      }

      divider.addEventListener('pointermove', move);
      divider.addEventListener('pointerup', up);
      divider.addEventListener('pointercancel', up);
   }

   function on_divider_key(e) {
      var step = e.shiftKey ? 10 : 2;
      if (e.key == 'ArrowLeft')
         set_split(left - step, true);
      else if (e.key == 'ArrowRight')
         set_split(left + step, true);
      else if (e.key == 'Home')
         set_split(MIN_SPLIT, true);
      else if (e.key == 'End')
         set_split(100 - MIN_SPLIT, true);
      else
         return;
      e.preventDefault();
   }

   /* double click puts the divider back in the middle */
   function on_divider_dblclick() {
      set_split(50, true);
   }

   function set_buttons() {
      document.querySelectorAll('.pv-toggle').forEach(function (b) {
         b.setAttribute('aria-pressed', on ? 'true' : 'false');
         b.classList.toggle('pv-active', on);
      });
   }

   function show() {
      if (on)
         return;
      on = true;
      split = document.createElement('div');
      split.className = 'pv-split';
      pane = document.createElement('div');
      pane.className = 'pv-pane';
      pane.setAttribute('aria-live', 'polite');
      divider = document.createElement('div');
      divider.className = 'pv-divider';
      divider.tabIndex = 0;
      divider.setAttribute('role', 'separator');
      divider.setAttribute('aria-orientation', 'vertical');
      divider.setAttribute('aria-valuemin', MIN_SPLIT);
      divider.setAttribute('aria-valuemax', 100 - MIN_SPLIT);
      divider.addEventListener('pointerdown', on_divider_down);
      divider.addEventListener('keydown', on_divider_key);
      divider.addEventListener('dblclick', on_divider_dblclick);
      text.parentNode.insertBefore(split, text);
      split.appendChild(text);
      split.appendChild(divider);
      split.appendChild(pane);
      var stored = NaN;
      try {
         stored = parseFloat(localStorage.getItem(STORE_SPLIT));
      } catch (e) {
      }
      set_split(isFinite(stored) ? stored : 50, false);
      fit_height();
      if (window.ResizeObserver) {
         resize_observer = new ResizeObserver(fit_height);
         resize_observer.observe(text);
      }
      pane.addEventListener('scroll', on_scroll);
      poll = setInterval(schedule, INTERVAL);
      sent_text = null;
      last_sent = 0;
      set_buttons();
      render();
   }

   function hide() {
      if (!on)
         return;
      on = false;
      if (timer) {
         clearTimeout(timer);
         timer = null;
      }
      clearInterval(poll);
      poll = null;
      if (resize_observer) {
         resize_observer.disconnect();
         resize_observer = null;
      }
      split.parentNode.insertBefore(text, split);
      split.parentNode.removeChild(split);
      split = pane = divider = null;
      set_buttons();
   }

   function toggle() {
      if (on)
         hide();
      else
         show();
      try {
         localStorage.setItem(STORE, on ? '1' : '0');
      } catch (e) {
      }
      text.focus();
      return false;
   }

   function init() {
      text = document.form1 ? document.form1.Text : null;
      var buttons = document.querySelectorAll('.pv-toggle');
      if (!text || text.tagName != 'TEXTAREA' || buttons.length == 0)
         return;

      // the buttons switch the split view instead of submitting the form
      buttons.forEach(function (b) {
         b.onclick = function (e) {
            e.preventDefault();
            return toggle();
         };
      });

      text.addEventListener('input', schedule);
      text.addEventListener('scroll', on_scroll);

      var stored = null;
      try {
         stored = localStorage.getItem(STORE);
      } catch (e) {
      }
      if (stored == '1')
         show();
   }

   window.ElogPreview = {toggle: toggle, refresh: function () { sent_text = null; schedule(); }};

   if (document.readyState == 'loading')
      document.addEventListener('DOMContentLoaded', init);
   else
      init();
})();
