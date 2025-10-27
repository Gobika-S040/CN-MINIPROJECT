# Smart Agriculture Monitoring using Wireless Sensor Networks (C)

A minimal C mini-project that simulates a wireless sensor network (WSN) for smart agriculture, aligned with UN SDG Goal 2: Zero Hunger.

The simulation models multiple sensor nodes scattered across a field that periodically send data (soil moisture, temperature, humidity, light, battery) to a central gateway over a lossy wireless link. The gateway aggregates data and prints actionable alerts (e.g., irrigation needed, heat stress, low battery). All node readings and delivery results are logged to a CSV file for analysis.

## SDG Goal 2 Alignment
- Efficient water use through irrigation alerts when soil moisture drops below a threshold.
- Crop health monitoring via temperature and humidity indicators for heat stress or frost risk.
- Operational continuity by tracking node battery levels for timely maintenance.
- Data-driven decisions: outputs as CSV for downstream analytics and dashboards.

## Features
- Configurable number of nodes and time steps (defaults provided).
- Simple field model with node positions and a central gateway.
- Wireless delivery model with distance and battery effects.
- Aggregation and alerts per time step.
- CSV logging of every reading and whether it reached the gateway.

## Build
You can use either GCC (MinGW) or Microsoft Visual C++ (MSVC) on Windows.

- GCC (MinGW):
```
gcc -O2 -std=c99 -o smart_agri main.c
```

- MSVC (Developer Command Prompt):
```
cl /O2 /Fe:smart_agri.exe main.c
```

No external dependencies are required.

## Run
```
smart_agri [num_nodes] [num_steps] [csv_path]
```
- `num_nodes`: optional integer (default: 10)
- `num_steps`: optional integer (default: 200)
- `csv_path`: optional output path for CSV (default: wsn_log.csv)

Examples:
```
smart_agri
smart_agri 20 300
smart_agri 12 500 data.csv
```

## Output
- Console: per-step summary, alerts for irrigation/heat/frost risk, and low battery notifications.
- CSV file with columns:
```
time_step,node_id,x,y,dist_to_gw,soil_moisture_pct,temperature_c,humidity_pct,light_lux_proxy,battery_pct,delivery_ok,rssi
```

## Next Steps (Optional Enhancements)
- Replace random generators with real sensor inputs (e.g., UART/serial logs).
- Multi-hop routing and energy-aware MAC simulation.
- Incorporate weather forecast to adjust thresholds.
- Simple GUI/dashboard to visualize CSV in real time.
