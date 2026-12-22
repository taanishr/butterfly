#include "gui/startup.hpp"
#include <cstdlib>

int main(int argc, char** argv) {
    bf_gui_main(std::atoi(argv[1]), std::atoi(argv[2]));
}
