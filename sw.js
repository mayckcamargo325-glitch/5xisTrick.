const CACHE_NAME = 'lucroffz-v4';
const CORE_ASSETS = [
  './manifest.json'
];

// Instala e já assume o controle sem esperar
self.addEventListener('install', (event) => {
  event.waitUntil(
    caches.open(CACHE_NAME).then((cache) => cache.addAll(CORE_ASSETS))
  );
  self.skipWaiting();
});

// Ativa, limpa caches antigos e assume os clientes
self.addEventListener('activate', (event) => {
  event.waitUntil(
    caches.keys().then((keys) =>
      Promise.all(
        keys.filter((k) => k !== CACHE_NAME).map((k) => caches.delete(k))
      )
    ).then(() => self.clients.claim())
  );
});

// Estratégia: Network First para HTML/JS (sempre pega versão nova)
// Cache First para imagens/manifest
self.addEventListener('fetch', (event) => {
  const req = event.request;
  if (req.method !== 'GET') return;

  const url = new URL(req.url);

  // Nunca intercepta chamadas para o backend local
  if (url.hostname === '127.0.0.1' || url.hostname === 'localhost') {
    return;
  }

  const isHTMLorJS =
    req.destination === 'document' ||
    req.destination === 'script' ||
    url.pathname.endsWith('.html') ||
    url.pathname.endsWith('.js');

  if (isHTMLorJS) {
    // Network First
    event.respondWith(
      fetch(req)
        .then((res) => {
          const clone = res.clone();
          caches.open(CACHE_NAME).then((cache) => cache.put(req, clone));
          return res;
        })
        .catch(() => caches.match(req))
    );
    return;
  }

  // Cache First para o resto
  event.respondWith(
    caches.match(req).then((cached) => {
      if (cached) return cached;
      return fetch(req)
        .then((res) => {
          const clone = res.clone();
          caches.open(CACHE_NAME).then((cache) => cache.put(req, clone));
          return res;
        })
        .catch(() => cached);
    })
  );
});

// Permite forçar atualização pelo painel
self.addEventListener('message', (event) => {
  if (event.data === 'SKIP_WAITING') {
    self.skipWaiting();
  }
});
