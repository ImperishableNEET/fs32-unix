'use strict';

const assert = require('node:assert/strict');
const fs = require('node:fs');
const path = require('node:path');
const sdk = path.resolve(process.env.N32_STATION || path.join(__dirname, '../../field-station-32'), 'machine');
const { N32Machine, N32_FRAME_CYCLES } = require(path.join(sdk, 'n32-machine.js'));
const { N32Video } = require(path.join(sdk, 'n32-video.js'));
const context = { createImageData: (w, h) => ({ data: new Uint8ClampedArray(w * h * 4) }), putImageData() {} };
const canvas = { hidden: true, hasAttribute: () => false, getContext: () => context,
  ownerDocument: { createElement: () => ({ getContext: () => context }) } };
const video = new N32Video(canvas);
const image = fs.readFileSync(process.argv[2] || path.join(__dirname, 'local/FS32-Unix-V6-trace.n32'));
let output = '';
let peak = 0;
let total = 0;
const machine = new N32Machine({ monitor: fs.readFileSync(path.join(sdk, 'monitor.rom')),
  cart: image, devices: video,
  onDebug: char => { if (char !== '\r' && char !== '\x7f') output += char; },
  onFault: fault => assert.fail(JSON.stringify(fault))
});
assert.equal(machine.header.flags, 0);
assert.equal(machine.devLink, undefined);
assert.equal(N32_FRAME_CYCLES, 564480);

function advance(blanks) {
  for (let i = 0; i < blanks; i++) {
    machine.runFrame();
    const { activeCycles, idleCycles } = machine.lastFrame;
    assert.equal(activeCycles + idleCycles, N32_FRAME_CYCLES);
    assert.equal(machine.cpu.cop0[13] & 0x7c, 0, 'MIPS exception at vblank ' + machine.frame);
    peak = Math.max(peak, activeCycles);
    total += activeCycles;
  }
}

function waitFor(condition, limit, description) {
  for (let i = 0; i < limit && !condition(); i++) advance(1);
  assert(condition(), description + '\n' + output.slice(-1500));
}

const grid = ['qwertyuiop-', 'asdfghjkl.=', 'zxcvbnm /|>', '1234567890#'];
let row = 0;
let column = 0;
function press(key) {
  assert(video.setKey(key, true));
  advance(2);
  video.setKey(key, false);
  advance(2);
}
function type(text) {
  for (const char of text) {
    if (char === ' ') {
      press(' ');
      continue;
    }
    const targetRow = grid.findIndex(line => line.includes(char));
    assert.notEqual(targetRow, -1, char);
    const targetColumn = grid[targetRow].indexOf(char);
    while (row !== targetRow) {
      press('ArrowDown');
      row = (row + 1) % grid.length;
    }
    while (column !== targetColumn) {
      press('ArrowRight');
      column = (column + 1) % grid[0].length;
    }
    press('e');
  }
  press('Enter');
}
const prompt = /(?:^|\n)# ?$/;
waitFor(() => /@ ?$/.test(output), 2000, 'Expected RK bootstrap');
const loaderBlank = machine.frame;
type('unix');
waitFor(() => prompt.test(output), 10000, 'Expected Research Unix shell');
const shellBlank = machine.frame;

function command(text, expected) {
  const start = output.length;
  type(text);
  const submitted = machine.frame;
  waitFor(() => prompt.test(output.slice(start)), 3000, 'Expected shell prompt after ' + text);
  if (expected) assert.match(output.slice(start), expected);
  console.log({command: text, resultBlanks: machine.frame - submitted});
}
command('stty -lcase');
command('pwd', /\n\/\n/);
command('echo field | wc', /\n\s*1\s+1[^\S\n]*\n/);
command('echo fs32-ok > /tmp/probe');
command('cat /tmp/probe', /\nfs32-ok\n/);
assert.equal(machine.overruns, 0);
console.log({loaderBlank, shellBlank, totalBlanks: machine.frame, peakCycles: peak, meanCycles: total / machine.frame});
