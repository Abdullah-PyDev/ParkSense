import { Suspense, lazy, useCallback, useEffect, useMemo, useRef, useState } from "react";
import {
  api, normalizeReg, validReg, validNewReg, validOwner, MAX_REG_LEN, MAX_OWNER_LEN,
  type Directions, type ParkingRecord, type SearchResult, type Slot, type Status, type Waiting,
} from "./api";
import Car from "./Car";
import { BellIcon, CalendarIcon, ClockIcon, CubeIcon, GaugeIcon, MoonIcon, PinIcon, SearchIcon, SunIcon, UsersIcon } from "./Icons";
import { applyTheme, initialTheme, type Theme } from "./theme";

const VehicleModal = lazy(() => import("./VehicleModal"));

type Notice = { kind: "ok" | "warn" | "err"; text: string };
type Tab = "dashboard" | "waiting" | "records";

const ZONE_COUNT = 4;
const METER_BARS = 40;

const fmtTime = (t: number) => (t ? new Date(t * 1000).toLocaleString() : "—");
const fmtDur = (from: number, to: number) => {
  const m = Math.max(0, Math.round((to - from) / 60));
  return m < 60 ? `${m} min` : `${Math.floor(m / 60)}h ${String(m % 60).padStart(2, "0")}m`;
};

const PARK_MSG: Record<string, [Notice["kind"], (r: { slotId: number; ticketId: number }) => string]> = {
  PARK_OK: ["ok", (r) => `Parked in slot ${r.slotId} (ticket #${r.ticketId}).`],
  PARK_QUEUED: ["warn", () => "Lot is full — vehicle added to the waiting list."],
  PARK_INVALID: ["err", () => "Invalid registration. Use 3-10 characters: letters, digits and '-', with at least one letter and one digit."],
  PARK_INVALID_OWNER: ["err", () => "Invalid owner name. Use 1-50 characters."],
  PARK_DUPLICATE: ["err", () => "That vehicle is already parked or waiting."],
  PARK_FULL: ["err", () => "Lot and waiting list are both full."],
  PARK_ERROR: ["err", () => "The lot could not process that request."],
};

// Slots are sorted by id and cut into ZONE_COUNT zones: A1.., B1.., ...
const zoneSizeFor = (n: number) => Math.max(1, Math.ceil(n / ZONE_COUNT));
const zoneLetter = (i: number, size: number) => String.fromCharCode(65 + Math.floor(i / size));
const slotLabel = (i: number, size: number) => `${zoneLetter(i, size)}${(i % size) + 1}`;

const fmtClock = (sec: number) => {
  const t = Math.max(0, Math.floor(sec));
  const p = (n: number) => String(n).padStart(2, "0");
  return `${p(Math.floor(t / 3600))}:${p(Math.floor((t % 3600) / 60))}:${p(t % 60)}`;
};

// Shared by the Check out card and the Current parked card.
async function doLeave(reg: string, onDone: (n: Notice) => void): Promise<boolean> {
  const r = normalizeReg(reg);
  if (!validReg(r)) { onDone({ kind: "err", text: "Enter a valid registration number." }); return false; }
  try {
    const { data: d } = await api.leave(r);
    if (d.status === "LEAVE_OK") {
      const next = d.nextParked ? ` ${d.nextRegNo} from the waiting list took slot ${d.nextSlotId}.` : "";
      onDone({ kind: "ok", text: `${r} left slot ${d.slotId} after ${fmtDur(d.entryTime, d.exitTime)}. Fee: ${d.fee}.${next}` });
      return true;
    }
    onDone({ kind: "err", text: d.status === "LEAVE_NOT_FOUND" ? `${r} is not currently parked.` : "Could not check that vehicle out." });
  } catch { onDone({ kind: "err", text: "Server unreachable." }); }
  return false;
}

export default function App() {
  const [status, setStatus] = useState<Status | null>(null);
  const [slots, setSlots] = useState<Slot[]>([]);
  const [waiting, setWaiting] = useState<Waiting[]>([]);
  const [offline, setOffline] = useState(false);
  const [notice, setNotice] = useState<Notice | null>(null);
  const [selected, setSelected] = useState<Slot | null>(null);
  const [route, setRoute] = useState<Directions | null>(null);
  const [tab, setTab] = useState<Tab>("dashboard");
  const [zone, setZone] = useState(0);
  const [theme, setTheme] = useState<Theme>(initialTheme);
  const [view3d, setView3d] = useState<number | null>(null); // slot ID shown in the 3D viewer
  const [, setTick] = useState(0);
  const clockOffset = useRef(0); // server time minus browser time, in seconds

  const refresh = useCallback(async () => {
    try {
      const [s, sl, w] = await Promise.all([api.status(), api.slots(), api.waiting()]);
      setStatus(s.data);
      if (s.data?.serverTime) clockOffset.current = s.data.serverTime - Date.now() / 1000;
      setSlots([...sl.data].sort((a, b) => a.slotId - b.slotId));
      setWaiting(w.data);
      setOffline(false);
    } catch {
      setOffline(true);
    }
  }, []);

  useEffect(() => {
    refresh();
    const poll = setInterval(refresh, 3000);
    const tick = setInterval(() => setTick((n) => n + 1), 1000);
    return () => { clearInterval(poll); clearInterval(tick); };
  }, [refresh]);

  useEffect(() => { applyTheme(theme); }, [theme]);

  useEffect(() => {
    if (!notice) return;
    const id = setTimeout(() => setNotice(null), 6000);
    return () => clearTimeout(id);
  }, [notice]);

  const done = (n: Notice) => { setNotice(n); refresh(); };

  const selectSlot = async (slot: Slot) => {
    setSelected(slot); setRoute(null);
    if (slot.occupied) setView3d(slot.slotId);
    const r = await api.directions(slot.slotId);
    if (r.ok) setRoute(r.data as Directions);
  };

  const zoneSize = zoneSizeFor(slots.length);
  const zones = useMemo(() => {
    const out: { letter: string; items: { slot: Slot; label: string }[]; free: number; used: number }[] = [];
    const size = zoneSizeFor(slots.length);
    slots.forEach((slot, i) => {
      const zi = Math.floor(i / size);
      if (!out[zi]) out[zi] = { letter: zoneLetter(i, size), items: [], free: 0, used: 0 };
      out[zi].items.push({ slot, label: slotLabel(i, size) });
      slot.occupied ? out[zi].used++ : out[zi].free++;
    });
    return out;
  }, [slots]);

  const labels = useMemo(() => {
    const m = new Map<number, string>();
    zones.forEach((z) => z.items.forEach((x) => m.set(x.slot.slotId, x.label)));
    return m;
  }, [zones]);

  const viewSlot = view3d !== null ? slots.find((s) => s.slotId === view3d && s.occupied) ?? null : null;
  // If the vehicle leaves while its 3D view is open, close the view.
  useEffect(() => { if (view3d !== null && slots.length > 0 && !viewSlot) setView3d(null); }, [view3d, viewSlot, slots.length]);

  const activeZone = zones[Math.min(zone, Math.max(zones.length - 1, 0))];
  const liveSelected = selected ? slots.find((s) => s.slotId === selected.slotId) ?? selected : null;

  // Vehicle shown in "Current parked": the selected one, else the most recent arrival.
  const focus = useMemo(() => {
    if (liveSelected?.occupied) return liveSelected;
    return slots.filter((s) => s.occupied).sort((a, b) => (b.entryTime ?? 0) - (a.entryTime ?? 0))[0] ?? null;
  }, [liveSelected, slots]);

  const nowSec = Date.now() / 1000 + clockOffset.current;
  const occPct = status && status.totalSlots ? Math.round((status.occupied / status.totalSlots) * 100) : 0;

  return (
    <div className="stage">
      <div className="shell">
        <nav className="topbar">
          <div className="brand">ParkSense</div>
          <div className="tabs" role="tablist">
            <TabBtn id="dashboard" cur={tab} set={setTab}>Dashboard</TabBtn>
            <TabBtn id="waiting" cur={tab} set={setTab}>Waiting</TabBtn>
            <TabBtn id="records" cur={tab} set={setTab}>Records</TabBtn>
          </div>
          <div className="tools">
            <button className="round" title="Search records" aria-label="Search records" onClick={() => setTab("records")}><SearchIcon /></button>
            <button className="round" title="Waiting list" aria-label="Waiting list" onClick={() => setTab("waiting")}>
              <BellIcon />{waiting.length > 0 && <i className="dot">{waiting.length}</i>}
            </button>
            <button className="round" onClick={() => setTheme(theme === "dark" ? "light" : "dark")}
                    title={theme === "dark" ? "Switch to light theme" : "Switch to dark theme"}
                    aria-label={theme === "dark" ? "Switch to light theme" : "Switch to dark theme"}>
              {theme === "dark" ? <SunIcon /> : <MoonIcon />}
            </button>
            <div className="user">
              <span className="avatar">P</span>
              <div><b>Operator</b><small className={offline ? "off" : "on"}>{offline ? "Offline" : "Live · lot manager"}</small></div>
            </div>
          </div>
        </nav>

        {offline && <div className="banner err">Cannot reach the ParkSense server. Is it running?</div>}

        {tab === "dashboard" && (
          <div className="layout">
            <section className="panel lot">
              <header className="panel-head">
                <h2>ParkSense Lot</h2>
                <span className="entrance">Entrance ▸</span>
              </header>

              <div className="zones">
                {zones.map((z, i) => (
                  <button key={z.letter} className={`zone ${i === zone ? "on" : ""}`} onClick={() => setZone(i)}
                          title={`${z.free} free of ${z.items.length}`}>
                    Zone {z.letter}<small>{z.free}</small>
                  </button>
                ))}
              </div>

              <div className="bays-wrap">
                <div className="bays">
                  {activeZone?.items.map(({ slot, label }) => {
                    const isSel = liveSelected?.slotId === slot.slotId;
                    return (
                      <button
                        key={slot.slotId}
                        className={`bay ${slot.occupied ? "taken" : "free"} ${isSel ? "sel" : ""}`}
                        title={slot.occupied ? `${slot.regNo} — ${slot.ownerName} · click for 3D view` : `Free · ${slot.distance} from entrance`}
                        onClick={() => selectSlot(slot)}
                      >
                        {slot.occupied ? (
                          <>
                            <Car tint={slot.slotId % 3} />
                            <span className="plate">{slot.regNo}</span>
                            <span className="tiny">{label}</span>
                          </>
                        ) : (
                          <span className="lbl">{label}</span>
                        )}
                      </button>
                    );
                  })}
                </div>
              </div>

              {liveSelected && route && (
                <div className="route"><b>Route to {labels.get(liveSelected.slotId)}</b>{route.path.map((p) => p.label).join("  →  ")}</div>
              )}
            </section>

            <Overview status={status} zones={zones} slots={slots} nowSec={nowSec} />
            <ParkForm status={status} onDone={done} />

            <div className="low">
              <section className="panel info">
                <header className="panel-head"><h2>Lot Info</h2></header>
                <div className="itile"><span><b>Occupancy</b><small>{occPct}%</small></span><GaugeIcon /></div>
                <div className="itile"><span><b>Waiting list</b><small>{status ? `${status.waiting} / ${status.maxWaiting}` : "—"}</small></span><UsersIcon /></div>
              </section>
              <CurrentParked slot={focus} label={focus ? labels.get(focus.slotId) ?? "" : ""} status={status} nowSec={nowSec} onDone={done} onView3d={(id) => setView3d(id)} />
            </div>

            <LeaveForm onDone={done} />
          </div>
        )}

        {tab === "waiting" && (
          <section className="panel narrow">
            <header className="panel-head"><h2>Waiting list</h2>
              <span className="muted">{waiting.length} / {status?.maxWaiting ?? "–"}</span></header>
            <WaitingList items={waiting} onDone={done} />
          </section>
        )}

        {tab === "records" && <Lookup />}
      </div>

      {viewSlot && (
        <Suspense fallback={null}>
          <VehicleModal
            slot={viewSlot} label={labels.get(viewSlot.slotId) ?? ""} rate={status?.hourlyRate ?? 0} nowSec={nowSec}
            onClose={() => setView3d(null)}
            onCheckout={async () => { if (await doLeave(viewSlot.regNo!, done)) setView3d(null); }}
          />
        </Suspense>
      )}

      {notice && (
        <div className={`toast ${notice.kind}`} onClick={() => setNotice(null)} role="status">{notice.text}</div>
      )}
    </div>
  );
}

function TabBtn({ id, cur, set, children }: { id: Tab; cur: Tab; set: (t: Tab) => void; children: React.ReactNode }) {
  return <button role="tab" aria-selected={cur === id} className={`tab ${cur === id ? "on" : ""}`} onClick={() => set(id)}>{children}</button>;
}

function Overview({ status, zones, slots, nowSec }: {
  status: Status | null;
  zones: { letter: string; used: number }[];
  slots: Slot[];
  nowSec: number;
}) {
  const total = status?.totalSlots ?? slots.length;
  const occ = status?.occupied ?? 0;
  const lit = total ? Math.round((occ / total) * METER_BARS) : 0;

  const busiest = zones.reduce<{ letter: string; used: number } | null>(
    (b, z) => (!b || z.used > b.used ? z : b), null);

  const live = slots.filter((s) => s.occupied && s.entryTime);
  const avgSec = live.length ? live.reduce((a, s) => a + (nowSec - (s.entryTime ?? nowSec)), 0) / live.length : 0;

  return (
    <section className="panel over">
      <header className="panel-head">
        <h2>Parking Overview</h2>
        <span className="muted">{occ}/{total} used · {status?.free ?? "–"} free</span>
      </header>
      <div className="meter" aria-label={`${occ} of ${total} slots occupied`}>
        {Array.from({ length: METER_BARS }, (_, i) => <i key={i} className={i < lit ? "on" : ""} />)}
      </div>
      <div className="tiles">
        <div className="tile">
          <span className="ico"><PinIcon /></span>
          <b>{busiest && busiest.used > 0 ? `Zone ${busiest.letter}` : "—"}</b>
          <small>Most used zone</small>
        </div>
        <div className="tile">
          <span className="ico"><ClockIcon /></span>
          <b>{live.length ? fmtDur(0, avgSec) : "—"}</b>
          <small>Avg parking</small>
        </div>
      </div>
    </section>
  );
}

function ParkForm({ status, onDone }: { status: Status | null; onDone: (n: Notice) => void }) {
  const [reg, setReg] = useState("");
  const [owner, setOwner] = useState("");
  const [urgent, setUrgent] = useState(false);
  const [busy, setBusy] = useState(false);

  const now = new Date();
  const date = now.toLocaleDateString(undefined, { day: "numeric", month: "long", year: "numeric" });
  const time = now.toLocaleTimeString(undefined, { hour: "2-digit", minute: "2-digit" });

  const submit = async () => {
    const r = normalizeReg(reg);
    if (!validNewReg(r)) return onDone({ kind: "err", text: "Registration must be 3-10 characters: letters, digits and '-', with at least one letter and one digit." });
    if (!validOwner(owner.trim())) return onDone({ kind: "err", text: "Enter an owner name (1-50 characters)." });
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
    <section className="panel book">
      <header className="panel-head"><h2>Book your parking</h2></header>
      <div className="fields">
        <div className="field ro wide"><span>Date</span><b>{date}</b><i className="fico"><CalendarIcon /></i></div>
        <label className="field"><span>Registration</span>
          <input placeholder="ABC-123" maxLength={MAX_REG_LEN} value={reg} onChange={(e) => setReg(e.target.value)}
                 onKeyDown={(e) => e.key === "Enter" && submit()} /></label>
        <label className="field"><span>Owner</span>
          <input placeholder="Owner name" maxLength={MAX_OWNER_LEN} value={owner} onChange={(e) => setOwner(e.target.value)} /></label>
        <div className="field ro"><span>Arrive</span><b>{time}</b></div>
        <div className="field ro"><span>Rate / hr</span><b>{status?.hourlyRate ?? "—"}</b></div>
        <label className="switch"><input type="checkbox" checked={urgent} onChange={(e) => setUrgent(e.target.checked)} />
          <i /> Urgent user</label>
      </div>
      <button className="cta" disabled={busy || !reg.trim()} onClick={submit}>Park now</button>
    </section>
  );
}

function CurrentParked({ slot, label, status, nowSec, onDone, onView3d }: {
  slot: Slot | null; label: string; status: Status | null; nowSec: number; onDone: (n: Notice) => void;
  onView3d: (slotId: number) => void;
}) {
  const [busy, setBusy] = useState(false);
  const rate = status?.hourlyRate ?? 0;

  if (!slot || !slot.regNo) {
    return (
      <section className="panel current empty-cur">
        <header className="panel-head"><h2>Current parked</h2></header>
        <p className="muted">No vehicle is parked right now.</p>
      </section>
    );
  }

  const elapsed = nowSec - (slot.entryTime ?? nowSec);
  const hours = Math.max(1, Math.ceil(elapsed / 3600)); // same rule as the lot: rounded up, minimum 1h
  const out = async () => { setBusy(true); await doLeave(slot.regNo!, onDone); setBusy(false); };

  return (
    <section className="panel current">
      <div className="ghost-car" aria-hidden="true"><Car tint={9} /></div>
      <header className="panel-head"><h2>Current parked</h2></header>
      <div className="cols">
        <div><small>Price per hour</small><b>{rate}</b></div>
        <div><small>Car number</small><b>{slot.regNo}</b></div>
        <div><small>Parking slot</small><b>Slot {label}</b></div>
      </div>
      <div className="foot">
        <div>
          <small>Duration</small>
          <div className="timer">{fmtClock(elapsed)}</div>
          <small className="est">Est. fee {hours * rate}</small>
        </div>
        <div className="actions">
          <button className="ghost icon-btn" onClick={() => onView3d(slot.slotId)}><CubeIcon />3D view</button>
          <button className="dark" disabled={busy} onClick={out}>Check out</button>
        </div>
      </div>
    </section>
  );
}

function LeaveForm({ onDone }: { onDone: (n: Notice) => void }) {
  const [reg, setReg] = useState("");
  const [busy, setBusy] = useState(false);

  const submit = async () => {
    setBusy(true);
    if (await doLeave(reg, onDone)) setReg("");
    setBusy(false);
  };

  return (
    <section className="panel near">
      <header className="panel-head"><h2>Check out</h2></header>
      <div className="inline">
        <input placeholder="Registration" value={reg} onChange={(e) => setReg(e.target.value)}
               onKeyDown={(e) => e.key === "Enter" && submit()} />
        <button className="dark" disabled={busy || !reg.trim()} onClick={submit}>Leave &amp; pay</button>
      </div>
      <p className="muted hint">Fee is the hourly rate, rounded up to the next hour (minimum 1h). The next waiting vehicle takes the freed slot.</p>
    </section>
  );
}

function WaitingList({ items, onDone }: { items: Waiting[]; onDone: (n: Notice) => void }) {
  const cancel = async (reg: string) => {
    const r = await api.cancelWaiting(reg);
    onDone(r.ok ? { kind: "ok", text: `${reg} removed from the waiting list.` } : { kind: "err", text: `${reg} is no longer waiting.` });
  };
  if (items.length === 0) return <p className="muted empty">Nobody is waiting.</p>;
  return (
    <ol className="waitlist">
      {items.map((w) => (
        <li key={w.regNo}>
          <span className="pos">{w.position}</span>
          <span className="who"><b>{w.regNo}</b>{w.ownerName && <em>{w.ownerName}</em>}</span>
          <span className={`pill ${w.priority === "urgent" ? "red" : "grey"}`}>
            {w.priority}{w.priority === "regular" ? ` · ${w.age}/3` : ""}
          </span>
          <button className="ghost" onClick={() => cancel(w.regNo)}>Cancel</button>
        </li>
      ))}
    </ol>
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

  const modes: [typeof mode, string][] = [["reg", "Registration"], ["ticket", "Ticket"], ["history", "Full history"]];

  return (
    <section className="panel">
      <header className="panel-head"><h2>Records</h2></header>
      <div className="inline wrap">
        <div className="seg">
          {modes.map(([m, label]) => (
            <button key={m} className={mode === m ? "on" : ""} onClick={() => { setMode(m); setRows(null); setMsg(""); }}>{label}</button>
          ))}
        </div>
        {mode !== "history" && (
          <input placeholder={mode === "reg" ? "ABC-123" : "Ticket number"} value={q}
                 onChange={(e) => setQ(e.target.value)} onKeyDown={(e) => e.key === "Enter" && run()} />
        )}
        <button className="dark" onClick={run}>{mode === "history" ? "Load" : "Search"}</button>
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
                  <td>#{r.ticketId}</td><td><b>{r.regNo}</b></td><td>{r.ownerName}</td><td>{r.slotId}</td>
                  <td>{fmtTime(r.entryTime)}</td>
                  <td>{r.active ? <span className="pill yellow">parked</span> : fmtTime(r.exitTime)}</td>
                  <td>{r.active ? "—" : r.fee}</td>
                </tr>
              ))}
            </tbody>
          </table>
        </div>
      )}
      {rows && rows.length === 0 && !msg && <p className="muted">No records found.</p>}
    </section>
  );
}
