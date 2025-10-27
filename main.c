#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <math.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

#define FIELD_SIZE 100.0f
#define GW_X 50.0f
#define GW_Y 50.0f

#define DEFAULT_NODES 10
#define DEFAULT_STEPS 200
#define DEFAULT_CSV "wsn_log.csv"

/* Thresholds */
#define TH_MOISTURE_LOW 30.0f
#define TH_TEMP_HEAT 35.0f
#define TH_HUMIDITY_LOW 40.0f
#define TH_TEMP_FROST 5.0f
#define TH_BATTERY_LOW 15.0f

/* Delivery probability parameters */
#define BASE_DELIVERY 0.92f
#define DIST_FACTOR 0.0065f   /* loss per meter */
#define BATTERY_FACTOR 0.30f  /* additional loss when battery is near empty */

/* Helpers */
static float frand_range(float a, float b) { return a + (float)rand() / (float)RAND_MAX * (b - a); }
static float clampf(float v, float lo, float hi) { return v < lo ? lo : (v > hi ? hi : v); }

typedef struct {
    int id;
    float x;
    float y;
    float battery; /* 0..100 percent */
} Node;

static float distance(float x1, float y1, float x2, float y2) {
    float dx = x1 - x2; float dy = y1 - y2; return sqrtf(dx*dx + dy*dy);
}

static void init_nodes(Node* nodes, int n) {
    for (int i = 0; i < n; ++i) {
        nodes[i].id = i;
        nodes[i].x = frand_range(0.0f, FIELD_SIZE);
        nodes[i].y = frand_range(0.0f, FIELD_SIZE);
        nodes[i].battery = frand_range(70.0f, 100.0f);
    }
}

static void generate_readings(const Node* node,
                              float* soil_moisture_pct,
                              float* temperature_c,
                              float* humidity_pct,
                              float* light_lux_proxy,
                              float* battery_next) {
    /* Simple diurnal temp model plus noise */
    float temp = frand_range(18.0f, 34.0f);
    float hum = clampf(frand_range(35.0f, 90.0f) - 0.15f * (temp - 25.0f), 20.0f, 100.0f);
    float soil = clampf(frand_range(20.0f, 60.0f), 5.0f, 100.0f);
    float light = clampf(frand_range(100.0f, 900.0f), 0.0f, 1200.0f);

    /* Battery drain per reading, slightly higher if delivery successful (modeled later). Here we only decay baseline. */
    float drain = frand_range(0.02f, 0.08f);

    *soil_moisture_pct = soil;
    *temperature_c = temp;
    *humidity_pct = hum;
    *light_lux_proxy = light;
    *battery_next = clampf(node->battery - drain, 0.0f, 100.0f);
}

static float delivery_probability(float dist, float battery_pct) {
    float p = BASE_DELIVERY
            - DIST_FACTOR * dist
            - BATTERY_FACTOR * (1.0f - battery_pct / 100.0f);
    return clampf(p, 0.05f, 0.99f);
}

static float rssi_proxy(float dist) {
    /* A crude monotonic mapping to dBm-ish values */
    float rssi = -35.0f - 0.8f * dist; /* closer is stronger */
    return rssi;
}

static void print_step_summary(int step, int received, int total,
                               float avg_moist, float avg_temp, float avg_hum) {
    printf("[t=%d] recv=%d/%d", step, received, total);
    if (received > 0) {
        printf(" | avg soil=%.1f%% temp=%.1fC hum=%.1f%%", avg_moist, avg_temp, avg_hum);
    }
    printf("\n");
}

int main(int argc, char** argv) {
    int num_nodes = DEFAULT_NODES;
    int num_steps = DEFAULT_STEPS;
    const char* csv_path = DEFAULT_CSV;

    if (argc >= 2) num_nodes = atoi(argv[1]);
    if (argc >= 3) num_steps = atoi(argv[2]);
    if (argc >= 4) csv_path = argv[3];

    if (num_nodes <= 0) num_nodes = DEFAULT_NODES;
    if (num_steps <= 0) num_steps = DEFAULT_STEPS;

    srand((unsigned int)time(NULL));

    Node* nodes = (Node*)malloc(sizeof(Node) * (size_t)num_nodes);
    if (!nodes) {
        fprintf(stderr, "Memory allocation failed.\n");
        return 1;
    }
    init_nodes(nodes, num_nodes);

    FILE* f = fopen(csv_path, "w");
    if (!f) {
        fprintf(stderr, "Could not open CSV file for writing: %s\n", csv_path);
        free(nodes);
        return 1;
    }
    fprintf(f, "time_step,node_id,x,y,dist_to_gw,soil_moisture_pct,temperature_c,humidity_pct,light_lux_proxy,battery_pct,delivery_ok,rssi\n");

    for (int t = 0; t < num_steps; ++t) {
        int received = 0;
        float sum_moist = 0.0f, sum_temp = 0.0f, sum_hum = 0.0f;

        for (int i = 0; i < num_nodes; ++i) {
            Node* nd = &nodes[i];

            float soil, temp, hum, light, next_bat;
            generate_readings(nd, &soil, &temp, &hum, &light, &next_bat);

            float dist = distance(nd->x, nd->y, GW_X, GW_Y);
            float p = delivery_probability(dist, nd->battery);
            float r = (float)rand() / (float)RAND_MAX;
            int ok = r < p ? 1 : 0;
            float rssi = rssi_proxy(dist);

            /* Additional battery drain if transmitted */
            if (ok) {
                next_bat = clampf(next_bat - frand_range(0.03f, 0.10f), 0.0f, 100.0f);
            }

            /* Update battery for next round */
            nd->battery = next_bat;

            /* Aggregation for received only */
            if (ok) {
                received++;
                sum_moist += soil;
                sum_temp += temp;
                sum_hum += hum;
            }

            /* Alerts are evaluated on sensor side but printed by gateway if delivered */
            if (ok) {
                if (soil < TH_MOISTURE_LOW) {
                    printf("  ALERT[Irrigation]: node=%d soil=%.1f%%\n", nd->id, soil);
                }
                if (temp > TH_TEMP_HEAT && hum < TH_HUMIDITY_LOW) {
                    printf("  ALERT[HeatStress]: node=%d temp=%.1fC hum=%.1f%%\n", nd->id, temp, hum);
                }
                if (temp < TH_TEMP_FROST) {
                    printf("  ALERT[FrostRisk]: node=%d temp=%.1fC\n", nd->id, temp);
                }
                if (nd->battery < TH_BATTERY_LOW) {
                    printf("  WARN[LowBattery]: node=%d battery=%.1f%%\n", nd->id, nd->battery);
                }
            }

            /* Log every attempt */
            fprintf(f, "%d,%d,%.2f,%.2f,%.2f,%.1f,%.1f,%.1f,%.1f,%.1f,%d,%.1f\n",
                    t, nd->id, nd->x, nd->y, dist,
                    soil, temp, hum, light, nd->battery, ok, rssi);
        }

        float avg_moist = received ? (sum_moist / received) : 0.0f;
        float avg_temp = received ? (sum_temp / received) : 0.0f;
        float avg_hum = received ? (sum_hum / received) : 0.0f;
        print_step_summary(t, received, num_nodes, avg_moist, avg_temp, avg_hum);
    }

    fclose(f);
    free(nodes);

    printf("\nSimulation complete. CSV written to %s\n", csv_path);
    return 0;
}
