// Paint colours for the 3D viewer. Kept apart from Car3D so importing them does not pull in three.js.
export const PAINTS = [
  { name: "Pearl white", hex: "#f1f3f5" },
  { name: "Silver", hex: "#aeb4ba" },
  { name: "Graphite", hex: "#2b2f35" },
  { name: "Racing red", hex: "#c8312f" },
  { name: "Ocean blue", hex: "#2f5fb3" },
  { name: "Sun yellow", hex: "#e9b93b" },
];

// Same plate always gets the same starting colour.
export const paintFor = (reg: string) => {
  let h = 0;
  for (let i = 0; i < reg.length; i++) h = (h * 31 + reg.charCodeAt(i)) >>> 0;
  return PAINTS[h % PAINTS.length].hex;
};
