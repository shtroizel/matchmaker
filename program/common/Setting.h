#pragma once

#include <string>

#include "matchable/matchable.h"

// each setting a variant, its value kept in the settings file of the program's root, the folder above its
// bin; cur_interface is the interface open now, and at the next start the one open at exit
PROPERTYx1_MATCHABLE(std::string, value, Setting, cur_interface)

// sets each setting the file names, or nothing when there is no file or it doesn't load
void load_settings();

// writes each setting that has a value, or nothing when none has or the program lies in no bin folder
void save_settings();
