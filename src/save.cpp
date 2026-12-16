#include "save.hpp"

#include <sys/stat.h>
#include <sys/types.h>

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <sstream>

namespace {
std::string clean(const std::string& n) {          // names are A-Z 0-9 and spaces, 8 at most
    std::string o;
    for(char c : n)
        if(o.size() < 8 && ((c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == ' ')) o += c;
    return o;
}
int clampi(int v, int lo, int hi) { return v < lo ? lo : (v > hi ? hi : v); }
}

void Save::load() {
    std::ifstream f(dir_ + "/settings.txt");
    std::string line;
    while(std::getline(f, line)) {
        size_t eq = line.find('=');
        if(eq == std::string::npos) continue;
        std::string k = line.substr(0, eq), v = line.substr(eq + 1);
        while(!v.empty() && (v.back() == '\r' || v.back() == '\n')) v.pop_back();
        int n = atoi(v.c_str());
        if(k == "music") s.music = clampi(n, 0, 4);
        else if(k == "sfx") s.sfx = clampi(n, 0, 4);
        else if(k == "skin") s.skin = clampi(n, 0, 8);
        else if(k == "track") s.track = clampi(n, 0, 2);
        else if(k == "crash") s.crashBanner = clampi(n, 0, 1);
        else if(k.size() == 6 && k.compare(0, 4, "name") == 0 && k[4] >= '1' && k[4] <= '3' && k[5] == 'n') s.name[k[4] - '1'] = clean(v);
        else if(k.size() == 6 && k.compare(0, 5, "score") == 0 && k[5] >= '1' && k[5] <= '3') s.score[k[5] - '1'] = n < 0 ? 0 : n;
    }
}

void Save::store() const {
    mkdir(dir_.c_str(), 0777);
    std::ofstream f(dir_ + "/settings.txt");
    f << "music=" << s.music << "\nsfx=" << s.sfx << "\nskin=" << s.skin << "\ntrack=" << s.track << "\ncrash=" << s.crashBanner << '\n';
    for(int i = 0; i < 3; i++) f << "score" << i + 1 << '=' << s.score[i] << "\nname" << i + 1 << "n=" << s.name[i] << '\n';
}

int Save::addScore(int score) {
    for(int i = 0; i < 3; i++) {
        if(score > s.score[i]) {
            for(int j = 2; j > i; j--) {
                s.score[j] = s.score[j - 1];
                s.name[j] = s.name[j - 1];
            }
            s.score[i] = score;
            s.name[i] = "";
            store();
            return i;
        }
    }
    return -1;
}

bool Save::hasRun() const {
    std::ifstream f(dir_ + "/run.txt");
    return f.good() && f.peek() != std::ifstream::traits_type::eof();
}

std::string Save::readRun() const {
    std::ifstream f(dir_ + "/run.txt");
    std::stringstream ss;
    ss << f.rdbuf();
    return ss.str();
}

void Save::writeRun(const std::string& text) const {
    mkdir(dir_.c_str(), 0777);
    std::ofstream f(dir_ + "/run.txt");
    f << text;
}

void Save::clearRun() const {
    remove((dir_ + "/run.txt").c_str());
}
