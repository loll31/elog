/********************************************************************\

 Name:         load-ckeditor.js
 Created by:   Stefan Ritt

 Contents:     Set up CKEditor 5 for the HTML encoding of the elogd
               entry form, including elog specific plugins for file
               upload, drag & drop, time stamps, equations and smileys.

               CKEditor 5 is bundled in scripts/ckeditor/ as the
               browser (UMD) build, which defines the global CKEDITOR.

 To update CKEditor, take dist/browser/ckeditor5.umd.js, ckeditor5.css,
 LICENSE.md and the translations/<lang>.umd.js files listed in
 elogCKLangMap from the "ckeditor5" npm package (npm pack ckeditor5)
 and update scripts/ckeditor/VERSION. Keep plugins/smiley/images, which
 are referenced by entries written with CKEditor 4.

 Interface to elogd generated JavaScript:

   window.elogEditor          The editor instance once it is ready, else null
   elogEditorResize(w, h)     Set outer size of the editor in pixels

 \********************************************************************/

window.elogEditor = null;

// This function takes a string that should be translated
// and asks the server for the translation to the server's locale.
// Translation of the string is returned.
//
// NOTE: This function works SYNCRHONOUSLY
function localize(str) {
   var URL = "?cmd=loc&value=" + str;

   return $.ajax({
      type: "GET",
      url: URL,
      async: false
   }).responseText;
}

// Map elogd language abbreviations to CKEditor 5 translation files
var elogCKLangMap = {
   br: 'pt-br', bg: 'bg', cz: 'cs', dk: 'da', nl: 'nl', fr: 'fr', de: 'de',
   id: 'id', it: 'it', jp: 'ja', pl: 'pl', ru: 'ru', sk: 'sk', es: 'es',
   se: 'sv', tr: 'tr', zh: 'zh-cn'
};

// Localized labels written by elogd into CKEditorStrings (fallback English)
function elogCKString(key, def) {
   if (typeof CKEditorStrings != 'undefined' && CKEditorStrings[key])
      return CKEditorStrings[key];
   return def;
}

// Insert an HTML fragment at the current selection
function elogInsertHtml(editor, html) {
   var viewFragment = editor.data.processor.toView(html);
   var modelFragment = editor.data.toModel(viewFragment);
   editor.model.insertContent(modelFragment);
}

function elogIsImage(name) {
   return /\.(png|jpe?g|gif|svg|webp|bmp)$/i.test(name);
}

function elogEscape(s) {
   return String(s).replace(/&/g, '&amp;').replace(/</g, '&lt;')
      .replace(/>/g, '&gt;').replace(/"/g, '&quot;');
}

// Upload files as elog attachments. The server answers with the full edit
// page, from which the new attachments are extracted. They are added to the
// attachment section of the current page, then callback(list) is called
// with a list of {src, thumb, name} of the new attachments, or
// error_callback() if the upload failed.
function elogUploadFiles(files, callback, error_callback) {
   if (!files || files.length == 0)
      return;

   var formData = new FormData();

   // add all the other attachments that were previously added
   $("input[name^='attachment']").each(function (idx, el) {
      formData.append($(el).attr('name'), $(el).attr('value'));
   });

   formData.append('drop-count', files.length);
   for (var i = 0; i < files.length; i++) {
      formData.append('next_attachment', parent.next_attachment);
      formData.append('encoding', "HTML");
      formData.append('attfile', files[i]);
      parent.next_attachment += 1;
   }
   formData.append('cmd', "Upload");

   var URL = 'upload.html?next_attachment=' + parent.next_attachment;

   $.ajax({
      xhr: function () {
         var xhr = new window.XMLHttpRequest();
         progressJs().start();
         xhr.upload.addEventListener("progress", function (evt) {
            if (evt.lengthComputable)
               progressJs().set(evt.loaded / evt.total);
         }, false);
         return xhr;
      },
      contentType: false,
      processData: false,
      type: 'POST',
      url: URL,
      data: formData,
      success: function (data) {
         // Extract the last attachment sections of the returned page
         var attch = $(".attachment", $(data)).slice(-files.length);

         // New attachment upload section that will replace the current one
         var attch_upload = $("#attachment_upload", $(data));

         var list = [];
         $("input", attch).each(function () {
            var src = this.defaultValue;
            if (!src || src === "Delete")
               return;
            // Server prepends 14 characters (date/time) to the file name
            list.push({src: src, thumb: this.alt || src, name: src.slice(14)});
         });

         // add the new attachments to the current page
         $("#attachment_upload").before(attch);
         $("#attachment_upload").replaceWith(attch_upload);

         progressJs().end();

         if (callback)
            callback(list);
      },
      error: function () {
         progressJs().end();
         console.log("Error uploading files...");
         if (error_callback)
            error_callback();
      }
   });
}

// Insert uploaded files: images as thumbnail linked to the full image,
// other files as a link
function elogInsertAttachments(editor, list) {
   var html = '';
   for (var i = 0; i < list.length; i++) {
      var a = list[i];
      if (elogIsImage(a.src))
         html += '<a href="' + elogEscape(a.src) + '"><img src="' + elogEscape(a.thumb) +
            '" alt="' + elogEscape(a.name) + '"></a> ';
      else
         html += '<a href="' + elogEscape(a.src) + '">' + elogEscape(a.name) + '</a> ';
   }
   if (html)
      elogInsertHtml(editor, html);
}

/*---- elog plugins ------------------------------------------------*/

var elogIconTimestamp = '<svg viewBox="0 0 20 20" xmlns="http://www.w3.org/2000/svg">' +
   '<path d="M10 2a8 8 0 1 1 0 16 8 8 0 0 1 0-16zm0 1.5a6.5 6.5 0 1 0 0 13 6.5 6.5 0 0 0 0-13z' +
   'M9.25 5h1.5v4.69l3.03 3.03-1.06 1.06-3.47-3.47V5z"/></svg>';

var elogIconEquation = '<svg viewBox="0 0 20 20" xmlns="http://www.w3.org/2000/svg">' +
   '<path d="M4 3h12v3h-1.5V4.5H6.6l4.6 5.5-4.6 5.5h7.9V14H16v3H4v-1.2L9.2 10 4 4.2V3z"/></svg>';

var elogIconSmiley = '<svg viewBox="0 0 20 20" xmlns="http://www.w3.org/2000/svg">' +
   '<path d="M10 2a8 8 0 1 1 0 16 8 8 0 0 1 0-16zm0 1.5a6.5 6.5 0 1 0 0 13 6.5 6.5 0 0 0 0-13z' +
   'M7.25 7a1.25 1.25 0 1 1 0 2.5 1.25 1.25 0 0 1 0-2.5zm5.5 0a1.25 1.25 0 1 1 0 2.5 1.25 1.25 0 0 1 0-2.5z' +
   'M6.2 11.5h1.6a2.4 2.4 0 0 0 4.4 0h1.6a3.9 3.9 0 0 1-7.6 0z"/></svg>';

function elogPlugins() {
   var C = window.CKEDITOR;

   // "Submit" button, replaces the "Save" button of CKEditor 4
   class ElogSubmit extends C.Plugin {
      init() {
         var editor = this.editor;
         editor.ui.componentFactory.add('elogSubmit', function (locale) {
            var button = new C.ButtonView(locale);
            button.set({label: elogCKString('submit', 'Submit'), icon: C.IconCheck, tooltip: true});
            button.on('execute', function () {
               // press the regular "Submit" button of the form, which
               // checks the form via chkform() and submits it
               var b = document.querySelector("input[type='submit'][name='cmd'][onclick*='chkform']");
               if (b)
                  b.click();
            });
            return button;
         });
      }
   }

   // Insert current date and time as formatted by the server
   class ElogTimestamp extends C.Plugin {
      init() {
         var editor = this.editor;
         editor.ui.componentFactory.add('elogTimestamp', function (locale) {
            var button = new C.ButtonView(locale);
            button.set({label: elogCKString('timestamp', 'Insert current time/date'),
               icon: elogIconTimestamp, tooltip: true});
            button.on('execute', function () {
               $.ajax({
                  url: "./?cmd=gettimedate",
                  success: function (data) {
                     elogInsertHtml(editor, data);
                     editor.editing.view.focus();
                  }
               });
            });
            return button;
         });
      }
   }

   // Upload files as attachments and insert them into the text
   class ElogUpload extends C.Plugin {
      init() {
         var editor = this.editor;

         editor.ui.componentFactory.add('elogUpload', function (locale) {
            var button = new C.ButtonView(locale);
            button.set({label: elogCKString('upload', 'Upload file'),
               icon: C.IconPaperClip, tooltip: true});
            button.on('execute', function () {
               var input = document.createElement('input');
               input.type = 'file';
               input.multiple = true;
               input.addEventListener('change', function () {
                  elogUploadFiles(input.files, function (list) {
                     elogInsertAttachments(editor, list);
                  });
               });
               input.click();
            });
            return button;
         });

         // Files dropped or pasted into the editor become attachments
         var viewDoc = editor.editing.view.document;
         this.listenTo(viewDoc, 'clipboardInput', function (evt, data) {
            var dt = data.dataTransfer;
            if (!dt || !dt.files || dt.files.length == 0)
               return;
            // pasted HTML from other applications sometimes comes with an image
            // rendering of the same content, prefer the HTML in that case
            if (data.method == 'paste' && dt.getData('text/html'))
               return;
            evt.stop();
            var files = Array.prototype.slice.call(dt.files);
            if (data.targetRanges && data.targetRanges.length) {
               editor.model.change(function (writer) {
                  writer.setSelection(data.targetRanges.map(function (r) {
                     return editor.editing.mapper.toModelRange(r);
                  }));
               });
            }
            elogUploadFiles(files, function (list) {
               elogInsertAttachments(editor, list);
            });
         }, {priority: 'high'});
      }
   }

   // Upload adapter for the "Insert image" -> "Upload from computer" button:
   // the image becomes an elog attachment, its thumbnail is shown in the
   // text with a link to the full image (like files dropped into the editor)
   class ElogUploadAdapter {
      constructor(loader) {
         this.loader = loader;
      }

      upload() {
         return this.loader.file.then(function (file) {
            return new Promise(function (resolve, reject) {
               elogUploadFiles([file], function (list) {
                  if (list.length)
                     resolve({default: list[0].thumb, full: list[0].src});
                  else
                     reject('Cannot upload ' + file.name);
               }, function () {
                  reject('Cannot upload ' + file.name);
               });
            });
         });
      }

      abort() {
      }
   }

   class ElogImageUpload extends C.Plugin {
      static get requires() {
         return [C.FileRepository, C.ImageUpload];
      }

      init() {
         var editor = this.editor;
         editor.plugins.get('FileRepository').createUploadAdapter = function (loader) {
            return new ElogUploadAdapter(loader);
         };
         this.listenTo(editor.plugins.get('ImageUploadEditing'), 'uploadComplete', function (evt, d) {
            if (d.data && d.data.full)
               editor.model.change(function (writer) {
                  writer.setAttribute('linkHref', d.data.full, d.imageElement);
               });
         });
      }
   }

   // New tables get a border like in CKEditor 4, since the CKEditor content
   // style sheet (which draws table borders) is not used when showing entries
   class ElogTable extends C.Plugin {
      afterInit() {
         var editor = this.editor;
         var cmd = editor.commands.get('insertTable');
         if (!cmd)
            return;
         this.listenTo(cmd, 'execute', function () {
            var table = editor.model.document.selection.getFirstPosition().findAncestor('table');
            if (table && !table.getAttribute('htmlTableAttributes'))
               editor.model.change(function (writer) {
                  writer.setAttribute('htmlTableAttributes',
                     {attributes: {border: '1', cellpadding: '3'}}, table);
               });
         }, {priority: 'low'});
      }
   }

   // LaTeX equations rendered by the CodeCogs service as images (like the
   // CKEditor 4 "eqneditor" plugin, which also relied on this service)
   class ElogEquation extends C.Plugin {
      init() {
         var editor = this.editor;
         var base = 'https://latex.codecogs.com/svg.latex?';

         function selectedEquation() {
            var el = editor.model.document.selection.getSelectedElement();
            if (el && (el.name == 'imageInline' || el.name == 'imageBlock')) {
               var m = String(el.getAttribute('src')).match(/(gif|svg|png)\.latex\?(.*)$/);
               if (m)
                  return {element: el, latex: decodeURIComponent(m[2])};
            }
            return null;
         }

         function openDialog() {
            var sel = selectedEquation();
            var overlay = document.createElement('div');
            overlay.className = 'elog-eq-overlay';
            overlay.innerHTML =
               '<div class="elog-eq-dialog">' +
               '<div class="elog-eq-title">' + elogEscape(elogCKString('equation', 'Insert equation')) + '</div>' +
               '<label>LaTeX:</label>' +
               '<textarea rows="4" spellcheck="false"></textarea>' +
               '<div class="elog-eq-preview"><img alt=""></div>' +
               '<div class="elog-eq-buttons">' +
               '<button type="button" class="elog-eq-ok">OK</button> ' +
               '<button type="button" class="elog-eq-cancel">' + elogEscape(elogCKString('cancel', 'Cancel')) + '</button>' +
               '</div></div>';
            document.body.appendChild(overlay);
            var ta = overlay.querySelector('textarea');
            var img = overlay.querySelector('img');
            var timer = null;

            function preview() {
               var v = ta.value.trim();
               img.style.display = v ? '' : 'none';
               if (v)
                  img.src = base + encodeURIComponent(v);
            }

            function close() {
               document.body.removeChild(overlay);
               editor.editing.view.focus();
            }

            ta.value = sel ? sel.latex : '';
            preview();
            ta.addEventListener('input', function () {
               clearTimeout(timer);
               timer = setTimeout(preview, 500);
            });
            ta.addEventListener('keydown', function (e) {
               if (e.key == 'Escape')
                  close();
            });
            overlay.querySelector('.elog-eq-cancel').addEventListener('click', close);
            overlay.querySelector('.elog-eq-ok').addEventListener('click', function () {
               var v = ta.value.trim();
               close();
               if (!v)
                  return;
               var src = base + encodeURIComponent(v);
               if (sel) {
                  editor.model.change(function (writer) {
                     writer.setAttribute('src', src, sel.element);
                     writer.setAttribute('alt', v, sel.element);
                  });
               } else
                  elogInsertHtml(editor, '<img src="' + elogEscape(src) + '" alt="' + elogEscape(v) + '">');
            });
            ta.focus();
         }

         editor.ui.componentFactory.add('elogEquation', function (locale) {
            var button = new C.ButtonView(locale);
            button.set({label: elogCKString('equation', 'Insert equation'),
               icon: elogIconEquation, tooltip: true});
            button.on('execute', openDialog);
            return button;
         });
      }
   }

   // Smileys, using the same images as the CKEditor 4 smiley plugin
   class ElogSmiley extends C.Plugin {
      init() {
         var editor = this.editor;
         var names = ['regular_smile', 'sad_smile', 'wink_smile', 'teeth_smile', 'confused_smile',
            'tongue_smile', 'embarrassed_smile', 'omg_smile', 'whatchutalkingabout_smile', 'angry_smile',
            'angel_smile', 'shades_smile', 'devil_smile', 'cry_smile', 'lightbulb', 'thumbs_down',
            'thumbs_up', 'heart', 'broken_heart', 'kiss', 'envelope'];
         var path = new URL('../ckeditor/plugins/smiley/images/', window.location.href).href;

         editor.ui.componentFactory.add('elogSmiley', function (locale) {
            var dropdown = C.createDropdown(locale);
            dropdown.buttonView.set({label: elogCKString('smiley', 'Smiley'),
               icon: elogIconSmiley, tooltip: true});

            var grid = new C.View(locale);
            grid.setTemplate({tag: 'div', attributes: {class: 'elog-smiley-grid'}});
            dropdown.panelView.children.add(grid);

            dropdown.on('change:isOpen', function () {
               if (grid.element.childNodes.length)
                  return;
               names.forEach(function (n) {
                  var img = document.createElement('img');
                  img.src = path + n + '.png';
                  img.title = n.replace(/_/g, ' ');
                  img.addEventListener('mousedown', function (e) {
                     e.preventDefault();
                  });
                  img.addEventListener('click', function () {
                     dropdown.isOpen = false;
                     elogInsertHtml(editor, '<img src="' + path + n + '.png" alt="' + n + '">');
                     editor.editing.view.focus();
                  });
                  grid.element.appendChild(img);
               });
            });
            return dropdown;
         });
      }
   }

   return [ElogSubmit, ElogTimestamp, ElogUpload, ElogImageUpload, ElogTable, ElogEquation, ElogSmiley];
}

/*---- editor size -------------------------------------------------*/

var elogEditorSize = null;

// Set the outer size of the editor (toolbar + editing area) in pixels
function elogEditorResize(width, height) {
   elogEditorSize = {width: width, height: height};
   var editor = window.elogEditor;
   if (!editor)
      return;
   var el = editor.ui.element;
   el.style.width = width + 'px';
   var tb = editor.ui.view.toolbar.element;
   var h = height - (tb ? tb.offsetHeight : 0) - 2;
   if (h < 100)
      h = 100;
   el.style.setProperty('--elog-editor-height', h + 'px');
}

/*---- styles ------------------------------------------------------*/

function elogEditorStyles() {
   var css =
      '.ck.ck-editor__main > .ck-editor__editable:not(.ck-editor__nested-editable),' +
      '.ck.ck-editor__main > .ck-source-editing-area {' +
      '  height: var(--elog-editor-height, 400px); overflow-y: auto; }' +
      '.ck.ck-editor__main > .ck-source-editing-area textarea { overflow-y: auto; }' +
      '.ck-content { font-family: Verdana, Arial, Helvetica, sans-serif; font-size: 10pt; }' +
      '.ck-editor { text-align: left; }' +
      '.elog-smiley-grid { display: grid; grid-template-columns: repeat(7, 28px); gap: 4px; padding: 6px; }' +
      '.elog-smiley-grid img { width: 24px; height: 24px; padding: 2px; cursor: pointer; border-radius: 3px; }' +
      '.elog-smiley-grid img:hover { background: #ddd; }' +
      '.elog-eq-overlay { position: fixed; inset: 0; background: rgba(0,0,0,0.3); z-index: 10000;' +
      '  display: flex; align-items: center; justify-content: center; }' +
      '.elog-eq-dialog { background: #fff; padding: 12px; border-radius: 4px; width: 520px; max-width: 95vw;' +
      '  box-shadow: 0 2px 12px rgba(0,0,0,0.3); font-family: sans-serif; font-size: 13px; text-align: left; }' +
      '.elog-eq-title { font-weight: bold; font-size: 14px; margin-bottom: 8px; }' +
      '.elog-eq-dialog textarea { width: 100%; box-sizing: border-box; font-family: monospace; font-size: 14px; }' +
      '.elog-eq-preview { min-height: 40px; margin: 8px 0; padding: 8px; border: 1px solid #ccc; text-align: center; }' +
      '.elog-eq-buttons { text-align: right; }';
   var style = document.createElement('style');
   style.appendChild(document.createTextNode(css));
   document.head.appendChild(style);
}

/*---- create editor -----------------------------------------------*/

function elogCreateEditor(lang) {
   var C = window.CKEDITOR;
   var textarea = document.getElementById('Text') || document.getElementsByName('Text')[0];
   if (!textarea)
      return;

   var config = {
      licenseKey: 'GPL',
      language: lang,
      plugins: [
         C.Essentials, C.Paragraph, C.Heading, C.Autoformat,
         C.Bold, C.Italic, C.Underline, C.Strikethrough, C.Subscript, C.Superscript, C.Code,
         C.RemoveFormat, C.Font, C.Alignment,
         C.List, C.Indent, C.IndentBlock, C.BlockQuote, C.CodeBlock,
         C.Link, C.AutoLink,
         C.Image, C.ImageToolbar, C.ImageCaption, C.ImageStyle, C.ImageResize,
         C.ImageInsert, C.LinkImage, C.AutoImage,
         // TableProperties and TableCellProperties are not used on purpose,
         // they would drop the "border" attribute of tables in existing entries
         C.Table, C.TableToolbar, C.TableColumnResize,
         C.HorizontalLine, C.SpecialCharacters, C.SpecialCharactersEssentials, C.PageBreak,
         C.FindAndReplace, C.PasteFromOffice, C.ShowBlocks, C.SourceEditing, C.Fullscreen,
         C.GeneralHtmlSupport, C.HtmlComment
      ].concat(elogPlugins()),
      toolbar: {
         items: [
            'sourceEditing', 'elogSubmit', '|', 'undo', 'redo', '|', 'findAndReplace', 'selectAll', '|',
            'heading', 'fontFamily', 'fontSize', 'fontColor', 'fontBackgroundColor', '|',
            'bold', 'italic', 'underline', 'strikethrough', 'subscript', 'superscript', 'code', 'removeFormat', '|',
            'bulletedList', 'numberedList', 'outdent', 'indent', 'blockQuote', 'alignment', '|',
            'link', 'insertImage', 'elogUpload', 'insertTable', 'codeBlock', 'horizontalLine',
            'specialCharacters', 'elogSmiley', 'pageBreak', 'elogTimestamp', 'elogEquation', '|',
            'showBlocks', 'fullscreen'
         ],
         shouldNotGroupWhenFull: true
      },
      fontSize: {
         options: [8, 9, 10, 11, 12, 'default', 14, 16, 18, 20, 22, 24, 26, 28, 36, 48, 72],
         supportAllValues: true
      },
      fontFamily: {
         supportAllValues: true
      },
      image: {
         toolbar: ['imageTextAlternative', 'toggleImageCaption', '|',
            'imageStyle:inline', 'imageStyle:wrapText', 'imageStyle:breakText', '|',
            'linkImage', 'resizeImage']
      },
      table: {
         contentToolbar: ['tableColumn', 'tableRow', 'mergeTableCells']
      },
      link: {
         addTargetToExternalLinks: false,
         defaultProtocol: 'https://'
      },
      // Keep any HTML of existing entries, except scripts and event handlers
      htmlSupport: {
         allow: [{name: /.*/, attributes: true, classes: true, styles: true}],
         disallow: [
            {name: /^(script|iframe|object|embed)$/i},
            {attributes: [{key: /^on.*/i, value: true}]}
         ]
      }
   };

   C.ClassicEditor.create(textarea, config).then(function (editor) {
      window.elogEditor = editor;

      // Do not consider the normalization of the initial text by the
      // editor as a modification of the entry (see checkText() in elogd)
      if (typeof initialText != 'undefined') {
         var t = editor.getData();
         oldText = t;
         initialText = t;
      }

      // re-apply size when toolbar wraps differently or editor goes fullscreen
      if (typeof init_resize == 'function')
         init_resize();
      else if (elogEditorSize)
         elogEditorResize(elogEditorSize.width, elogEditorSize.height);

   }).catch(function (error) {
      console.error('Cannot start CKEditor:', error);
   });
}

// After the page has loaded, start the editor
$(document).ready(function () {
   elogEditorStyles();

   var lang = 'en';
   if (typeof CKEditorLang != 'undefined' && elogCKLangMap[CKEditorLang])
      lang = elogCKLangMap[CKEditorLang];

   if (lang == 'en') {
      elogCreateEditor(lang);
   } else {
      // load translation, fall back to English if it cannot be loaded
      var s = document.createElement('script');
      s.charset = 'utf-8';
      // use same version tag as the editor script to bypass stale caches
      var main = document.querySelector("script[src*='ckeditor5.umd.js']");
      var q = main && main.src.indexOf('?') >= 0 ? main.src.substring(main.src.indexOf('?')) : '';
      s.src = '../ckeditor/translations/' + lang + '.umd.js' + q;
      s.onload = function () {
         elogCreateEditor(lang);
      };
      s.onerror = function () {
         elogCreateEditor('en');
      };
      document.head.appendChild(s);
   }
});
