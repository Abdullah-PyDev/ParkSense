// Top-down car illustration (white hatchback, dark glass, red tail lights).
export default function Car({ tint = 0 }: { tint?: number }) {
  const id = `cb${tint}`;
  return (
    <svg className="car" viewBox="0 0 60 120" aria-hidden="true">
      <defs>
        <linearGradient id={id} x1="0" x2="1">
          <stop offset="0" stopColor="#dde1e6" />
          <stop offset=".45" stopColor="#ffffff" />
          <stop offset="1" stopColor="#d5dae0" />
        </linearGradient>
      </defs>
      <ellipse cx="30" cy="112" rx="23" ry="5" fill="rgba(20,25,35,.18)" />
      <rect x="1.5" y="36" width="8" height="9" rx="4" fill="#e3e6ea" stroke="#c9ced5" strokeWidth=".6" />
      <rect x="50.5" y="36" width="8" height="9" rx="4" fill="#e3e6ea" stroke="#c9ced5" strokeWidth=".6" />
      <path d="M30 3 C44 3 52 10 53 26 L55 90 C55 106 46 114 30 114 C14 114 5 106 5 90 L7 26 C8 10 16 3 30 3Z"
            fill={`url(#${id})`} stroke="#c5cbd3" strokeWidth=".8" />
      <path d="M12 20 C22 15 38 15 48 20" fill="none" stroke="#d3d8de" strokeWidth="1" />
      <path d="M12.5 36 C20 30.5 40 30.5 47.5 36 L45.5 53 C38 49.5 22 49.5 14.5 53Z" fill="#14171b" />
      <path d="M17 38 C24 35 36 35 43 38" fill="none" stroke="#3a4048" strokeWidth="1" />
      <path d="M14.5 79 C22 82.5 38 82.5 45.5 79 L47.5 92 C40 96 20 96 12.5 92Z" fill="#14171b" />
      <path d="M17 60 L43 60" stroke="#e2e6ea" strokeWidth="1.2" />
      <path d="M9.5 104 L18 108" stroke="#e5383b" strokeWidth="3.2" strokeLinecap="round" />
      <path d="M50.5 104 L42 108" stroke="#e5383b" strokeWidth="3.2" strokeLinecap="round" />
    </svg>
  );
}
