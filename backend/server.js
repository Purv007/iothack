const express = require('express');
const http = require('http');
const { Server } = require('socket.io');
const cors = require('cors');

const app = express();
const server = http.createServer(app);
const io = new Server(server, {
  cors: {
    origin: '*',
    methods: ['GET', 'POST']
  }
});

app.use(cors());
app.use(express.json());

// Store the latest data internally
let latestData = {
  temperature: 0,
  humidity: 0,
  mq135: 0,
  mq9: 0,
  flame: 0,
  force: 0,
  vibration: 0,
  weight: 0,
  status: "SAFE",
  source: "simulation" // or hardware
};

// ESP32 or Postman can POST data here
app.post('/api/data', (req, res) => {
  const data = req.body;
  if (!data) {
    return res.status(400).json({ error: 'No data provided' });
  }

  // Update latest data and broadcast via WebSocket
  latestData = { ...latestData, ...data };
  
  // Tag as simulation since this system gets data from Wokwi simulation
  latestData.source = "simulation";

  io.emit('sensor_data', latestData);
  res.status(200).json({ message: 'Data received', latestData });
});

// Allow user to view the data in the browser natively
app.get('/api/data', (req, res) => {
  res.status(200).json(latestData);
});

// Serve basic route
app.get('/', (req, res) => {
  res.send('Smart Grain Spoilage System Backend is running.');
});

// WebSocket connection
io.on('connection', (socket) => {
  console.log(`Client connected: ${socket.id}`);
  
  // Send latest data on first connection
  socket.emit('sensor_data', latestData);

  socket.on('disconnect', () => {
    console.log(`Client disconnected: ${socket.id}`);
  });
});

const PORT = 4000;
server.listen(PORT, () => {
  console.log(`Backend server listening on port ${PORT}`);
  console.log(`Provide HTTP POST payload to http://localhost:${PORT}/api/data`);
});
