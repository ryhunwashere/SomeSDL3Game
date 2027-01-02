#pragma once
#include <array>
#include <cstdarg>
#include <cstdio>
#include <ctime>
#include <fstream>
#include <string>
#include <string_view>

#include <SDL3/SDL_log.h>

namespace rgp::util::logging {
    constexpr auto FILE_NAME = "error_log.txt";
    constexpr std::size_t BUFFER_SIZE = 2048;

    inline std::string currentTimestamp() {
        const std::time_t now = std::time(nullptr);
        std::tm timeInfo{};

// why tf did they swap the localtime function params for different os
#if defined(_WIN32)
        localtime_s(&timeInfo, &now);
#else
        localtime_r(&now, &timeInfo);
#endif

        std::array<char, 20> timestamp{};
        std::strftime(timestamp.data(), timestamp.size(), "%Y-%m-%d %H:%M:%S", &timeInfo);
        return timestamp.data();
    }

    inline void writeToFile(const std::string_view message) {
        std::ofstream logFile(FILE_NAME, std::ios::app);

        if (!logFile.is_open()) {
            SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, "Could not open or create the log file!");
            return;
        }

        logFile << "[" << currentTimestamp() << "] " << message << '\n';
    }

    inline std::string formatMessage(const char* format, std::va_list args) {
        std::array<char, BUFFER_SIZE> buffer{};
        std::vsnprintf(buffer.data(), buffer.size(), format, args);
        return buffer.data();
    }

    // Debug: print info to terminal. Release: no-op.
    inline void log(const char* format, ...) {
#ifndef NDEBUG
        std::va_list args;
        va_start(args, format);
        const std::string message = formatMessage(format, args);
        va_end(args);

        SDL_LogDebug(SDL_LOG_CATEGORY_APPLICATION, "[%s] %s",
                     currentTimestamp().c_str(), message.c_str());
#else
        (void)format;
#endif
    }

    // Debug: print error to terminal. Release: append error to log file.
    inline void logError(const char* format, ...) {
        std::va_list args;
        va_start(args, format);
        const std::string message = formatMessage(format, args);
        va_end(args);

#ifndef NDEBUG
        SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, "[%s] %s",
                     currentTimestamp().c_str(), message.c_str());
#else
        writeToFile(message);
#endif
    }
}
