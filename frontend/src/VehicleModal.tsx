import { Suspense, lazy, useEffect, useState } from "react";
import type { Slot } from "./api";
import { PAINTS, paintFor } from "./paints";
import { CloseIcon } from "./Icons";

// three.js is large, so the viewer is only downloaded when someone opens a vehicle.
const Car3D = lazy(() => import("./Car3D"));

const clock = (sec: number) => {
  const t = Math.max(0, Math.floor(sec));
  const p = (n: number) => String(n).padStart(2, "0");
  return `${p(Math.floor(t / 3600))}:${p(Math.floor((t % 3600) / 60))}:${p(t % 60)}`;
};

interface Props {
  slot: Slot;          // an occupied slot
  label: string;       // e.g. "A6"
  rate: number;
  nowSec: number;
  onClose: () => void;
  onCheckout: () => Promise<void>;
}

export default function VehicleModal({ slot, label, rate, nowSec, onClose, onCheckout }: Props) {
  const reg = slot.regNo ?? "";
  const [paint, setPaint] = useState(() => paintFor(reg));
  const [busy, setBusy] = useState(false);

  useEffect(() => {
    const onKey = (e: KeyboardEvent) => e.key === "Escape" && onClose();
    window.addEventListener("keydown", onKey);
    const prev = document.body.style.overflow;
    document.body.style.overflow = "hidden";
    return () => { window.removeEventListener("keydown", onKey); document.body.style.overflow = prev; };
  }, [onClose]);

  const elapsed = nowSec - (slot.entryTime ?? nowSec);
  const hours = Math.max(1, Math.ceil(elapsed / 3600));

  return (
    <div className="backdrop" onClick={onClose}>
      <section className="vmodal" role="dialog" aria-modal="true" aria-label={`Vehicle ${reg}`} onClick={(e) => e.stopPropagation()}>
        <header className="vhead">
          <div>
            <h2>{reg}</h2>
            <small className="muted">Slot {label} · ticket #{slot.ticketId ?? "—"}</small>
          </div>
          <button className="round" onClick={onClose} aria-label="Close 3D view" autoFocus><CloseIcon /></button>
        </header>

        <div className="vstage">
          <Suspense fallback={<div className="v3d-loading muted">Loading 3D view…</div>}>
            <Car3D regNo={reg} color={paint} />
          </Suspense>
          <span className="vhint">Drag to rotate · scroll to zoom</span>
        </div>

        <div className="paints" role="radiogroup" aria-label="Paint colour">
          {PAINTS.map((p) => (
            <button key={p.hex} role="radio" aria-checked={paint === p.hex} aria-label={p.name} title={p.name}
                    className={`swatch ${paint === p.hex ? "on" : ""}`} style={{ background: p.hex }}
                    onClick={() => setPaint(p.hex)} />
          ))}
        </div>

        <div className="vinfo">
          <div><small>Owner</small><b>{slot.ownerName || "—"}</b></div>
          <div><small>Parked since</small><b>{slot.entryTime ? new Date(slot.entryTime * 1000).toLocaleTimeString([], { hour: "2-digit", minute: "2-digit" }) : "—"}</b></div>
          <div><small>Duration</small><b className="mono">{clock(elapsed)}</b></div>
          <div><small>Est. fee</small><b>{hours * rate}</b></div>
        </div>

        <footer className="vfoot">
          <button className="ghost" onClick={onClose}>Close</button>
          <button className="dark" disabled={busy} onClick={async () => { setBusy(true); await onCheckout(); setBusy(false); }}>Check out</button>
        </footer>
      </section>
    </div>
  );
}
