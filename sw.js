'use strict';
// Cache only this app's static shell. Never cache user text, Bluetooth data, or unrelated requests.
const CACHE = 'phonebridge-shell-v1';
const base = new URL(self.registration.scope);
const shell = ['index.html','manifest.webmanifest','pwa.js','icons/icon-180.png','icons/icon-192.png','icons/icon-512.png'].map(p => new URL(p,base).href);
const index = shell[0];
self.addEventListener('install', event => {
  event.waitUntil(caches.open(CACHE).then(cache => cache.addAll(shell.map(url => new Request(url,{cache:'reload'})))));
});
self.addEventListener('activate', event => {
  event.waitUntil(caches.keys().then(keys => Promise.all(keys.filter(k => k.startsWith('phonebridge-shell-') && k !== CACHE).map(k => caches.delete(k)))).then(() => self.clients.claim()));
});
self.addEventListener('fetch', event => {
  const request = event.request;
  if (request.method !== 'GET') return;
  const url = new URL(request.url);
  if (url.origin !== base.origin) return;
  const navigation = request.mode === 'navigate' && (url.pathname === base.pathname || url.pathname === new URL(index).pathname);
  const key = navigation ? index : url.href;
  if (!navigation && !shell.includes(key)) return;
  // Network first so new deployments and rollbacks are visible online. Fall back only on network failure.
  event.respondWith((async () => {
    try {
      const response = await fetch(request,{cache:'no-cache'});
      if (response.ok && response.type === 'basic' && !url.search) {
        try { const cache = await caches.open(CACHE); await cache.put(key,response.clone()); } catch (_) {}
      }
      return response;
    } catch (_) {
      const cached = await caches.match(key,{cacheName:CACHE});
      return cached || new Response('PhoneBridge: offline cache unavailable',{status:503,headers:{'Content-Type':'text/plain; charset=utf-8'}});
    }
  })());
});
