# InfluxDB Setup Guide

Guia completo para configurar o InfluxDB para o projeto Serviço2.

## 🚀 Início Rápido (Docker Compose)

O InfluxDB já está configurado no `docker-compose.yml` com valores padrão. Basta iniciar:

```bash
docker-compose up -d influxdb
```

**Credenciais padrão (definidas no docker-compose.yml):**
- URL: `http://localhost:8086`
- Username: `admin`
- Password: `adminpassword123`
- Organization: `servio2`
- Bucket: `sensor_data`
- Token: `my-super-secret-auth-token`
- Retenção: 30 dias

⚠️ **IMPORTANTE**: Em produção, altere essas credenciais no `docker-compose.yml` antes de subir!

## 📋 Verificar Status

```bash
# Verificar se container está rodando
docker ps | grep influxdb

# Verificar logs
docker logs servio2-influxdb

# Health check
curl http://localhost:8086/health
```

## 🌐 Acessar UI Web

1. Abra o navegador em: http://localhost:8086
2. Faça login com:
   - Username: `admin`
   - Password: `adminpassword123`

## 🔑 Configuração Manual (Opcional)

Se preferir configurar manualmente ao invés de usar as variáveis do Docker:

### 1. Primeira Vez (Setup Wizard)

Ao acessar http://localhost:8086 pela primeira vez:

1. Clique em "Get Started"
2. Preencha:
   - Username: `admin`
   - Password: (sua senha segura)
   - Confirm Password: (repita a senha)
   - Initial Organization Name: `servio2`
   - Initial Bucket Name: `sensor_data`
3. Clique em "Continue"
4. O token será gerado automaticamente - **COPIE E SALVE!**

### 2. Criar Bucket Manualmente

Se já configurou mas precisa criar novo bucket:

1. Acesse http://localhost:8086
2. Login
3. Sidebar esquerda → "Load Data" → "Buckets"
4. Clique em "Create Bucket"
5. Preencha:
   - Name: `sensor_data`
   - Retention Policy: `30 days` (ou conforme necessário)
6. Clique em "Create"

### 3. Gerar Token de API

1. Sidebar esquerda → "Load Data" → "API Tokens"
2. Clique em "Generate API Token"
3. Selecione "Read/Write Token"
4. Selecione:
   - Read: `sensor_data`
   - Write: `sensor_data`
5. Clique em "Generate"
6. **COPIE O TOKEN** - não pode ser visualizado novamente!

Exemplo de token:
```
xyzABC123def456GHI789jklMNO012pqrSTU345vwx==
```

## 🔧 Configurar Backend

Após obter o token, configure o backend:

1. Copie `.env.example` para `.env`:
   ```bash
   cd backend
   cp .env.example .env
   ```

2. Edite `.env`:
   ```env
   INFLUX_URL=http://localhost:8086
   INFLUX_TOKEN=seu-token-copiado-aqui
   INFLUX_ORG=servio2
   INFLUX_BUCKET=sensor_data
   ```

3. Reinicie o backend:
   ```bash
   npm start
   ```

## 📊 Testar Escrita

### Via curl

```bash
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

### Via InfluxDB UI

1. Acesse http://localhost:8086
2. Sidebar esquerda → "Data Explorer"
3. Selecione bucket: `sensor_data`
4. Monte query:
   ```flux
   from(bucket: "sensor_data")
     |> range(start: -1h)
     |> filter(fn: (r) => r["_measurement"] == "sensor_reading")
   ```
5. Clique em "Submit" (ou Ctrl+Enter)
6. Verifique se dados aparecem na tabela

## 🔍 Queries Úteis

### Ver todas as leituras da última hora

```flux
from(bucket: "sensor_data")
  |> range(start: -1h)
  |> filter(fn: (r) => r["_measurement"] == "sensor_reading")
```

### Último valor de nível do tanque

```flux
from(bucket: "sensor_data")
  |> range(start: -5m)
  |> filter(fn: (r) => r["_measurement"] == "sensor_reading")
  |> filter(fn: (r) => r["_field"] == "nivel")
  |> last()
```

### Média de temperatura por minuto

```flux
from(bucket: "sensor_data")
  |> range(start: -1h)
  |> filter(fn: (r) => r["_measurement"] == "sensor_reading")
  |> filter(fn: (r) => r["_field"] == "temperatura")
  |> aggregateWindow(every: 1m, fn: mean, createEmpty: false)
```

### Detectar quando presença foi ativada

```flux
from(bucket: "sensor_data")
  |> range(start: -1h)
  |> filter(fn: (r) => r["_measurement"] == "sensor_reading")
  |> filter(fn: (r) => r["_field"] == "presenca")
  |> filter(fn: (r) => r["_value"] == 1)
```

## 🗑️ Limpeza de Dados

### Deletar bucket

```bash
# Via CLI (precisa do token)
influx bucket delete \
  --name sensor_data \
  --org servio2 \
  --token YOUR_TOKEN
```

Ou via UI:
1. Load Data → Buckets
2. Clique no ícone de lixeira ao lado do bucket
3. Confirme

### Limpar dados antigos manualmente

Via UI:
1. Data Explorer
2. Query para selecionar dados
3. Clique em "Delete Data"
4. Selecione range de tempo
5. Confirme

## 🔒 Segurança

### Produção

1. **Altere as credenciais padrão!**
2. Use tokens com permissões mínimas necessárias
3. Configure firewall para expor apenas em rede interna
4. Use HTTPS com TLS
5. Backups regulares:
   ```bash
   docker exec servio2-influxdb \
     influx backup /backup/$(date +%Y%m%d) \
     --token YOUR_TOKEN
   ```

### Rotacionar Token

1. Gere novo token na UI
2. Atualize `.env` do backend
3. Reinicie backend
4. Delete token antigo (API Tokens → Delete)

## 🐛 Troubleshooting

### "Connection refused" no backend

- Verifique se InfluxDB está rodando: `docker ps | grep influxdb`
- Teste health: `curl http://localhost:8086/health`
- Verifique logs: `docker logs servio2-influxdb`

### "Unauthorized" no backend

- Token incorreto ou expirado
- Verifique se token tem permissões de escrita no bucket
- Gere novo token e atualize `.env`

### Dados não aparecem no Grafana

- Verifique se dados estão no InfluxDB (via Data Explorer)
- Confirme que datasource está configurado corretamente
- Verifique nome do bucket na query do Grafana
- Tente range de tempo maior (ex: last 24h ao invés de 1h)

### Disco cheio

- Verifique tamanho dos volumes: `docker system df -v`
- Ajuste retention policy do bucket (ex: 7 dias ao invés de 30)
- Limpe dados antigos manualmente
- Configure downsampling para dados históricos

## 📁 Estrutura de Dados

**Measurement:** `sensor_reading`

**Fields:**
- `nivel` (float): 0-100%
- `temperatura` (float): °C
- `umidade` (float): 0-100%
- `luminosidade` (integer): 0-4095
- `presenca` (integer): 0 ou 1

**Tags (opcionais, configuráveis):**
- `location`: "factory_floor" (definido no backend)

**Timestamp:** Automático (UTC) ou fornecido pelo ESP32

## 🔄 Backup e Restore

### Backup

```bash
# Backup completo
docker exec servio2-influxdb \
  influx backup /tmp/backup \
  --token YOUR_TOKEN

# Copiar do container
docker cp servio2-influxdb:/tmp/backup ./influxdb_backup_$(date +%Y%m%d)
```

### Restore

```bash
# Copiar para container
docker cp ./influxdb_backup servio2-influxdb:/tmp/restore

# Restaurar
docker exec servio2-influxdb \
  influx restore /tmp/restore \
  --token YOUR_TOKEN
```

## 📚 Recursos Adicionais

- [Documentação oficial InfluxDB 2.x](https://docs.influxdata.com/influxdb/v2/)
- [Flux query language](https://docs.influxdata.com/flux/v0/)
- [API reference](https://docs.influxdata.com/influxdb/v2/api/)

---

✅ **Setup completo!** Seu InfluxDB está pronto para receber dados dos ESP32s.
