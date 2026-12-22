#pragma once

namespace threebody {

enum class HostState {
    Running,
    Paused,
    Locked,
    BatterySaving,
};

class DesktopHost {
public:
    virtual ~DesktopHost() = default;
    virtual bool start() = 0;
    virtual void stop() = 0;
    virtual void set_state(HostState state) = 0;
};

} // namespace threebody
