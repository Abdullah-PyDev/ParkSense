import { defineConfig } from "vite";
import react from "@vitejs/plugin-react";

// In dev, /api is proxied to the C++ server (./parksense 8080).
export default defineConfig({
  plugins: [react()],
  build: { chunkSizeWarningLimit: 900 }, // the 3D viewer (three.js) is a separate lazy chunk
  server: { proxy: { "/api": "http://localhost:8080" } },
});
