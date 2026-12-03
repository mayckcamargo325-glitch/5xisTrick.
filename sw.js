const CACHE = 'lucroffz-v4';
const ASSETS = ['./', './index.html', './manifest.json'];

self.addEventListener('install', (e) => {
  self.skipWaiting();
  e.waitUntil(caches.open(CACHE).then((c) => c.addAll(ASSETS).catch(() => {})));
});

self.addEventListener('activate', (e) => {
  e.waitUntil(
    caches.keys().then((keys) =>
      Promise.all(keys.filter((k) => k !== CACHE).map((k) => caches.delete(k)))
    ).then(() => self.clients.claim())
  );
});

// Handler de fetch obrigatório para o Chrome Android considerar instalável
self.addEventListener('fetch', (event) => {
  const url = new URL(event.request.url);

  // Nunca cacheia a API local (127.0.0.1 / localhost)
  if (url.hostname === '127.0.0.1' || url.hostname === 'localhost') {
    return; // deixa o browser fazer a requisição normal
  }

  event.respondWith(
    fetch(event.request)
      .then((r) => {
        const copy = r.clone();
        caches.open(CACHE).then((c) => c.put(event.request, copy)).catch(() => {});
        return r;
      })
      .catch(() => caches.match(event.request))
  );
});
