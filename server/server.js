const express = require('express');
const fs = require('fs/promises');
const path = require('path');

const app = express();
const port = Number(process.env.PORT || 3001);
const uploadDir = path.join(__dirname, 'uploads');
const latestImagePath = path.join(uploadDir, 'latest.jpg');
const latestMetaPath = path.join(uploadDir, 'latest.json');

app.use('/api/images/latest', express.raw({ type: 'image/jpeg', limit: '1mb' }));

async function ensureUploadDir() {
  await fs.mkdir(uploadDir, { recursive: true });
}

async function readLatestMeta() {
  try {
    const meta = await fs.readFile(latestMetaPath, 'utf8');
    return JSON.parse(meta);
  } catch (error) {
    return { available: false };
  }
}

app.get('/health', (request, response) => {
  response.json({ ok: true });
});

app.post('/api/images/latest', async (request, response, next) => {
  try {
    if (!Buffer.isBuffer(request.body) || request.body.length === 0) {
      response.status(400).json({ error: 'JPEG body is required.' });
      return;
    }

    await ensureUploadDir();
    await fs.writeFile(latestImagePath, request.body);

    const meta = {
      available: true,
      uploadedAt: new Date().toISOString(),
      size: request.body.length
    };

    await fs.writeFile(latestMetaPath, JSON.stringify(meta, null, 2));
    response.json(meta);
  } catch (error) {
    next(error);
  }
});

app.get('/api/images/latest', async (request, response, next) => {
  try {
    await fs.access(latestImagePath);
    response.type('image/jpeg');
    response.sendFile(latestImagePath);
  } catch (error) {
    response.status(404).json({ error: 'No image has been uploaded yet.' });
  }
});

app.get('/api/images/latest/meta', async (request, response) => {
  response.json(await readLatestMeta());
});

app.use((error, request, response, next) => {
  if (error.type === 'entity.too.large') {
    response.status(413).json({ error: 'Image is larger than 1MB.' });
    return;
  }

  if (error.type === 'entity.parse.failed') {
    response.status(400).json({ error: 'Invalid image body.' });
    return;
  }

  console.error(error);
  response.status(500).json({ error: 'Internal server error.' });
});

ensureUploadDir()
  .then(() => {
    app.listen(port, () => {
      console.log(`Image relay server listening on port ${port}`);
    });
  })
  .catch((error) => {
    console.error('Failed to start server:', error);
    process.exit(1);
  });