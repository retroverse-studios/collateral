// Collateral's player: the test ROM in Stellerator, for the landing page
// and for play/index.html. Needs stellerator-embedded.js loaded first.
//
//   CollateralPlayer.mount({
//     base:   'play/',                 // where this folder is, from the page
//     rom:    'downloads/....bin',     // from the page
//     canvas, power, note,             // elements: the screen, the button on it, a line for errors
//     box,                             // gets the class "on" once running
//     reset, select, diff, full        // buttons, any may be left out
//   })
(function () {
  'use strict';

  function mount(o) {
    var st = null, panel = null, diffA = false;

    function hold(sw) {                    // a console switch pressed for a moment
      if (!sw) return;
      sw.toggle(true);
      setTimeout(function () { sw.toggle(false); }, 150);
      o.canvas.focus();
    }

    async function start() {
      if (st) return;
      o.power.disabled = true;
      o.power.textContent = 'Loading';
      try {
        var S = $6502.Stellerator;
        // Ask the server each time, so a new build shows at once.
        var response = await fetch(o.rom, { cache: 'no-cache' });
        if (!response.ok) throw new Error('the ROM did not load: ' + response.status);
        var rom = new Uint8Array(await response.arrayBuffer());
        st = new S(o.canvas, o.base + 'worker/stellerator.js', {
          gamma: 1,
          scalingMode: S.ScalingMode.qis,
          tvEmulation: S.TvEmulation.composite,
          phosphorLevel: 0.5,              // nothing to blend for scanlines; with flicker, and on the chart, it joins the two halves
          scanlineLevel: 0.2
        });
        // A 128K 3E cartridge cannot be told from its size, so the type is given.
        await st.run(rom, S.TvMode.ntsc, { cartridgeType: 'bankswitch_3E' });
        panel = st.getControlPanel();
        o.box.classList.add('on');
        [o.reset, o.select, o.diff, o.full].forEach(function (b) { if (b) b.disabled = false; });
        o.canvas.focus();
        window.addEventListener('resize', function () { st.isFullscreen() || st.resize(); });
        window.sv = st;
      } catch (e) {
        st = null;
        o.power.disabled = false;
        o.power.textContent = 'Power on';
        if (o.note) o.note.textContent = 'Could not start: ' + e.message + '. The page has to come from a web server, not from a file.';
      }
    }

    o.power.addEventListener('click', start);
    if (o.reset) o.reset.addEventListener('click', function () { hold(panel && panel.reset()); });
    if (o.select) o.select.addEventListener('click', function () { hold(panel && panel.select()); });
    if (o.diff) o.diff.addEventListener('click', function () {
      var sw = panel && panel.difficultyPlayer1 && panel.difficultyPlayer1();
      if (!sw) return;
      diffA = !diffA;
      sw.toggle(diffA);
      o.canvas.focus();
    });
    if (o.full) o.full.addEventListener('click', function () { st && st.toggleFullscreen(); });
    // The keys that play should not scroll the page while the screen has them.
    o.canvas.addEventListener('keydown', function (e) {
      if (st && [32, 37, 38, 39, 40].indexOf(e.keyCode) >= 0) e.preventDefault();
    });
    return { start: start };
  }

  window.CollateralPlayer = { mount: mount };
})();
