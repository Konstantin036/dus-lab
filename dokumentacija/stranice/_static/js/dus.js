/* Ponašanje sajta: oblačići pojmova, napomene u isečcima koda i provera dijagrama. Ne zavisi od teme. */
(function () {
  "use strict";

  /* Pojmovi: title -> data-tip, da se ne prikazuju dva oblačića (sistemski i naš);
     tabindex omogućava prikaz i sa tastature.
     Oblačić je jedan element u body, sa position: fixed. Zato ga ne seče nijedan roditelj sa
     overflow (tabela, kolona sadržaja), a položaj se ograničava na vidljivi deo prozora. */
  var tip = null;
  var MARGIN = 8;

  function hideTip() {
    if (tip) {
      tip.hidden = true;
    }
  }

  function showTip(el) {
    if (!tip) {
      tip = document.createElement("div");
      tip.className = "dus-tip";
      tip.setAttribute("role", "tooltip");
      document.body.appendChild(tip);
    }
    tip.textContent = el.dataset.tip;
    tip.hidden = false;
    var r = el.getBoundingClientRect();
    var vw = document.documentElement.clientWidth;
    var w = tip.offsetWidth;
    var h = tip.offsetHeight;
    var left = Math.max(MARGIN, Math.min(r.left + r.width / 2 - w / 2, vw - w - MARGIN));
    /* iznad reči, a ispod ako iznad nema mesta (ispod gornje trake koju tema ima na uskim ekranima) */
    var header = document.querySelector(".wy-nav-top");
    var minTop = (header ? Math.max(0, header.getBoundingClientRect().bottom) : 0) + MARGIN;
    var top = r.top - h - MARGIN;
    if (top < minTop) {
      top = r.bottom + MARGIN;
    }
    tip.style.left = left + "px";
    tip.style.top = top + "px";
  }

  function initAbbreviations() {
    document.querySelectorAll("abbr[title]").forEach(function (el) {
      el.dataset.tip = el.getAttribute("title");
      el.setAttribute("aria-label", el.textContent + ": " + el.dataset.tip);
      el.removeAttribute("title");
      el.tabIndex = 0;
      el.addEventListener("mouseenter", function () { showTip(el); });
      el.addEventListener("focus", function () { showTip(el); });
      el.addEventListener("mouseleave", hideTip);
      el.addEventListener("blur", hideTip);
    });
    window.addEventListener("scroll", hideTip, { passive: true, capture: true });
    window.addEventListener("resize", hideTip);
  }

  /* Dijagrami: Mermaid meri tekst čvora u trenutku crtanja. Ako font tada još nije učitan,
     meri se rezervnim fontom, pa tekst posle izlazi iz okvira. Kada su fontovi učitani i
     dijagrami iscrtani, proverava se svaki natpis i, ako je širi od okvira, dijagrami se crtaju
     ponovo (najviše dva puta). Proverava se rezultat, a ne pretpostavljeni uzrok. */
  function labelOverflows() {
    var labels = document.querySelectorAll("pre.mermaid svg foreignObject");
    for (var i = 0; i < labels.length; i++) {
      var fo = labels[i];
      var box = fo.width.baseVal.value;
      var screen = fo.getBoundingClientRect().width;
      if (!box || !screen) {
        continue;
      }
      var range = document.createRange();
      range.selectNodeContents(fo);
      if (range.getBoundingClientRect().width * box / screen > box + 1) {
        return true;
      }
    }
    return false;
  }

  function diagramsDrawn() {
    var all = document.querySelectorAll("pre.mermaid");
    var done = document.querySelectorAll("pre.mermaid[data-processed='true']");
    return all.length === done.length;
  }

  function guardDiagrams(attempt) {
    if (!document.querySelector("pre.mermaid") || attempt > 2) {
      return;
    }
    var waited = 0;
    (function poll() {
      if (!diagramsDrawn() || typeof window.runMermaid !== "function") {
        waited += 100;
        if (waited < 15000) {
          setTimeout(poll, 100);
        }
        return;
      }
      if (labelOverflows()) {
        Promise.resolve(window.runMermaid(true)).then(function () { guardDiagrams(attempt + 1); });
      }
    })();
  }

  function initDiagramGuard() {
    var fonts = document.fonts;
    var ready = fonts ? fonts.ready : Promise.resolve();
    ready.then(function () { guardDiagrams(1); }, function () { guardDiagrams(1); });
    /* font koji stigne kasnije (npr. stranica iz keša) menja širinu teksta: proveriti ponovo */
    if (fonts && fonts.addEventListener) {
      fonts.addEventListener("loadingdone", function () { guardDiagrams(1); });
    }
  }

  /* Napomene: dugme n u isečku pokazuje n-tu stavku liste ol.dus-annotations ispod isečka. */
  var pop = null;
  var popOwner = null;

  function closePop() {
    if (pop) {
      pop.remove();
      pop = null;
    }
    if (popOwner) {
      popOwner.setAttribute("aria-expanded", "false");
      popOwner = null;
    }
  }

  function annotationList(button) {
    /* isečak sa naslovom (putanjom) je umotan u .literal-block-wrapper, lista je posle njega */
    var block = button.closest(".literal-block-wrapper") || button.closest("div[class*='highlight-']");
    var el = block;
    while (el && !(el.matches && el.matches("ol.dus-annotations"))) {
      el = el.nextElementSibling;
    }
    return el;
  }

  function openPop(button) {
    var list = annotationList(button);
    var n = parseInt(button.dataset.ann, 10);
    var item = list && list.children[n - 1];
    if (!item) {
      return;
    }
    closePop();
    pop = document.createElement("div");
    pop.className = "dus-ann-pop";
    pop.setAttribute("role", "note");
    pop.innerHTML = item.innerHTML;
    document.body.appendChild(pop);
    var r = button.getBoundingClientRect();
    var left = Math.min(r.left + window.scrollX - 12,
                        window.scrollX + document.documentElement.clientWidth - pop.offsetWidth - 16);
    pop.style.left = Math.max(window.scrollX + 16, left) + "px";
    pop.style.top = r.bottom + window.scrollY + 8 + "px";
    popOwner = button;
    button.setAttribute("aria-expanded", "true");
    item.classList.add("dus-flash");
    setTimeout(function () { item.classList.remove("dus-flash"); }, 1600);
  }

  function initAnnotations() {
    document.querySelectorAll("button.dus-ann").forEach(function (button) {
      button.setAttribute("aria-expanded", "false");
      button.addEventListener("click", function (event) {
        event.stopPropagation();
        if (popOwner === button) {
          closePop();
        } else {
          openPop(button);
        }
      });
    });
    document.addEventListener("click", function (event) {
      if (pop && !pop.contains(event.target)) {
        closePop();
      }
    });
    document.addEventListener("keydown", function (event) {
      if (event.key === "Escape") {
        /* fokus se vraća na dugme koje je otvorilo napomenu */
        var owner = popOwner;
        closePop();
        if (owner) {
          owner.focus();
        }
      }
    });
    window.addEventListener("resize", closePop);
  }

  /* Isečak koda koji je širi od okvira može da se pomera i tastaturom. */
  function markScrollable() {
    document.querySelectorAll("div.highlight pre").forEach(function (box) {
      if (box.scrollWidth > box.clientWidth + 1) {
        box.tabIndex = 0;
      } else {
        box.removeAttribute("tabindex");
      }
    });
  }

  document.addEventListener("DOMContentLoaded", function () {
    initAbbreviations();
    initAnnotations();
  });
  window.addEventListener("load", function () {
    markScrollable();
    window.addEventListener("resize", markScrollable);
  });
  window.addEventListener("load", initDiagramGuard);
})();
