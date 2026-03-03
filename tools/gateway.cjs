#!/usr/bin/env node
/**
 * gateway.cjs — Minimal Node.js serial bridge for ESP32 BSV gateway
 *
 * Usage: node gateway.cjs /dev/ttyUSB0 [baudRate]
 *
 * Commands:
 *   sign <hex_sighash>  — ask ESP32 to sign
 *   pubkey              — get pubkey
 *   address             — get address
 *   broadcast <hex_tx>  — broadcast raw tx via WhatsOnChain API
 *   quit                — exit
 */

const { SerialPort } = require('serialport');
const { ReadlineParser } = require('@serialport/parser-readline');
const readline = require('readline');
const https = require('https');

const portPath = process.argv[2] || '/dev/ttyUSB0';
const baudRate = parseInt(process.argv[3]) || 115200;

console.log(`Connecting to ${portPath} @ ${baudRate}...`);

const port = new SerialPort({ path: portPath, baudRate });
const parser = port.pipe(new ReadlineParser({ delimiter: '\n' }));

parser.on('data', (line) => {
  try {
    const json = JSON.parse(line.trim());
    console.log('ESP32:', JSON.stringify(json, null, 2));
  } catch {
    console.log('ESP32:', line.trim());
  }
});

port.on('error', (err) => {
  console.error('Serial error:', err.message);
  process.exit(1);
});

const rl = readline.createInterface({ input: process.stdin, output: process.stdout, prompt: '> ' });

port.on('open', () => {
  console.log('Connected. Commands: sign <hash>, pubkey, address, broadcast <rawtx>, quit');
  rl.prompt();
});

rl.on('line', (line) => {
  const cmd = line.trim();
  if (!cmd) { rl.prompt(); return; }

  if (cmd === 'quit') {
    port.close();
    process.exit(0);
  }

  if (cmd.startsWith('broadcast ')) {
    const rawTx = cmd.slice(10).trim();
    broadcastTx(rawTx);
    rl.prompt();
    return;
  }

  // Send command to ESP32
  const espCmd = cmd.startsWith('sign ')
    ? 'SIGN ' + cmd.slice(5).trim()
    : cmd.toUpperCase();

  port.write(espCmd + '\n');
  rl.prompt();
});

function broadcastTx(hexTx) {
  const data = JSON.stringify({ txhex: hexTx });
  const options = {
    hostname: 'api.whatsonchain.com',
    path: '/v1/bsv/main/tx/raw',
    method: 'POST',
    headers: { 'Content-Type': 'application/json', 'Content-Length': data.length }
  };

  const req = https.request(options, (res) => {
    let body = '';
    res.on('data', (chunk) => body += chunk);
    res.on('end', () => {
      try {
        console.log('WoC:', JSON.parse(body));
      } catch {
        console.log('WoC:', body);
      }
    });
  });
  req.on('error', (e) => console.error('Broadcast error:', e.message));
  req.write(data);
  req.end();
}
