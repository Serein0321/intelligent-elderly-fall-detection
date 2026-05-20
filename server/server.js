const express = require('express');
const fs = require('fs/promises');
const path = require('path');

const port = Number(process.env.PORT || 3001);
const defaultUploadDir = path.join(__dirname, 'uploads');

function createPaths(uploadDir) {
  return {
    uploadDir,
    latestImagePath: path.join(uploadDir, 'latest.jpg'),
    latestMetaPath: path.join(uploadDir, 'latest.json')
  };
}

async function ensureUploadDir(uploadDir) {
  await fs.mkdir(uploadDir, { recursive: true });
}

async function readLatestMeta(latestMetaPath) {
  try {
    const meta = await fs.readFile(latestMetaPath, 'utf8');
    return JSON.parse(meta);
  } catch (error) {
    return { available: false };
  }
}

function createApp(options = {}) {
  const paths = createPaths(options.uploadDir || defaultUploadDir);
  const app = express();

  app.use('/api/images/latest', express.raw({ type: 'image/jpeg', limit: '1mb' }));

  app.get('/health', (request, response) => {
    response.json({ ok: true });
  });

  app.post('/api/images/latest', async (request, response, next) => {
    try {
      if (!Buffer.isBuffer(request.body) || request.body.length === 0) {
        response.status(400).json({ error: 'JPEG body is required.' });
        return;
      }

      await ensureUploadDir(paths.uploadDir);
      await fs.writeFile(paths.latestImagePath, request.body);

      const meta = {
        available: true,
        uploadedAt: new Date().toISOString(),
        size: request.body.length
      };

      await fs.writeFile(paths.latestMetaPath, JSON.stringify(meta, null, 2));
      response.json(meta);
    } catch (error) {
      next(error);
    }
  });

  app.get('/api/images/latest', async (request, response) => {
    try {
      await fs.access(paths.latestImagePath);
      response.type('image/jpeg');
      response.sendFile(paths.latestImagePath);
    } catch (error) {
      response.status(404).json({ error: 'No image has been uploaded yet.' });
    }
  });

  app.get('/api/images/latest/meta', async (request, response) => {
    response.json(await readLatestMeta(paths.latestMetaPath));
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

  return app;
}

async function startServer() {
  await ensureUploadDir(defaultUploadDir);
  const app = createApp();

  app.listen(port, () => {
    console.log(`Image relay server listening on port ${port}`);
  });
}

if (require.main === module) {
  startServer().catch((error) => {
    console.error('Failed to start server:', error);
    process.exit(1);
  });
}

module.exports = {
  createApp,
  createPaths,
  defaultUploadDir,
  ensureUploadDir,
  readLatestMeta,
  startServer
};