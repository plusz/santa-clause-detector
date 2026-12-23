import { useEffect, useState } from "react";
import "./App.css";

const API_URL = import.meta.env.VITE_API_URL || "http://192.168.2.43:8090";
const POLL_MS = Number(import.meta.env.VITE_POLL_MS || 10000);

function formatTime(iso) {
  if (!iso) return "—";
  return new Date(iso).toLocaleTimeString("en-GB", {
    hour: "2-digit",
    minute: "2-digit",
    second: "2-digit",
  });
}

function App() {
  const [sensor, setSensor] = useState(null);
  const [error, setError] = useState(null);
  const [fetchedAt, setFetchedAt] = useState(null);
  const [live, setLive] = useState(false);

  useEffect(() => {
    let alive = true;
    let es = null;

    const apply = (data) => {
      if (!alive) return;
      setSensor(data);
      setFetchedAt(new Date());
      setError(data.state === "error" ? data.error : null);
    };

    const poll = async () => {
      try {
        const res = await fetch(`${API_URL}/api/santa`, { cache: "no-store" });
        if (!res.ok) throw new Error(`HTTP ${res.status}`);
        apply(await res.json());
      } catch (e) {
        if (alive) setError(e.message);
      }
    };

    try {
      es = new EventSource(`${API_URL}/api/santa/stream`);
      es.onopen = () => alive && setLive(true);
      es.onmessage = (e) => apply(JSON.parse(e.data));
      es.onerror = () => alive && setLive(false);
    } catch {
      es = null;
    }

    poll();
    const id = setInterval(() => {
      if (!es || es.readyState !== EventSource.OPEN) poll();
    }, POLL_MS);

    return () => {
      alive = false;
      clearInterval(id);
      es?.close();
    };
  }, []);

  const open = sensor?.state === "open";

  return (
    <main className={`page ${open ? "is-open" : ""}`}>
      <h1 className="title">Santa Clause Detector</h1>

      <div className="scene">
        <div className="doorway">
          {open && <div className="santa">🎅</div>}
          <div className={`door ${open ? "door-open" : ""}`}>
            <div className="knob" />
          </div>
        </div>
        <div className="floor" />
      </div>

      <p className={`status ${open ? "status-open" : ""}`}>
        {error
          ? `Cannot reach API (${error})`
          : sensor === null
            ? "Connecting…"
            : open
              ? "Santa opened the door!"
              : "Door closed"}
      </p>

      <p className="updated">
        {live ? "live updates" : `refreshing every ${POLL_MS / 1000}s`}
        {fetchedAt &&
          ` · last: ${fetchedAt.toLocaleTimeString("en-GB")}`}
      </p>

      {sensor && !error && (
        <div className="stats">
          <div className="stat">
            <span className="stat-value">{sensor.openings_today}</span>
            <span className="stat-label">openings today</span>
          </div>
          <div className="stat">
            <span className="stat-value">{formatTime(sensor.last_open)}</span>
            <span className="stat-label">last opened</span>
          </div>
          <div className="stat">
            <span className="stat-value">
              {sensor.battery != null ? `${Math.round(sensor.battery)}%` : "—"}
            </span>
            <span className="stat-label">battery</span>
          </div>
        </div>
      )}
    </main>
  );
}

export default App;
