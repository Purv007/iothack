# 🌐 GRAINAGE — Frontend Dashboard

The real-time monitoring dashboard for the Grainage IoT Grain Spoilage Monitoring & Control System.

## Tech Stack

| Technology | Purpose |
|-----------|---------|
| [React 19](https://react.dev/) | UI framework |
| [Vite](https://vite.dev/) | Build tool & dev server |
| [Recharts](https://recharts.org/) | Multi-parameter telemetry area charts |
| [Lucide React](https://lucide.dev/) | Vector icon library |
| [Socket.IO Client](https://socket.io/) | Real-time WebSocket data streaming |
| Web Audio API | Browser buzzer alarm on CRITICAL state |

## Features

- **9 live sensor cards** — Temperature, Humidity, MQ-135, MQ-9, Moisture, Force, Weight, Vibration, Flame
- **Actuator status panel** — Green LED, Red LED, Buzzer, Fan indicators with dynamic glow effects
- **Telemetry stream chart** — Real-time area chart plotting Temperature, Humidity, Air Quality, and Moisture
- **Data Archives** — Tabular historical log with all 12 data columns and color-coded status tags
- **Mission Control** — Pause, Resume, and Abort the data stream
- **Browser buzzer** — Pulsing 800Hz alarm from your laptop speakers during CRITICAL state
- **Dark cyberpunk "Nexus" UI** — Glassmorphism, gradient borders, and glowing status indicators

## Project Structure

```
frontend/
├── src/
│   ├── App.jsx        # Main dashboard component (all logic + UI)
│   ├── index.css      # Complete design system (dark theme, cards, charts)
│   └── main.jsx       # React entry point
├── index.html
├── package.json
├── vite.config.js
└── README.md
```

## Running Locally

```bash
# Install dependencies
npm install

# Start dev server (http://localhost:5173)
npm run dev
```

> **Requires:** The backend server must be running on `http://localhost:4000` for WebSocket data to flow.

## Environment

| Variable | Default | Description |
|----------|---------|-------------|
| Backend URL | `http://localhost:4000` | Hardcoded in `App.jsx` Socket.IO connection |

## Key Dependencies

```json
{
  "react": "^19.x",
  "socket.io-client": "^4.x",
  "recharts": "^2.x",
  "lucide-react": "^0.x"
}
```

---

> Part of the [GRAINAGE IoT System](../README.md) — refer to the root README for the full project documentation.
