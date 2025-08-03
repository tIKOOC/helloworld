const WebSocket = require('ws');

const wss = new WebSocket.Server({ port: 8765 });
let browserClient = null;

wss.on('connection', (ws, req) => {
  const ip = req.socket.remoteAddress;
  console.log(`[+] Client connected from ${ip}`);

  ws.on('message', (data, isBinary) => {
    // Nếu trình duyệt kết nối thì lưu lại
    if (!isBinary && data.toString() === 'browser') {
      browserClient = ws;
      console.log('[📺] Browser client registered');
      return;
    }

    // Relay: Gửi raw PCM từ ESP32 đến browser
    if (browserClient && browserClient.readyState === WebSocket.OPEN) {
      browserClient.send(data);
    }
  });

  ws.on('close', () => {
    if (ws === browserClient) browserClient = null;
    console.log('[-] Client disconnected');
  });
});