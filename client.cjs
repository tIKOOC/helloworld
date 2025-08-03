// client.js - Fixed WebSocket Server
const WebSocket = require("ws");
const express = require("express");
const path = require("path");

const app = express();
const PORT = 8080;

// Serve browser client files
app.use(express.static(path.join(__dirname, "public")));

// Add CORS headers for WebSocket
app.use((req, res, next) => {
  res.header('Access-Control-Allow-Origin', '*');
  res.header('Access-Control-Allow-Headers', 'Origin, X-Requested-With, Content-Type, Accept');
  next();
});

const server = app.listen(PORT, () => {
  console.log(`🌐 Server running on http://localhost:${PORT}`);
  console.log(`📁 Serving files from: ${path.join(__dirname, "public")}`);
});

const wss = new WebSocket.Server({ server });

let browserClient = null;
let esp32Client = null;
let audioDataCount = 0;

wss.on("connection", (ws, req) => {
  const url = req.url;
  console.log(`🔗 New connection from: ${req.socket.remoteAddress} → ${url}`);

  if (url === "/browser") {
    console.log("🧠 Browser client connected");
    browserClient = ws;
    
    ws.on("close", () => {
      console.log("🧠 Browser client disconnected");
      browserClient = null;
    });

  } else if (url === "/esp32" || url === "/") {
    console.log("🎙️ ESP32 client connected");
    esp32Client = ws;
    
    ws.on("message", (audioData) => {
      audioDataCount++;
      
      // Forward audio to browser if connected
      if (browserClient && browserClient.readyState === WebSocket.OPEN) {
        browserClient.send(audioData);
        
        // Debug info every 100 audio packets
        if (audioDataCount % 100 === 0) {
          console.log(`📊 Relayed ${audioDataCount} audio packets (${audioData.length} bytes each)`);
        }
      } else {
        // Log if browser is not connected
        if (audioDataCount % 200 === 0) {
          console.log("⚠️ Receiving audio from ESP32, but no browser connected");
        }
      }
    });

    ws.on("close", () => {
      console.log("🎙️ ESP32 client disconnected");
      esp32Client = null;
    });

    ws.on("error", (error) => {
      console.error("🚨 ESP32 WebSocket error:", error);
    });
  }

  // Handle connection errors
  ws.on("error", (error) => {
    console.error("🚨 WebSocket error:", error);
  });
});

// Graceful shutdown
process.on('SIGINT', () => {
  console.log('\n🛑 Shutting down server...');
  wss.close(() => {
    server.close(() => {
      console.log('✅ Server shut down gracefully');
      process.exit(0);
    });
  });
});