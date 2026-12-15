/*
   Date picker for the date fields of elogd

   Each date field consists of the selects m<i> (month) and d<i> (day) and
   the text input y<i> (year) of one form. elogd writes a button with the
   class "dp-button" and data-index="<i>" behind them; a click opens a
   calendar below the button, a click on a day fills the three fields.

   The texts come from window.elogDateText, written by elogd in the
   language of the server.

   Keyboard: arrow keys move by day and week, Page Up/Down by month,
   Shift+Page Up/Down by year, Home/End to the start and end of the week,
   Enter or Space selects, Escape closes.
*/

(function () {
   if (window.ElogDatePicker)
      return;

   var popup = null;      // open calendar
   var state = null;      // {button, form, index, year, month, focus}

   function text() {
      return window.elogDateText || {
         months: ["January", "February", "March", "April", "May", "June", "July",
                  "August", "September", "October", "November", "December"],
         days: ["Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat"],
         today: "Today", clear: "Clear",
         prevMonth: "Previous month", nextMonth: "Next month",
         prevYear: "Previous year", nextYear: "Next year"
      };
   }

   function field(name) {
      return state.form.elements[name + state.index];
   }

   // date currently in the fields, or null
   function fieldDate() {
      var m = parseInt(field("m").value, 10);
      var d = parseInt(field("d").value, 10);
      var y = parseInt(field("y").value, 10);
      if (isNaN(m) || isNaN(d) || isNaN(y) || y < 1 || m < 1 || m > 12)
         return null;
      if (y < 100)
         y += 2000;
      return new Date(y, m - 1, d);
   }

   function sameDay(a, b) {
      return a && b && a.getFullYear() === b.getFullYear() &&
             a.getMonth() === b.getMonth() && a.getDate() === b.getDate();
   }

   function fire(el) {
      var ev;
      if (typeof Event === "function")
         ev = new Event("change", {bubbles: true});
      else {
         ev = document.createEvent("HTMLEvents");
         ev.initEvent("change", true, false);
      }
      el.dispatchEvent(ev);
   }

   function setFields(date) {
      var m = field("m"), d = field("d"), y = field("y");
      m.value = date ? String(date.getMonth() + 1) : "";
      d.value = date ? String(date.getDate()) : "";
      y.value = date ? String(date.getFullYear()) : "";
      fire(m);
      fire(d);
      fire(y);
   }

   function el(tag, cls, content) {
      var e = document.createElement(tag);
      if (cls)
         e.className = cls;
      if (content !== undefined)
         e.textContent = content;
      return e;
   }

   function navButton(cls, label, svgPath, onclick) {
      var b = el("button", "dpbtn dp-nav " + cls);
      b.type = "button";
      b.title = label;
      b.setAttribute("aria-label", label);
      b.innerHTML = '<svg width="16" height="16" viewBox="0 0 24 24" fill="none" stroke="currentColor" ' +
         'stroke-width="2" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true">' +
         svgPath + '</svg>';
      b.addEventListener("click", function (e) {
         e.stopPropagation();
         onclick();
      });
      return b;
   }

   function moveMonth(n) {
      var d = new Date(state.focus.getFullYear(), state.focus.getMonth() + n, 1);
      var last = new Date(d.getFullYear(), d.getMonth() + 1, 0).getDate();
      d.setDate(Math.min(state.focus.getDate(), last));
      state.focus = d;
      render(false);
   }

   function render(keepFocusOnNav) {
      var t = text();
      var today = new Date();
      var selected = fieldDate();
      var year = state.focus.getFullYear(), month = state.focus.getMonth();
      var active = document.activeElement;
      var navFocused = active && popup.contains(active) && active.classList.contains("dp-nav") ?
                       active.className : null;

      popup.innerHTML = "";

      var head = el("div", "dp-head");
      head.appendChild(navButton("dp-prev-year", t.prevYear,
         '<polyline points="11 17 6 12 11 7"/><polyline points="18 17 13 12 18 7"/>',
         function () { moveMonth(-12); }));
      head.appendChild(navButton("dp-prev-month", t.prevMonth,
         '<polyline points="15 18 9 12 15 6"/>', function () { moveMonth(-1); }));
      var title = el("div", "dp-title", t.months[month] + " " + year);
      title.setAttribute("aria-live", "polite");
      head.appendChild(title);
      head.appendChild(navButton("dp-next-month", t.nextMonth,
         '<polyline points="9 18 15 12 9 6"/>', function () { moveMonth(1); }));
      head.appendChild(navButton("dp-next-year", t.nextYear,
         '<polyline points="13 17 18 12 13 7"/><polyline points="6 17 11 12 6 7"/>',
         function () { moveMonth(12); }));
      popup.appendChild(head);

      var grid = el("div", "dp-grid");
      grid.setAttribute("role", "grid");
      for (var i = 0; i < 7; i++) {
         var wd = el("div", "dp-weekday" + (i === 0 || i === 6 ? " dp-weekend" : ""), t.days[i]);
         wd.setAttribute("role", "columnheader");
         grid.appendChild(wd);
      }

      var first = new Date(year, month, 1);
      var start = new Date(year, month, 1 - first.getDay());
      var focusButton = null;
      for (i = 0; i < 42; i++) {
         var day = new Date(start.getFullYear(), start.getMonth(), start.getDate() + i);
         if (i === 35 && day.getMonth() !== month)
            break;                                  // no empty last row
         var cls = "dpbtn dp-day";
         if (day.getMonth() !== month)
            cls += " dp-other";
         if (day.getDay() === 0 || day.getDay() === 6)
            cls += " dp-weekend";
         if (sameDay(day, today))
            cls += " dp-today";
         if (sameDay(day, selected))
            cls += " dp-selected";
         var b = el("button", cls, String(day.getDate()));
         b.type = "button";
         b.tabIndex = sameDay(day, state.focus) ? 0 : -1;
         b.setAttribute("role", "gridcell");
         b.setAttribute("aria-label", day.getDate() + " " + t.months[day.getMonth()] + " " + day.getFullYear());
         if (sameDay(day, selected))
            b.setAttribute("aria-selected", "true");
         b.dpDate = day;
         b.addEventListener("click", function (e) {
            e.stopPropagation();
            setFields(this.dpDate);
            close(true);
         });
         if (sameDay(day, state.focus))
            focusButton = b;
         grid.appendChild(b);
      }
      popup.appendChild(grid);

      var foot = el("div", "dp-foot");
      var bt = el("button", "dpbtn dp-link", t.today);
      bt.type = "button";
      bt.addEventListener("click", function (e) {
         e.stopPropagation();
         setFields(new Date());
         close(true);
      });
      var bc = el("button", "dpbtn dp-link", t.clear);
      bc.type = "button";
      bc.addEventListener("click", function (e) {
         e.stopPropagation();
         setFields(null);
         close(true);
      });
      foot.appendChild(bt);
      foot.appendChild(bc);
      popup.appendChild(foot);

      if (navFocused && keepFocusOnNav !== true) {
         var nb = popup.querySelector("." + navFocused.split(" ")[2]);
         if (nb)
            nb.focus();
      } else if (focusButton)
         focusButton.focus();
   }

   function position() {
      var r = state.button.getBoundingClientRect();
      var pw = popup.offsetWidth, ph = popup.offsetHeight;
      var vw = document.documentElement.clientWidth, vh = document.documentElement.clientHeight;
      var left = r.left, top = r.bottom + 4;
      if (left + pw > vw - 8)
         left = Math.max(8, vw - pw - 8);
      if (top + ph > vh - 8 && r.top - ph - 4 > 8)
         top = r.top - ph - 4;                      // open above the button
      popup.style.left = (left + window.pageXOffset) + "px";
      popup.style.top = (top + window.pageYOffset) + "px";
   }

   function onKey(e) {
      if (!popup)
         return;
      if (e.key === "Escape" || e.key === "Esc") {
         e.preventDefault();
         close(true);
         return;
      }
      if (!e.target.classList || !e.target.classList.contains("dp-day"))
         return;
      var f = state.focus, n = null;
      switch (e.key) {
         case "ArrowLeft": case "Left": n = -1; break;
         case "ArrowRight": case "Right": n = 1; break;
         case "ArrowUp": case "Up": n = -7; break;
         case "ArrowDown": case "Down": n = 7; break;
         case "Home": n = -f.getDay(); break;
         case "End": n = 6 - f.getDay(); break;
         case "PageUp": e.preventDefault(); moveMonth(e.shiftKey ? -12 : -1); return;
         case "PageDown": e.preventDefault(); moveMonth(e.shiftKey ? 12 : 1); return;
         default: return;
      }
      e.preventDefault();
      state.focus = new Date(f.getFullYear(), f.getMonth(), f.getDate() + n);
      render(true);
   }

   function onOutside(e) {
      if (popup && !popup.contains(e.target) && e.target !== state.button && !state.button.contains(e.target))
         close(false);
   }

   function close(refocus) {
      if (!popup)
         return;
      document.removeEventListener("keydown", onKey, true);
      document.removeEventListener("mousedown", onOutside, true);
      window.removeEventListener("resize", position);
      popup.parentNode.removeChild(popup);
      popup = null;
      state.button.setAttribute("aria-expanded", "false");
      if (refocus)
         state.button.focus();
      state = null;
   }

   function open(button) {
      var form = button.form || button.closest("form");
      var index = button.getAttribute("data-index");
      if (!form || !form.elements["m" + index])
         return;
      if (popup) {
         var same = state.button === button;
         close(false);
         if (same)
            return;
      }
      state = {button: button, form: form, index: index};
      state.focus = fieldDate() || new Date();
      if (isNaN(state.focus.getTime()))
         state.focus = new Date();

      popup = el("div", "dp-popup");
      popup.setAttribute("role", "dialog");
      popup.setAttribute("aria-label", button.getAttribute("title") || "");
      document.body.appendChild(popup);
      button.setAttribute("aria-expanded", "true");
      render(true);
      position();

      document.addEventListener("keydown", onKey, true);
      document.addEventListener("mousedown", onOutside, true);
      window.addEventListener("resize", position);
   }

   document.addEventListener("click", function (e) {
      var b = e.target.closest ? e.target.closest(".dp-button") : null;
      if (b) {
         e.preventDefault();
         open(b);
      }
   });

   window.ElogDatePicker = {open: open, close: close};
})();
