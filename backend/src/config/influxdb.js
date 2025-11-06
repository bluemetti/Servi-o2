const { InfluxDB, Point } = require('@influxdata/influxdb-client');

const url = process.env.INFLUX_URL;
const token = process.env.INFLUX_TOKEN;
const org = process.env.INFLUX_ORG;
const bucket = process.env.INFLUX_BUCKET;

if (!url || !token || !org || !bucket) {
  console.error('❌ Missing InfluxDB configuration. Check your .env file!');
  process.exit(1);
}

const influxDB = new InfluxDB({ url, token });
const writeApi = influxDB.getWriteApi(org, bucket);
writeApi.useDefaultTags({ location: 'factory_floor' });

/**
 * Write sensor reading to InfluxDB
 * @param {Object} data - Sensor data { nivel, temp, umd, lux, prs, ts }
 * @returns {Promise<void>}
 */
async function writeReading(data) {
  try {
    const point = new Point('sensor_reading')
      .floatField('nivel', parseFloat(data.nivel))
      .floatField('temperatura', parseFloat(data.temp))
      .floatField('umidade', parseFloat(data.umd))
      .intField('luminosidade', parseInt(data.lux))
      .intField('presenca', parseInt(data.prs))
      .timestamp(data.ts ? new Date(data.ts) : new Date());

    writeApi.writePoint(point);
    await writeApi.flush();
    
    console.log(`✅ Data written to InfluxDB: nivel=${data.nivel}% temp=${data.temp}°C`);
  } catch (error) {
    console.error('❌ Error writing to InfluxDB:', error);
    throw error;
  }
}

/**
 * Close InfluxDB connection
 */
async function close() {
  try {
    await writeApi.close();
    console.log('InfluxDB connection closed');
  } catch (error) {
    console.error('Error closing InfluxDB:', error);
  }
}

// Handle graceful shutdown
process.on('SIGINT', async () => {
  console.log('\n🛑 Shutting down gracefully...');
  await close();
  process.exit(0);
});

module.exports = {
  writeReading,
  close
};
