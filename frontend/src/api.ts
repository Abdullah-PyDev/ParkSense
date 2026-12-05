// Typed client for the ParkSense C++ bridge (server/server.cpp).
// Field names and status strings mirror ParkingLot.h exactly.

export type ParkStatus = "PARK_OK" | "PARK_QUEUED" | "PARK_INVALID" | "PARK_INVALID_OWNER" | "PARK_DUPLICATE" | "PARK_FULL" | "PARK_ERROR";
export type LeaveStatus = "LEAVE_OK" | "LEAVE_INVALID" | "LEAVE_NOT_FOUND" | "LEAVE_ERROR";

export interface Status {
  totalSlots: number; free: number; occupied: number; waiting: number;
  maxWaiting: number; records: number; hourlyRate: number; serverTime: number;
}
export interface Slot {
  slotId: number; distance: number; occupied: boolean;
  ticketId?: number; regNo?: string; ownerName?: string; entryTime?: number;
}
export interface Waiting { position: number; regNo: string; ownerName: string; priority: "urgent" | "regular"; age: number }
export interface ParkingRecord {
  ticketId: number; regNo: string; ownerName: string; slotId: number;
  entryTime: number; exitTime: number; fee: number; active: boolean;
}
export interface ParkResult { status: ParkStatus; ticketId: number; slotId: number }
export interface LeaveResult {
  status: LeaveStatus; ticketId: number; slotId: number; entryTime: number; exitTime: number; fee: number;
  nextParked: boolean; nextRegNo: string; nextTicketId: number; nextSlotId: number;
}
export interface Directions { slotId: number; distance: number; path: { id: number; label: string }[] }
export interface SearchResult { records: ParkingRecord[]; waiting: boolean }
export interface ApiError { status: string; message: string }

export interface Reply<T> { ok: boolean; code: number; data: T }

// Never throws on HTTP 4xx/5xx: the body of those responses is meaningful
// (e.g. PARK_DUPLICATE is a normal outcome). Only network failures throw.
async function call<T>(path: string, init?: RequestInit): Promise<Reply<T>> {
  const res = await fetch(`/api${path}`, {
    ...init,
    headers: init?.body ? { "Content-Type": "application/json" } : undefined,
  });
  let data: unknown = {};
  try { data = await res.json(); } catch { /* empty body */ }
  return { ok: res.ok, code: res.status, data: data as T };
}

const post = (body: unknown) => ({ method: "POST", body: JSON.stringify(body) });

export const api = {
  status: () => call<Status>("/status"),
  slots: () => call<Slot[]>("/slots"),
  waiting: () => call<Waiting[]>("/waiting"),
  park: (regNo: string, ownerName: string, urgent: boolean) =>
    call<ParkResult>("/park", post({ regNo, ownerName, urgent })),
  leave: (regNo: string) => call<LeaveResult>("/leave", post({ regNo })),
  cancelWaiting: (regNo: string) =>
    call<{ cancelled: boolean } | ApiError>(`/waiting/${encodeURIComponent(regNo)}`, { method: "DELETE" }),
  history: () => call<ParkingRecord[]>("/history"),
  searchReg: (reg: string) => call<SearchResult | ApiError>(`/search?reg=${encodeURIComponent(reg)}`),
  searchTicket: (t: string) => call<SearchResult | ApiError>(`/search?ticket=${encodeURIComponent(t)}`),
  directions: (slot: number) => call<Directions | ApiError>(`/directions/${slot}`),
};

// Same rule as ParkingLot::normalizeRegNo: letters, digits and '-', upper-cased.
export const normalizeReg = (s: string) => s.trim().toUpperCase();
export const validReg = (s: string) => /^[A-Z0-9-]+$/.test(s);

// Rules for NEW vehicles (mirrors ParkingLot::isValidRegNo and cleanOwnerName).
// Check-out and search keep using validReg so older records stay reachable.
export const MAX_REG_LEN = 10;
export const MAX_OWNER_LEN = 50;
export const validNewReg = (s: string) =>
  /^(?=.*[A-Z])(?=.*[0-9])[A-Z0-9-]{3,10}$/.test(s);
export const validOwner = (s: string) =>
  s.length >= 1 && s.length <= MAX_OWNER_LEN && !/[\u0000-\u001f\u007f]/.test(s);
