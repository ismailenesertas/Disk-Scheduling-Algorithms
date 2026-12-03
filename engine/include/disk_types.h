#ifndef DISK_TYPES_H
#define DISK_TYPES_H

#include <stdbool.h>
#include <stddef.h>

#define MAX_REQUESTS 1000
#define MAX_CYLINDER 1000000

typedef enum { DIR_LEFT, DIR_RIGHT } Direction;

typedef enum {
    ALG_FCFS,
    ALG_SSTF,
    ALG_SCAN,
    ALG_CSCAN,
    ALG_LOOK,
    ALG_CLOOK,
    ALG_COUNT   // algoritma sayısı (ALL modunda döngü için)
} AlgorithmId;

typedef enum { PT_START, PT_REQUEST, PT_BOUNDARY } PathPointType;

// Dönüş kodları programın exit kodlarıyla aynı
typedef enum {
    SIM_OK = 0,
    SIM_ERR_INPUT = 1,
    SIM_ERR_MEMORY = 2,
    SIM_ERR_INTERNAL = 3
} SimStatus;

typedef struct {
    int min_cylinder;
    int max_cylinder;
    int initial_head;
    Direction direction;
    const int *requests;   // const: algoritmalar kullanıcının kuyruğunu değiştirmesin
    size_t request_count;
} DiskConfig;

typedef struct {
    int cylinder;
    PathPointType type;
    bool jump;   // bu noktaya C-SCAN/C-LOOK dönüşüyle gelindiyse true
} PathPoint;

typedef struct {
    AlgorithmId algorithm;

    int *service_order;
    size_t service_count;
    size_t service_capacity;

    PathPoint *head_path;
    size_t path_count;
    size_t path_capacity;

    long long total_head_movement;   // Windows'ta long 32 bit olduğu için long long
    double average_head_movement;
} SimulationResult;

#endif
