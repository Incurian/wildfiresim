#pragma once

#include "wf/snapshot.hpp"

namespace wf {

class IRealtimeSink {
public:
    virtual ~IRealtimeSink() = default;
    virtual void onFrame(const FrameDelta& frame) = 0;
};

} // namespace wf
