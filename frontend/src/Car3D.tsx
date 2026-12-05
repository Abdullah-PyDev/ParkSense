import { useEffect, useRef, useState } from "react";
import * as THREE from "three";
import { OrbitControls } from "three/examples/jsm/controls/OrbitControls.js";
import { RoomEnvironment } from "three/examples/jsm/environments/RoomEnvironment.js";
import Car from "./Car";

// ---- geometry helpers -------------------------------------------------------
// Car axes: length along X (front is +X), height along Y, width along Z.

function extrude(shape: THREE.Shape, width: number, bevel = 0.05) {
  const depth = Math.max(0.01, width - bevel * 2);
  const g = new THREE.ExtrudeGeometry(shape, {
    depth, bevelEnabled: true, bevelThickness: bevel, bevelSize: bevel, bevelSegments: 4, curveSegments: 20,
  });
  g.translate(0, 0, -depth / 2);
  return g;
}

function plateTexture(text: string) {
  const c = document.createElement("canvas");
  c.width = 512; c.height = 128;
  const x = c.getContext("2d")!;
  x.fillStyle = "#f5f5f0"; x.fillRect(0, 0, 512, 128);
  x.strokeStyle = "#1b1d21"; x.lineWidth = 8; x.strokeRect(8, 8, 496, 112);
  let size = 84;
  x.font = `700 ${size}px Inter, Arial, sans-serif`;
  while (x.measureText(text).width > 440 && size > 28) { size -= 4; x.font = `700 ${size}px Inter, Arial, sans-serif`; }
  x.fillStyle = "#14161a"; x.textAlign = "center"; x.textBaseline = "middle";
  x.fillText(text, 256, 68);
  const t = new THREE.CanvasTexture(c);
  t.colorSpace = THREE.SRGBColorSpace;
  t.anisotropy = 8;
  return t;
}

function buildWheel(tire: THREE.Material, alloy: THREE.Material, dark: THREE.Material) {
  const g = new THREE.Group();
  const t = new THREE.Mesh(new THREE.CylinderGeometry(0.35, 0.35, 0.26, 36), tire);
  const face = new THREE.Mesh(new THREE.CylinderGeometry(0.23, 0.23, 0.27, 28), dark);
  const hub = new THREE.Mesh(new THREE.CylinderGeometry(0.06, 0.06, 0.29, 16), alloy);
  [t, face, hub].forEach((m) => { m.rotation.x = Math.PI / 2; g.add(m); });
  for (let i = 0; i < 5; i++) {
    const s = new THREE.Mesh(new THREE.BoxGeometry(0.05, 0.42, 0.28), alloy);
    s.rotation.z = (i * Math.PI) / 5;
    g.add(s);
  }
  return g;
}

function buildCar(body: THREE.MeshPhysicalMaterial, plate: THREE.Texture) {
  const car = new THREE.Group();
  const glass = new THREE.MeshPhysicalMaterial({ color: 0x10151b, roughness: 0.05, metalness: 0.2, clearcoat: 1, clearcoatRoughness: 0.03 });
  const trim = new THREE.MeshStandardMaterial({ color: 0x16181c, roughness: 0.6, metalness: 0.2 });
  const tire = new THREE.MeshStandardMaterial({ color: 0x0f1012, roughness: 0.9 });
  const alloy = new THREE.MeshStandardMaterial({ color: 0xc9ced4, roughness: 0.25, metalness: 0.9 });
  const head = new THREE.MeshStandardMaterial({ color: 0xfff6dc, emissive: 0xfff0c0, emissiveIntensity: 1.4 });
  const tail = new THREE.MeshStandardMaterial({ color: 0xff2a2a, emissive: 0xff1010, emissiveIntensity: 1.2 });

  // lower body (side profile, extruded across the width)
  const lower = new THREE.Shape();
  lower.moveTo(-1.9, 0.3); lower.lineTo(1.9, 0.3);
  lower.quadraticCurveTo(2.08, 0.32, 2.1, 0.56);
  lower.quadraticCurveTo(2.1, 0.8, 1.92, 0.84);
  lower.lineTo(0.7, 0.92); lower.lineTo(-1.6, 0.95);
  lower.quadraticCurveTo(-2.06, 0.95, -2.1, 0.7);
  lower.quadraticCurveTo(-2.12, 0.42, -1.9, 0.3);
  car.add(new THREE.Mesh(extrude(lower, 1.8), body));

  // cabin: dark glass, with a painted roof cap and pillars on top
  const cabin = new THREE.Shape();
  cabin.moveTo(0.78, 0.9); cabin.lineTo(0.14, 1.38);
  cabin.quadraticCurveTo(0.02, 1.46, -0.2, 1.46);
  cabin.lineTo(-1.0, 1.46);
  cabin.quadraticCurveTo(-1.3, 1.45, -1.5, 1.3);
  cabin.lineTo(-1.88, 0.93); cabin.closePath();
  car.add(new THREE.Mesh(extrude(cabin, 1.48, 0.04), glass));

  const roof = new THREE.Shape();
  roof.moveTo(0.14, 1.36); roof.lineTo(0.08, 1.4);
  roof.quadraticCurveTo(0.0, 1.5, -0.2, 1.5);
  roof.lineTo(-1.0, 1.5);
  roof.quadraticCurveTo(-1.32, 1.49, -1.54, 1.32);
  roof.lineTo(-1.5, 1.28);
  roof.quadraticCurveTo(-1.3, 1.4, -1.0, 1.42);
  roof.lineTo(-0.2, 1.42);
  roof.quadraticCurveTo(0.0, 1.42, 0.14, 1.36); roof.closePath();
  car.add(new THREE.Mesh(extrude(roof, 1.46, 0.03), body));

  for (const side of [-1, 1]) {
    const pillar = new THREE.Shape();           // C pillar
    pillar.moveTo(-1.5, 1.3); pillar.lineTo(-1.88, 0.93); pillar.lineTo(-1.62, 0.93); pillar.lineTo(-1.32, 1.3); pillar.closePath();
    const p = new THREE.Mesh(extrude(pillar, 0.06, 0.015), body);
    p.position.z = side * 0.74; car.add(p);
    const b = new THREE.Mesh(new THREE.BoxGeometry(0.1, 0.52, 0.05), body);   // B pillar
    b.position.set(-0.32, 1.17, side * 0.745); b.rotation.z = 0.12; car.add(b);
    const mirror = new THREE.Mesh(new THREE.BoxGeometry(0.12, 0.1, 0.16), body);
    mirror.position.set(0.58, 1.0, side * 0.94); car.add(mirror);
  }

  // bumpers, grille, lights, plates
  for (const [x, w] of [[2.07, 1] , [-2.09, -1]] as const) {
    const bumper = new THREE.Mesh(new THREE.BoxGeometry(0.1, 0.16, 1.62), trim);
    bumper.position.set(x, 0.38, 0); car.add(bumper);
    const pl = new THREE.Mesh(new THREE.PlaneGeometry(0.62, 0.155), new THREE.MeshStandardMaterial({ map: plate, roughness: 0.5 }));
    pl.position.set(w * 2.2, 0.46, 0); pl.rotation.y = w * (Math.PI / 2); car.add(pl);
  }
  const grille = new THREE.Mesh(new THREE.BoxGeometry(0.06, 0.12, 0.7), trim);
  grille.position.set(2.1, 0.62, 0); car.add(grille);
  for (const z of [-0.62, 0.62]) {
    const h = new THREE.Mesh(new THREE.BoxGeometry(0.1, 0.12, 0.36), head); h.position.set(2.06, 0.7, z); car.add(h);
    const t = new THREE.Mesh(new THREE.BoxGeometry(0.1, 0.11, 0.4), tail); t.position.set(-2.1, 0.74, z * 1.02); car.add(t);
  }

  // wheels with dark arches behind them
  for (const x of [1.28, -1.28]) for (const z of [-0.8, 0.8]) {
    const w = buildWheel(tire, alloy, trim); w.position.set(x, 0.35, z); car.add(w);
    const arch = new THREE.Mesh(new THREE.CylinderGeometry(0.4, 0.4, 0.05, 32), trim);
    arch.rotation.x = Math.PI / 2; arch.position.set(x, 0.4, z * 1.115); car.add(arch);
  }

  car.traverse((o) => { if ((o as THREE.Mesh).isMesh) { o.castShadow = true; } });
  return car;
}

// ---- component --------------------------------------------------------------

export default function Car3D({ regNo, color }: { regNo: string; color: string }) {
  const host = useRef<HTMLDivElement>(null);
  const bodyMat = useRef<THREE.MeshPhysicalMaterial | null>(null);
  const colorRef = useRef(color);
  colorRef.current = color;
  const [failed, setFailed] = useState(false);

  useEffect(() => {
    const el = host.current;
    if (!el) return;

    let renderer: THREE.WebGLRenderer;
    try {
      renderer = new THREE.WebGLRenderer({ antialias: true, alpha: true });
    } catch { setFailed(true); return; }

    renderer.setPixelRatio(Math.min(window.devicePixelRatio || 1, 2));
    renderer.toneMapping = THREE.ACESFilmicToneMapping;
    renderer.shadowMap.enabled = true;
    renderer.shadowMap.type = THREE.PCFShadowMap;
    el.appendChild(renderer.domElement);
    renderer.domElement.style.display = "block";

    const scene = new THREE.Scene();
    const pmrem = new THREE.PMREMGenerator(renderer);
    const envTex = pmrem.fromScene(new RoomEnvironment(), 0.04).texture;
    scene.environment = envTex;

    const camera = new THREE.PerspectiveCamera(34, 1, 0.1, 100);
    camera.position.set(4.7, 2.1, 5.3);

    const sun = new THREE.DirectionalLight(0xffffff, 1.6);
    sun.position.set(3.5, 6, 4);
    sun.castShadow = true;
    sun.shadow.mapSize.set(1024, 1024);
    Object.assign(sun.shadow.camera, { left: -4, right: 4, top: 4, bottom: -4, near: 1, far: 18 });
    sun.shadow.bias = -0.0004;
    scene.add(sun);

    const floor = new THREE.Mesh(new THREE.PlaneGeometry(14, 14), new THREE.ShadowMaterial({ opacity: 0.28 }));
    floor.rotation.x = -Math.PI / 2; floor.receiveShadow = true; scene.add(floor);
    const ring = new THREE.Mesh(new THREE.RingGeometry(2.75, 2.81, 96), new THREE.MeshBasicMaterial({ color: 0xe9b93b, transparent: true, opacity: 0.85 }));
    ring.rotation.x = -Math.PI / 2; ring.position.y = 0.002; scene.add(ring);

    const body = new THREE.MeshPhysicalMaterial({ color: colorRef.current, roughness: 0.32, metalness: 0.45, clearcoat: 1, clearcoatRoughness: 0.08 });
    bodyMat.current = body;
    const plate = plateTexture(regNo);
    const car = buildCar(body, plate);
    scene.add(car);

    const reduce = window.matchMedia?.("(prefers-reduced-motion: reduce)").matches;
    const controls = new OrbitControls(camera, renderer.domElement);
    controls.target.set(0, 0.7, 0);
    controls.enablePan = false; controls.enableDamping = true;
    controls.minDistance = 4.2; controls.maxDistance = 11;
    controls.maxPolarAngle = Math.PI / 2 - 0.04;
    controls.autoRotate = !reduce; controls.autoRotateSpeed = 1.4;
    let resume: number | undefined;
    controls.addEventListener("start", () => { controls.autoRotate = false; window.clearTimeout(resume); });
    controls.addEventListener("end", () => { if (!reduce) resume = window.setTimeout(() => (controls.autoRotate = true), 3500); });

    const resize = () => {
      const w = Math.max(el.clientWidth, 1), h = Math.max(el.clientHeight, 1);
      renderer.setSize(w, h, false);
      renderer.domElement.style.width = "100%"; renderer.domElement.style.height = "100%";
      camera.aspect = w / h;
      // On tall, narrow screens widen the vertical field of view so the whole car stays in frame.
      const widen = Math.max(1, 1.6 / camera.aspect);
      camera.fov = Math.min(80, (2 * Math.atan(Math.tan((34 * Math.PI) / 360) * widen) * 180) / Math.PI);
      camera.updateProjectionMatrix();
    };
    resize();
    const ro = new ResizeObserver(resize); ro.observe(el);

    let raf = 0;
    const loop = () => { raf = requestAnimationFrame(loop); controls.update(); renderer.render(scene, camera); };
    loop();

    return () => {
      cancelAnimationFrame(raf); window.clearTimeout(resume); ro.disconnect(); controls.dispose();
      scene.traverse((o) => {
        const m = o as THREE.Mesh;
        if (m.isMesh) {
          m.geometry.dispose();
          (Array.isArray(m.material) ? m.material : [m.material]).forEach((x) => x.dispose());
        }
      });
      plate.dispose(); envTex.dispose(); pmrem.dispose(); renderer.dispose();
      renderer.domElement.remove(); bodyMat.current = null;
    };
  }, [regNo]);

  useEffect(() => { bodyMat.current?.color.set(color); }, [color]);

  if (failed) {
    return (
      <div className="v3d-fallback">
        <Car tint={0} />
        <p className="muted">3D view needs WebGL, which is not available in this browser.</p>
      </div>
    );
  }
  return <div className="v3d" ref={host} role="img" aria-label={`3D model of vehicle ${regNo}. Drag to rotate.`} />;
}
