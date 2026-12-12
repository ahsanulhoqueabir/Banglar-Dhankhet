#include "core/Paths.h"

#include <filesystem>
#include <fstream>
#include <sstream>
#include <vector>

namespace fs = std::filesystem;

namespace dk {
namespace {
fs::path g_root;

bool hasData(const fs::path &dir) {
    std::error_code ec;
    return fs::exists(dir / "shaders", ec) && fs::exists(dir / "assets", ec);
}
} // namespace

void initPaths(const char *argv0) {
    std::error_code ec;
    std::vector<fs::path> candidates;
    if (argv0 && *argv0) {
        fs::path exe = fs::absolute(fs::path(argv0), ec).parent_path();
        candidates.push_back(exe);
        candidates.push_back(exe.parent_path());
        candidates.push_back(exe.parent_path().parent_path());
    }
    fs::path cwd = fs::current_path(ec);
    candidates.push_back(cwd);
    candidates.push_back(cwd.parent_path());
    candidates.push_back(cwd.parent_path().parent_path());
    for (const fs::path &c : candidates) {
        if (hasData(c)) { g_root = c; return; }
    }
    g_root = cwd;
}

std::string dataPath(const std::string &relative) {
    return (g_root / relative).string();
}

bool readTextFile(const std::string &path, std::string &out) {
    std::ifstream in(path, std::ios::binary);
    if (!in) return false;
    std::ostringstream ss;
    ss << in.rdbuf();
    out = ss.str();
    return true;
}

} // namespace dk
