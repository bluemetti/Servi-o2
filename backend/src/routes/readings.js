const express = require('express');
const router = express.Router();
const { writeReading } = require('../config/influxdb');

/**
 * POST /api/readings
 * Receive sensor data from ESP32 and store in InfluxDB
 * 
 * Expected JSON body:
 * {
 *   "nivel": 75,      // 0-100 (%)
 *   "temp": 24.5,     // temperature in Celsius
 *   "umd": 55,        // 0-100 (%)
 *   "lux": 680,       // 0-4095
 *   "prs": 1,         // 0 or 1
 *   "ts": "2025-09-02T14:35:00Z" // ISO timestamp (optional)
 * }
 */
router.post('/', async (req, res) => {
  try {
    const { nivel, temp, umd, lux, prs, ts } = req.body;

    // Validate required fields
    if (nivel === undefined || temp === undefined || umd === undefined || 
        lux === undefined || prs === undefined) {
      return res.status(400).json({
        error: 'Missing required fields',
        required: ['nivel', 'temp', 'umd', 'lux', 'prs'],
        received: Object.keys(req.body)
      });
    }

    // Validate ranges
    if (nivel < 0 || nivel > 100) {
      return res.status(400).json({ error: 'nivel must be between 0 and 100' });
    }
    if (umd < 0 || umd > 100) {
      return res.status(400).json({ error: 'umd must be between 0 and 100' });
    }
    if (lux < 0 || lux > 4095) {
      return res.status(400).json({ error: 'lux must be between 0 and 4095' });
    }
    if (prs !== 0 && prs !== 1) {
      return res.status(400).json({ error: 'prs must be 0 or 1' });
    }

    // Write to InfluxDB
    await writeReading({ nivel, temp, umd, lux, prs, ts });

    // Log reception
    console.log(`📥 Received: nivel=${nivel}% temp=${temp}°C umd=${umd}% lux=${lux} prs=${prs}`);

    res.status(201).json({
      message: 'Reading stored successfully',
      data: { nivel, temp, umd, lux, prs, ts: ts || new Date().toISOString() }
    });

  } catch (error) {
    console.error('Error processing reading:', error);
    res.status(500).json({
      error: 'Failed to store reading',
      details: error.message
    });
  }
});

/**
 * GET /api/readings
 * Health check for readings endpoint
 */
router.get('/', (req, res) => {
  res.json({
    message: 'Readings endpoint is active',
    usage: 'POST to this endpoint with sensor data JSON'
  });
});

module.exports = router;
