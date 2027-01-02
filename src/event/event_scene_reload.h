#pragma once

#include "event.h"
#include "../enum/enum_scenetype.h"

namespace rgp::event {
    struct SceneReloadEvent final : Event {
        SceneType scene;
    };
}
