// Project backup and restore (BACKUP reads the pack + saved-state area back, RESTORE writes them) against the real C device code, over a lossy link.
const fs = require('fs'), path = require('path'), cp = require('child_process'); const LF = {}; for (const f of ['codec', 'proto', 'pack']) Object.assign(LF, require('../src/' + f + '.js'));
const root = path.join(__dirname, '..', '..'), img = new Uint8Array(fs.readFileSync(path.join(root, 'out/demo.lfp')));
function device() {
  const proc = cp.spawn(path.join(root, 'core/dev_server')), lines = []; let waiter = null, buf = '';
  proc.stdout.on('data', d => { buf += d; let i; while ((i = buf.indexOf('\n')) >= 0) { const l = buf.slice(0, i); buf = buf.slice(i + 1); if (waiter) { const w = waiter; waiter = null; w(l); } else lines.push(l); } });
  const ask = line => new Promise(res => { if (lines.length) return res(lines.shift()); waiter = res; proc.stdin.write(line + '\n'); });
  return { ask, kill: () => proc.kill() };
}
const hex = u8 => Buffer.from(u8).toString('hex'), unhex = s => new Uint8Array(Buffer.from(s, 'hex'));
function lossy(dev, loss, seed) {
  let x = seed; const rnd = () => (x = (x * 1664525 + 1013904223) >>> 0) / 4294967296; const replies = []; let chain = Promise.resolve();
  return { send(m) { chain = chain.then(async () => { if (rnd() * 100 < loss) return; const r = await dev.ask(hex(m)); if (r && rnd() * 100 >= loss) replies.push(unhex(r)); }); },
    async receive(ms) { await chain; return replies.length ? replies.shift() : null; }, drain() { replies.length = 0; } };
}
(async () => {
  let bad = 0; const eq = (a, b) => Buffer.compare(Buffer.from(a), Buffer.from(b)) === 0;
  for (const loss of [0, 5, 10]) for (const seed of [1, 2, 3]) {
    const dev = device(), up = new LF.proto.Uploader(lossy(dev, loss, seed), { pacingMs: 0, replyTimeoutMs: 20 });
    await up.send(img);
    const tail = new Uint8Array(8192).map((_, i) => (i * 13 + seed) & 255); await up.writeTail(tail);
    const pack = await up.readPack(), back = await up.readTail();
    const file = LF.proto.projectBuild(pack, back), proj = LF.proto.projectParse(file);
    // "wipe" a device, restore the project file into it, reboot, read everything again
    dev.kill(); const dev2 = device(), up2 = new LF.proto.Uploader(lossy(dev2, loss, seed + 10), { pacingMs: 0, replyTimeoutMs: 20 });
    await up2.send(proj.pack); await up2.writeTail(proj.tail); await dev2.ask('reboot');
    const pack2 = await up2.readPack(), tail2 = await up2.readTail(); dev2.kill();
    const ok = eq(pack, img) && eq(back, tail) && eq(pack2, img) && eq(tail2, tail); if (!ok) bad++;
    console.log((ok ? 'PASS  ' : 'FAIL  ') + 'loss ' + loss + '% seed ' + seed + ': backup ' + file.length + ' bytes, restored into a fresh device, identical after reboot');
  }
  try { LF.proto.projectParse(new Uint8Array(100)); bad++; console.log('FAIL  a wrong file is refused'); } catch (e) { console.log('PASS  a wrong file is refused: ' + e.message); }
  console.log(bad ? 'FAILED ' + bad : 'ALL PASSED'); process.exit(bad ? 1 : 0);
})();
