/* Progressive enhancement only: every value is also in the page's tables.
   1. Tooltip for chart marks on hover and keyboard focus (data-tip).
   2. Click-to-sort table headers (data-sort on cells). */
(function () {
  "use strict";
  var tip = document.createElement("div");
  tip.className = "tip";
  tip.setAttribute("role", "tooltip");
  tip.id = "chart-tip";
  document.body.appendChild(tip);

  function place(x, y) {
    var w = tip.offsetWidth, h = tip.offsetHeight;
    var left = Math.min(x + 14, window.innerWidth - w - 8);
    var top = y - h - 12 < 8 ? y + 18 : y - h - 12;
    tip.style.left = Math.max(8, left) + "px";
    tip.style.top = top + "px";
  }
  function show(mark, x, y) {
    tip.textContent = mark.getAttribute("data-tip");
    tip.classList.add("on");
    mark.setAttribute("aria-describedby", "chart-tip");
    place(x, y);
  }
  function hide(mark) {
    tip.classList.remove("on");
    if (mark) { mark.removeAttribute("aria-describedby"); }
  }
  document.addEventListener("pointermove", function (ev) {
    var mark = ev.target.closest ? ev.target.closest("[data-tip]") : null;
    if (mark) { show(mark, ev.clientX, ev.clientY); } else { hide(null); }
  });
  document.addEventListener("focusin", function (ev) {
    var mark = ev.target.closest ? ev.target.closest("[data-tip]") : null;
    if (mark) {
      var r = mark.getBoundingClientRect();
      show(mark, r.left + r.width / 2, r.top);
    }
  });
  document.addEventListener("focusout", function (ev) { hide(ev.target); });
  document.addEventListener("keydown", function (ev) { if (ev.key === "Escape") { hide(null); } });

  Array.prototype.forEach.call(document.querySelectorAll("table.sortable"), function (table) {
    var heads = table.tHead ? table.tHead.rows[0].cells : [];
    Array.prototype.forEach.call(heads, function (th, col) {
      var button = th.querySelector("button");
      if (!button) { return; }
      button.addEventListener("click", function () {
        var asc = th.getAttribute("aria-sort") !== "ascending";
        Array.prototype.forEach.call(heads, function (h) { h.removeAttribute("aria-sort"); });
        th.setAttribute("aria-sort", asc ? "ascending" : "descending");
        var body = table.tBodies[0];
        var rows = Array.prototype.slice.call(body.rows);
        rows.sort(function (a, b) {
          var x = a.cells[col].getAttribute("data-sort"), y = b.cells[col].getAttribute("data-sort");
          var numeric = x !== "" && y !== "" && !isNaN(Number(x)) && !isNaN(Number(y));
          var cmp = numeric ? Number(x) - Number(y) : x.localeCompare(y, "ko");
          return asc ? cmp : -cmp;
        });
        rows.forEach(function (r) { body.appendChild(r); });
      });
    });
  });
}());
