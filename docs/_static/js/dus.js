/* Ponašanje sajta: oblačići pojmova i napomene u isečcima koda. */
(function () {
  "use strict";

  /* Pojmovi: title -> data-tip, da se ne prikazuju dva oblačića (sistemski i naš);
     tabindex omogućava prikaz i sa tastature. */
  function initAbbreviations() {
    document.querySelectorAll(".bd-article abbr[title]").forEach(function (el) {
      el.dataset.tip = el.getAttribute("title");
      el.setAttribute("aria-label", el.textContent + ": " + el.dataset.tip);
      el.removeAttribute("title");
      el.tabIndex = 0;
    });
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
        closePop();
      }
    });
    window.addEventListener("resize", closePop);
  }

  document.addEventListener("DOMContentLoaded", function () {
    initAbbreviations();
    initAnnotations();
  });
})();
