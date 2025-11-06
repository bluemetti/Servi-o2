# Serviço2 Backend API

API Node.js/Express para receber dados dos sensores ESP32 e armazenar no InfluxDB.

## 📋 Arquitetura

```
ESP32 Receptor → HTTP POST → Backend API → InfluxDB → Grafana
```

## 🚀 Como Rodar

### 1. Instalar dependências

```bash
cd backend
npm install
```

### 2. Configurar variáveis de ambiente

Copie o arquivo `.env.example` para `.env` e preencha com suas credenciais:

```bash
cp .env.example .env
```

Edite `.env` com suas configurações:

```env
INFLUX_URL=http://localhost:8086
INFLUX_TOKEN=your-super-secret-token-here
INFLUX_ORG=servio2
INFLUX_BUCKET=sensor_data
PORT=3000
```

**Como obter o token do InfluxDB:**
1. Acesse http://localhost:8086
2. Login com suas credenciais
3. Vá em "Data" → "API Tokens"
4. Copie o token ou crie um novo com permissões de escrita no bucket

### 3. Iniciar o servidor

**Modo produção:**
```bash
npm start
```

**Modo desenvolvimento (com auto-reload):**
```bash
npm run dev
```

O servidor estará rodando em `http://localhost:3000`

## 📡 Endpoints

### POST /api/readings

Recebe dados dos sensores do ESP32.

**Request Body (JSON):**
```json
{
  "nivel": 75,
  "temp": 24.5,
  "umd": 55,
  "lux": 680,
  "prs": 1,
  "ts": "2025-09-02T14:35:00Z"
}
```

**Campos:**
- `nivel` (number, 0-100): Nível do tanque de tinta (%)
- `temp` (number): Temperatura (°C)
- `umd` (number, 0-100): Umidade relativa (%)
- `lux` (number, 0-4095): Luminosidade
- `prs` (number, 0 ou 1): Presença detectada
- `ts` (string, opcional): Timestamp ISO 8601

**Response 201:**
```json
{
  "message": "Reading stored successfully",
  "data": { ... }
}
```

**Response 400 (erro de validação):**
```json
{
  "error": "Missing required fields",
  "required": ["nivel", "temp", "umd", "lux", "prs"],
  "received": [...]
}
```

### GET /health

Health check do servidor.

**Response 200:**
```json
{
  "status": "ok",
  "timestamp": "2025-11-06T10:30:00.000Z"
}
```

## 🧪 Testando a API

### Com curl

```bash
# Health check
curl http://localhost:3000/health

# Enviar leitura
curl -X POST http://localhost:3000/api/readings \
  -H "Content-Type: application/json" \
  -d '{
    "nivel": 75,
    "temp": 24.5,
    "umd": 55,
    "lux": 680,
    "prs": 1,
    "ts": "2025-11-06T10:30:00Z"
  }'
```

### Com Postman ou Insomnia

1. Crie uma requisição POST para `http://localhost:3000/api/readings`
2. Adicione header `Content-Type: application/json`
3. No body, cole o JSON de exemplo acima
4. Envie e verifique a resposta 201

## 📊 Verificando dados no InfluxDB

### Via UI Web

1. Acesse http://localhost:8086
2. Vá em "Data Explorer"
3. Selecione o bucket `sensor_data`
4. Execute query:
   ```flux
   from(bucket: "sensor_data")
     |> range(start: -1h)
     |> filter(fn: (r) => r["_measurement"] == "sensor_reading")
   ```

### Via Flux CLI

```bash
influx query '
  from(bucket: "sensor_data")
    |> range(start: -1h)
    |> filter(fn: (r) => r["_measurement"] == "sensor_reading")
' --org servio2 --token YOUR_TOKEN
```

## 🐛 Troubleshooting

### Erro: "Missing InfluxDB configuration"

- Verifique se o arquivo `.env` existe e está preenchido corretamente
- Certifique-se de que todas as variáveis estão definidas (INFLUX_URL, INFLUX_TOKEN, etc.)

### Erro: "Failed to store reading"

- Verifique se o InfluxDB está rodando: `docker ps | grep influxdb`
- Teste a conexão: `curl http://localhost:8086/health`
- Verifique se o token tem permissões de escrita no bucket

### ESP32 não consegue enviar dados

- Confirme que o backend está acessível na rede local
- Use o IP da máquina (não `localhost`) no `config.h` do ESP32
- Exemplo: `http://192.168.1.100:3000` (descubra seu IP com `ifconfig` ou `ipconfig`)
- Desabilite firewall temporariamente para testar

## 📁 Estrutura do Projeto

```
backend/
├── src/
│   ├── config/
│   │   └── influxdb.js      # Cliente InfluxDB
│   ├── routes/
│   │   └── readings.js      # Rotas de leituras
│   └── index.js             # Servidor principal
├── .env.example             # Template de variáveis
├── .gitignore
├── package.json
└── README.md
```

## 🔒 Segurança

- **NUNCA** commite o arquivo `.env` com credenciais reais
- Use tokens específicos com permissões mínimas necessárias
- Em produção, configure CORS para permitir apenas origens confiáveis
- Use HTTPS em produção

## 📚 Dependências

- **express**: Framework web
- **@influxdata/influxdb-client**: Cliente oficial do InfluxDB
- **dotenv**: Gerenciamento de variáveis de ambiente
- **cors**: Cross-Origin Resource Sharing
- **morgan**: Logger HTTP
- **nodemon** (dev): Auto-reload durante desenvolvimento

## 🔗 Próximos Passos

1. Configure o InfluxDB (ver `../docker-compose.yml`)
2. Configure o Grafana para visualizar os dados
3. Configure o ESP32 receptor para enviar para este backend
4. Monitore logs em tempo real: `npm run dev`
