const express = require('express');

const algorithmInfo = require('./algorithm-info');
const { runEngine, buildArgs, EngineError } = require('./engine');
const { validateInput, ALGORITHMS } = require('./validation');

function validationFailed(res, errors) {
  return res.status(400).json({
    status: 'error',
    code: 'VALIDATION_ERROR',
    message: errors[0],
    errors
  });
}

// Motorun cevabı beklediğimiz şekilde mi? (sayısı doğru results dizisi)
function checkResults(data, expectedCount) {
  if (!Array.isArray(data.results) || data.results.length !== expectedCount) {
    throw new EngineError(502, 'ENGINE_BAD_OUTPUT', 'Motor beklenmeyen bir sonuç döndürdü.');
  }
}

function createRouter(engineOptions) {
  const router = express.Router();

  router.get('/algorithms', (req, res) => {
    res.json({ status: 'ok', algorithms: algorithmInfo });
  });

  // Tek algoritma
  router.post('/simulate', async (req, res) => {
    const { errors, value } = validateInput(req.body, true);
    if (errors.length > 0) {
      return validationFailed(res, errors);
    }

    const data = await runEngine(buildArgs(value, value.algorithm), engineOptions);
    checkResults(data, 1);
    res.json({ status: 'ok', input: data.input, result: data.results[0] });
  });

  // Altı algoritma aynı girdiyle
  router.post('/compare', async (req, res) => {
    const { errors, value } = validateInput(req.body, false);
    if (errors.length > 0) {
      return validationFailed(res, errors);
    }

    const data = await runEngine(buildArgs(value, 'ALL'), engineOptions);
    checkResults(data, ALGORITHMS.length);
    res.json({ status: 'ok', input: data.input, results: data.results });
  });

  return router;
}

module.exports = { createRouter };
