#ifndef SENSOR_H
#define SENSOR_H

/*
 * sensor.h — one sensor's identity and latest reading.
 *
 * value/last_updated are only ever what a real source measured;
 * a sensor with no source reports "never read" (last_updated 0)
 * rather than a fabricated value. Sources, subscriptions, and
 * built-ins live in sensors.c.
 */

typedef struct {
    int id;
    char name[32];
    int type; 
    float value;
    long last_updated;
} Sensor;

#endif
