#include "app.hpp"

int main(int, char**) {
    vimo::App app;
    if (app.init()) {
        app.run();
    }
    app.shutdown();
    return 0;
}
