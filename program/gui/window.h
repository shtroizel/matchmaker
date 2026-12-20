#pragma once



// the window's completions hold the book's words, and it follows the library's state: call before a load
void prepare_window();

bool display_answers();

// runs the window until it closes, on the command line Fl::args read
int run_window(int argc, char ** argv);
