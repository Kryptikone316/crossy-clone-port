#include <unistd.h>

#include <cstdio>
#include <cstdlib>
#include <string>

#include "config.hpp"
#include "game.hpp"
#include "platform.hpp"

int main(int argc, char** argv) {
    std::string home = ".";
    if(argc > 1) home = argv[1];
    else if(const char* h = getenv("CROSSY_HOME")) home = h;
    if(!plat::init(kScreenW, kScreenH)) return 1;
    int rc = 0;
    {
        Game game;
        if(game.init(home)) game.run();
        else rc = 2;
    }
    plat::shutdown();
    return rc;
}
