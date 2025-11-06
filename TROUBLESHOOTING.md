# 🔧 TROUBLESHOOTING - Serviço2

Guia completo de solução de problemas para o sistema de monitoramento ESP32.

## 📑 Índice

1. [ESP32 Transmissor](#esp32-transmissor)
2. [ESP32 Receptor](#esp32-receptor)
3. [Backend API](#backend-api)
4. [InfluxDB](#influxdb)
5. [Grafana](#grafana)
6. [Rede e Conectividade](#rede-e-conectividade)

---

## ESP32 Transmissor

### ❌ ESP-NOW: TX Failed

**Sintoma:** Serial Monitor mostra "TX: Failed"

**Causas e Soluções:**

1. **MAC do receptor incorreto**
   - Verifique o MAC no código: `uint8_t receiverMAC[]`
   - Para descobrir o MAC do receptor, rode qualquer sketch que imprima `WiFi.macAddress()`
   - Formato correto: `{0x24, 0x0A, 0xC4, 0x12, 0x34, 0x56}`

2. **Receptor não está ligado ou não inicializou ESP-NOW**
   - Confirme que o receptor está energizado
   - Verifique logs do receptor: deve mostrar "ESP-NOW initialized"

3. **Distância muito grande**
   - ESP-NOW funciona melhor até ~20m em linha de visão
   - Evite obstáculos metálicos ou muitas paredes

4. **Interferência WiFi**
   - Tente mudar o canal WiFi do roteador
   - ESP-NOW funciona no mesmo canal do WiFi

**Teste:**
```cpp
// No setup(), adicione:
Serial.print("Transmitter MAC: ");
Serial.println(WiFi.macAddress());

// Confirme que ambos ESP32s estão no mesmo canal
```

### ❌ Sensor DHT22 retorna NaN

**Sintoma:** Serial mostra `temp=0.0 umd=0`

**Soluções:**

1. **Conexões soltas**
   - Verifique DATA, VCC (3.3V), GND
   - DHT22 precisa de pull-up 10kΩ entre DATA e VCC (alguns módulos já têm)

2. **GPIO incorreto**
   - Confirme `#define DHT_PIN 4` no código
   - Teste outro GPIO se problema persistir

3. **Aguardar estabilização**
   - DHT22 precisa de ~2s entre leituras
   - Nosso intervalo de 5s é suficiente

**Teste:**
```cpp
// Adicione no loop antes de readSensors():
Serial.println("Tentando ler DHT22...");
float h = dht.readHumidity();
float t = dht.readTemperature();
Serial.printf("Raw: H=%.1f T=%.1f\n", h, t);
```

### ❌ Ultrassônico sempre retorna -1 ou 0

**Sintoma:** `nivel` sempre 0%

**Soluções:**

1. **Conexões TRIG/ECHO**
   - TRIG → GPIO 5
   - ECHO → GPIO 18
   - Não inverta os pinos!

2. **Alimentação insuficiente**
   - HC-SR04 precisa de 5V no VCC (não 3.3V)
   - Use regulador 5V ou pino VIN do ESP32

3. **Timeout ou superfície inadequada**
   - Superfície deve ser plana e perpendicular
   - Evite espuma, tecido ou superfícies absorventes
   - Range: 2cm a 400cm

**Teste:**
```cpp
// No loop(), adicione:
float dist = readUltrasonic();
Serial.printf("Distancia: %.2f cm\n", dist);
delay(1000);
```

### ❌ PIR sempre 0 (nunca detecta presença)

**Soluções:**

1. **Alimentação**
   - A maioria dos PIR precisa de 5V (não 3.3V)
   - Verifique datasheet do seu módulo

2. **Calibração inicial**
   - PIR precisa de 30-60s após ligar para calibrar
   - Não movimente nada durante esse tempo

3. **Jumpers do módulo**
   - Alguns PIR têm jumpers para "repeatable" vs "non-repeatable"
   - Ajuste potenciômetros de sensibilidade e delay

**Teste:**
```cpp
// Loop simples:
void loop() {
  int pir = digitalRead(PIR_PIN);
  Serial.printf("PIR: %d\n", pir);
  delay(500);
}
```

---

## ESP32 Receptor

### ❌ WiFi connection failed

**Sintoma:** "WiFi connection failed!" no Serial Monitor

**Soluções:**

1. **Credenciais incorretas em config.h**
   ```cpp
   #define WIFI_SSID "SEU_WIFI"  // Verifique maiúsculas/minúsculas
   #define WIFI_PASSWORD "sua_senha"  // Sem espaços extras
   ```

2. **WiFi 5GHz não suportado**
   - ESP32 só conecta em 2.4GHz
   - Configure seu roteador para 2.4GHz ou use rede separada

3. **Sinal fraco**
   - Aproxime ESP32 do roteador
   - Use antena externa se disponível

**Teste:**
```cpp
// Adicione no setup() após WiFi.begin():
while (WiFi.status() != WL_CONNECTED) {
  delay(500);
  Serial.print(".");
  Serial.print(" Status: ");
  Serial.println(WiFi.status());  // Mostra código de erro
}
```

**Códigos de status WiFi:**
- `0` WL_IDLE_STATUS - iniciando
- `3` WL_CONNECTED - conectado ✅
- `4` WL_CONNECT_FAILED - senha errada ou SSID não encontrado
- `6` WL_DISCONNECTED - desconectado

### ❌ HTTP POST error ou timeout

**Sintoma:** "HTTP POST error: connection refused"

**Soluções:**

1. **Backend não está rodando**
   ```bash
   # Verifique se está rodando
   curl http://192.168.1.100:3000/health
   
   # Inicie o backend
   cd backend
   npm start
   ```

2. **URL incorreta no config.h**
   ```cpp
   // ❌ Errado (não use localhost no ESP32!)
   #define BACKEND_URL "http://localhost:3000"
   
   // ✅ Correto (use IP da máquina)
   #define BACKEND_URL "http://192.168.1.100:3000"
   ```
   
   Descubra seu IP:
   ```bash
   # Linux/Mac
   ifconfig | grep inet
   
   # Windows
   ipconfig | findstr IPv4
   ```

3. **Firewall bloqueando**
   - Desabilite firewall temporariamente para testar
   - Ou adicione regra para porta 3000

4. **Backend em Docker com porta errada**
   - No docker-compose, backend expõe porta 3001:3000
   - Use: `http://SEU_IP:3001/api/readings`

**Teste:**
```bash
# Do computador, teste o endpoint:
curl -X POST http://192.168.1.100:3000/api/readings \
  -H "Content-Type: application/json" \
  -d '{"nivel":75,"temp":24.5,"umd":55,"lux":680,"prs":1}'
```

### ❌ Display SSD1306 não funciona

**Sintoma:** "SSD1306 allocation failed"

**Soluções:**

1. **Endereço I2C incorreto**
   - Padrão é `0x3C`, mas alguns usam `0x3D`
   - Teste ambos:
   ```cpp
   if(!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
     if(!display.begin(SSD1306_SWITCHCAPVCC, 0x3D)) {
       Serial.println("SSD1306 failed");
     }
   }
   ```

2. **Conexões I2C**
   - SDA → GPIO 21 (padrão ESP32)
   - SCL → GPIO 22 (padrão ESP32)
   - VCC → 3.3V ou 5V (depende do módulo)
   - GND → GND

3. **Scanner I2C**
   - Use sketch de scanner I2C para detectar dispositivos
   - Disponível em: File → Examples → Wire → i2c_scanner

---

## Backend API

### ❌ Error: Missing InfluxDB configuration

**Sintoma:** Backend não inicia, mostra erro de configuração

**Soluções:**

1. **Arquivo .env não existe**
   ```bash
   cd backend
   cp .env.example .env
   # Edite .env com suas credenciais
   ```

2. **Variáveis vazias no .env**
   ```env
   # ❌ Errado
   INFLUX_TOKEN=
   
   # ✅ Correto
   INFLUX_TOKEN=my-super-secret-auth-token
   ```

3. **Sintaxe incorreta no .env**
   - Sem espaços ao redor do `=`
   - Sem aspas (exceto se forem parte do valor)

**Verificação:**
```bash
node -e "require('dotenv').config(); console.log(process.env.INFLUX_TOKEN)"
```

### ❌ Failed to store reading - Unauthorized

**Sintoma:** HTTP POST retorna 500, logs mostram "Unauthorized"

**Soluções:**

1. **Token inválido ou expirado**
   - Gere novo token no InfluxDB UI
   - Data → API Tokens → Generate
   - Atualize `.env` com novo token

2. **Token sem permissões**
   - Token precisa de permissão de **escrita** no bucket `sensor_data`
   - Recrie token com permissões corretas

**Teste:**
```bash
# Teste conexão com InfluxDB
curl -v http://localhost:8086/api/v2/buckets \
  -H "Authorization: Token YOUR_TOKEN"
```

---

## InfluxDB

### ❌ Connection refused (porta 8086)

**Sintoma:** Backend não consegue conectar ao InfluxDB

**Soluções:**

1. **Container não está rodando**
   ```bash
   docker ps | grep influxdb
   # Se não aparecer:
   docker-compose up -d influxdb
   ```

2. **Porta já em uso**
   ```bash
   # Verificar o que está na porta 8086
   lsof -i :8086
   
   # Alterar porta no docker-compose.yml se necessário
   ports:
     - "8087:8086"  # Usa 8087 externamente
   ```

3. **URL incorreta no .env**
   ```env
   # Backend rodando no host
   INFLUX_URL=http://localhost:8086
   
   # Backend rodando no Docker
   INFLUX_URL=http://influxdb:8086
   ```

**Teste:**
```bash
curl http://localhost:8086/health
# Deve retornar: {"name":"influxdb","message":"ready for queries and writes","status":"pass"}
```

### ❌ Bucket not found

**Sintoma:** Dados não são gravados, erro "bucket not found"

**Soluções:**

1. **Bucket não foi criado**
   - Acesse http://localhost:8086
   - Load Data → Buckets → Create Bucket
   - Nome: `sensor_data`

2. **Nome do bucket errado no .env**
   ```env
   # Deve ser exatamente igual ao criado no InfluxDB
   INFLUX_BUCKET=sensor_data
   ```

**Verificar buckets existentes:**
```bash
curl http://localhost:8086/api/v2/buckets \
  -H "Authorization: Token YOUR_TOKEN" | jq '.buckets[].name'
```

---

## Grafana

### ❌ Grafana não abre (localhost:3000)

**Soluções:**

1. **Container não está rodando**
   ```bash
   docker ps | grep grafana
   docker-compose up -d grafana
   ```

2. **Porta 3000 já em uso**
   - Backend também usa 3000
   - docker-compose.yml já mapeia Grafana para 3000 e backend para 3001
   - Acesse: http://localhost:3000 (Grafana) e http://localhost:3001 (backend)

### ❌ No data in dashboard

**Sintoma:** Dashboard carrega mas gráficos vazios

**Soluções:**

1. **Sem dados no InfluxDB**
   - Verifique no InfluxDB UI: Data Explorer
   - Execute query manualmente
   - Envie dados de teste via curl (ver seção Backend)

2. **Time range incorreto**
   - Dashboard está configurado para "Last 1 hour"
   - Se dados são mais antigos, ajuste o range: canto superior direito

3. **Datasource não configurado**
   - Settings (engrenagem) → Data Sources
   - Deve ter "InfluxDB_Servio2"
   - Teste conexão (botão "Save & Test")

4. **Query Flux incorreta**
   - Abra painel → Edit
   - Execute query manualmente no Data Explorer do InfluxDB para validar

**Teste manual no Grafana:**
```flux
from(bucket: "sensor_data")
  |> range(start: -24h)  // Últimas 24h
  |> filter(fn: (r) => r["_measurement"] == "sensor_reading")
  |> filter(fn: (r) => r["_field"] == "nivel")
```

### ❌ Datasource error: Unauthorized

**Soluções:**

1. **Token incorreto no provisioning**
   - Edite `grafana/provisioning/datasources/influxdb.yml`
   - Atualizar `secureJsonData.token`
   - Reinicie Grafana: `docker-compose restart grafana`

2. **Reconfigurar datasource manualmente**
   - Settings → Data Sources → InfluxDB_Servio2
   - Flux query language
   - URL: `http://influxdb:8086`
   - Organization: `servio2`
   - Token: (copie do InfluxDB UI)
   - Save & Test

---

## Rede e Conectividade

### ❌ ESP32s não se comunicam via ESP-NOW

**Checklist:**

- [ ] Ambos ESP32s ligados e com código carregado
- [ ] MAC do receptor está correto no transmissor
- [ ] "ESP-NOW initialized" aparece no Serial Monitor de ambos
- [ ] Distância < 20m sem muitos obstáculos
- [ ] Ambos no mesmo canal WiFi (ESP-NOW herda canal do WiFi)

**Forçar mesmo canal:**
```cpp
// No receptor (após WiFi.begin):
WiFi.begin(SSID, PASSWORD);
while (WiFi.status() != WL_CONNECTED) delay(500);
int channel = WiFi.channel();
Serial.printf("WiFi channel: %d\n", channel);

// No transmissor (em esp_now_peer_info_t):
peerInfo.channel = 1;  // Use o mesmo canal descoberto
```

### ❌ ESP32 e backend em redes diferentes

**Sintoma:** ESP32 conecta no WiFi mas HTTP POST falha

**Solução:**

- ESP32 e servidor backend precisam estar na **mesma rede local**
- Ou configurar port forwarding no roteador
- Teste ping do ESP32 para o servidor (adicione código de ping se necessário)

### ❌ Docker containers não se comunicam

**Sintoma:** Backend não alcança InfluxDB

**Solução:**

- Containers precisam estar na mesma network do Docker
- docker-compose.yml já define `servio2-network`
- Use nomes de serviço como hostname: `http://influxdb:8086` (não `localhost`)

**Teste:**
```bash
# Entre no container do backend
docker exec -it servio2-backend sh

# Teste conexão
wget -O- http://influxdb:8086/health
# ou
ping influxdb
```

---

## 🆘 Ainda com problemas?

### Logs úteis

```bash
# Backend
docker logs servio2-backend -f

# InfluxDB
docker logs servio2-influxdb -f

# Grafana
docker logs servio2-grafana -f

# Ver todos
docker-compose logs -f
```

### Reset completo

```bash
# Parar tudo
docker-compose down

# Remover volumes (CUIDADO: apaga dados!)
docker volume rm servio2_influxdb-data servio2_grafana-data

# Subir novamente
docker-compose up -d

# Reconfigurar InfluxDB e Grafana do zero
```

### Modo debug no ESP32

Adicione ao código:
```cpp
#define DEBUG 1

#ifdef DEBUG
  #define DEBUG_PRINT(x) Serial.print(x)
  #define DEBUG_PRINTLN(x) Serial.println(x)
#else
  #define DEBUG_PRINT(x)
  #define DEBUG_PRINTLN(x)
#endif

// Uso:
DEBUG_PRINTLN("Conectando WiFi...");
```

---

**✅ Problema resolvido?** Ótimo! Considere documentar a solução para ajudar outros.

**❓ Ainda travado?** Abra uma issue no GitHub com:
- Descrição do problema
- Logs relevantes
- Código modificado (se aplicável)
- Versão do hardware/software
