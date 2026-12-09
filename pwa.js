(() => {
  'use strict';
  const $ = id => document.getElementById(id);
  const install = $('installApp'), feedback = $('appFeedback'), status = $('offlineStatus');
  let prompt = null;
  window.addEventListener('beforeinstallprompt', event => {
    event.preventDefault(); prompt = event; install.hidden = false;
  });
  window.addEventListener('appinstalled', () => {
    prompt = null; install.hidden = true; feedback.textContent = '앱 설치 완료';
  });
  install.addEventListener('click', async () => {
    const request = prompt; if (!request) return;
    prompt = null; install.hidden = true;
    try { await request.prompt(); await request.userChoice; }
    catch (_) { feedback.textContent = '브라우저 메뉴에서 앱을 설치하세요.'; }
  });
  $('copyShortcut').addEventListener('click', async () => {
    const value = $('shortcutURL').textContent;
    try {
      if (!navigator.clipboard || !navigator.clipboard.writeText) throw Error('unsupported');
      await navigator.clipboard.writeText(value); feedback.textContent = '실행 주소 복사 완료';
    } catch (_) {
      const range = document.createRange(); range.selectNodeContents($('shortcutURL'));
      const selection = window.getSelection();
      if (selection) { selection.removeAllRanges(); selection.addRange(range); }
      feedback.textContent = '주소를 길게 눌러 복사하세요.';
    }
  });
  if (!('serviceWorker' in navigator) || !window.isSecureContext) {
    status.textContent = '이 브라우저에서는 오프라인 저장을 사용할 수 없습니다.'; return;
  }
  navigator.serviceWorker.register('./sw.js', {updateViaCache:'none'}).then(() => {
    status.textContent = '오프라인 저장 준비 중';
    return navigator.serviceWorker.ready;
  }).then(() => {
    status.textContent = '웹앱 오프라인 실행 준비 완료 · 블루투스는 브라우저 지원 필요';
  }).catch(() => {
    status.textContent = '오프라인 저장을 사용할 수 없습니다. 온라인으로 이용하세요.';
  });
})();
