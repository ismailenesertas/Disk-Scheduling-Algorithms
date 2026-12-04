const express = require('express');
const path = require('path');

const { createRouter } = require('./routes');
const { EngineError } = require('./engine');

function errorHandler(err, req, res, next) {
  if (err instanceof EngineError) {
    return res.status(err.httpStatus).json({ status: 'error', code: err.code, message: err.message });
  }
  if (err.type === 'entity.parse.failed') {
    return res.status(400).json({ status: 'error', code: 'INVALID_JSON', message: 'İstek gövdesi geçerli JSON değil.' });
  }
  if (err.type === 'entity.too.large') {
    return res.status(413).json({ status: 'error', code: 'PAYLOAD_TOO_LARGE', message: 'İstek gövdesi çok büyük.' });
  }
  console.error(err);
  res.status(500).json({ status: 'error', code: 'INTERNAL_ERROR', message: 'Sunucu hatası.' });
}

// options.engine: testlerde motor ayarlarını değiştirmek için
function createApp(options = {}) {
  const app = express();
  app.disable('x-powered-by');

  app.use(express.json({ limit: '100kb' }));
  app.use('/api', createRouter(options.engine));

  // tanımsız API adresleri
  app.use('/api', (req, res) => {
    res.status(404).json({ status: 'error', code: 'NOT_FOUND', message: 'Böyle bir API adresi yok.' });
  });

  // frontend dosyaları
  app.use(express.static(path.join(__dirname, '..', '..', 'public')));

  app.use(errorHandler);
  return app;
}

module.exports = { createApp };
