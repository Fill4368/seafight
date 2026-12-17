#include <pybind11/pybind11.h>

namespace py = pybind11;

int add(int a, int b) {
    return a + b;
}

PYBIND11_MODULE(battleship_core, m) {
    m.doc() = "Battleship C++ core module";
    m.def("add", &add, "Test function that adds two numbers");
}
