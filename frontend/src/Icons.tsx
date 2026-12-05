import type { ReactNode } from "react";

const base = { width: 18, height: 18, viewBox: "0 0 24 24", fill: "none", stroke: "currentColor", strokeWidth: 1.8, strokeLinecap: "round" as const, strokeLinejoin: "round" as const, "aria-hidden": true };
const I = ({ children }: { children: ReactNode }) => <svg {...base}>{children}</svg>;

export const SearchIcon = () => <I><circle cx="11" cy="11" r="6.5" /><path d="M20 20l-4-4" /></I>;
export const BellIcon = () => <I><path d="M6 17V11a6 6 0 1112 0v6l1.5 2h-15L6 17z" /><path d="M10 21h4" /></I>;
export const PinIcon = () => <I><path d="M12 21s7-6.2 7-11.5A7 7 0 005 9.5C5 14.8 12 21 12 21z" /><circle cx="12" cy="9.5" r="2.5" /></I>;
export const ClockIcon = () => <I><circle cx="12" cy="12" r="8.5" /><path d="M12 7.5V12l3 2" /></I>;
export const CalendarIcon = () => <I><rect x="4" y="5.5" width="16" height="14.5" rx="3" /><path d="M4 10h16M9 3.5v4M15 3.5v4" /></I>;
export const GaugeIcon = () => <I><path d="M4.5 17a8.5 8.5 0 1115 0" /><path d="M12 13l4-4" /></I>;
export const UsersIcon = () => <I><circle cx="9" cy="8.5" r="3" /><path d="M3.5 19c.5-3.2 2.6-5 5.5-5s5 1.8 5.5 5" /><path d="M16 5.8a3 3 0 010 5.4M17.5 14.3c1.8.5 3 2 3.3 4.7" /></I>;
export const SunIcon = () => <I><circle cx="12" cy="12" r="4" /><path d="M12 3v2M12 19v2M3 12h2M19 12h2M5.6 5.6L7 7M17 17l1.4 1.4M18.4 5.6L17 7M7 17l-1.4 1.4" /></I>;
export const MoonIcon = () => <I><path d="M20 14.5A8 8 0 019.5 4a8 8 0 1010.5 10.5z" /></I>;
export const CubeIcon = () => <I><path d="M12 3l8 4.5v9L12 21l-8-4.5v-9L12 3z" /><path d="M12 12l8-4.5M12 12L4 7.5M12 12v9" /></I>;
export const CloseIcon = () => <I><path d="M6 6l12 12M18 6L6 18" /></I>;
