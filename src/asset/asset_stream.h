#pragma once
#include <utility>
#include <SDL3/SDL.h>

namespace rgp {
    // Owns an SDL_IOStream and closes it on destruction; movable, not copyable
    class IOStreamHandle {
    public:
        IOStreamHandle() = default;
        explicit IOStreamHandle(SDL_IOStream* stream) noexcept : m_stream(stream) {}
        ~IOStreamHandle() {
            if (m_stream)
                SDL_CloseIO(m_stream);
        }

        IOStreamHandle(const IOStreamHandle&) = delete;
        auto operator=(const IOStreamHandle&) -> IOStreamHandle& = delete;

        IOStreamHandle(IOStreamHandle&& other) noexcept
            : m_stream(std::exchange(other.m_stream, nullptr)) {}

        auto operator=(IOStreamHandle&& other) noexcept -> IOStreamHandle& {
            if (this != &other) {
                if (m_stream)
                    SDL_CloseIO(m_stream);
                m_stream = std::exchange(other.m_stream, nullptr);
            }
            return *this;
        }

        [[nodiscard]] auto get() const noexcept -> SDL_IOStream* { return m_stream; }
        [[nodiscard]] explicit operator bool() const noexcept { return m_stream != nullptr; }

    private:
        SDL_IOStream* m_stream = nullptr;
    };
} // namespace rgp
