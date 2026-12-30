#!/usr/bin/env node
/**
 * Zaid Asim — Lightweight Room-Code WebSocket Relay (Zero external deps!)
 * Supports browser + PC + LAN crossplay rooms using pure Node.js http/crypto.
 * Usage: node tools/net_relay.js [port=8765]
 * Note: Forwards compact 12-128 B binary CRC16 frames between peers sharing a room code.
 */
'use strict';

const http = require('http');
const crypto = require('crypto');

const PORT = Number(process.argv[2] || process.env.PORT || 8765);
const MAX_FRAME_BYTES = 256;
const MAX_PEERS_PER_ROOM = 16;
const WS_GUID = '258EAFA5-E914-47DA-95CA-C5AB0DC85B11';

const rooms = new Map(); // roomCode -> Map(peerId -> socket)

function makeWsFrame(payload, opcode = 0x02) {
  const len = payload.length;
  let header;
  if (len < 126) {
    header = Buffer.alloc(2);
    header[0] = 0x80 | opcode;
    header[1] = len;
  } else {
    header = Buffer.alloc(4);
    header[0] = 0x80 | opcode;
    header[1] = 126;
    header.writeUInt16BE(len, 2);
  }
  return Buffer.concat([header, payload]);
}

function parseWsFrame(buf) {
  if (buf.length < 2) return null;
  const opcode = buf[0] & 0x0f;
  const masked = (buf[1] & 0x80) !== 0;
  let len = buf[1] & 0x7f;
  let off = 2;
  if (len === 126) {
    if (buf.length < 4) return null;
    len = buf.readUInt16BE(2);
    off = 4;
  } else if (len === 127) {
    return { error: true };
  }
  if (len > MAX_FRAME_BYTES) return { error: true };
  const maskLen = masked ? 4 : 0;
  if (buf.length < off + maskLen + len) return null;
  const out = Buffer.alloc(len);
  if (masked) {
    const mask = buf.subarray(off, off + 4);
    off += 4;
    for (let i = 0; i < len; i++) out[i] = buf[off + i] ^ mask[i & 3];
  } else {
    buf.copy(out, 0, off, off + len);
  }
  return { opcode, payload: out, total: off + len };
}

function getRoom(code) {
  let r = rooms.get(code);
  if (!r) {
    r = new Map();
    rooms.set(code, r);
  }
  return r;
}

const server = http.createServer((req, res) => {
  if (req.url === '/health') {
    res.writeHead(200, { 'Content-Type': 'application/json' });
    res.end(JSON.stringify({ ok: true, game: 'Zaid Asim', rooms: rooms.size }));
    return;
  }
  res.writeHead(200, { 'Content-Type': 'text/plain' });
  res.end('Zaid Asim WebSocket Relay\n');
});

server.on('upgrade', (req, socket) => {
  const key = req.headers['sec-websocket-key'];
  if (!key) {
    socket.destroy();
    return;
  }
  const url = new URL(req.url || '/', 'http://localhost');
  const rawCode = (url.searchParams.get('room') || 'ZASIM1').toUpperCase().replace(/[^A-Z0-9]/g, '');
  const roomCode = rawCode.slice(0, 6) || 'ZASIM1';
  const room = getRoom(roomCode);
  if (room.size >= MAX_PEERS_PER_ROOM) {
    socket.end('HTTP/1.1 503 Service Unavailable\r\n\r\n');
    return;
  }
  let peerId = 0;
  while (room.has(peerId) && peerId < MAX_PEERS_PER_ROOM) peerId++;
  room.set(peerId, socket);

  const accept = crypto.createHash('sha1').update(key + WS_GUID).digest('base64');
  socket.write(
    'HTTP/1.1 101 Switching Protocols\r\n' +
    'Upgrade: websocket\r\n' +
    'Connection: Upgrade\r\n' +
    `Sec-WebSocket-Accept: ${accept}\r\n\r\n`
  );

  let rx = Buffer.alloc(0);
  socket.on('data', (chunk) => {
    rx = Buffer.concat([rx, chunk]);
    if (rx.length > 4096) {
      socket.destroy();
      return;
    }
    while (rx.length >= 2) {
      const f = parseWsFrame(rx);
      if (!f) break;
      if (f.error) {
        socket.destroy();
        return;
      }
      rx = rx.subarray(f.total);
      if (f.opcode === 0x08) {
        socket.end();
        return;
      }
      if (f.opcode === 0x09) {
        socket.write(makeWsFrame(f.payload, 0x0a));
        continue;
      }
      if (f.opcode === 0x02 && f.payload.length >= 8) {
        const tagged = Buffer.concat([Buffer.from([peerId]), f.payload]);
        const outFrame = makeWsFrame(tagged, 0x02);
        for (const [id, peer] of room.entries()) {
          if (id !== peerId && !peer.destroyed) peer.write(outFrame);
        }
      }
    }
  });

  const cleanup = () => {
    room.delete(peerId);
    if (room.size === 0) rooms.delete(roomCode);
  };
  socket.on('close', cleanup);
  socket.on('error', cleanup);
});

if (require.main === module) {
  server.listen(PORT, () => {
    console.log(`Zaid Asim Relay listening on ws://0.0.0.0:${PORT}/?room=ZASIM1`);
  });
}

module.exports = { makeWsFrame, parseWsFrame, server };
