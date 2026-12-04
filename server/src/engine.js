// C motorunu (disksim) çalıştırır ve sonucunu döndürür.
// Burada hiçbir disk zamanlama hesabı yapılmaz, sadece motor çağrılır.

const { execFile } = require('child_process');
const path = require('path');

const ENGINE_FILE = process.platform === 'win32' ? 'disksim.exe' : 'disksim';
const DEFAULT_ENGINE = process.env.DISKSIM_PATH ||
  path.join(__dirname, '..', '..', 'engine', 'bin', ENGINE_FILE);

const TIMEOUT_MS = 5000;
const MAX_OUTPUT = 4 * 1024 * 1024; // 1000 istekli ALL çıktısı yaklaşık 780 KB

class EngineError extends Error {
  constructor(httpStatus, code, message) {
    super(message);
    this.httpStatus = httpStatus;
    this.code = code;
  }
}

// Doğrulanmış girdiyi motorun argüman dizisine çevirir
function buildArgs(input, algorithm) {
  return [
    '--algo', algorithm,
    '--min', String(input.min),
    '--max', String(input.max),
    '--head', String(input.head),
    '--dir', input.direction,
    '--requests', input.requests.join(',')
  ];
}

// options: testlerde sahte motor kullanmak için command / prefixArgs / timeout
function runEngine(args, options = {}) {
  const command = options.command || DEFAULT_ENGINE;
  const allArgs = (options.prefixArgs || []).concat(args);
  const execOptions = {
    timeout: options.timeout || TIMEOUT_MS,
    maxBuffer: MAX_OUTPUT,
    windowsHide: true,
    encoding: 'utf8'
  };

  return new Promise((resolve, reject) => {
    // execFile shell kullanmaz: argümanlar olduğu gibi programa gider,
    // kullanıcı girdisi komut olarak yorumlanamaz
    execFile(command, allArgs, execOptions, (err, stdout) => {
      if (err && err.code === 'ENOENT') {
        return reject(new EngineError(500, 'ENGINE_NOT_FOUND',
          'Simülasyon motoru bulunamadı. Önce engine klasöründe derleyin.'));
      }
      if (err && err.code === 'ERR_CHILD_PROCESS_STDIO_MAXBUFFER') {
        return reject(new EngineError(502, 'ENGINE_OUTPUT_TOO_LARGE', 'Motor çıktısı çok büyük.'));
      }
      if (err && err.killed) {
        return reject(new EngineError(504, 'ENGINE_TIMEOUT', 'Simülasyon motoru zamanında yanıt vermedi.'));
      }

      const exitCode = err ? err.code : 0;

      let data;
      try {
        data = JSON.parse(stdout);
      } catch (e) {
        return reject(new EngineError(502, 'ENGINE_BAD_OUTPUT',
          `Motor geçersiz çıktı üretti (çıkış kodu: ${exitCode}).`));
      }

      if (exitCode === 0 && data.status === 'ok') {
        return resolve(data);
      }
      if (exitCode === 1) {
        return reject(new EngineError(400, 'INVALID_INPUT', data.message || 'Geçersiz girdi.'));
      }
      if (exitCode === 2) {
        return reject(new EngineError(500, 'OUT_OF_MEMORY', 'Motorda bellek yetersiz.'));
      }
      if (exitCode === 3) {
        return reject(new EngineError(500, 'ENGINE_INTERNAL_ERROR', 'Motorda dahili hata oluştu.'));
      }
      reject(new EngineError(502, 'ENGINE_CRASHED',
        `Motor beklenmeyen şekilde sonlandı (çıkış kodu: ${exitCode}).`));
    });
  });
}

module.exports = { runEngine, buildArgs, EngineError, DEFAULT_ENGINE };
