// Passes the page's events to the functions that main.cpp exports, which decide
// what they mean, and does what WebAssembly cannot do to the page itself.
// Emscripten links this into the bundle.
addToLibrary({
  page_size_canvas: (width, height) => {
    GLctx.canvas.width = width;
    GLctx.canvas.height = height;
  },
  page_size_canvas__deps: ["$GL"],

  page_attach: () => {
    const canvas = GLctx.canvas;
    const frame = document.querySelector(".frame");
    const name = document.querySelector("header").lastElementChild;
    const text = document.querySelector("main");
    const motion = window.matchMedia("(prefers-reduced-motion: reduce)");

    // Frames come only while the renderer wants them, and any event may make it.
    let requested = 0;
    const wake = () => {
      requested ||= requestAnimationFrame((now) => {
        requested = 0;
        if (_on_frame(now)) wake();
      });
    };

    const on_resize = () => {
      const { left, top, width, height } = canvas.getBoundingClientRect();
      const { right, top: text_top } = text.getBoundingClientRect();
      const { bottom } = name.getBoundingClientRect();
      const scrolled = frame.scrollTop - top;
      const room = [right - left, bottom + scrolled, text_top + scrolled];
      _on_resize(width, height, devicePixelRatio, ...room);
      wake();
    };
    const on_scroll = () => {
      _on_scroll(frame.scrollTop / frame.clientHeight);
      wake();
    };
    const on_motion_preference = () => {
      _on_motion_preference(motion.matches);
      wake();
    };

    const position = ({ clientX, clientY }) => {
      const { left, top } = canvas.getBoundingClientRect();
      return [clientX - left, clientY - top];
    };
    // Links keep their clicks, and text beside the sculpture can be selected.
    const is_turnable = (at) => !at.target.closest("a") && !!_is_turnable(...position(at));
    const is_text = ({ target }) => !!target.closest("main, footer");
    const show_grip = (cursor) => {
      frame.style.cursor = cursor;
      frame.style.userSelect = _is_held() ? "none" : "";
    };
    const on_pointer = (event) => {
      const { type, pointerId, pointerType } = event;
      const mouse = pointerType == "mouse";
      const [x, y] = position(event);
      if (type == "pointerdown") {
        if (event.button || !is_turnable(event)) return;
        if (!_on_press(pointerId, x, y, mouse, is_text(event))) return;
        frame.setPointerCapture(pointerId);
      } else if (type == "pointermove") {
        _on_move(pointerId, x, y);
      } else {
        _on_lift(pointerId, type == "pointercancel");
      }
      show_grip(_is_held() ? "grabbing" : mouse && is_turnable(event) ? "grab" : "");
      wake();
    };

    // A finger that holds the sculpture keeps the page from scrolling. A second
    // one lets go, so the page can still be pinched to zoom.
    let holding = false;
    const on_touch_start = ({ touches }) => {
      const [touch] = touches;
      holding =
        touches.length == 1 &&
        is_turnable(touch) &&
        !is_text(touch) &&
        !!_is_on_sculpture(...position(touch));
    };
    const on_touch_move = (event) => {
      if ((holding || _is_held()) && event.touches.length == 1 && event.cancelable) {
        event.preventDefault();
      }
    };

    addEventListener("resize", on_resize);
    // The text also changes size on its own, when its fonts arrive.
    new ResizeObserver(on_resize).observe(text);
    motion.addEventListener("change", on_motion_preference);
    frame.addEventListener("scroll", on_scroll, { passive: true });
    for (const type of ["pointerdown", "pointermove", "pointerup", "pointercancel"]) {
      frame.addEventListener(type, on_pointer);
    }
    frame.addEventListener("touchstart", on_touch_start, { passive: true });
    frame.addEventListener("touchmove", on_touch_move, { passive: false });

    on_resize();
    on_scroll();
    on_motion_preference();
  },
  page_attach__deps: [
    "$GL",
    "on_frame",
    "on_resize",
    "on_scroll",
    "on_motion_preference",
    "on_press",
    "on_move",
    "on_lift",
    "is_held",
    "is_on_sculpture",
    "is_turnable",
  ],
});
