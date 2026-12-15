/********************************************************************\
 
 Name:         dnd.js
 Created by:   Stefan Ritt
 
 Contents:     JavaScript code for Drag & Drop interface
 
 \********************************************************************/

function XMLHttpRequestGeneric()
{
   var request;
   try {
      request = new XMLHttpRequest(); // Firefox, Opera 8.0+, Safari
   }
   catch (e) {
      try {
         request = new ActiveXObject('Msxml2.XMLHTTP'); // Internet Explorer
      }
      catch (e) {
         try {
            request = new ActiveXObject('Microsoft.XMLHTTP');
         }
         catch (e) {
            alert('Your browser does not support AJAX!');
            return undefined;
         }
      }
   }
   return request;
}

// asend does an AJAX call to send current form data to server
function asend() {
   var f = document.form1;
   var r = XMLHttpRequestGeneric();
   r.onreadystatechange = function()
     {
       if (r.readyState==4)
          in_asend = false;
     
       // after successful completion ...
       if (r.readyState==4 && r.status==200) {
          // restore original title
          document.title = page_title;
       
          // set "saved" message
          d = new Date();
          e1 = document.getElementById('saved1');
          e1.style.display = 'inline';
          s = e1.innerHTML.substring(0, e1.innerHTML.length-8);
          e1.innerHTML = s+d.toTimeString().substring(0, 8);
          e2 = document.getElementById('saved2');
          e2.innerHTML = e1.innerHTML;
          e2.style.display = 'inline';
          
          // append edit_id (to prevent creation of new messages)
          if (r.responseText.substring(0,2) == 'OK') {
             if (document.getElementById('edit_id') == null) {
                var id = r.responseText.substring(3);
                var input = document.createElement('input');
                input.type  = 'hidden';
                input.name  = 'edit_id';
                input.id    = 'edit_id';
                input.value = parseInt(id);
                document.form1.appendChild(input);
             }
          }
       }
     }

   r.open("Post", ".");
   
   // get all form fields
   var f = new FormData(document.form1);
   var t;

   // append text for CKEDITOR and textarea, respectively
   if (typeof f.delete == 'function') // not avalable in all browsers
      f.delete("Text");
   if (window.elogEditor)
      t = elogEditor.getData();
   else if (document.form1.Text != undefined)
      t = document.form1.Text.value;
   
   if (t != undefined)
      f.append("Text", t);
   
   // add jcmd
   f.append("jcmd", "Save");
   in_asend = true;
   r.send(f);
}

// getElementById
function $id(id) {
   return document.getElementById(id);
}

// Upload files as elog attachments. The server answers with the full edit
// page, from which the new attachments are taken. They are added to the
// attachment section of the current page, then callback(list) is called
// with a list of {src, thumb, name} of the new attachments. If the upload
// failed, error_callback(message) is called, or the message is shown if
// there is no error_callback.
function elogUploadFiles(files, callback, error_callback) {
   if (!files || files.length == 0)
      return;

   var first_attachment = parent.next_attachment;

   var formData = new FormData();

   // add all the other attachments that were previously added
   document.querySelectorAll("input[name^='attachment']").forEach(function (el) {
      formData.append(el.name, el.value);
   });

   formData.append('drop-count', files.length);
   for (var i = 0; i < files.length; i++) {
      formData.append('next_attachment', parent.next_attachment);
      formData.append('encoding', "HTML");
      formData.append('attfile', files[i]);
      parent.next_attachment += 1;
   }

   // command for the server to recognize this as a file upload
   formData.append('cmd', "Upload");

   // other attributes may be missing, but the author is needed
   var author = document.querySelector("input[name^='Author']");
   if (author)
      formData.append('Author', author.value);

   var failed = function (message) {
      progressJs().end();
      // the attachments were not added, so their numbers are free again
      parent.next_attachment = first_attachment;
      if (!message)
         message = "Error uploading files" + (xhr.status ? " (HTTP " + xhr.status + ")" : "");
      console.log(message);
      if (error_callback)
         error_callback(message);
      else
         alert(message);
   };

   var xhr = new XMLHttpRequest();
   progressJs().start();
   xhr.upload.addEventListener("progress", function (evt) {
      if (evt.lengthComputable)
         progressJs().set(100 * evt.loaded / evt.total);
   });
   xhr.onerror = function () {
      failed("");
   };
   xhr.onload = function () {
      if (xhr.status != 200) {
         failed("");
         return;
      }

      var doc = new DOMParser().parseFromString(xhr.responseText, "text/html");

      // without an upload section, the answer is the login page (guests may
      // not upload) or an error page
      if (!doc.getElementById("attachment_upload")) {
         var err = doc.querySelector(".errormsg");
         if (doc.querySelector("input[name='uname']"))
            failed(window.elogUploadText && elogUploadText.login ? elogUploadText.login : "Please login");
         else
            failed(err ? err.textContent.trim() : "");
         return;
      }

      // the last attachment sections of the returned page are the new ones
      var all = doc.querySelectorAll(".attachment");
      var attch = Array.prototype.slice.call(all, Math.max(0, all.length - files.length));

      var list = [];
      attch.forEach(function (a) {
         a.querySelectorAll("input").forEach(function (input) {
            var src = input.defaultValue;
            if (!src || src === "Delete")
               return;
            // the server prepends 14 characters (date/time) to the file name
            list.push({src: src, thumb: input.alt || src, name: src.slice(14)});
         });
      });

      // add the new attachments to the current page and replace the
      // upload section by the new one, which has the next attachment number
      var upload = document.getElementById("attachment_upload");
      var new_upload = doc.getElementById("attachment_upload");
      if (upload) {
         attch.forEach(function (a) {
            upload.parentNode.insertBefore(document.importNode(a, true), upload);
         });
         if (new_upload)
            upload.parentNode.replaceChild(document.importNode(new_upload, true), upload);
      }

      progressJs().end();
      if (callback)
         callback(list);
   };
   xhr.open("POST", 'upload.html?next_attachment=' + parent.next_attachment);
   xhr.send(formData);
}

// upload file(s) after they have been dropped
function upload(files) {
   elogUploadFiles(files);
}

function dragover(e)
{
   e.dataTransfer.dropEffect = 'copy';
   e.preventDefault();
}

function dragenter(e)
{
   e.stopPropagation();
   e.preventDefault();
   $id('holder').style.border = '6px dashed #0c0';
}

function dragleave(e)
{
   e.stopPropagation();
   e.preventDefault();
   $id('holder').style.border = '6px dashed #ccc';
}

function drop(e)
{
   e.stopPropagation();
   e.preventDefault();
   $id('holder').style.border = '6px dashed #ccc';
   upload(e.dataTransfer.files);
}

function dndInit()
{
   document.body.addEventListener('dragover', function(e) {
                                  e.preventDefault();
                                  });
   document.body.addEventListener('drop', function(e) {
                                  e.preventDefault();
                                  });
   
   d = $id('holder');
   d.addEventListener('dragover', dragover);
   d.addEventListener('dragenter', dragenter);
   d.addEventListener('dragleave', dragleave);
   d.addEventListener('drop', drop);
}
