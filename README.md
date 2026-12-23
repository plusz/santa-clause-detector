# Santa Clause Detector

When the Tuya door sensor opens, Santa has arrived. 🎅

Monorepo for the Santa Clause Detector project:

- `web/` — React (Vite) page that polls the
  [home-event-sensor-api](https://github.com/plusz/home-event-sensor-api)
  `/api/santa` endpoint and shows an animated door that opens when the
  sensor reports `open`.
- `arduino/` — Arduino UNO firmware (coming next).

## web

```bash
cd web
npm install
cp .env.example .env.local   # point VITE_API_URL at your API
npm run dev
```

Environment:

| Variable | Default | Meaning |
|---|---|---|
| `VITE_API_URL` | `http://192.168.2.43:8090` | base URL of home-event-sensor-api |
| `VITE_POLL_MS` | `10000` | poll interval for `/api/santa` |
