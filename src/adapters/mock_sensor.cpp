#include "mock_sensor.hpp"

RoomReading mock_sensor_read(void)
{
    RoomReading reading{};
    reading.temperature_deci_c = 224;
    reading.humidity_percent = 47;
    reading.lux = 15;
    return reading;
}
