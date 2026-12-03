const CACHE = 'lucroffz-v9';
const ASSETS = [
  './',
  './index.html',
  './manifest.json',
  './lucroffz.json'
];

self.addEventListener('install', (e) => {
  self.skipWaiting();
  e.waitUntil(
    caches.open(CACHE).then((c) => c.addAll(ASSETS).catch(() => {}))
  );
});

self.addEventListener('activate', (e) => {
  e.waitUntil(
    caches.keys().then((keys) =>
      Promise.all(keys.filter((k) => k !== CACHE).map((k) => caches.delete(k)))
    ).then(() => self.clients.claim())
  );
});

self.addEventListener('fetch', (event) => {
  const url = new URL(event.request.url);

  // Não intercepta o servidor C++ local
  if (url.port === '5050') return;
  if (url.hostname === '127.0.0.1' || url.hostname === 'localhost') return;

  // Só cacheia GET
  if (event.request.method !== 'GET') return;

  event.respondWith(
    fetch(event.request)
      .then((r) => {
        // Só cacheia respostas OK
        if (r && r.status === 200) {
          const copy = r.clone();
          caches.open(CACHE).then((c) => c.put(event.request, copy)).catch(() => {});
        }
        return r;
      })
      .catch(() => caches.match(event.request))
  );
});
