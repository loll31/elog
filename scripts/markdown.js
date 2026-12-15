/********************************************************************\

 Name:         markdown.js
 Created by:   Stefan Ritt

 Contents:     Toolbar and keyboard shortcuts for the Markdown editor
               of elogd. The toolbar is built into the element with
               id "md_toolbar" and works on document.form1.Text.

               Localized strings are passed in the global variable
               md_strings by elogd.

 \********************************************************************/

/* simple line icons, 24x24, drawn with currentColor */
var md_icons = {
   bold: '<path d="M6 4h8a4 4 0 0 1 4 4 4 4 0 0 1-4 4H6z"></path><path d="M6 12h9a4 4 0 0 1 4 4 4 4 0 0 1-4 4H6z"></path>',
   italic: '<line x1="19" y1="4" x2="10" y2="4"></line><line x1="14" y1="20" x2="5" y2="20"></line><line x1="15" y1="4" x2="9" y2="20"></line>',
   strike: '<path d="M4 12h16"/><path d="M16.5 7.5C16 6 14.3 5 12 5 9.5 5 7.5 6.3 7.5 8.3c0 1.5 1 2.6 3 3.2"/><path d="M8 16.5c.6 1.5 2.3 2.5 4.5 2.5 2.6 0 4.5-1.3 4.5-3.3 0-.9-.3-1.7-1-2.2"/>',
   heading: '<path d="M6 5v14M16 5v14M6 12h10"/><path d="M19.5 13.5l1.5-1v7"/>',
   link: '<path d="M10 13a5 5 0 0 0 7.54.54l3-3a5 5 0 0 0-7.07-7.07l-1.72 1.71"></path><path d="M14 11a5 5 0 0 0-7.54-.54l-3 3a5 5 0 0 0 7.07 7.07l1.71-1.71"></path>',
   image: '<rect x="3" y="3" width="18" height="18" rx="2" ry="2"></rect><circle cx="8.5" cy="8.5" r="1.5"></circle><polyline points="21 15 16 10 5 21"></polyline>',
   code: '<polyline points="16 18 22 12 16 6"></polyline><polyline points="8 6 2 12 8 18"></polyline>',
   codeblock: '<rect x="3" y="4" width="18" height="16" rx="2"/><path d="M10 9.5L7.5 12l2.5 2.5M14 9.5l2.5 2.5-2.5 2.5"/>',
   quote: '<path d="M5 5.5v13"/><path d="M9.5 8h9.5M9.5 12h9.5M9.5 16h6"/>',
   ul: '<path d="M9.5 6.5H20M9.5 12H20M9.5 17.5H20"/><circle cx="5" cy="6.5" r="1.1" fill="currentColor"/><circle cx="5" cy="12" r="1.1" fill="currentColor"/><circle cx="5" cy="17.5" r="1.1" fill="currentColor"/>',
   ol: '<path d="M10.5 6.5H20M10.5 12H20M10.5 17.5H20"/><path d="M4.5 4.5h1.2v4M4.3 8.5h2.6"/><path d="M4.2 14.6c.3-.7 1-1.1 1.6-1 .8.1 1.2.8.9 1.5L4.2 19h2.8"/>',
   task: '<rect x="3.5" y="4.5" width="6" height="6" rx="1.2"/><path d="M5 7.5l1.2 1.2 2-2.4"/><rect x="3.5" y="13.5" width="6" height="6" rx="1.2"/><path d="M13 7.5h7.5M13 16.5h7.5"/>',
   table: '<path d="M9 3H5a2 2 0 0 0-2 2v4m6-6h10a2 2 0 0 1 2 2v4M9 3v18m0 0h10a2 2 0 0 0 2-2V9M9 21H5a2 2 0 0 1-2-2V9m0 0h18"></path>',
   hr: '<path d="M3.5 12h17"/><path d="M7 7h10M7 17h10" stroke-opacity=".35"/>',
   time: '<circle cx="12" cy="12" r="10"></circle><polyline points="12 6 12 12 16 14"></polyline>',
   help: '<circle cx="12" cy="12" r="10"></circle><path d="M9.09 9a3 3 0 0 1 5.83 1c0 2-3 3-3 3"></path><line x1="12" y1="17" x2="12.01" y2="17"></line>'
};

var md_text = null;

function md_str(key, def) {
   if (typeof md_strings != 'undefined' && md_strings[key])
      return md_strings[key];
   return def;
}

/* replace the selection by text and select [selStart, selEnd) relative to the insert position,
   using execCommand so that the browser's undo history stays intact */
function md_replace(text, selStart, selEnd) {
   var t = md_text;
   var start = t.selectionStart;
   t.focus();
   var ok = false;
   try {
      ok = document.execCommand('insertText', false, text);
   } catch (e) {
      ok = false;
   }
   if (!ok || t.value.substr(start, text.length) != text) {
      // fallback for browsers which do not support insertText on a textarea
      t.setRangeText(text, start, t.selectionEnd, 'end');
   }
   if (selStart === undefined) {
      selStart = selEnd = text.length;
   }
   t.selectionStart = start + selStart;
   t.selectionEnd = start + selEnd;
   t.dispatchEvent(new Event('input', {bubbles: true}));
}

function md_selection() {
   return md_text.value.substring(md_text.selectionStart, md_text.selectionEnd);
}

/* wrap the selection with a marker like "**", or remove it if already present */
function md_wrap(before, after, placeholder) {
   var t = md_text;
   var s = t.selectionStart, e = t.selectionEnd;
   var v = t.value;
   var sel = v.substring(s, e);

   // keep white space at the end of the selection outside (double click selects trailing blank)
   var trail = sel.match(/\s*$/)[0];
   if (trail.length && trail.length < sel.length) {
      e -= trail.length;
      t.selectionEnd = e;
      sel = v.substring(s, e);
   }

   // toggle off if the selection is already wrapped
   if (v.substring(s - before.length, s) == before && v.substring(e, e + after.length) == after) {
      t.selectionStart = s - before.length;
      t.selectionEnd = e + after.length;
      md_replace(sel, 0, sel.length);
      return;
   }
   if (sel.length >= before.length + after.length && sel.indexOf(before) == 0 &&
       sel.substring(sel.length - after.length) == after) {
      var inner = sel.substring(before.length, sel.length - after.length);
      md_replace(inner, 0, inner.length);
      return;
   }

   if (sel.length == 0)
      sel = placeholder;
   md_replace(before + sel + after, before.length, before.length + sel.length);
}

/* select complete lines touched by the selection */
function md_select_lines() {
   var t = md_text;
   var v = t.value;
   var s = v.lastIndexOf('\n', t.selectionStart - 1) + 1;
   var e = t.selectionEnd;
   if (e > t.selectionStart && v.charAt(e - 1) == '\n')
      e--;
   var n = v.indexOf('\n', e);
   if (n < 0)
      n = v.length;
   t.selectionStart = s;
   t.selectionEnd = n;
   return v.substring(s, n).split('\n');
}

/* add a prefix to all selected lines, or remove it if all lines have one */
function md_prefix(re, make) {
   var lines = md_select_lines();
   var all = true;
   for (var i = 0; i < lines.length; i++)
      if (!re.test(lines[i]) && lines[i].trim() != '')
         all = false;
   var n = 0;
   for (var i = 0; i < lines.length; i++) {
      if (all)
         lines[i] = lines[i].replace(re, '');
      else if (lines[i].trim() != '' || lines.length == 1)
         lines[i] = make(n++) + lines[i].replace(/^(\s*)([-*+]\s+\[[ xX]\]\s+|[-*+]\s+|\d+[.)]\s+|>\s?)/, '$1');
   }
   var text = lines.join('\n');
   if (lines.length == 1)
      md_replace(text);
   else
      md_replace(text, 0, text.length);
}

/* insert a block on lines of its own */
function md_block(text, selStart, selEnd) {
   var t = md_text;
   var v = t.value;
   var s = t.selectionStart;
   var pre = '';
   if (s > 0 && v.charAt(s - 1) != '\n')
      pre = '\n\n';
   else if (s > 1 && v.charAt(s - 2) != '\n')
      pre = '\n';
   var post = '';
   var e = t.selectionEnd;
   if (e < v.length && v.charAt(e) != '\n')
      post = '\n\n';
   else if (e < v.length - 1 && v.charAt(e + 1) != '\n')
      post = '\n';
   else if (e >= v.length)
      post = '\n';
   if (selStart === undefined)
      selStart = selEnd = text.length;
   md_replace(pre + text + post, pre.length + selStart, pre.length + selEnd);
}

/* set the heading level (0 = normal text) of all selected lines */
function md_set_heading(level) {
   var lines = md_select_lines();
   for (var i = 0; i < lines.length; i++) {
      if (lines[i].trim() == '' && lines.length > 1)
         continue;
      var line = lines[i].replace(/^#{1,6}\s+/, '');
      lines[i] = level > 0 ? '#'.repeat(level) + ' ' + line : line;
   }
   md_replace(lines.join('\n'));
}

/* cycle the heading level of the current line: none -> # -> ## -> ### -> none */
function md_heading() {
   var t = md_text;
   var s = t.value.lastIndexOf('\n', t.selectionStart - 1) + 1;
   var m = t.value.substring(s).match(/^(#{1,6})\s+/);
   var level = m ? m[1].length : 0;
   md_set_heading(level < 3 ? level + 1 : 0);
}

/* heading drop-down menu */
var md_heading_menu = null;

function md_menu_close(focus_text) {
   if (!md_heading_menu || md_heading_menu.hidden)
      return;
   md_heading_menu.hidden = true;
   document.getElementById('md_heading').setAttribute('aria-expanded', 'false');
   if (focus_text)
      md_text.focus();
}

function md_menu_open() {
   var menu = md_heading_menu;
   menu.hidden = false;
   document.getElementById('md_heading').setAttribute('aria-expanded', 'true');
   menu.querySelector('[role=menuitem]').focus();
}

function md_create_heading_menu(btn) {
   var wrap = document.createElement('span');
   wrap.className = 'md-dropdown';
   btn.setAttribute('aria-haspopup', 'menu');
   btn.setAttribute('aria-expanded', 'false');
   btn.classList.add('md-button-menu');
   btn.innerHTML += '<svg class="md-caret" viewBox="0 0 10 10" width="8" height="8" aria-hidden="true">' +
                    '<path d="M2 3.5l3 3 3-3" fill="none" stroke="currentColor" stroke-width="1.5"/></svg>';
   btn.onclick = function () {
      if (md_heading_menu.hidden)
         md_menu_open();
      else
         md_menu_close(true);
   };
   wrap.appendChild(btn);

   var menu = document.createElement('div');
   menu.className = 'md-menu';
   menu.setAttribute('role', 'menu');
   menu.hidden = true;
   var items = [[1, md_str('h1', 'Heading 1')], [2, md_str('h2', 'Heading 2')],
                [3, md_str('h3', 'Heading 3')], [0, md_str('h0', 'Normal text')]];
   for (var i = 0; i < items.length; i++) {
      var it = document.createElement('button');
      it.type = 'button';
      it.className = 'md-menu-item md-menu-h' + items[i][0];
      it.setAttribute('role', 'menuitem');
      it.tabIndex = -1;
      it.textContent = items[i][1];
      it.onmousedown = function (e) { e.preventDefault(); };
      it.onclick = (function (level) {
         return function () {
            md_menu_close(true);
            md_set_heading(level);
         };
      })(items[i][0]);
      menu.appendChild(it);
   }
   menu.addEventListener('keydown', function (e) {
      var list = menu.querySelectorAll('[role=menuitem]');
      var idx = Array.prototype.indexOf.call(list, document.activeElement);
      if (e.key == 'ArrowDown' || e.key == 'ArrowUp') {
         idx = (idx + (e.key == 'ArrowDown' ? 1 : list.length - 1)) % list.length;
         list[idx].focus();
         e.preventDefault();
      } else if (e.key == 'Escape' || e.key == 'Tab') {
         md_menu_close(e.key == 'Escape');
         if (e.key == 'Escape')
            e.preventDefault();
      }
   });
   btn.addEventListener('keydown', function (e) {
      if (e.key == 'ArrowDown') {
         md_menu_open();
         e.preventDefault();
      }
   });
   document.addEventListener('mousedown', function (e) {
      if (!wrap.contains(e.target))
         md_menu_close(false);
   });
   wrap.appendChild(menu);
   md_heading_menu = menu;
   return wrap;
}

function md_link() {
   var sel = md_selection();
   if (/^(https?|ftp|mailto|elog):\S+$/i.test(sel.trim())) {
      var text = md_str('linktext', 'link text');
      md_replace('[' + text + '](' + sel.trim() + ')', 1, 1 + text.length);
   } else {
      if (sel.length == 0)
         sel = md_str('linktext', 'link text');
      var url = 'https://';
      md_replace('[' + sel + '](' + url + ')', sel.length + 3, sel.length + 3 + url.length);
   }
}

function md_code() {
   var sel = md_selection();
   if (sel.indexOf('\n') >= 0)
      md_codeblock();
   else
      md_wrap('`', '`', md_str('code', 'code'));
}

function md_codeblock() {
   var sel = md_selection();
   if (sel.length && sel.charAt(sel.length - 1) == '\n')
      sel = sel.substring(0, sel.length - 1);
   md_block('```\n' + sel + '\n```', 4 + sel.length, 4 + sel.length);
}

function md_table() {
   var c = md_str('column', 'Column');
   var t = md_str('text', 'Text');
   var table = '| ' + c + ' 1 | ' + c + ' 2 | ' + c + ' 3 |\n' +
               '| --- | --- | --- |\n' +
               '| ' + t + ' | ' + t + ' | ' + t + ' |';
   md_block(table, 2, 2 + c.length + 2);
}

function md_hr() {
   md_block('---');
}

function md_time() {
   var r = new XMLHttpRequest();
   r.onreadystatechange = function () {
      if (r.readyState == 4 && r.status == 200)
         md_replace(r.responseText);
   };
   r.open('GET', '?cmd=gettimedate', true);
   r.send(null);
}

function md_is_image(name) {
   return /\.(png|jpe?g|gif|bmp|svg|webp|tiff?)$/i.test(name);
}

/* upload files as attachments and insert references to them once the
   upload succeeded; if it failed (e.g. not logged in), say why */
function md_upload(files) {
   if (!files || files.length == 0 || typeof elogUploadFiles != 'function')
      return;
   var first = parseInt(window.next_attachment);
   var names = [];
   for (var i = 0; i < files.length; i++)
      names.push(files[i].name);

   // remember where to insert, the text may get the focus elsewhere meanwhile
   var start = md_text.selectionStart, end = md_text.selectionEnd;

   elogUploadFiles(files, function () {
      var text = '';
      for (var i = 0; i < names.length; i++) {
         var name = names[i].replace(/[\[\]]/g, '');
         var ref = '(elog:/' + (first + i) + ')';
         if (md_is_image(names[i]))
            text += '![' + name + ']' + ref;
         else
            text += '[' + name + ']' + ref;
         if (i < names.length - 1)
            text += '\n';
      }
      md_text.focus();
      md_text.setSelectionRange(start, end);
      md_replace(text);
   }, function (message) {
      alert(message);
   });
}

function md_image() {
   var input = document.getElementById('md_file');
   if (input) {
      input.value = '';
      input.click();
   }
}

function md_help() {
   window.open('?cmd=HelpMarkdown', '_blank');
}

var md_buttons = [
   ['bold', 'Bold (Ctrl+B)', function () { md_wrap('**', '**', md_str('boldtext', 'bold text')); }],
   ['italic', 'Italic (Ctrl+I)', function () { md_wrap('*', '*', md_str('italictext', 'italic text')); }],
   ['strike', 'Strikethrough', function () { md_wrap('~~', '~~', md_str('striketext', 'text')); }],
   ['heading', 'Heading (Ctrl+H)', md_heading],
   null,
   ['link', 'Link (Ctrl+K)', md_link],
   ['image', 'Image or file (Ctrl+M)', md_image],
   null,
   ['ul', 'Bulleted list (Ctrl+L)', function () { md_prefix(/^\s*[-*+]\s+(?!\[[ xX]\])/, function () { return '- '; }); }],
   ['ol', 'Numbered list', function () { md_prefix(/^\s*\d+[.)]\s+/, function (n) { return (n + 1) + '. '; }); }],
   ['task', 'Task list', function () { md_prefix(/^\s*[-*+]\s+\[[ xX]\]\s+/, function () { return '- [ ] '; }); }],
   ['quote', 'Quote', function () { md_prefix(/^>\s?/, function () { return '> '; }); }],
   null,
   ['code', 'Code (Ctrl+O)', md_code],
   ['codeblock', 'Code block', md_codeblock],
   ['table', 'Table', md_table],
   ['hr', 'Horizontal line', md_hr],
   null,
   ['time', 'Insert current time/date', md_time],
   ['help', 'Markdown help', md_help]
];

function md_keydown(e) {
   if (!(e.ctrlKey || e.metaKey) || e.altKey)
      return true;
   var k = e.key ? e.key.toLowerCase() : '';
   var f = null;
   if (k == 'b')
      f = md_buttons[0][2];
   else if (k == 'i')
      f = md_buttons[1][2];
   else if (k == 'h' && !e.metaKey)
      f = md_heading;
   else if (k == 'k')
      f = md_link;
   else if (k == 'm')
      f = md_image;
   else if (k == 'l' && !e.metaKey)
      f = md_buttons[8][2];
   else if (k == 'o' && !e.metaKey)
      f = md_code;
   else if (k == 'enter' && typeof cond_submit == 'function') {
      document.form1.jcmd.value = 'Submit';
      if (typeof chkform != 'function' || chkform())
         cond_submit();
      e.preventDefault();
      return false;
   }
   if (f) {
      e.preventDefault();
      f();
      return false;
   }
   return true;
}

/* continue lists and quotes when pressing return */
function md_keypress_enter(e) {
   if (e.key != 'Enter' || e.shiftKey || e.ctrlKey || e.metaKey || e.altKey || e.isComposing)
      return;
   var t = md_text;
   if (t.selectionStart != t.selectionEnd)
      return;
   var v = t.value;
   var s = v.lastIndexOf('\n', t.selectionStart - 1) + 1;
   var line = v.substring(s, t.selectionStart);
   var m = line.match(/^(\s*)([-*+] \[[ xX]\] |[-*+] |(\d+)([.)]) |> ?)(.*)$/);
   if (!m)
      return;
   e.preventDefault();
   if (m[5].trim() == '' && v.substring(t.selectionStart, v.indexOf('\n', t.selectionStart) < 0 ? v.length : v.indexOf('\n', t.selectionStart)).trim() == '') {
      // empty item: end the list, leaving an empty line so the next text is not part of it
      t.selectionStart = s;
      md_replace('\n');
      return;
   }
   var marker = m[2];
   if (m[3])
      marker = (parseInt(m[3]) + 1) + m[4] + ' ';
   else if (/\[[xX]\]/.test(marker))
      marker = marker.replace(/\[[xX]\]/, '[ ]');
   md_replace('\n' + m[1] + marker);
}

function md_init() {
   md_text = document.form1 ? document.form1.Text : null;
   var bar = document.getElementById('md_toolbar');
   if (!md_text || !bar)
      return;

   for (var i = 0; i < md_buttons.length; i++) {
      var b = md_buttons[i];
      if (b == null) {
         var sep = document.createElement('span');
         sep.className = 'md-sep';
         bar.appendChild(sep);
         continue;
      }
      var btn = document.createElement('button');
      btn.type = 'button';
      btn.className = 'md-button';
      btn.id = 'md_' + b[0];
      btn.title = md_str(b[0], b[1]);
      btn.setAttribute('aria-label', btn.title);
      btn.innerHTML = '<svg viewBox="0 0 24 24" width="18" height="18" fill="none" stroke="currentColor" ' +
                      'stroke-width="1.8" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true">' +
                      md_icons[b[0]] + '</svg>';
      btn.onmousedown = function (e) { e.preventDefault(); };   // keep selection in textarea
      btn.onclick = (function (f) { return function () { md_text.focus(); f(); }; })(b[2]);
      if (b[0] == 'heading')
         bar.appendChild(md_create_heading_menu(btn));
      else
         bar.appendChild(btn);
   }

   var file = document.createElement('input');
   file.type = 'file';
   file.id = 'md_file';
   file.multiple = true;
   file.style.display = 'none';
   file.onchange = function () { md_upload(this.files); };
   bar.appendChild(file);

   md_text.addEventListener('keydown', md_keydown);
   md_text.addEventListener('keydown', md_keypress_enter);

   // drop and paste of files into the text area uploads them as attachments
   md_text.addEventListener('dragover', function (e) {
      if (e.dataTransfer && Array.prototype.indexOf.call(e.dataTransfer.types, 'Files') >= 0) {
         e.preventDefault();
         e.stopPropagation();
         e.dataTransfer.dropEffect = 'copy';
         md_text.classList.add('md-drop');
      }
   });
   md_text.addEventListener('dragleave', function () { md_text.classList.remove('md-drop'); });
   md_text.addEventListener('drop', function (e) {
      md_text.classList.remove('md-drop');
      if (e.dataTransfer && e.dataTransfer.files && e.dataTransfer.files.length) {
         e.preventDefault();
         e.stopPropagation();
         md_text.focus();
         md_upload(e.dataTransfer.files);
      }
   });
   md_text.addEventListener('paste', function (e) {
      var items = e.clipboardData ? e.clipboardData.files : null;
      if (items && items.length) {
         e.preventDefault();
         md_upload(items);
      }
   });
}

/* called by the upload window (show_uploader_finished) */
function md_insert_image(ref, name) {
   if (!md_text)
      md_init();
   md_replace('![' + (name || '') + '](' + ref + ')');
}
