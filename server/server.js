const { createApp } = require('./src/app');

const PORT = Number(process.env.PORT) || 3000;

createApp().listen(PORT, '127.0.0.1', () => {
  console.log(`Disk Scheduling Simulator: http://localhost:${PORT}`);
});
