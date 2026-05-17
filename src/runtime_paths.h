#ifndef RUNTIME_PATHS_H
#define RUNTIME_PATHS_H

#include <fstream>
#include <cstdlib>

#if defined(_WIN32)
#include <windows.h>
#include <direct.h>
#elif defined(__linux__)
#include <unistd.h>
#include <limits.h>
#include <libgen.h>
#include <sys/stat.h>
#endif

#include <string>

inline std::string executableDirectory()
{
#if defined(_WIN32)

    char path[MAX_PATH];
    DWORD len = GetModuleFileNameA(nullptr, path, MAX_PATH);
    if (len == 0 || len == MAX_PATH)
        return ".";

    std::string p(path);
    size_t pos = p.find_last_of("\\/");
    return (pos == std::string::npos) ? "." : p.substr(0, pos);

#elif defined(__linux__)

    char path[PATH_MAX];
    ssize_t len = readlink("/proc/self/exe", path, sizeof(path) - 1);
    if (len <= 0)
        return ".";

    path[len] = '\0';
    std::string p(path);
    size_t pos = p.find_last_of('/');
    return (pos == std::string::npos) ? "." : p.substr(0, pos);

#else
    return ".";
#endif
}

static bool fileExists(const std::string &path)
{
    std::ifstream f(path.c_str());
    return f.good();
}

static bool copyFile(const std::string &src, const std::string &dst)
{
    std::ifstream in(src.c_str(), std::ios::binary);
    if (!in.is_open())
        return false;

    std::ofstream out(dst.c_str(), std::ios::binary);
    if (!out.is_open())
        return false;

    out << in.rdbuf();
    return true;
}

inline std::string writableDirectory()
{
#if defined(__linux__)
    const char *appImage = std::getenv("APPIMAGE");
    if (appImage && appImage[0] != '\0')
    {
        std::string appPath(appImage);
        size_t pos = appPath.find_last_of('/');
        return (pos == std::string::npos) ? "." : appPath.substr(0, pos);
    }
#endif

    return executableDirectory();
}

/// @brief return path for config, in the same folder as executable
/// @param config config.cfg or configADC.cfg
inline std::string resolveConfigPath(std::string config)
{
    const std::string baseDir = writableDirectory();
    const std::string cfgPath = baseDir + "/" + config;

    if (!fileExists(cfgPath))
    {
        const std::string defaultCfg = executableDirectory() + "/" + config;

        if (fileExists(defaultCfg))
        {
            copyFile(defaultCfg, cfgPath);
        }
    }

    return cfgPath;
}

#endif