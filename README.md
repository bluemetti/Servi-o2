# 🏭 Serviço2 - Sistema de Monitoramento IoT com ESP32

Sistema completo de monitoramento industrial usando ESP32, sensores, ESP-NOW, backend Node.js, InfluxDB e Grafana.

![Status](https://img.shields.io/badge/status-active-success.svg)
![Version](https://img.shields.io/badge/version-1.0.0-blue.svg)
![License](https://img.shields.io/badge/license-MIT-green.svg)

## 📋 Índice

- [Sobre o Projeto](#sobre-o-projeto)
- [Arquitetura](#arquitetura)
- [Componentes](#componentes)
- [Funcionalidades](#funcionalidades)
- [Pré-requisitos](#pré-requisitos)
- [Instalação e Configuração](#instalação-e-configuração)
- [Uso](#uso)
- [Estrutura do Projeto](#estrutura-do-projeto)
- [Troubleshooting](#troubleshooting)

## 🎯 Sobre o Projeto

Sistema de monitoramento em tempo real para ambientes industriais (chão de fábrica) que coleta dados de múltiplos sensores e apresenta informações em dashboards interativos.

### Sensores Monitorados

- **🪣 Nível do Tanque de Tinta** (0-100%) via ultrassônico HC-SR04
- **🌡️ Temperatura** (°C) via sensor DHT22
- **💧 Umidade Relativa** (%) via sensor DHT22
- **💡 Luminosidade** (0-4095) via LDR
- **👤 Presença/Movimento** (detectado/não detectado) via sensor PIR

### Principais Características

✅ Comunicação sem fio entre ESP32s usando **ESP-NOW** (baixo consumo)  
✅ Gateway com WiFi que envia dados para backend via **HTTP REST API**  
✅ Armazenamento de séries temporais no **InfluxDB 2.x**  
✅ Dashboards em tempo real no **Grafana** com refresh automático  
✅ Display OLED local mostrando dados em tempo real  
✅ LEDs indicadores de status (verde = OK, vermelho = sem dados)  
✅ Sistema de timeout e detecção de falhas  
✅ Infraestrutura completa em **Docker Compose**  

## 🏗️ Arquitetura

```
┌─────────────────────────────────────────────────────────────────────┐
│                     CHÃO DE FÁBRICA (Físico)                        │
├─────────────────────────────────────────────────────────────────────┤
│                                                                       │
│  ┌──────────────────────┐         ESP-NOW           ┌──────────────┐│
│  │  ESP32 Transmissor   │──────────(2.4GHz)────────▶│ ESP32 Receptor│
│  │                      │         Sem Router         │              ││
│  │  • HC-SR04 (Nível)   │                            │  • Display   ││
│  │  • DHT22 (Temp/Umd)  │                            │    OLED      ││
│  │  • LDR (Luz)         │                            │  • LEDs      ││
│  │  • PIR (Presença)    │                            │              ││
│  └──────────────────────┘                            └───────┬──────┘│
│                                                              │        │
└──────────────────────────────────────────────────────────────┼────────┘
                                                               │
                                                               │ WiFi
                                                               │ HTTP POST
                                                               ▼
┌─────────────────────────────────────────────────────────────────────┐
│                     BACKEND (Docker / Servidor)                     │
├─────────────────────────────────────────────────────────────────────┤
│                                                                       │
│  ┌────────────────┐      ┌──────────────┐      ┌─────────────────┐ │
│  │  Node.js API   │─────▶│  InfluxDB    │─────▶│    Grafana      │ │
│  │  Express       │      │  (Banco TS)  │      │  (Dashboard)    │ │
│  │  Port 3001     │      │  Port 8086   │      │  Port 3000      │ │
│  └────────────────┘      └──────────────┘      └─────────────────┘ │
│         │                                                             │
│         └─ POST /api/readings                                        │
│            (JSON com dados dos sensores)                             │
│                                                                       │
└─────────────────────────────────────────────────────────────────────┘
                                │
                                ▼
                    ┌───────────────────────┐
                    │  Acesso via Browser   │
                    │  http://IP:3000       │
                    │  (Grafana Dashboard)  │
                    └───────────────────────┘
```

### Fluxo de Dados

1. **ESP32 Transmissor** lê sensores físicos a cada 5s
2. Envia dados via **ESP-NOW** para receptor (sem necessidade de WiFi router)
3. **ESP32 Receptor** recebe, valida e exibe em display OLED
4. A cada 10s, receptor envia via **HTTP POST** para backend
5. **Backend Node.js** valida e grava no **InfluxDB**
6. **Grafana** consulta InfluxDB e atualiza dashboards automaticamente (refresh 5s)

## 🔧 Componentes

### Hardware

| Componente | Quantidade | Descrição |
|-----------|------------|-----------|
| ESP32 Dev Board | 2 | Microcontrolador principal (transmissor + receptor) |
| HC-SR04 | 1 | Sensor ultrassônico (nível do tanque) |
| DHT22 | 1 | Sensor temperatura e umidade |
| LDR | 1 | Fotoresistor (luminosidade) |
| PIR HC-SR501 | 1 | Sensor de presença/movimento |
| SSD1306 OLED 128x64 | 1 | Display I2C para visualização local |
| LEDs (Verde e Vermelho) | 2 | Indicadores de status |
| Resistores 220Ω | 2 | Para LEDs |
| Resistor 10kΩ | 1 | Pull-up DHT22 e divisor LDR |

### Stack Backend

- **Node.js + Express** - API REST
- **InfluxDB 2.7** - Banco de dados de séries temporais
- **Grafana 10.2** - Visualização e dashboards
- **Docker Compose** - Orquestração de containers

## 🚀 Instalação Rápida

```bash
# 1. Clone o repositório
git clone https://github.com/bluemetti/Servi-o2.git
cd Servi-o2

# 2. Suba a infraestrutura
docker-compose up -d

# 3. Configure os ESP32s (ver docs em firmware/)
# 4. Acesse Grafana: http://localhost:3000 (admin/admin)
```

## 📊 Dashboards

Acesse **http://localhost:3000** e veja:
- 📊 Gauge do nível do tanque com alertas coloridos
- 📈 Gráficos temporais de todas as variáveis
- 🌡️ Temperatura e umidade em tempo real
- 💡 Monitoramento de luminosidade
- 👤 Histórico de detecções de presença

## 📚 Documentação Completa

- [Firmware Transmissor](./firmware/esp32_transmitter/README.md) - Montagem e configuração
- [Firmware Receptor](./firmware/esp32_receptor/README.md) - WiFi, HTTP e display
- [Backend API](./backend/README.md) - Endpoints e variáveis de ambiente
- [Setup InfluxDB](./docs/INFLUXDB_SETUP.md) - Buckets, tokens e queries
- [Troubleshooting](./TROUBLESHOOTING.md) - Solução de problemas comuns

## 🐛 Problemas?

Consulte o **[TROUBLESHOOTING.md](./TROUBLESHOOTING.md)** para soluções detalhadas de:
- ESP-NOW não funciona
- WiFi não conecta
- Backend sem dados
- Grafana vazio
- E muito mais...

## 📁 Estrutura

```
Servi-o2/
├── firmware/           # Código ESP32 (transmissor + receptor)
├── backend/            # API Node.js + InfluxDB client
├── grafana/            # Dashboards e provisioning
├── docs/               # Documentação adicional
├── docker-compose.yml  # Infraestrutura completa
└── TROUBLESHOOTING.md
```

## 📝 Licença

MIT License - veja [LICENSE](LICENSE) para detalhes.

---

✅ **Status:** Projeto completo e funcional  
🚀 **Deploy:** Docker Compose  
📊 **Monitoramento:** Grafana + InfluxDB  
🔧 **IoT:** ESP32 + ESP-NOW  

**Dúvidas?** Abra uma issue no GitHub!