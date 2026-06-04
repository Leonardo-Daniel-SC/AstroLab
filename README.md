# 🚀 AstroLab — Sistema de Monitoramento para Fabricação em Missão Espacial

Sistema embarcado desenvolvido em Arduino para monitoramento de ambiente em missões espaciais. O dispositivo coleta dados de temperatura e pressão atmosférica em tempo real, controla LEDs de status, gerencia um menu de seleção de peças e registra eventos na EEPROM — garantindo que a fabricação por impressão 3D só ocorra em condições ambientais seguras.

---

## 🔗 Simulação no Wokwi

[![Simular no Wokwi](https://img.shields.io/badge/Wokwi-Simular%20Projeto-brightgreen?logo=data:image/svg+xml;base64,PHN2ZyB4bWxucz0iaHR0cDovL3d3dy53My5vcmcvMjAwMC9zdmciIHZpZXdCb3g9IjAgMCAyNCAyNCI+PHBhdGggZmlsbD0id2hpdGUiIGQ9Ik0xMiAyQzYuNDggMiAyIDYuNDggMiAxMnM0LjQ4IDEwIDEwIDEwIDEwLTQuNDggMTAtMTBTMTcuNTIgMiAxMiAyek0xMCAyMHYtNmw4IDMtOCAzeiIvPjwvc3ZnPg==)](https://wokwi.com/projects/465766610428746753)

**👉 [https://wokwi.com/projects/465766610428746753](https://wokwi.com/projects/465766610428746753)**

---

## 👥 Equipe — AsiaDev

| Nome | RM |
|---|---|
| Bernardo Suk Ju | RM568968 |
| Leonardo Daniel | RM574142 |
| Matheus da Costa | RM573172 |
| Matheus Tamataya | RM572842 |
| Vinycius Lu | RM569300 |

---

## 🛠️ Componentes e Hardware

| Componente | Função |
|---|---|
| Arduino Uno | Microcontrolador principal |
| BMP180 | Sensor de temperatura e pressão |
| LCD I2C 16x2 | Display de informações |
| RTC DS1307 | Relógio em tempo real |
| EEPROM interna | Registro de eventos e configurações |
| LED Verde | Status: ambiente liberado |
| LED Amarelo | Status: aviso — margem de segurança |
| LED Vermelho | Status: bloqueado — fora dos limites |
| Buzzer | Alarme sonoro em estado crítico |
| Botão Vermelho (pino 3) | Liga/desliga (através de pressão longa por 2s) |
| Botão Próximo (pino 4) | Navega entre opções |
| Botão Confirmar (pino 5) | Confirma seleção / inicia fabricação |

---

## ⚙️ Funcionalidades

- **Monitoramento contínuo** de temperatura e pressão a cada 30 segundos
- **Três estados de operação** com feedback visual e sonoro:
  - 🟢 **Liberado** — condições ideais para impressão
  - 🟡 **Aviso** — dentro da margem de segurança (LED amarelo piscando)
  - 🔴 **Bloqueado** — fora dos limites seguros (LED vermelho + buzzer)
- **Menu de seleção de peças** (Coifa, Suporte, Tubeira, Tanque, Engrenagem)
- **Controle de estoque de filamento** com persistência em EEPROM
- **Suporte a dois idiomas**: Português e Inglês
- **Suporte a duas unidades de temperatura**: Celsius e Fahrenheit
- **Configurações salvas** em EEPROM (idioma + unidade)
- **Log de eventos** com timestamp via RTC
- **Liga/desliga** por pressão longa (2s) no botão vermelho — tela apaga e sistema fica inativo sem perder o estado atual

---

## 📖 Como Usar o Sistema

### 1. Inicialização
Ao ligar o Arduino, o sistema exibe uma animação de boas-vindas no LCD e em seguida abre o **menu de configuração**.

### 2. Configuração de idioma e unidade de temperatura
- O LCD exibe as opções de idioma (**Português / Inglês**)
- Use o **Botão Próximo** (Botão Verde) para alternar entre as opções
- Pressione o **Botão Confirmar** (Botão Azul) para selecionar
- Em seguida, escolha a unidade de temperatura (**Celsius / Fahrenheit**) da mesma forma
- Se já houver uma configuração salva, o sistema pergunta se deseja mantê-la (`OK=manter  >=cfg`)
  - **Botão Confirmar** → mantém a configuração salva
  - **Botão Próximo** → abre o menu de reconfiguração
- Se nenhum botão for pressionado em 10 segundos, o sistema usa o padrão: **Português + Celsius**

### 3. Seleção de peça
- O LCD exibe `Escolha peça` com o nome da peça atual
- Use o **Botão Próximo** para navegar entre as 5 opções:
  - Coifa / Suporte / Tubeira / Tanque / Engrenagem
- Pressione o **Botão Confirmar** para confirmar a peça desejada

### 4. Monitoramento do ambiente
Após a seleção, o sistema entra em modo de monitoramento contínuo:

| LED | Significado | Ação possível |
|---|---|---|
| 🟢 Verde fixo | Ambiente liberado para impressão | Pressione Confirmar para fabricar |
| 🟡 Amarelo piscando | Aviso — próximo dos limites | Aguarde normalização |
| 🔴 Vermelho piscando + buzzer | Bloqueado — fora dos limites seguros | Impressão impedida automaticamente |

### 5. Fabricação de uma peça
- Com o LED verde aceso, o LCD exibe `Pressione OK para fabricar`
- Pressione o **Botão Confirmar** para iniciar a fabricação
- O sistema consome **10 unidades de filamento** do estoque
- Ao concluir, exibe o estoque restante e retorna ao menu de seleção de peça
- Se o estoque estiver abaixo de 10 unidades, a fabricação é bloqueada com a mensagem `Sem filamento!`

### 6. Desligar e religar
- Mantenha o **Botão Vermelho** pressionado por **2 segundos** para desligar
- A tela apaga e os botões ficam inativos — o sistema **preserva o estado atual**
- Para religar, mantenha o **Botão Vermelho** pressionado por **2 segundos** novamente
- O sistema retoma exatamente de onde parou, sem passar pelo menu de peças novamente

---

## 💻 Linguagem Utilizada

O projeto foi desenvolvido em **C++** (linguagem padrão do Arduino), utilizando o **Wolwi** como ambiente de desenvolvimento. O código faz uso de recursos avançados como:

- `PROGMEM` — armazenamento de strings na memória flash para economizar RAM
- `EEPROM` — leitura e escrita de dados persistentes
- `Wire` (I2C) — comunicação com LCD e RTC

---

## 📚 Bibliotecas Utilizadas

```
LiquidCrystal I2C
RTClib
Adafruit BMP085 Library
Adafruit Unified Sensor
```

---

## 📁 Estrutura do Projeto

```
AstroLab/
├── sketch.ino          # Código-fonte principal (Em C++)
├── diagram.json        # Diagrama de circuito (Wokwi)
├── libraries.txt       # Lista de bibliotecas
└── README.md           # Este arquivo
```

---

## 🚀 Como Executar

**Via Wokwi (simulação):**
1. Acesse [https://wokwi.com/projects/465766610428746753](https://wokwi.com/projects/465766610428746753)
2. Clique em **Play ▶** para iniciar a simulação

**Via Arduino IDE (hardware real):**
1. Instale as bibliotecas listadas em `libraries.txt` pelo Gerenciador de Bibliotecas
2. Conecte os componentes conforme `diagram.json`
3. Faça upload do `sketch.ino` para o Arduino Uno

---
