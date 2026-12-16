#include <cstdio>

#include "desk.hpp"
#include "mock_sensor.hpp"

int main()
{
    DeskState state{};
    RoomReading reading = mock_sensor_read();
    desk_update_room(&state, &reading);

    std::printf("Simulated room: %.1f C, %d%% RH, %u lux\n",
           state.room.temperature_deci_c / 10.0,
           state.room.humidity_percent, state.room.lux);
    std::printf("Brightness mode: %s\n", state.dim ? "dim" : "bright");
    return 0;
}
