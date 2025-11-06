const express = require('express');
const cors = require('cors');
const morgan = require('morgan');
require('dotenv').config();

const readingsRouter = require('./routes/readings');

const app = express();
const PORT = process.env.PORT || 3000;

// Middleware
app.use(cors({
  origin: process.env.CORS_ORIGINS === '*' ? '*' : process.env.CORS_ORIGINS.split(',')
}));
app.use(morgan('combined'));
app.use(express.json());

// Health check
app.get('/health', (req, res) => {
  res.json({ status: 'ok', timestamp: new Date().toISOString() });
});

// Routes
app.use('/api/readings', readingsRouter);

// 404 handler
app.use((req, res) => {
  res.status(404).json({ error: 'Endpoint not found' });
});

// Error handler
app.use((err, req, res, next) => {
  console.error('Error:', err);
  res.status(err.status || 500).json({
    error: err.message || 'Internal server error'
  });
});

// Start server
app.listen(PORT, () => {
  console.log(`🚀 Backend API running on port ${PORT}`);
  console.log(`📊 InfluxDB: ${process.env.INFLUX_URL}`);
  console.log(`📦 Bucket: ${process.env.INFLUX_BUCKET}`);
  console.log(`🏢 Org: ${process.env.INFLUX_ORG}`);
});

module.exports = app;
