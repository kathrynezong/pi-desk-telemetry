#ifndef DESK_H
#define DESK_H

typedef struct {
    int temperature_deci_c;
    int humidity_percent;
    unsigned lux;
} RoomReading;

typedef struct {
    RoomReading room;
    bool room_available;
    bool dim;
} DeskState;

void desk_update_room(DeskState *state, const RoomReading *reading);

#endif
