// Light / dark theme. The choice is stored in localStorage; the first visit follows the OS setting.
// index.html runs the same lookup before React starts, so the page never flashes the wrong theme.
export type Theme = "light" | "dark";
const KEY = "parksense-theme";

export function initialTheme(): Theme {
  try {
    const saved = localStorage.getItem(KEY);
    if (saved === "light" || saved === "dark") return saved;
  } catch { /* storage blocked: fall through */ }
  return window.matchMedia?.("(prefers-color-scheme: dark)").matches ? "dark" : "light";
}

export function applyTheme(t: Theme) {
  document.documentElement.dataset.theme = t;
  try { localStorage.setItem(KEY, t); } catch { /* ignore */ }
}
