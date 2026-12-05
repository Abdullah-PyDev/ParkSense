import { useCallback, useEffect, useState } from "react";
import {
  api, normalizeReg, validReg,
  type Directions, type ParkingRecord, type SearchResult, type Slot, type Status, type Waiting,
} from "./api";

type Notice = { kind: "ok" | "warn" | "err"; text: string };

const fmtTime = (t: number) => (t ? new Date(t * 1000).toLocaleString() : "—");
const fmtDur = (from: number, to: number) => {
  const m = Math.max(0, Math.round((to - from) / 60));
  return m < 60 ? `${m} min` : `${Math.floor(m / 60)} h ${m % 60} min`;
};

const PARK_MSG: Record<string, [Notice["kind"], (r: { slotId: number; ticketId: number }) => string]> = {
  PARK_OK: ["ok", (r) => `Parked in slot ${r.slotId} (ticket #${r.ticketId}).`],
  PARK_QUEUED: ["warn", () => "Lot is full — vehicle added to the waiting list."],
  PARK_INVALID: ["err", () => "Invalid registration. Use letters, digits and '-' only."],
  PARK_DUPLICATE: ["err", () => "That vehicle is already parked or waiting."],
  PARK_FULL: ["err", () => "Lot and waiting list are both full."],
  PARK_ERROR: ["err", () => "The lot could not process that request."],
};

export default function App() {
  const [status, setStatus] = useState<Status | null>(null);
  const [slots, setSlots] = useState<Slot[]>([]);
  const [waiting, setWaiting] = useState<Waiting[]>([]);
  const [offline, setOffline] = useState(false);
  const [notice, setNotice] = useState<Notice | null>(null);
  const [selected, setSelected] = useState<Slot | null>(null);
  const [route, setRoute] = useState<Directions | null>(null);

  const refresh = useCallback(async () => {
    try {
      const [s, sl, w] = await Promise.all([api.status(), api.slots(), api.waiting()]);
      setStatus(s.data); setSlots(sl.data); setWaiting(w.data); setOffline(false);
    } catch {
      setOffline(true);
    }
  }, []);

  useEffect(() => {
    refresh();
    const id = setInterval(refresh, 3000);
    return () => clearInterval(id);
  }, [refresh]);

  const selectSlot = async (slot: Slot) => {
    setSelected(slot); setRoute(null);
    const r = await api.directions(slot.slotId);
    if (r.ok) setRoute(r.data as Directions);
  };

  // keep the selected slot's details in sync with polling
  const liveSelected = selected ? slots.find((s) => s.slotId === selected.slotId) ?? selected : null;

  return (
    <div className="app">
      <header>
        <h1>ParkSense</h1>
        {status && (
          <div className="stats">
            <Stat label="Free" value={status.free} />
            <Stat label="Occupied" value={status.occupied} />
            <Stat label={`Waiting / ${status.maxWaiting}`} value={status.waiting} />
            <Stat label="Rate / hr" value={status.hourlyRate} />
          </div>
        )}
      </header>

      {offline && <div className="banner err">Cannot reach the ParkSense server. Is it running?</div>}
      {notice && <div className={`banner ${notice.kind}`} onClick={() => setNotice(null)}>{notice.text}</div>}

      <main>
        <section className="card lot">
          <h2>Lot</h2>
          <div className="entrance">Entrance ▸</div>
          <div className="grid">
            {slots.map((s) => (
              <button
                key={s.slotId}
                className={`slot ${s.occupied ? "taken" : "free"} ${liveSelected?.slotId === s.slotId ? "sel" : ""}`}
                title={s.occupied ? `${s.regNo} — ${s.ownerName}` : `Free · ${s.distance} from entrance`}
                onClick={() => selectSlot(s)}
              >
                {s.slotId}
              </button>
            ))}
          </div>
          {liveSelected && (
            <div className="detail">
              <strong>Slot {liveSelected.slotId}</strong> · distance {liveSelected.distance}
              {liveSelected.occupied
                ? <> · {liveSelected.regNo} ({liveSelected.ownerName}) · since {fmtTime(liveSelected.entryTime ?? 0)}</>
                : <> · free</>}
              {route && <div className="route">{route.path.map((p) => p.label).join(" → ")}</div>}
            </div>
          )}
        </section>

        <div className="side">
          <ParkForm onDone={(n) => { setNotice(n); refresh(); }} />
          <LeaveForm onDone={(n) => { setNotice(n); refresh(); }} />
          <WaitingList items={waiting} onDone={(n) => { setNotice(n); refresh(); }} />
        </div>
      </main>

      <Lookup />
    </div>
  );
}

function Stat({ label, value }: { label: string; value: number }) {
  return <div className="stat"><b>{value}</b><span>{label}</span></div>;
}

function ParkForm({ onDone }: { onDone: (n: Notice) => void }) {
  const [reg, setReg] = useState("");
  const [owner, setOwner] = useState("");
  const [urgent, setUrgent] = useState(false);
  const [busy, setBusy] = useState(false);

  const submit = async () => {
    const r = normalizeReg(reg);
    if (!validReg(r)) return onDone({ kind: "err", text: "Enter a registration: letters, digits and '-' only." });
    setBusy(true);
    try {
      const res = await api.park(r, owner.trim(), urgent);
      const [kind, msg] = PARK_MSG[res.data.status] ?? PARK_MSG.PARK_ERROR;
      onDone({ kind, text: msg(res.data) });
      if (res.ok) { setReg(""); setOwner(""); setUrgent(false); }
    } catch { onDone({ kind: "err", text: "Server unreachable." }); }
    setBusy(false);
  };

  return (
    <section className="card">
      <h2>Park a vehicle</h2>
      <input placeholder="Registration (e.g. ABC-123)" value={reg} onChange={(e) => setReg(e.target.value)} />
      <input placeholder="Owner name" value={owner} onChange={(e) => setOwner(e.target.value)} />
      <label className="check"><input type="checkbox" checked={urgent} onChange={(e) => setUrgent(e.target.checked)} /> Urgent user</label>
      <button className="primary" disabled={busy || !reg.trim()} onClick={submit}>Park</button>
    </section>
  );
}

function LeaveForm({ onDone }: { onDone: (n: Notice) => void }) {
  const [reg, setReg] = useState("");
  const [busy, setBusy] = useState(false);

  const submit = async () => {
    const r = normalizeReg(reg);
    if (!validReg(r)) return onDone({ kind: "err", text: "Enter a valid registration number." });
    setBusy(true);
    try {
      const { data: d } = await api.leave(r);
      if (d.status === "LEAVE_OK") {
        const next = d.nextParked ? ` ${d.nextRegNo} from the waiting list took slot ${d.nextSlotId}.` : "";
        onDone({ kind: "ok", text: `${r} left slot ${d.slotId} after ${fmtDur(d.entryTime, d.exitTime)}. Fee: ${d.fee}.${next}` });
        setReg("");
      } else if (d.status === "LEAVE_NOT_FOUND") {
        onDone({ kind: "err", text: `${r} is not currently parked.` });
      } else {
        onDone({ kind: "err", text: "Could not check that vehicle out." });
      }
    } catch { onDone({ kind: "err", text: "Server unreachable." }); }
    setBusy(false);
  };

  return (
    <section className="card">
      <h2>Check out</h2>
      <input placeholder="Registration" value={reg} onChange={(e) => setReg(e.target.value)} />
      <button className="primary" disabled={busy || !reg.trim()} onClick={submit}>Leave &amp; pay</button>
    </section>
  );
}

function WaitingList({ items, onDone }: { items: Waiting[]; onDone: (n: Notice) => void }) {
  const cancel = async (reg: string) => {
    const r = await api.cancelWaiting(reg);
    onDone(r.ok ? { kind: "ok", text: `${reg} removed from the waiting list.` } : { kind: "err", text: `${reg} is no longer waiting.` });
  };
  return (
    <section className="card">
      <h2>Waiting list</h2>
      {items.length === 0 && <p className="muted">Nobody is waiting.</p>}
      <ol className="waitlist">
        {items.map((w) => (
          <li key={w.regNo}>
            <span><b>{w.regNo}</b> {w.ownerName && <em>· {w.ownerName}</em>}</span>
            <span className={`tag ${w.priority}`}>{w.priority}{w.priority === "regular" ? ` · ${w.age}/3` : ""}</span>
            <button className="link" onClick={() => cancel(w.regNo)}>cancel</button>
          </li>
        ))}
      </ol>
    </section>
  );
}

function Lookup() {
  const [mode, setMode] = useState<"reg" | "ticket" | "history">("reg");
  const [q, setQ] = useState("");
  const [rows, setRows] = useState<ParkingRecord[] | null>(null);
  const [isWaiting, setIsWaiting] = useState(false);
  const [msg, setMsg] = useState("");

  const run = async () => {
    setMsg(""); setIsWaiting(false);
    try {
      if (mode === "history") {
        const r = await api.history();
        setRows(r.data);
        return;
      }
      const r = mode === "reg" ? await api.searchReg(normalizeReg(q)) : await api.searchTicket(q.trim());
      if (r.ok) {
        const d = r.data as SearchResult;
        setRows(d.records); setIsWaiting(d.waiting);
      } else {
        setRows([]); setMsg((r.data as { message: string }).message);
      }
    } catch { setMsg("Server unreachable."); }
  };

  return (
    <section className="card">
      <h2>Records</h2>
      <div className="row">
        <select value={mode} onChange={(e) => { setMode(e.target.value as typeof mode); setRows(null); setMsg(""); }}>
          <option value="reg">By registration</option>
          <option value="ticket">By ticket</option>
          <option value="history">Full history</option>
        </select>
        {mode !== "history" && (
          <input placeholder={mode === "reg" ? "ABC-123" : "Ticket number"} value={q}
                 onChange={(e) => setQ(e.target.value)} onKeyDown={(e) => e.key === "Enter" && run()} />
        )}
        <button className="primary" onClick={run}>{mode === "history" ? "Load" : "Search"}</button>
      </div>
      {isWaiting && <p className="muted">This vehicle is currently on the waiting list.</p>}
      {msg && <p className="muted">{msg}</p>}
      {rows && rows.length > 0 && (
        <div className="scroll">
          <table>
            <thead><tr><th>Ticket</th><th>Vehicle</th><th>Owner</th><th>Slot</th><th>In</th><th>Out</th><th>Fee</th></tr></thead>
            <tbody>
              {rows.map((r) => (
                <tr key={r.ticketId}>
                  <td>#{r.ticketId}</td><td>{r.regNo}</td><td>{r.ownerName}</td><td>{r.slotId}</td>
                  <td>{fmtTime(r.entryTime)}</td><td>{r.active ? <em>parked</em> : fmtTime(r.exitTime)}</td>
                  <td>{r.active ? "—" : r.fee}</td>
                </tr>
              ))}
            </tbody>
          </table>
        </div>
      )}
    </section>
  );
}
