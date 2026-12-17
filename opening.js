(() => {
  const film = document.querySelector('.flight');
  const video = film.querySelector('video');
  const reduced = matchMedia('(prefers-reduced-motion: reduce)');
  if (reduced.matches) return;

  const events = new AbortController();
  const options = { signal: events.signal };
  const clamp = x => Math.max(0, Math.min(1, x));
  const ease = u => u * u * (3 - 2 * u);
  const smooth = (a, b, x) => ease(clamp((x - a) / (b - a)));
  let screen, display, frame, timeout;

  function finish() {
    if (events.signal.aborted) return;
    events.abort();
    clearTimeout(timeout);
    if (video.cancelVideoFrameCallback) video.cancelVideoFrameCallback(frame);
    else cancelAnimationFrame(frame);
    video.pause();
    video.removeAttribute('src');
    video.load();
    display?.remove();
    if (screen) screen.replaceWith(...screen.childNodes);
    film.remove();
  }

  // On portrait displays keep the horizon still. Ease toward Liberty
  // and the desk with a minimum-jerk curve instead of tracking every turn.
  function pan(a,b,t) {
    const u = clamp((t-a)/(b-a));
    return u**3 * (10 - 15*u + 6*u*u);
  }

  // Share the lens track between live geometry, monitor projection and playback.
  function distance(t) {
    const dt = t-9.6;
    return .181 + 55.139*Math.exp(-.906801*dt-.53*dt*dt)
      - .119*smooth(12.78,14.84,t);
  }

  function project(t, surface=video, studio=false) {
    const width = Math.max(innerWidth, innerHeight*16/9);
    const extra = width-innerWidth;
    const valley = .134*(1-pan(.32,1.44,t))
      - .115*(pan(.62,1.54,t)-pan(1.54,2.8,t));
    const harbor = pan(5.19,6.53,t) - pan(6.53,7.92,t);
    const desk = pan(11.76,12.94,t) - pan(12.94,14.26,t);
    const offset = extra * (valley + .324*harbor + .331*desk);
    surface.style.transform = 'translate3d(' + (offset-extra/2) + 'px,0,0)';
    if (t < 11.35) {
      if (screen) display.style.opacity = screen.style.opacity = 0;
      return;
    }
    if (!screen) {
      display = document.createElement('div');
      display.className = 'monitor';
      document.body.append(display);
      screen = document.createElement('div');
      screen.className = 'in-screen';
      document.body.append(screen);
      screen.append(...document.querySelectorAll('.wrap, footer, .ccw'));
    }

    // The inner bezel spans 292 × 150 texture units, at .0005 per unit.
    const pixels = width * .5375 / distance(t);
    const sw = .147 * pixels;
    const sh = .0756 * pixels;
    const scale = Math.min(1, sw/innerWidth, sh/innerHeight);
    const margin = Math.max(0, (sw - innerWidth * scale) / 2);
    const left = Math.min(margin,offset) * smooth(.97, .52, innerWidth / innerHeight);
    display.style.transform = 'translate3d(' + offset + 'px,0,0) scale(' + sw + ',' + sh + ')';
    screen.style.transform = 'translate3d(' + (offset-left) + 'px,0,0) scale(' + scale + ')';
    display.style.opacity = screen.style.opacity = smooth(11.35, 12.53, t);
    if (scale === 1 && !studio) finish();
  }

  function update(now, metadata) {
    if (events.signal.aborted) return;
    project(metadata ? metadata.mediaTime : video.currentTime);
    if (events.signal.aborted) return;
    frame = video.requestVideoFrameCallback
      ? video.requestVideoFrameCallback(update)
      : requestAnimationFrame(update);
  }

  // A failed or stalled video must never keep the page covered.
  function watchdog() {
    clearTimeout(timeout);
    timeout = setTimeout(finish, 5000);
  }
  const studio = new URLSearchParams(location.search).has('studio');
  (studio ? film.querySelector('button') : film).addEventListener('click', finish, options);
  window.addEventListener('keydown', e => { if (!studio || e.key === 'Escape') finish(); }, options);
  if (!studio) window.addEventListener('wheel', finish, options);
  window.addEventListener('pagehide', finish, options);
  reduced.addEventListener('change', finish, options);
  video.addEventListener('ended', finish, options);
  video.addEventListener('error', finish, options);
  video.addEventListener('timeupdate', watchdog, options);
  film.hidden = false;
  const live = new AbortController();
  events.signal.addEventListener('abort', () => live.abort(), {once:true});
  function fallback(err) {
    if (events.signal.aborted || video.hasAttribute('src')) return;
    if (err) console.warn('Using the rendered flight', err);
    clearTimeout(timeout);
    live.abort();
    film.classList.remove('studio');
    if (screen) screen.style.opacity = display.style.opacity = 0;
    video.muted = true;
    video.src = 'flight/river.mp4?v=3';
    watchdog();
    update();
    video.play().catch(finish);
  }
  timeout = setTimeout(fallback, 6000);
  import('./flight/live.js').then(module => {
    if (live.signal.aborted) return;
    return module.start({ film, signal: live.signal, distance, project, finish, fallback });
  }).then(() => {
    if (!live.signal.aborted) clearTimeout(timeout);
  }).catch(fallback);
})();
