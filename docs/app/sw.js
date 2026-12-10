// Service worker : permet l'installation sur l'écran d'accueil et l'ouverture hors ligne.
// Les pages et images de l'appli sont gardées en cache ; data.json est toujours redemandé au réseau
// (la page garde elle-même la dernière copie pour le mode hors ligne).
const CACHE = "compteur-v3";
const COQUILLE = ["./", "index.html", "manifest.webmanifest", "logo.png", "icone-192.png", "icone-512.png"];

self.addEventListener("install", (e) => {
  e.waitUntil(caches.open(CACHE).then((c) => c.addAll(COQUILLE)).then(() => self.skipWaiting()));
});

self.addEventListener("activate", (e) => {
  e.waitUntil(caches.keys().then((cles) => Promise.all(cles.filter((k) => k !== CACHE).map((k) => caches.delete(k))))
    .then(() => self.clients.claim()));
});

self.addEventListener("fetch", (e) => {
  const url = new URL(e.request.url);
  if (e.request.method !== "GET" || url.origin !== location.origin || url.pathname.endsWith("data.json")) return;
  // Réseau d'abord (pour recevoir les mises à jour de l'appli), cache en secours
  e.respondWith(
    fetch(e.request).then((r) => {
      const copie = r.clone();
      caches.open(CACHE).then((c) => c.put(e.request, copie));
      return r;
    }).catch(() => caches.match(e.request))
  );
});
