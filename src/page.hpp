#ifndef PORTFOLIO_PAGE_HPP
#define PORTFOLIO_PAGE_HPP

// What src/page.js does for the renderer.
extern "C" {

// Reports the page's current state, then everything that changes it, through
// the functions that main.cpp exports, and asks for frames while they are wanted.
void page_attach();

// Sizes the canvas's drawing buffer, in device pixels.
void page_size_canvas(int width, int height);
}

#endif
