// sw.js - Versão 3.0 (Força a atualização do cache)

self.addEventListener('install', (event) => {
    // Força o novo Service Worker a se ativar imediatamente
    self.skipWaiting();
});

self.addEventListener('activate', (event) => {
    // Apaga TODOS os caches antigos salvos no celular
    event.waitUntil(
        caches.keys().then((cacheNames) => {
            return Promise.all(
                cacheNames.map((cacheName) => {
                    return caches.delete(cacheName);
                })
            );
        }).then(() => {
            // Assume o controle de todas as abas abertas na hora
            return self.clients.claim();
        })
    );
});

// Estratégia de rede: Tenta pegar da internet primeiro, se falhar pega do cache
self.addEventListener('fetch', (event) => {
    event.respondWith(
        fetch(event.request).catch(() => {
            return caches.match(event.request);
        })
    );
});
