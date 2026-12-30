#!/usr/bin/env node
/**
 * Zaid Asim — Live Multi-Client WebSocket Relay Loopback Integration Test
 *
 * Tests tools/net_relay.js end-to-end with real RFC 6455 masked WebSocket clients
 * exchanging CRC16-CCITT binary "ZA" protocol frames matching src/net/mod_net.c.
 *
 * Zero external dependencies. Runs cleanly with: node tests/test_net_loopback.js
 */
'use strict';

const assert = require('assert');
const crypto = require('crypto');
const http = require('http');
const net = require('net');
const { server, rooms, parseWsFrame, MAX_FRAME_BYTES, MAX_PACKET_BYTES } = require('../tools/net_relay.js');

const WS_GUID = '258EAFA5-E914-47DA-95CA-C5AB0DC85B11';

/* Protocol constants matching src/net/mod_net.h */
const NET_MAGIC = 0x5A41;
const NET_PROTOCOL_VER = 1;
const NET_HEADER_BYTES = 8;
const NET_ROOM_CODE_LEN = 6;
const NET_PLAYER_INPUT_BYTES = 8;
const NET_PLAYER_STATE_BYTES = 12;

const MSG = {
  HELLO: 1,
  WELCOME: 2,
  INPUT_MUX: 3,
  SNAPSHOT: 4,
  WORLD_EVT: 5,
  PING: 6,
  PONG: 7,
  DISCONNECT: 8
};

let passedAssertions = 0;
function check(cond, label) {
  assert.ok(cond, label);
  passedAssertions++;
}
function checkEq(actual, expected, label) {
  assert.strictEqual(actual, expected, `${label} (got ${actual}, expected ${expected})`);
  passedAssertions++;
}

/* Exact CRC16-CCITT matching net_crc16() in src/net/mod_net.c */
function crc16Ccitt(buf, len = buf.length) {
  let crc = 0xFFFF;
  for (let i = 0; i < len; i++) {
    crc ^= (buf[i] << 8);
    for (let bit = 0; bit < 8; bit++) {
      if ((crc & 0x8000) !== 0) {
        crc = ((crc << 1) ^ 0x1021) & 0xFFFF;
      } else {
        crc = (crc << 1) & 0xFFFF;
      }
    }
  }
  return crc;
}

function finalizeHeader(buf, msgType, seq) {
  buf.writeUInt16LE(NET_MAGIC, 0);
  buf[2] = NET_PROTOCOL_VER;
  buf[3] = msgType;
  buf.writeUInt16LE(seq & 0xFFFF, 4);
  buf[6] = 0;
  buf[7] = 0;
  const crc = crc16Ccitt(buf, buf.length);
  buf.writeUInt16LE(crc, 6);
  return buf;
}

function validateAndDecodeHeader(buf) {
  if (buf.length < NET_HEADER_BYTES || buf.length > MAX_PACKET_BYTES) {
    return { ok: false, reason: 'length' };
  }
  const magic = buf.readUInt16LE(0);
  const version = buf[2];
  const msgType = buf[3];
  const seq = buf.readUInt16LE(4);
  const gotCrc = buf.readUInt16LE(6);
  if (magic !== NET_MAGIC) return { ok: false, reason: 'magic' };
  if (version !== NET_PROTOCOL_VER) return { ok: false, reason: 'version' };
  const tmp = Buffer.from(buf);
  tmp[6] = 0;
  tmp[7] = 0;
  const calcCrc = crc16Ccitt(tmp, tmp.length);
  if (gotCrc !== calcCrc) return { ok: false, reason: 'crc' };
  return { ok: true, magic, version, msgType, seq, crc16: gotCrc };
}

function encodeHello(seq, roomCode, localPlayers) {
  const buf = Buffer.alloc(NET_HEADER_BYTES + NET_ROOM_CODE_LEN + 2);
  for (let i = 0; i < NET_ROOM_CODE_LEN && i < roomCode.length; i++) {
    buf[NET_HEADER_BYTES + i] = roomCode.charCodeAt(i);
  }
  buf[NET_HEADER_BYTES + NET_ROOM_CODE_LEN] = localPlayers;
  buf[NET_HEADER_BYTES + NET_ROOM_CODE_LEN + 1] = 1;
  return finalizeHeader(buf, MSG.HELLO, seq);
}

function encodeWelcome(seq, peerId, dayNum, worldMin, floorNum) {
  const buf = Buffer.alloc(NET_HEADER_BYTES + 6);
  buf[NET_HEADER_BYTES] = peerId;
  buf.writeUInt16LE(dayNum, NET_HEADER_BYTES + 1);
  buf.writeUInt16LE(worldMin, NET_HEADER_BYTES + 3);
  buf[NET_HEADER_BYTES + 5] = floorNum;
  return finalizeHeader(buf, MSG.WELCOME, seq);
}

function encodeInputMux(seq, peerId, inputs) {
  const buf = Buffer.alloc(NET_HEADER_BYTES + 2 + inputs.length * NET_PLAYER_INPUT_BYTES);
  buf[NET_HEADER_BYTES] = peerId;
  buf[NET_HEADER_BYTES + 1] = inputs.length;
  for (let i = 0; i < inputs.length; i++) {
    const off = NET_HEADER_BYTES + 2 + i * NET_PLAYER_INPUT_BYTES;
    const inp = inputs[i];
    buf[off] = inp.localSlot;
    buf[off + 1] = inp.roomId;
    buf.writeUInt16LE(inp.padBits, off + 2);
    buf[off + 4] = inp.facingDir;
    buf[off + 5] = inp.flags;
    buf.writeUInt16LE(inp.clientTick16, off + 6);
  }
  return finalizeHeader(buf, MSG.INPUT_MUX, seq);
}

function encodeSnapshot(seq, dayNum, worldMin, floorNum, pvpActive, states) {
  const buf = Buffer.alloc(NET_HEADER_BYTES + 7 + states.length * NET_PLAYER_STATE_BYTES);
  buf.writeUInt16LE(dayNum, NET_HEADER_BYTES);
  buf.writeUInt16LE(worldMin, NET_HEADER_BYTES + 2);
  buf[NET_HEADER_BYTES + 4] = floorNum;
  buf[NET_HEADER_BYTES + 5] = pvpActive;
  buf[NET_HEADER_BYTES + 6] = states.length;
  for (let i = 0; i < states.length; i++) {
    const off = NET_HEADER_BYTES + 7 + i * NET_PLAYER_STATE_BYTES;
    const st = states[i];
    buf[off] = st.peerId;
    buf[off + 1] = st.localSlot;
    buf[off + 2] = st.roomId;
    buf[off + 3] = st.elevAndDir;
    buf.writeInt16LE(st.tileX, off + 4);
    buf.writeInt16LE(st.tileY, off + 6);
    buf[off + 8] = st.hp;
    buf[off + 9] = st.maxHp;
    buf[off + 10] = st.stepProgress;
    buf[off + 11] = st.animPhase;
  }
  return finalizeHeader(buf, MSG.SNAPSHOT, seq);
}

function encodePing(seq, stamp16, isPong) {
  const buf = Buffer.alloc(NET_HEADER_BYTES + 2);
  buf.writeUInt16LE(stamp16, NET_HEADER_BYTES);
  return finalizeHeader(buf, isPong ? MSG.PONG : MSG.PING, seq);
}

/* RFC 6455 masked client frame encoder (supports 126 and 127 headers for negative testing) */
function makeMaskedClientFrame(payload, opcode = 0x02, forceExtLen = null) {
  const len = payload.length;
  const mask = crypto.randomBytes(4);
  let header;
  if (forceExtLen === 127) {
    header = Buffer.alloc(10);
    header[0] = 0x80 | (opcode & 0x0f);
    header[1] = 0x80 | 127;
    header.writeUInt32BE(0, 2);
    header.writeUInt32BE(len, 6);
  } else if (len < 126) {
    header = Buffer.alloc(2);
    header[0] = 0x80 | (opcode & 0x0f);
    header[1] = 0x80 | len;
  } else if (len <= 65535) {
    header = Buffer.alloc(4);
    header[0] = 0x80 | (opcode & 0x0f);
    header[1] = 0x80 | 126;
    header.writeUInt16BE(len, 2);
  } else {
    throw new Error('Payload too big for test encoder');
  }
  const masked = Buffer.alloc(len);
  for (let i = 0; i < len; i++) masked[i] = payload[i] ^ mask[i & 3];
  return Buffer.concat([header, mask, masked]);
}

function createWsClient(port, room) {
  return new Promise((resolve, reject) => {
    const key = crypto.randomBytes(16).toString('base64');
    const expectedAccept = crypto.createHash('sha1').update(key + WS_GUID).digest('base64');
    const req = http.request({
      host: '127.0.0.1',
      port,
      path: `/?room=${encodeURIComponent(room)}`,
      headers: {
        Connection: 'Upgrade',
        Upgrade: 'websocket',
        'Sec-WebSocket-Key': key,
        'Sec-WebSocket-Version': '13'
      }
    });

    req.on('error', reject);
    req.on('upgrade', (res, socket, head) => {
      try {
        checkEq(res.statusCode, 101, `WS upgrade status for room ${room}`);
        checkEq(res.headers['sec-websocket-accept'], expectedAccept, `Sec-WebSocket-Accept for room ${room}`);
      } catch (err) {
        socket.destroy();
        reject(err);
        return;
      }

      const frames = [];
      const waiters = [];
      let closed = false;
      let closeWaiters = [];
      let rx = head && head.length ? Buffer.from(head) : Buffer.alloc(0);

      function pumpFrames(chunk) {
        if (chunk && chunk.length) rx = Buffer.concat([rx, chunk]);
        while (rx.length >= 2) {
          const f = parseWsFrame(rx);
          if (!f) break;
          if (f.error) {
            socket.destroy();
            return;
          }
          rx = rx.subarray(f.total);
          if (waiters.length > 0) {
            waiters.shift().resolve(f);
          } else {
            frames.push(f);
          }
        }
      }

      socket.on('data', pumpFrames);
      socket.on('close', () => {
        closed = true;
        while (waiters.length > 0) waiters.shift().reject(new Error('Socket closed'));
        while (closeWaiters.length > 0) closeWaiters.shift()();
      });
      socket.on('error', () => {});
      if (rx.length > 0) pumpFrames(null);

      resolve({
        socket,
        get frames() { return frames; },
        get closed() { return closed; },
        sendBinary(buf) {
          socket.write(makeMaskedClientFrame(buf, 0x02));
        },
        sendRaw(buf) {
          socket.write(buf);
        },
        sendPing(buf = Buffer.from('HI')) {
          socket.write(makeMaskedClientFrame(buf, 0x09));
        },
        nextFrame(timeoutMs = 2000) {
          if (frames.length > 0) return Promise.resolve(frames.shift());
          return new Promise((resNext, rejNext) => {
            const timer = setTimeout(() => {
              const idx = waiters.findIndex((w) => w.resolve === wrappedResolve);
              if (idx >= 0) waiters.splice(idx, 1);
              rejNext(new Error(`Timed out waiting for WS frame on room ${room}`));
            }, timeoutMs);
            const wrappedResolve = (f) => {
              clearTimeout(timer);
              resNext(f);
            };
            const wrappedReject = (err) => {
              clearTimeout(timer);
              rejNext(err);
            };
            waiters.push({ resolve: wrappedResolve, reject: wrappedReject });
          });
        },
        waitClose(timeoutMs = 2000) {
          if (closed) return Promise.resolve();
          return new Promise((resClose, rejClose) => {
            const timer = setTimeout(() => rejClose(new Error('Timed out waiting for socket close')), timeoutMs);
            closeWaiters.push(() => {
              clearTimeout(timer);
              resClose();
            });
          });
        },
        close() {
          if (closed || socket.destroyed) return Promise.resolve();
          socket.write(makeMaskedClientFrame(Buffer.alloc(0), 0x08));
          socket.end();
          return this.waitClose(1000).catch(() => {
            socket.destroy();
          });
        }
      });
    });

    req.end();
  });
}

function httpGet(port, path) {
  return new Promise((resolve, reject) => {
    http.get({ host: '127.0.0.1', port, path }, (res) => {
      let body = '';
      res.on('data', (c) => { body += c.toString('utf8'); });
      res.on('end', () => resolve({ status: res.statusCode, body }));
    }).on('error', reject);
  });
}

function sendInvalidUpgrade(port, rawRequest) {
  return new Promise((resolve, reject) => {
    const sock = net.createConnection({ host: '127.0.0.1', port }, () => {
      sock.write(rawRequest);
    });
    let data = '';
    sock.on('data', (c) => { data += c.toString('utf8'); });
    sock.on('close', () => resolve(data));
    sock.on('error', () => resolve(data));
    sock.setTimeout(1500, () => {
      sock.destroy();
      reject(new Error('Timed out waiting for invalid upgrade rejection'));
    });
  });
}

function delay(ms) {
  return new Promise((resolve) => setTimeout(resolve, ms));
}

async function run() {
  let port = 0;
  let clientA = null;
  let clientB = null;
  let clientC = null;
  let rogueD = null;
  let rogueE = null;

  try {
    await new Promise((resolve) => server.listen(0, '127.0.0.1', resolve));
    port = server.address().port;
    check(port > 0, `Relay bound to ephemeral port ${port}`);

    // 1. Health endpoint check
    const healthBefore = await httpGet(port, '/health');
    checkEq(healthBefore.status, 200, '/health status code');
    const hJson = JSON.parse(healthBefore.body);
    checkEq(hJson.ok, true, '/health ok flag');
    checkEq(hJson.game, 'Zaid Asim', '/health game title');
    checkEq(hJson.rooms, 0, '/health starts with 0 rooms');

    // 2. Connect Client A + Client B in ZASIM1, Client C in OTHER9
    clientA = await createWsClient(port, 'ZASIM1');
    clientB = await createWsClient(port, 'ZASIM1');
    clientC = await createWsClient(port, 'OTHER9');

    const healthLive = JSON.parse((await httpGet(port, '/health')).body);
    checkEq(healthLive.rooms, 2, '/health shows 2 active rooms');
    checkEq(healthLive.peers, 3, '/health shows 3 active peers');

    // 3. HELLO: Client A -> Client B
    const helloPkt = encodeHello(1, 'ZASIM1', 4);
    checkEq(helloPkt.length, 16, 'HELLO encoded length == 16 B');
    clientA.sendBinary(helloPkt);
    const rxHello = await clientB.nextFrame();
    checkEq(rxHello.opcode, 0x02, 'HELLO relayed as binary frame');
    checkEq(rxHello.payload[0], 0, 'HELLO peer tag == 0 (Client A)');
    const helloBody = rxHello.payload.subarray(1);
    check(helloBody.equals(helloPkt), 'HELLO bytes match verbatim');
    const helloHdr = validateAndDecodeHeader(helloBody);
    checkEq(helloHdr.ok, true, 'HELLO CRC16 valid');
    checkEq(helloHdr.msgType, MSG.HELLO, 'HELLO msg_type');
    checkEq(helloHdr.seq, 1, 'HELLO seq');
    checkEq(helloBody.subarray(8, 14).toString('ascii'), 'ZASIM1', 'HELLO room code');
    checkEq(helloBody[14], 4, 'HELLO local_players == 4');

    // 4. WELCOME: Client B -> Client A
    const welcomePkt = encodeWelcome(1, 0, 3, 720, 2);
    checkEq(welcomePkt.length, 14, 'WELCOME encoded length == 14 B');
    clientB.sendBinary(welcomePkt);
    const rxWelcome = await clientA.nextFrame();
    checkEq(rxWelcome.payload[0], 1, 'WELCOME peer tag == 1 (Client B)');
    const welcomeBody = rxWelcome.payload.subarray(1);
    check(welcomeBody.equals(welcomePkt), 'WELCOME bytes match verbatim');
    const welcomeHdr = validateAndDecodeHeader(welcomeBody);
    checkEq(welcomeHdr.ok, true, 'WELCOME CRC16 valid');
    checkEq(welcomeHdr.msgType, MSG.WELCOME, 'WELCOME msg_type');
    checkEq(welcomeBody.readUInt16LE(9), 3, 'WELCOME day_number == 3');
    checkEq(welcomeBody.readUInt16LE(11), 720, 'WELCOME world_minute == 720');
    checkEq(welcomeBody[13], 2, 'WELCOME floor_num == 2');

    // 5. 4P INPUT_MUX: Client A -> Client B
    const muxInputs = [
      { localSlot: 0, roomId: 0, padBits: 0x0011, facingDir: 0, flags: 1, clientTick16: 1200 },
      { localSlot: 1, roomId: 1, padBits: 0x0022, facingDir: 1, flags: 0, clientTick16: 1201 },
      { localSlot: 2, roomId: 2, padBits: 0x0104, facingDir: 2, flags: 2, clientTick16: 1202 },
      { localSlot: 3, roomId: 3, padBits: 0x0048, facingDir: 3, flags: 0, clientTick16: 1203 }
    ];
    const muxPkt = encodeInputMux(2, 0, muxInputs);
    checkEq(muxPkt.length, 42, '4P INPUT_MUX encoded length == 42 B');
    clientA.sendBinary(muxPkt);
    const rxMux = await clientB.nextFrame();
    checkEq(rxMux.payload[0], 0, 'INPUT_MUX peer tag == 0 (Client A)');
    const muxBody = rxMux.payload.subarray(1);
    check(muxBody.equals(muxPkt), '4P INPUT_MUX bytes match verbatim');
    const muxHdr = validateAndDecodeHeader(muxBody);
    checkEq(muxHdr.ok, true, '4P INPUT_MUX CRC16 valid');
    checkEq(muxHdr.msgType, MSG.INPUT_MUX, '4P INPUT_MUX msg_type');
    checkEq(muxBody[9], 4, '4P INPUT_MUX count == 4');
    checkEq(muxBody.readUInt16LE(10 + 2 * 8 + 2), 0x0104, '4P INPUT_MUX slot 2 pad_bits intact');

    // 6. SNAPSHOT: Client B -> Client A
    const snapStates = [
      { peerId: 0, localSlot: 0, roomId: 0, elevAndDir: 0x15, tileX: 12, tileY: 18, hp: 6, maxHp: 6, stepProgress: 120, animPhase: 48 },
      { peerId: 0, localSlot: 1, roomId: 0, elevAndDir: 0x09, tileX: 14, tileY: 19, hp: 5, maxHp: 6, stepProgress: 0, animPhase: 0 },
      { peerId: 1, localSlot: 0, roomId: 1, elevAndDir: 0x22, tileX: 8, tileY: 7, hp: 4, maxHp: 8, stepProgress: 60, animPhase: 96 },
      { peerId: 1, localSlot: 1, roomId: 2, elevAndDir: 0x0C, tileX: 30, tileY: 22, hp: 8, maxHp: 8, stepProgress: 20, animPhase: 16 }
    ];
    const snapPkt = encodeSnapshot(2, 3, 725, 2, 1, snapStates);
    checkEq(snapPkt.length, 63, '4P SNAPSHOT encoded length == 63 B');
    clientB.sendBinary(snapPkt);
    const rxSnap = await clientA.nextFrame();
    checkEq(rxSnap.payload[0], 1, 'SNAPSHOT peer tag == 1 (Client B)');
    const snapBody = rxSnap.payload.subarray(1);
    check(snapBody.equals(snapPkt), '4P SNAPSHOT bytes match verbatim');
    const snapHdr = validateAndDecodeHeader(snapBody);
    checkEq(snapHdr.ok, true, 'SNAPSHOT CRC16 valid');
    checkEq(snapHdr.msgType, MSG.SNAPSHOT, 'SNAPSHOT msg_type');
    checkEq(snapBody[13], 1, 'SNAPSHOT pvp_active == 1');
    checkEq(snapBody[14], 4, 'SNAPSHOT count == 4');
    checkEq(snapBody.readInt16LE(15 + 3 * 12 + 4), 30, 'SNAPSHOT state 3 tile_x == 30');

    // 7. ZA PING / PONG: Client A -> Client B -> Client A
    const pingPkt = encodePing(3, 0xBEEF, false);
    checkEq(pingPkt.length, 10, 'PING encoded length == 10 B');
    clientA.sendBinary(pingPkt);
    const rxPing = await clientB.nextFrame();
    checkEq(rxPing.payload[0], 0, 'PING peer tag == 0 (Client A)');
    const pingBody = rxPing.payload.subarray(1);
    check(pingBody.equals(pingPkt), 'PING bytes match verbatim');
    checkEq(validateAndDecodeHeader(pingBody).ok, true, 'PING CRC16 valid');
    checkEq(pingBody.readUInt16LE(8), 0xBEEF, 'PING stamp == 0xBEEF');

    const pongPkt = encodePing(3, 0xBEEF, true);
    clientB.sendBinary(pongPkt);
    const rxPong = await clientA.nextFrame();
    checkEq(rxPong.payload[0], 1, 'PONG peer tag == 1 (Client B)');
    const pongBody = rxPong.payload.subarray(1);
    check(pongBody.equals(pongPkt), 'PONG bytes match verbatim');
    checkEq(validateAndDecodeHeader(pongBody).ok, true, 'PONG CRC16 valid');
    checkEq(pongBody[3], MSG.PONG, 'PONG msg_type');

    // 8. WebSocket protocol Ping (0x09) -> Pong (0x0a)
    clientA.sendPing(Buffer.from('ZA_PING'));
    const rxWsPong = await clientA.nextFrame();
    checkEq(rxWsPong.opcode, 0x0a, 'WS control Pong opcode == 0x0a');
    checkEq(rxWsPong.payload.toString('ascii'), 'ZA_PING', 'WS control Pong payload echoed');

    // 9. Strict room isolation: Client C in OTHER9 must have received 0 frames
    await delay(100);
    checkEq(clientC.frames.length, 0, 'Client C in OTHER9 received 0 packets from ZASIM1');

    // Reverse isolation: Client C sends valid HELLO in OTHER9 -> A and B get 0 frames
    clientC.sendBinary(encodeHello(1, 'OTHER9', 1));
    await delay(80);
    checkEq(clientA.frames.length, 0, 'Client A in ZASIM1 received 0 packets from OTHER9');
    checkEq(clientB.frames.length, 0, 'Client B in ZASIM1 received 0 packets from OTHER9');

    // 10. Negative / hardening tests: bad magic, >128B ZA packet, >256B WS frame, len=127, bad HTTP upgrade
    rogueD = await createWsClient(port, 'ZASIM1');
    const badMagic = Buffer.from('DEADBEEF0102030405060708090A0B0C', 'hex');
    rogueD.sendBinary(badMagic);

    const oversizedZa = Buffer.alloc(160);
    oversizedZa.writeUInt16LE(NET_MAGIC, 0);
    oversizedZa[2] = NET_PROTOCOL_VER;
    oversizedZa[3] = MSG.SNAPSHOT;
    rogueD.sendBinary(oversizedZa);
    await delay(80);
    checkEq(clientA.frames.length, 0, 'Relay dropped non-ZA and >128B binary frames (Client A)');
    checkEq(clientB.frames.length, 0, 'Relay dropped non-ZA and >128B binary frames (Client B)');

    const oversizedWs = Buffer.alloc(MAX_FRAME_BYTES + 44, 0x41);
    rogueD.sendBinary(oversizedWs);
    await rogueD.waitClose(2000);
    check(rogueD.closed, 'Relay closed rogue socket sending >256B WS frame');

    rogueE = await createWsClient(port, 'ZASIM1');
    rogueE.sendRaw(makeMaskedClientFrame(Buffer.from('12345678'), 0x02, 127));
    await rogueE.waitClose(2000);
    check(rogueE.closed, 'Relay closed rogue socket sending 64-bit length (127) frame');

    const badHttp = await sendInvalidUpgrade(
      port,
      'GET /?room=ZASIM1 HTTP/1.1\r\nHost: 127.0.0.1\r\nUpgrade: websocket\r\nConnection: Upgrade\r\n\r\n'
    );
    check(badHttp.includes('400 Bad Request'), 'Relay rejected missing Sec-WebSocket-Key with 400');

    // 11. Confirm relay is still alive and healthy between A & B after malformed inputs
    const finalPing = encodePing(4, 0x1234, false);
    clientA.sendBinary(finalPing);
    const rxFinalPing = await clientB.nextFrame();
    check(rxFinalPing.payload.subarray(1).equals(finalPing), 'Post-attack PING survived cleanly');
    checkEq(validateAndDecodeHeader(rxFinalPing.payload.subarray(1)).ok, true, 'Post-attack PING CRC16 valid');

    // 12. Clean shutdown & verify room map empties completely
    await clientA.close();
    await clientB.close();
    await clientC.close();
    await delay(80);
    checkEq(rooms.size, 0, 'All rooms purged after clients disconnect');

    await new Promise((resolve) => server.close(resolve));
    console.log(`PASS: test_net_loopback.js (${passedAssertions} assertions passed)`);
    console.log('  Verified: HELLO(16B), WELCOME(14B), 4P INPUT_MUX(42B), 4P SNAPSHOT(63B), PING/PONG(10B), WS Ping/Pong');
    console.log('  Verified: Room isolation (ZASIM1 vs OTHER9 = 0 leaked frames)');
    console.log('  Verified: Hardening (bad magic drop, >128B drop, >256B close, len=127 close, bad upgrade 400, clean room purge)');
    process.exit(0);
  } catch (err) {
    console.error('FAIL: test_net_loopback.js:', err && err.stack ? err.stack : err);
    if (clientA) await clientA.close().catch(() => {});
    if (clientB) await clientB.close().catch(() => {});
    if (clientC) await clientC.close().catch(() => {});
    if (rogueD) rogueD.socket.destroy();
    if (rogueE) rogueE.socket.destroy();
    try { server.close(); } catch (_e) {}
    process.exit(1);
  }
}

run();
