
#include "manager_event.h"

#include <utility>

rgp::EventManager::EventManager() : m_eventNum(SDL_RegisterEvents(1)) {
    if (m_eventNum == 0) throw SDLException("Register event error");
    SDL_SetEventEnabled(m_eventNum, true);
}

rgp::EventManager::~EventManager() {
    SDL_FlushEvent(m_eventNum);
    SDL_SetEventEnabled(m_eventNum, false);
}

rgp::EventManager::Subscription::Subscription(EventManager& manager, const std::type_index typeId, const uint64_t id) noexcept
    : m_manager(&manager), m_typeId(typeId), m_id(id) {}

rgp::EventManager::Subscription::Subscription(Subscription&& other) noexcept
    : m_manager(std::exchange(other.m_manager, nullptr)),
      m_typeId(other.m_typeId),
      m_id(std::exchange(other.m_id, 0)) {}

auto rgp::EventManager::Subscription::operator=(Subscription&& other) noexcept -> Subscription& {
    if (this != &other) {
        if (m_manager)
            m_manager->removeListener(m_typeId, m_id);

        m_manager = std::exchange(other.m_manager, nullptr);
        m_typeId = other.m_typeId;
        m_id = std::exchange(other.m_id, 0);
    }
    return *this;
}

rgp::EventManager::Subscription::~Subscription() {
    if (m_manager)
        m_manager->removeListener(m_typeId, m_id);
}

void rgp::EventManager::removeListener(const std::type_index typeId, const uint64_t id) {
    const auto it = m_listeners.find(typeId);
    if (it == m_listeners.end()) return;

    std::erase_if(it->second, [id](const Listener& listener) -> bool {
        return listener.id == id;
    });
}

auto rgp::EventManager::processEvent(const SDL_Event& event) -> bool {
    if (event.type != m_eventNum) return false;

    if (auto* variantPtr = static_cast<EventVariant*>(event.user.data1)) [[likely]] {
        dispatch(*variantPtr);
        *variantPtr = std::monostate{};
    }

    return true;
}

void rgp::EventManager::dispatch(const EventVariant& eventVariant) {
    if (std::holds_alternative<std::monostate>(eventVariant)) return;

    std::visit([this]<typename T>(const T& concreteEvent) -> void {
        if constexpr (std::is_same_v<std::decay_t<T>, std::monostate>) return;

        const auto typeId = std::type_index(typeid(concreteEvent));
        const auto it = m_listeners.find(typeId);

        if (it == m_listeners.end()) return;

        for (const auto listeners = it->second;
            const auto& [id, callback] : listeners)
            callback(static_cast<const void*>(&concreteEvent));
    }, eventVariant);
}