#pragma once

#include "wf/snapshot.hpp"

namespace wf {

class IRealtimeSink {
public:
    virtual ~IRealtimeSink() = default;
    // Realtime sinks observe the same consumptive frame surface used by buildFrameDelta().
    virtual void onFrame(const FrameDelta& frame) = 0;
};

} // namespace wf
