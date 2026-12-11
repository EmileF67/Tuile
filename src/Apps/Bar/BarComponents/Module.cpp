#include "Apps/Bar/BarComponents/Module.h"


Module::Module(std::time_t refresh_time_, int size_)
    : refresh_time(static_cast<std::time_t>(refresh_time_)),
      last_drawn(static_cast<std::time_t>(0)),
      size(size_),
      dirty(true)
{

}


bool Module::should_be_drawn() {
    bool result = false;

    std::time_t now = std::time(nullptr);
    if ((now - last_drawn) >= refresh_time) {
        last_drawn = now;
        result = true;
    }

    result = result || dirty;
    if (dirty) { dirty = !dirty; }
    
    return result;
}



void Module::set_win(WINDOW* win_) {
    win = win_;
}



void Module::invalidate() {
    this->dirty = true;
}