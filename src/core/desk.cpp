#include "desk.hpp"

void desk_update_room(DeskState *state, const RoomReading *reading)
{
    state->room_available = reading != nullptr;
    if (!state->room_available) {
        return;
    }

    state->room = *reading;

    /* The gap keeps readings near either threshold from toggling the display. */
    if (reading->lux <= 20) {
        state->dim = true;
    } else if (reading->lux >= 40) {
        state->dim = false;
    }
}
