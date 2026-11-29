# GaitWatch Dashboard

Serve this folder over HTTP (rather than opening `index.html` directly):

```powershell
python -m http.server 5500
```

Run the FastAPI backend separately, then open `http://localhost:5500`. The
dashboard polls `GET /api/telemetry/history` every five seconds. Its backend URL
can be changed in the dashboard and is saved in browser local storage.

The backend returns up to 250 recent telemetry records. The ESP32 sends a
`STEP_UPDATE` when its step count has changed, at most once every 10 seconds,
and sends a separate `FALL_DETECTED` record when a fall alert is not canceled.
It does not upload continuous IMU samples. Step updates include recent step
intervals (up to the latest 10), which the backend uses for cadence and gait
variability. Leaflet, OpenStreetMap tiles, Chart.js, and web fonts are loaded
from external CDNs and require an internet connection.

While connected to Wi-Fi, the ESP32 sends a device heartbeat every 15 seconds.
With the dashboard open and phone location permission granted, phone GPS starts
automatically when the device is online and stops after 45 seconds without a
heartbeat. The manual location controls remain available as a fallback.
The header's battery and Wi-Fi chips show "Chưa có dữ liệu" while the ESP32
is offline; historical telemetry remains available in the dashboard.
Choose either date card to open the fall-history calendar. Select a start and
end date, then press "Truy vấn". If the second date is earlier, the range
automatically swaps its start and end dates. Quick 7-, 15-, and 30-day presets
are available, and "Tất cả" restores the full history.
