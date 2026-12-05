#ifndef SENSOR_H
#define SENSOR_H

typedef struct {
    int id;
    char name[32];
    int type; 
    float value;
    long last_updated;
} Sensor;

#endif
