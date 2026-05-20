const assert = require('node:assert/strict');
const fs = require('node:fs/promises');
const http = require('node:http');
const os = require('node:os');
const path = require('node:path');
const { afterEach, beforeEach, test } = require('node:test');

const { createApp } = require('../server');

let server;
let baseUrl;
let uploadDir;

async function startTestServer() {
  uploadDir = await fs.mkdtemp(path.join(os.tmpdir(), 'fall-detection-server-'));
  const app = createApp({ uploadDir });

  server = http.createServer(app);
  await new Promise((resolve) => server.listen(0, '127.0.0.1', resolve));

  const address = server.address();
  baseUrl = `http://127.0.0.1:${address.port}`;
}

async function stopTestServer() {
  if (server) {
    await new Promise((resolve, reject) => {
      server.close((error) => error ? reject(error) : resolve());
    });
    server = null;
  }

  if (uploadDir) {
    await fs.rm(uploadDir, { recursive: true, force: true });
    uploadDir = null;
  }
}

beforeEach(startTestServer);
afterEach(stopTestServer);

test('health endpoint reports service is online', async () => {
  const response = await fetch(`${baseUrl}/health`);
  const body = await response.json();

  assert.equal(response.status, 200);
  assert.deepEqual(body, { ok: true });
});

test('latest image endpoints report empty state before upload', async () => {
  const imageResponse = await fetch(`${baseUrl}/api/images/latest`);
  const metaResponse = await fetch(`${baseUrl}/api/images/latest/meta`);
  const meta = await metaResponse.json();

  assert.equal(imageResponse.status, 404);
  assert.equal(metaResponse.status, 200);
  assert.deepEqual(meta, { available: false });
});

test('jpeg upload updates metadata and can be downloaded unchanged', async () => {
  const jpegBytes = Buffer.from([0xff, 0xd8, 0xff, 0xdb, 0x00, 0x43, 0xff, 0xd9]);

  const uploadResponse = await fetch(`${baseUrl}/api/images/latest`, {
    method: 'POST',
    headers: { 'Content-Type': 'image/jpeg' },
    body: jpegBytes
  });
  const uploadMeta = await uploadResponse.json();

  assert.equal(uploadResponse.status, 200);
  assert.equal(uploadMeta.available, true);
  assert.equal(uploadMeta.size, jpegBytes.length);
  assert.match(uploadMeta.uploadedAt, /^\d{4}-\d{2}-\d{2}T/);

  const metaResponse = await fetch(`${baseUrl}/api/images/latest/meta`);
  const storedMeta = await metaResponse.json();
  assert.deepEqual(storedMeta, uploadMeta);

  const imageResponse = await fetch(`${baseUrl}/api/images/latest`);
  const downloaded = Buffer.from(await imageResponse.arrayBuffer());

  assert.equal(imageResponse.status, 200);
  assert.equal(imageResponse.headers.get('content-type'), 'image/jpeg');
  assert.deepEqual(downloaded, jpegBytes);
});