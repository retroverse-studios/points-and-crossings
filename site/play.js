// The cartridge on the page: the power button, the console's switches and the sound.
(function () {
  'use strict';
  var $ = function (id) { return document.getElementById(id); };
  var screen = $('screen'), cover = $('cover'), power = $('power'), note = $('status'), sound = $('sound');
  if (!window.PointsPlayer) {
    power.disabled = true;
    note.textContent = 'The player did not load. Reload the page to try again.';
    return;
  }
  var player = window.PointsPlayer.mount({ canvas: $('tv'), rom: 'points-and-crossings.bin', worker: 'player/worker.js', keys: screen });
  window.PointsPad.mount(screen, $('pad'));
  function back() { screen.focus({ preventScroll: true }); }
  power.addEventListener('click', function () {
    power.disabled = true;
    note.textContent = 'Loading...';
    player.start().then(function () {
      cover.hidden = true;
      $('reset').disabled = $('select').disabled = false;
      player.sound(sound.getAttribute('aria-pressed') === 'true');
      back();
    }).catch(function (e) {
      power.disabled = false;
      note.textContent = 'The emulator could not start: ' + e.message;
    });
  });
  // A switch is held while its button is down, and for a tenth of a second at least.
  ['reset', 'select'].forEach(function (name) {
    var b = $(name), since = 0, isDown = false;
    function down(e) { e.preventDefault(); if (!isDown) { isDown = true; since = Date.now(); player[name](true); } }
    function up() {
      if (!isDown) return;
      isDown = false;
      setTimeout(function () { player[name](false); }, Math.max(0, 100 - (Date.now() - since)));
      back();
    }
    b.addEventListener('pointerdown', down);
    b.addEventListener('pointerup', up);
    b.addEventListener('pointerleave', up);
    b.addEventListener('keydown', function (e) { if (e.key === ' ' || e.key === 'Enter') down(e); });
    b.addEventListener('keyup', up);
  });
  sound.addEventListener('click', function () {
    var on = sound.getAttribute('aria-pressed') !== 'true';
    sound.setAttribute('aria-pressed', on);
    sound.textContent = on ? 'Sound on' : 'Sound off';
    if (cover.hidden) { player.sound(on); back(); }
  });
  screen.addEventListener('keydown', function (e) {
    if (['ArrowUp', 'ArrowDown', 'ArrowLeft', 'ArrowRight', ' '].indexOf(e.key) !== -1 && e.target === screen) e.preventDefault();
  });
  window.addEventListener('resize', function () { player.resize(); });
})();
